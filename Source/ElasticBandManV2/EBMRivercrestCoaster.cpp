#include "EBMWorld.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

struct FRivercrestCoasterRuntime
{
    bool bCached=false,bReturnedAtStation=false,bSmokeRan=false;
    TWeakObjectPtr<ATargetPoint> Gate;
    TWeakObjectPtr<AEBMCharacter> Rider;
    TWeakObjectPtr<UPoseableMeshComponent> SeatedMesh;
    bool bOriginalMeshVisible=true;
    TArray<FVector> Track;
    TArray<double> Distances;
    TArray<TWeakObjectPtr<AActor>> Cars;
    TOptional<FVector> Exit;
    FVector Boarding=FVector::ZeroVector;
    double Travel=0., Speed=0., Peak=0., RideTime=0.;
};

namespace
{
const FName CoasterTag(TEXT("EBM_RIVERCREST_COASTER"));
const FName MovingTrainTag(TEXT("EBM_RIVERCREST_COASTER_TRAIN"));
constexpr double CarPitch=395.;
constexpr double StationSpeed=415.;

bool CoasterXYZ(const FString& Text,FVector& Out)
{
    TArray<FString> P;
    Text.ParseIntoArray(P,TEXT(","),false);
    if(P.Num()!=3||!P[0].IsNumeric()||!P[1].IsNumeric()||!P[2].IsNumeric())return false;
    Out=FVector(FCString::Atod(*P[0]),FCString::Atod(*P[1]),FCString::Atod(*P[2]));
    return !Out.ContainsNaN()&&Out.GetAbsMax()<2000000.;
}

bool StationFooting(AEBMCharacter& Hero,const FVector& Foot,FVector& Out)
{
    const auto* Cap=Hero.GetCapsuleComponent();
    if(!Cap)return false;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMCoasterExit),false,&Hero);
    FHitResult Hit;
    if(!Hero.GetWorld()->LineTraceSingleByProfile(Hit,Foot+FVector(0,0,100.),Foot-FVector(0,0,135.),TEXT("Pawn"),Query)||
        !Hero.GetCharacterMovement()->IsWalkable(Hit))return false;
    const double HH=Cap->GetScaledCapsuleHalfHeight();
    const FVector Center=Hit.ImpactPoint+FVector(0.,0.,HH+5.);
    if(Hero.GetWorld()->OverlapBlockingTestByProfile(Center,FQuat::Identity,TEXT("Pawn"),
       FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius()-1.f,HH-1.f),Query))return false;
    Out=Center;
    return true;
}

bool DecodeTrack(ATargetPoint& Marker,FRivercrestCoasterRuntime& S)
{
    TArray<TPair<int32,FVector>> Sorted;
    TOptional<FVector> Exit;
    for(const FName& Tag:Marker.Tags)
    {
        FString Str=Tag.ToString();
        if(Str.RemoveFromStart(TEXT("CoasterExit=")))
        {
            FVector P;
            if(CoasterXYZ(Str,P))Exit=P;
        }
        else if(Str.RemoveFromStart(TEXT("CoasterPoint=")))
        {
            FVector P;
            FString Index,Text;
            if(Str.Split(TEXT(":"),&Index,&Text)&&Index.Len()<=5&&Index.IsNumeric()&&CoasterXYZ(Text,P))
                Sorted.Emplace(FCString::Atoi(*Index),P);
        }
    }
    if(Sorted.Num()<300||Sorted.Num()>2800||!Exit.IsSet())return false;
    Sorted.Sort([](const auto& L,const auto& R){return L.Key<R.Key;});
    TArray<FVector> Track;
    TArray<double> Distances;
    Track.Reserve(Sorted.Num()+1);
    Distances.Reserve(Sorted.Num()+1);
    for(const auto& P:Sorted)
    {
        if(P.Key!=Track.Num())return false;
        const double Length=Track.IsEmpty()?0.:FVector::Dist(Track.Last(),P.Value);
        if(!Track.IsEmpty()&&(Length<.5||Length>1450.))return false;
        Distances.Add((Distances.IsEmpty()?0.:Distances.Last())+Length);
        Track.Add(P.Value);
    }
    const double Closure=FVector::Dist(Track.Last(),Track[0]);
    if(Closure>850.||FVector::Dist(Track[0],Marker.GetActorLocation())>1250.||
        FVector::Dist(Track[0],Exit.GetValue())>1600.||
        Distances.Last()<20000.||Distances.Last()>500000.)return false;
    if(Closure>.5)
    {
        Distances.Add(Distances.Last()+Closure);
        const FVector FirstPoint=Track[0];
        Track.Add(FirstPoint);
    }
    S.Track=MoveTemp(Track);
    S.Distances=MoveTemp(Distances);
    S.Exit=Exit;
    return true;
}

FVector RailPoint(const FRivercrestCoasterRuntime& S,double Distance)
{
    const double Lap=S.Distances.Last();
    Distance=FMath::Fmod(Distance,Lap);
    if(Distance<0.)Distance+=Lap;
    int32 Lo=1,Hi=S.Distances.Num()-1;
    while(Lo<Hi)
    {
        const int32 Mid=(Lo+Hi)/2;
        if(S.Distances[Mid]<Distance)Lo=Mid+1;
        else Hi=Mid;
    }
    const double D0=S.Distances[Lo-1],D1=S.Distances[Lo];
    return FMath::Lerp(S.Track[Lo-1],S.Track[Lo],FMath::Clamp((Distance-D0)/(D1-D0),0.,1.));
}

FTransform RailFrame(const FRivercrestCoasterRuntime& S,double Distance)
{
    const FVector Center=RailPoint(S,Distance);
    const FVector A=RailPoint(S,Distance-125.),B=RailPoint(S,Distance+125.);
    const FVector Direction=(B-A).GetSafeNormal();
    const FRotator R=FRotationMatrix::MakeFromXZ(Direction,FVector::UpVector).Rotator();
    return FTransform(R,Center);
}

bool SetSeatedPose(AEBMCharacter& Hero,FRivercrestCoasterRuntime& S)
{
    auto* Mesh=Hero.GetMesh();
    if(!Mesh||!Mesh->GetSkeletalMeshAsset())return false;
    const FName Hip(TEXT("pelvis"));
    const FName Thigh[]{TEXT("thigh_l"),TEXT("thigh_r")};
    const FName Calf[]{TEXT("calf_l"),TEXT("calf_r")};
    const FName Foot[]{TEXT("foot_l"),TEXT("foot_r")};
    if(Mesh->GetBoneIndex(Hip)==INDEX_NONE)return false;
    for(int32 I=0;I<2;++I)
        if(Mesh->GetBoneIndex(Thigh[I])==INDEX_NONE||Mesh->GetBoneIndex(Calf[I])==INDEX_NONE||
           Mesh->GetBoneIndex(Foot[I])==INDEX_NONE)return false;
    auto* Pose=NewObject<UPoseableMeshComponent>(&Hero,NAME_None,RF_Transient);
    Hero.AddInstanceComponent(Pose);
    Pose->SetupAttachment(Mesh->GetAttachParent());
    Pose->SetSkinnedAssetAndUpdate(Mesh->GetSkeletalMeshAsset(),true);
    Pose->SetRelativeTransform(Mesh->GetRelativeTransform());
    Pose->SetCollisionProfileName(TEXT("NoCollision"));
    Pose->SetGenerateOverlapEvents(false);
    for(int32 I=0;I<Mesh->GetNumMaterials();++I)Pose->SetMaterial(I,Mesh->GetMaterial(I));
    Pose->RegisterComponent();
    Pose->CopyPoseFromSkeletalComponent(Mesh);
    Pose->RefreshBoneTransforms();
    const FVector Forward=Mesh->GetComponentTransform().InverseTransformVectorNoScale(Hero.GetActorForwardVector());
    const FVector Up=Mesh->GetComponentTransform().InverseTransformVectorNoScale(FVector::UpVector);
    const FTransform HipPose=Pose->GetBoneTransformByName(Hip,EBoneSpaces::ComponentSpace);
    bool bBent=true;
    for(int32 I=0;I<2;++I)
    {
        const FTransform T=Pose->GetBoneTransformByName(Thigh[I],EBoneSpaces::ComponentSpace);
        const FTransform C=Pose->GetBoneTransformByName(Calf[I],EBoneSpaces::ComponentSpace);
        const FTransform F=Pose->GetBoneTransformByName(Foot[I],EBoneSpaces::ComponentSpace);
        const FVector ThighDir=(Forward-.12*Up).GetSafeNormal();
        const FVector CalfDir=(.14*Forward-Up).GetSafeNormal();
        const FVector TC=(C.GetLocation()-T.GetLocation()).GetSafeNormal();
        const FVector CF=(F.GetLocation()-C.GetLocation()).GetSafeNormal();
        if(TC.IsNearlyZero()||CF.IsNearlyZero()){bBent=false;continue;}
        const FQuat D0=FQuat::FindBetweenNormals(TC,ThighDir);
        const FQuat D1=FQuat::FindBetweenNormals(D0.RotateVector(CF),CalfDir);
        Pose->SetBoneRotationByName(Thigh[I],(D0*T.GetRotation()).Rotator(),EBoneSpaces::ComponentSpace);
        Pose->RefreshBoneTransforms();
        Pose->SetBoneRotationByName(Calf[I],(D1*D0*C.GetRotation()).Rotator(),EBoneSpaces::ComponentSpace);
        Pose->RefreshBoneTransforms();
        Pose->SetBoneRotationByName(Foot[I],F.GetRotation().Rotator(),EBoneSpaces::ComponentSpace);
        Pose->RefreshBoneTransforms();
        const FVector A=Pose->GetBoneLocationByName(Calf[I],EBoneSpaces::ComponentSpace)
                       -Pose->GetBoneLocationByName(Thigh[I],EBoneSpaces::ComponentSpace);
        const FVector B=Pose->GetBoneLocationByName(Foot[I],EBoneSpaces::ComponentSpace)
                       -Pose->GetBoneLocationByName(Calf[I],EBoneSpaces::ComponentSpace);
        bBent&=FVector::DotProduct(A.GetSafeNormal(),Forward)>.83&&
               FVector::DotProduct(B.GetSafeNormal(),Up)<-.82&&
               FMath::Abs(FVector::DotProduct(A.GetSafeNormal(),B.GetSafeNormal()))<.50;
    }
    if(!bBent){Pose->DestroyComponent();return false;}
    FTransform Relative=Mesh->GetRelativeTransform();
    const FVector HipLocal=Relative.TransformPosition(HipPose.GetLocation());
    const double H=Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Adjust(-8.-HipLocal.X,-HipLocal.Y,37.-H-HipLocal.Z);
    Relative.AddToTranslation(Adjust);
    Pose->SetRelativeTransform(Relative);
    S.bOriginalMeshVisible=Mesh->IsVisible();
    S.SeatedMesh=Pose;
    Mesh->SetVisibility(false,false);
    return true;
}

void RestoreWalkingMesh(AEBMCharacter& Hero,FRivercrestCoasterRuntime& S)
{
    if(auto* Pose=S.SeatedMesh.Get())
    {
        Pose->DestroyComponent();
        S.SeatedMesh.Reset();
        if(auto* Mesh=Hero.GetMesh())Mesh->SetVisibility(S.bOriginalMeshVisible,false);
    }
}

void PositionTrain(FRivercrestCoasterRuntime& S)
{
    for(int32 K=0;K<S.Cars.Num();++K)
        if(AActor* Car=S.Cars[K].Get())
            Car->SetActorTransform(RailFrame(S,S.Travel-CarPitch*K),false,nullptr,ETeleportType::TeleportPhysics);
}

bool MakeTrain(UWorld& World,FRivercrestCoasterRuntime& S)
{
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UStaticMesh* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(!Cube||!Cylinder||!Sphere)return false;
    const FLinearColor Brass(.78f,.49f,.10f),Chocolate(.065f,.027f,.022f),Rail(.16f,.18f,.16f),
                       Aqua(.025f,.62f,.57f),Maroon(.55f,.045f,.035f),Bone(.90f,.69f,.34f);
    FActorSpawnParameters Params;
    Params.ObjectFlags|=RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    for(int32 K=0;K<3;++K)
    {
        AActor* Car=World.SpawnActor<AActor>(AActor::StaticClass(),FVector::ZeroVector,FRotator::ZeroRotator,Params);
        if(!Car)
        {
            for(auto& Ptr:S.Cars)if(AActor* Old=Ptr.Get())Old->Destroy();
            S.Cars.Reset();
            return false;
        }
        Car->Tags.Add(MovingTrainTag);
        USceneComponent* Mount=NewObject<USceneComponent>(Car);
        Car->AddInstanceComponent(Mount);
        Car->SetRootComponent(Mount);
        Mount->SetMobility(EComponentMobility::Movable);
        Mount->RegisterComponent();
        S.Cars.Add(Car);
        struct FTrainMaterial {UStaticMesh* Model;FLinearColor Tint;UMaterialInstanceDynamic* Instance;};
        TArray<FTrainMaterial> Palette;
        const auto Piece=[&](UStaticMesh* Model,const FVector& At,const FVector& Size,const FLinearColor& Tint,
                             const FRotator& Rotation=FRotator::ZeroRotator)
        {
            auto* Shape=NewObject<UStaticMeshComponent>(Car);
            Car->AddInstanceComponent(Shape);
            Shape->SetupAttachment(Mount);
            Shape->SetMobility(EComponentMobility::Movable);
            Shape->SetStaticMesh(Model);
            Shape->SetCollisionProfileName(TEXT("NoCollision"));
            Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Shape->SetGenerateOverlapEvents(false);
            Shape->SetCanEverAffectNavigation(false);
            Shape->SetRelativeLocationAndRotation(At,Rotation);
            Shape->SetRelativeScale3D(Size/100.);
            Shape->RegisterComponent();
            for(const auto& M:Palette)if(M.Model==Model&&M.Tint==Tint){if(M.Instance)Shape->SetMaterial(0,M.Instance);return;}
            auto* Mat=Shape->CreateDynamicMaterialInstance(0);
            if(Mat)
            {
                Mat->SetVectorParameterValue(TEXT("Color"),Tint);
                Mat->SetVectorParameterValue(TEXT("BaseColor"),Tint);
                Mat->SetVectorParameterValue(TEXT("Base Color"),Tint);
            }
            Palette.Add({Model,Tint,Mat});
        };
        const FLinearColor Coach=K==1?Aqua:Maroon;
        Piece(Cube,FVector(0,0,41),FVector(355,181,43),Brass);
        Piece(Cube,FVector(-4,0,62),FVector(341,169,19),Chocolate);
        for(double Side:{-1.,1.})
        {
            Piece(Cube,FVector(-12,Side*83.,76),FVector(312,14,62),Coach);
            Piece(Cube,FVector(-12,Side*89.,94),FVector(291,6,13),Bone);
            Piece(Cube,FVector(-75,Side*67.,121),FVector(105,5,12),Brass,FRotator(0,0,0));
            for(double X:{-126.,116.})
            {
                Piece(Cylinder,FVector(X,Side*75.,19),FVector(64,64,32),Rail,FRotator(0,0,90.));
                Piece(Cylinder,FVector(X,Side*89.,19),FVector(26,26,11),Brass,FRotator(0,0,90.));
            }
        }
        Piece(Sphere,FVector(145.,0.,83.),FVector(124,172,76),Coach);
        Piece(Cube,FVector(136,0,74),FVector(17,143,47),Coach);
        Piece(Cube,FVector(-163,0,82),FVector(19,163,58),Coach);
        for(double X:{-99.,30.})
        {
            Piece(Cube,FVector(X,0,81),FVector(81,117,23),Chocolate);
            Piece(Cube,FVector(X-38.,0,105),FVector(20,115,74),Coach,FRotator(-10.,0,0));
            Piece(Cube,FVector(X-32.,0,117),FVector(8,101,39),Chocolate,FRotator(-10.,0,0));
        }
        Piece(Cube,FVector(-184,0,37),FVector(41,44,24),Rail);
        if(K==0)
        {
            Piece(Cylinder,FVector(197,0,101),FVector(34,34,19),Brass,FRotator(90.,0,0));
            Piece(Sphere,FVector(209,0,101),FVector(8,25,25),Bone);
        }
    }
    PositionTrain(S);
    return true;
}
}

void AEBMController::CacheRivercrestCoaster()
{
    UWorld* World=GetWorld();
    if(!World)return;
    if(!RivercrestCoaster.IsValid())RivercrestCoaster=MakeShared<FRivercrestCoasterRuntime>();
    auto& S=*RivercrestCoaster;
    if(S.bCached)return;
    S.bCached=true;
    for(TActorIterator<ATargetPoint> It(World);It;++It)
    {
        if(!It->ActorHasTag(CoasterTag))continue;
        if(DecodeTrack(**It,S)&&MakeTrain(*World,S))
        {
            S.Gate=*It;
            UE_LOG(LogTemp,Display,TEXT("EBM_COASTER_TRACK_LOADED points=%d length=%.1fm cars=%d"),
                S.Track.Num(),S.Distances.Last()/100.,S.Cars.Num());
            return;
        }
        UE_LOG(LogTemp,Warning,TEXT("EBM_COASTER_TRACK_INVALID %s"),*It->GetActorNameOrLabel());
    }
}

AActor* AEBMController::RivercrestCoasterPrompt()
{
    if(bMiniMapExpanded||bKeyMarkerSettingsOpen||RivercrestRider.IsValid())return nullptr;
    const auto* Hero=Cast<AEBMCharacter>(GetPawn());
    if(!Hero||Hero->bWaitingAfterWorldFall||Hero->bGrappling||
        Hero->RoofPhase!=AEBMCharacter::ERoofPhase::None||!Hero->GetCharacterMovement()->IsMovingOnGround())return nullptr;
    CacheRivercrestCoaster();
    if(!RivercrestCoaster||RivercrestCoaster->Rider.IsValid())return nullptr;
    ATargetPoint* Gate=RivercrestCoaster->Gate.Get();
    if(!Gate)return nullptr;
    const FVector Foot=Hero->GetActorLocation()-FVector(0,0,Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const FVector Delta=Foot-Gate->GetActorLocation();
    return Delta.SizeSquared2D()<=FMath::Square(315.)&&FMath::Abs(Delta.Z)<=130.?Gate:nullptr;
}

bool AEBMController::TryRivercrestCoaster(AActor* Expected)
{
    // While aboard, absorb repeated interact presses without starting a different ride.
    if(RivercrestCoaster&&RivercrestCoaster->Rider.IsValid())return true;
    AActor* Gate=RivercrestCoasterPrompt();
    if(!Gate||(Expected&&Gate!=Expected))return false;
    auto* Hero=CastChecked<AEBMCharacter>(GetPawn());
    auto& S=*RivercrestCoaster;
    FVector Safe;
    if(!S.Exit.IsSet()||!StationFooting(*Hero,S.Exit.GetValue(),Safe))
    {
        Hero->Notify(TEXT("Coaster station exit is blocked. Ride paused."));
        return true;
    }
    if(!SetSeatedPose(*Hero,S)){Hero->Notify(TEXT("Coaster seat pose unavailable."));return true;}
    S.Rider=Hero;
    S.Boarding=Hero->GetActorLocation();
    S.Travel=0.;S.Peak=0.;S.RideTime=0.;S.Speed=StationSpeed;S.bReturnedAtStation=false;
    bMiniMapExpanded=false;
    CancelMiniMapTravel();
    StretchOwner.Reset();StretchFlightOwner.Reset();
    bShowStretchMarker=false;bRoofHintReachable=false;
    Hero->Target=nullptr;Hero->bCharging=false;Hero->Charge=0.;
    Hero->GetCharacterMovement()->StopMovementImmediately();
    Hero->GetCharacterMovement()->DisableMovement();
    Hero->Notify(TEXT("Rivercrest Skyway | Enjoy the ride!"));
    return true;
}

bool AEBMController::TickRivercrestCoaster(AEBMCharacter& Hero,float Dt)
{
    CacheRivercrestCoaster();
    if(!RivercrestCoaster)return false;
    auto& S=*RivercrestCoaster;
    static const bool bSmoke=FParse::Param(FCommandLine::Get(),TEXT("EBMRivercrestCoasterSmoke"));
    if(bSmoke&&!S.bSmokeRan&&GetWorld()->GetTimeSeconds()>3.)
    {
        S.bSmokeRan=true;
        bool bPlaced=false;
        bool bBoarded=false;
        bool bTrainMoved=false,bSeated=false;
        bool bActualExit=false;
        if(AActor* Gate=S.Gate.Get())
        {
            const auto Foot=Gate->GetActorLocation();
            FVector Stand;
            for(const FVector& Offset : {FVector::ZeroVector,FVector(55.,0.,0.),FVector(-55.,0.,0.),
                                        FVector(0.,55.,0.),FVector(0.,-55.,0.)})
            {
                if(!StationFooting(Hero,Foot+Offset,Stand))continue;
                Hero.SetActorLocation(Stand,false,nullptr,ETeleportType::TeleportPhysics);
                Hero.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
                bPlaced=true;
                bBoarded=TryRivercrestCoaster(Gate)&&S.Rider.Get()==&Hero;
                break;
            }
            if(bBoarded)
            {
                bSeated=S.SeatedMesh.IsValid()&&!Hero.GetMesh()->IsVisible();
                const FVector Initial=S.Cars[0]->GetActorLocation();
                for(int32 I=0;I<8000&&S.Rider.IsValid();++I)
                {
                    TickRivercrestCoaster(Hero,.05f);
                    if(!bTrainMoved)
                        if(AActor* First=S.Cars[0].Get())
                            bTrainMoved=S.Travel>1500.&&FVector::DistSquared(Initial,First->GetActorLocation())>FMath::Square(800.);
                }
                FVector ExitCenter;
                bActualExit=S.bReturnedAtStation&&S.Exit.IsSet()&&StationFooting(Hero,S.Exit.GetValue(),ExitCenter)&&
                    FVector::Dist(ExitCenter,Hero.GetActorLocation())<50.;
            }
        }
        const double Length=S.Distances.IsEmpty()?0.:S.Distances.Last();
        const bool bPass=bPlaced&&bBoarded&&bSeated&&!S.SeatedMesh.IsValid()&&Hero.GetMesh()->IsVisible()&&bTrainMoved&&!S.Rider.IsValid()&&bActualExit&&
            Hero.GetCharacterMovement()->IsMovingOnGround()&&S.Cars.Num()==3&&S.Travel>=Length-1.&&
            S.Peak>900.&&S.RideTime>10.;
        UE_LOG(LogTemp,Display,
            TEXT("EBM_RIVERCREST_COASTER_%s start_floor=%d boarded=%d seated=%d train_moved=%d station_exit=%d cars=%d points=%d lap_m=%.1f elapsed_s=%.2f peak_kph=%.1f"),
            bPass?TEXT("PASS"):TEXT("FAIL"),bPlaced,bBoarded,bSeated,bTrainMoved,bActualExit,S.Cars.Num(),S.Track.Num(),
            S.Travel/100.,S.RideTime,S.Peak*.036);
        FPlatformMisc::RequestExitWithStatus(false,bPass?0:7);
        return true;
    }
    if(S.Rider.Get()!=&Hero)return false;
    bMiniMapExpanded=false;
    const double Length=S.Distances.Last();
    double Remaining=FMath::Clamp<double>(Dt,0.,.135);
    while(Remaining>UE_DOUBLE_SMALL_NUMBER&&S.Travel<Length)
    {
        const double Step=FMath::Min(Remaining,.028);
        const FVector Dir=(RailPoint(S,S.Travel+150.)-RailPoint(S,S.Travel-30.)).GetSafeNormal();
        // Powered departure and anti-rollback drive on climbs; downhill
        // acceleration comes from gravity, not a boost or camera multiplier.
        double Accel=-Dir.Z*980.665-(28.+.000011*S.Speed*S.Speed);
        if(Dir.Z>.075&&S.Speed<1450.)Accel=FMath::Max(Accel,FMath::Min(300.,(1450.-S.Speed)*2.));
        if(S.Travel<2200.)Accel=FMath::Max(Accel,290.);
        const double Left=Length-S.Travel;
        double Allowed=3460.;
        // Anticipate tight bends from smoothed changes in heading over 12 m.
        // Examine the next 28 m and approach the tightest cap progressively.
        for(double Look:{0.,700.,1400.,2100.,2800.})
        {
            const double At=S.Travel+Look;
            const FVector In=(RailPoint(S,At)-RailPoint(S,At-600.)).GetSafeNormal2D();
            const FVector Out=(RailPoint(S,At+600.)-RailPoint(S,At)).GetSafeNormal2D();
            const double Curvature=(Out-In).Size()/600.;
            const double Corner=FMath::Clamp(FMath::Sqrt(1450./FMath::Max(Curvature,.000001)),1500.,3460.);
            Allowed=FMath::Min(Allowed,FMath::Sqrt(FMath::Square(Corner)+2.*740.*Look));
        }
        const double StationEnvelope=FMath::Sqrt(2.*425.*Left);
        Allowed=FMath::Min(Allowed,StationEnvelope);
        const double Floor=Left<2400.?0.:(Dir.Z>.075?670.:610.);
        Accel=Left<2400.?FMath::Max(Accel,42.):Accel; // Creep drive releases into the platform brake.
        S.Speed=FMath::Clamp(S.Speed+Accel*Step,Floor,3460.);
        // Brake with bounded deceleration rather than snapping to the envelope.
        if(S.Speed>Allowed)S.Speed=FMath::Max(Allowed,S.Speed-850.*Step);
        S.Peak=FMath::Max(S.Peak,S.Speed);
        S.Travel=FMath::Min(S.Travel+S.Speed*Step,Length);
        S.RideTime+=Step;
        Remaining-=Step;
    }
    PositionTrain(S);
    if(S.Travel>=Length)
    {
        S.Speed=0.; // Full stop before checking the disembarkation floor.
        FVector Land=S.Boarding;
        S.bReturnedAtStation=S.Exit.IsSet()&&StationFooting(Hero,S.Exit.GetValue(),Land);
        if(!S.bReturnedAtStation)
        {
            const FVector StartFoot=S.Boarding-FVector(0.,0.,Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
            bool bBackup=false;
            for(const FVector& Offset:{FVector::ZeroVector,FVector(80,0,0),FVector(-80,0,0),FVector(0,80,0),FVector(0,-80,0)})
                if(StationFooting(Hero,StartFoot+Offset,Land)){bBackup=true;break;}
            if(!bBackup)
            {
                Hero.Notify(TEXT("Station blocked. Waiting to disembark."));
                return true;
            }
        }
        Hero.SetActorLocation(Land,false,nullptr,ETeleportType::TeleportPhysics);
        Hero.GetCharacterMovement()->StopMovementImmediately();
        Hero.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        Hero.LastStableGround=Land;
        RestoreWalkingMesh(Hero,S);
        S.Rider.Reset();
        Hero.Notify(S.bReturnedAtStation?TEXT("Back at Rivercrest Station."):TEXT("Ride complete. Back at the boarding gate."));
        return true;
    }
    const FTransform CarFrame=RailFrame(S,S.Travel);
    // Keep the capsule vertical. Placing its centre above the upholstered front
    // seat lets the regular third-person arm and independent orbit follow it.
    const FVector Seat=CarFrame.TransformPosition(FVector(39.,0.,67.));
    Hero.SetActorLocation(Seat+FVector(0.,0.,Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),
                        false,nullptr,ETeleportType::TeleportPhysics);
    Hero.SetActorRotation(FRotator(0.,CarFrame.Rotator().Yaw,0.));
    return true;
}