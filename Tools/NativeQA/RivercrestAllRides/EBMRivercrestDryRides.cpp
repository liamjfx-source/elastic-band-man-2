#include "EBMWorld.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace {
const FName GateTag(TEXT("EBM_RIVERCREST_DRY_RIDE"));
const FName PartTag(TEXT("EBM_RIVERCREST_DRY_MOVING"));
FString Value(const AActor& A,const TCHAR* Prefix)
{
    for(FName Key:A.Tags){FString S=Key.ToString();if(S.RemoveFromStart(Prefix))return S;}
    return {};
}
bool XYZ(const FString& S,FVector& Out)
{
    TArray<FString> P;S.ParseIntoArray(P,TEXT(","));
    if(P.Num()!=3||!P[0].IsNumeric()||!P[1].IsNumeric()||!P[2].IsNumeric())return false;
    Out=FVector(FCString::Atod(*P[0]),FCString::Atod(*P[1]),FCString::Atod(*P[2]));
    return !Out.ContainsNaN()&&Out.GetAbsMax()<2000000.;
}
bool SafeFloor(AEBMCharacter& H,const FVector& Foot,FVector& Center)
{
    const auto* C=H.GetCapsuleComponent();
    const FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMDryRideFloor),false,&H);
    FHitResult Hit;
    if(!H.GetWorld()->LineTraceSingleByProfile(Hit,Foot+FVector(0,0,95),Foot-FVector(0,0,150),TEXT("Pawn"),Q)
       ||!H.GetCharacterMovement()->IsWalkable(Hit))return false;
    Center=Hit.ImpactPoint+FVector(0,0,C->GetScaledCapsuleHalfHeight()+5.);
    return !H.GetWorld()->OverlapBlockingTestByProfile(Center,FQuat::Identity,TEXT("Pawn"),
        FCollisionShape::MakeCapsule(C->GetScaledCapsuleRadius()-1.f,C->GetScaledCapsuleHalfHeight()-1.f),Q);
}

struct FMoving
{
    TWeakObjectPtr<AActor> Actor;
    FTransform Home;
    bool bUpright=false;
    TArray<TPair<TWeakObjectPtr<UPrimitiveComponent>,ECollisionEnabled::Type>> Collision;
};
struct FRide
{
    TWeakObjectPtr<ATargetPoint> Gate;
    FString Id,Name,Mode;
    FVector Pivot,Seat,Exit;
    TArray<FVector> Path;
    TArray<double> Distance;
    TArray<FMoving> Parts;
    FVector Axis=FVector::ZeroVector;
    double Duration=18.,Height=820.;
    bool bClosed=false;
};
}
struct FRivercrestDryRuntime
{
    TArray<FRide> Rides;
    int32 Active=INDEX_NONE;
    int32 Markers=0;
    bool bCached=false,bSmoke=false,bReturned=false;
    TWeakObjectPtr<AEBMCharacter> Hero;
    TWeakObjectPtr<UPoseableMeshComponent> SeatedMesh;
    bool bOriginalMeshVisible=true;
    FVector Board=FVector::ZeroVector;
    double Elapsed=0., PartTravel=0., HeroTravel=0.;
};

namespace {
bool Decode(ATargetPoint& G,FRide& R)
{
    R.Gate=&G;
    R.Id=Value(G,TEXT("RideId="));
    R.Name=Value(G,TEXT("RideName="));
    R.Mode=Value(G,TEXT("RideProfile=")).ToLower();
    if(R.Id.IsEmpty()||!XYZ(Value(G,TEXT("RideCenter=")),R.Pivot)||
       !XYZ(Value(G,TEXT("RideSeat=")),R.Seat)||!XYZ(Value(G,TEXT("RideExit=")),R.Exit))return false;
    XYZ(Value(G,TEXT("RideAxis=")),R.Axis);R.Axis=R.Axis.GetSafeNormal();
    const FString Height=Value(G,TEXT("RideHeight="));
    if(Height.IsNumeric())R.Height=FMath::Clamp(FCString::Atod(*Height),100.,4800.);
    if(R.Name.IsEmpty())R.Name=R.Id;
    const bool bRail=R.Mode==TEXT("train")||R.Mode==TEXT("drive")||R.Mode==TEXT("slide")||
                     R.Mode==TEXT("darkride")||R.Mode==TEXT("helter")||R.Mode==TEXT("dark");
    if(!bRail)
    {
        if(R.Mode==TEXT("spin"))R.Duration=18.;
        else if(R.Mode==TEXT("wheel"))R.Duration=35.;
        else if(R.Mode==TEXT("swing"))R.Duration=19.;
        else if(R.Mode==TEXT("tower"))R.Duration=18.;
        else return false;
        return true;
    }
    TArray<TPair<int32,FVector>> P;
    for(FName Tag:G.Tags)
    {
        FString S=Tag.ToString(),I,Coord;FVector At;
        if(S.RemoveFromStart(TEXT("RidePoint="))&&S.Split(TEXT(":"),&I,&Coord)&&I.IsNumeric()&&XYZ(Coord,At))
            P.Emplace(FCString::Atoi(*I),At);
    }
    if(P.Num()<3||P.Num()>1000)return false;
    P.Sort([](const auto& A,const auto& B){return A.Key<B.Key;});
    for(const auto& Q:P)
    {
        if(Q.Key!=R.Path.Num())return false;
        const double Seg=R.Path.IsEmpty()?0.:FVector::Dist(R.Path.Last(),Q.Value);
        if(!R.Path.IsEmpty()&&(Seg<.3||Seg>4000.))return false;
        R.Distance.Add((R.Distance.IsEmpty()?0.:R.Distance.Last())+Seg);R.Path.Add(Q.Value);
    }
    R.bClosed=R.Mode!=TEXT("slide")&&R.Mode!=TEXT("helter");
    if(R.bClosed)
    {
        const double Gap=FVector::Dist(R.Path.Last(),R.Path[0]);
        if(Gap>2200.)return false;
        if(Gap>.3){R.Path.Add(R.Path[0]);R.Distance.Add(R.Distance.Last()+Gap);}
    }
    R.Duration=FMath::Clamp(R.Distance.Last()/(R.Mode==TEXT("slide")?475.:385.),9.,55.);
    return true;
}

FVector Sample(const FRide& R,double D)
{
    const double L=R.Distance.Last();
    if(R.bClosed){D=FMath::Fmod(D,L);if(D<0.)D+=L;}else D=FMath::Clamp(D,0.,L);
    int32 Lo=1,Hi=R.Distance.Num()-1;
    while(Lo<Hi){const int32 M=(Lo+Hi)/2;if(R.Distance[M]<D)Lo=M+1;else Hi=M;}
    return FMath::Lerp(R.Path[Lo-1],R.Path[Lo],(D-R.Distance[Lo-1])/(R.Distance[Lo]-R.Distance[Lo-1]));
}
double S3(double T){T=FMath::Clamp(T,0.,1.);return T*T*(3.-2.*T);}
void RideFrame(const FRide& R,double U,FVector& Center,FVector& Offset,FQuat& Spin)
{
    Center=R.Pivot;Offset=FVector::ZeroVector;Spin=FQuat::Identity;
    const double Phase=S3(U),Envelope=S3(U/.21)*S3((1.-U)/.25);
    if(!R.Path.IsEmpty())
    {
        Center=R.Path[0];
        const double At=R.Distance.Last()*Phase;
        Offset=Sample(R,At)-Center;
        const double H0=(Sample(R,105.)-Center).Rotation().Yaw;
        const double H1=(Sample(R,At+105.)-Sample(R,At-105.)).Rotation().Yaw;
        Spin=FQuat(FVector::UpVector,FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(H0,H1)));
        return;
    }
    if(R.Mode==TEXT("spin"))Spin=FQuat(FVector::UpVector,2.*UE_PI*2.*Phase);
    else if(R.Mode==TEXT("wheel"))Spin=FQuat((R.Axis.IsNearlyZero()?FVector::ForwardVector:R.Axis),2.*UE_PI*Phase);
    else if(R.Mode==TEXT("swing"))
    {
        // Seat leaves the lowest point along local track, then slows smoothly.
        const FVector Radial=(R.Seat-R.Pivot).GetSafeNormal2D();
        const FVector Axis=Radial.IsNearlyZero()?FVector::YAxisVector:FVector(-Radial.Y,Radial.X,0.);
        Spin=FQuat(R.Axis.IsNearlyZero()?Axis:R.Axis,Envelope*1.03*FMath::Sin(2.*UE_PI*3.*U));
    }
    else if(R.Mode==TEXT("tower"))
        Offset.Z=R.Height*(U<.59?S3(U/.59):(1.-S3((U-.68)/.29)));
}
bool SetSeatedPose(AEBMCharacter& Hero,FRivercrestDryRuntime& S)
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
    const FVector Adjust(-HipLocal.X,-HipLocal.Y,42.-H-HipLocal.Z);
    Relative.AddToTranslation(Adjust);
    Pose->SetRelativeTransform(Relative);
    S.bOriginalMeshVisible=Mesh->IsVisible();
    S.SeatedMesh=Pose;
    Mesh->SetVisibility(false,false);
    return true;
}

void RestoreWalkingMesh(AEBMCharacter& Hero,FRivercrestDryRuntime& S)
{
    if(auto* Pose=S.SeatedMesh.Get())
    {
        Pose->DestroyComponent();
        S.SeatedMesh.Reset();
        if(auto* Mesh=Hero.GetMesh())Mesh->SetVisibility(S.bOriginalMeshVisible,false);
    }
}

void RestoreParts(FRide& R)
{
    for(auto& Part:R.Parts)
    {
        if(auto* A=Part.Actor.Get())A->SetActorTransform(Part.Home,false,nullptr,ETeleportType::TeleportPhysics);
        for(auto& Saved:Part.Collision)if(auto* C=Saved.Key.Get())C->SetCollisionEnabled(Saved.Value);
        Part.Collision.Reset();
    }
}
}

void AEBMController::CacheRivercrestDryRides()
{
    auto* W=GetWorld();
    if(!W)return;
    if(!RivercrestDry.IsValid())RivercrestDry=MakeShared<FRivercrestDryRuntime>();
    auto& S=*RivercrestDry;
    if(S.bCached)return;
    S.bCached=true;
    TMap<FString,int32> Index;
    for(TActorIterator<ATargetPoint> I(W);I;++I)
    {
        if(!I->ActorHasTag(GateTag))continue;
        ++S.Markers;
        FRide R;
        if(!Decode(**I,R)||Index.Contains(R.Id))
        {UE_LOG(LogTemp,Warning,TEXT("EBM_DRY_RIDE_BAD_METADATA %s"),*I->GetName());continue;}
        const FString RideId=R.Id;
        const int32 Added=S.Rides.Add(MoveTemp(R));
        Index.Add(RideId,Added);
    }
    int32 PartMarkers=0,MatchedParts=0,SkippedById=0;
    for(TActorIterator<AActor> I(W);I;++I)
    {
        if(!I->ActorHasTag(PartTag))continue;
        ++PartMarkers;
        const int32* Found=Index.Find(Value(**I,TEXT("RideId=")));
        if(!Found){++SkippedById;continue;}
        auto* Root=I->GetRootComponent();
        if(!Root)continue;
        ++MatchedParts;
        Root->SetMobility(EComponentMobility::Movable);
        S.Rides[*Found].Parts.Add({*I,I->GetActorTransform(),I->ActorHasTag(TEXT("RideUpright")),{}});
    }
    UE_LOG(LogTemp,Display,TEXT("EBM_DRY_RIDE_CACHE rides=%d tagged_parts=%d matched_parts=%d skipped_by_id=%d"),Index.Num(),PartMarkers,MatchedParts,SkippedById);
}

AActor* AEBMController::RivercrestDryRidePrompt()
{
    if(bMiniMapExpanded||bKeyMarkerSettingsOpen||RivercrestRider.IsValid()||RivercrestCoasterRiding())return nullptr;
    auto* H=Cast<AEBMCharacter>(GetPawn());
    if(!H||H->bWaitingAfterWorldFall||H->bGrappling||H->RoofPhase!=AEBMCharacter::ERoofPhase::None||
        !H->GetCharacterMovement()->IsMovingOnGround())return nullptr;
    CacheRivercrestDryRides();
    if(!RivercrestDry||RivercrestDry->Active!=INDEX_NONE)return nullptr;
    const FVector Foot=H->GetActorLocation()-FVector(0,0,H->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    double Best=FMath::Square(280.);AActor* Target=nullptr;
    for(const auto& R:RivercrestDry->Rides)if(auto* G=R.Gate.Get();G&&!R.Parts.IsEmpty())
    {
        const FVector D=Foot-G->GetActorLocation();
        const double Score=D.SizeSquared2D()+FMath::Square(D.Z);
        if(FMath::Abs(D.Z)<125.&&Score<Best){Best=Score;Target=G;}
    }
    return Target;
}

bool AEBMController::TryRivercrestDryRide(AActor* Expected)
{
    if(RivercrestDry&&RivercrestDry->Active!=INDEX_NONE)return true;
    AActor* G=RivercrestDryRidePrompt();
    if(!G||(Expected&&Expected!=G))return false;
    auto* H=CastChecked<AEBMCharacter>(GetPawn());auto& S=*RivercrestDry;
    for(int32 K=0;K<S.Rides.Num();++K)
    {
        auto& R=S.Rides[K];if(R.Gate.Get()!=G)continue;
        FVector Safe;
        if(!SafeFloor(*H,R.Exit,Safe)){H->Notify(TEXT("Ride exit blocked"));return true;}
        if(!SetSeatedPose(*H,S)){H->Notify(TEXT("Ride seating is unavailable"));return true;}
        S.Active=K;S.Hero=H;S.Board=H->GetActorLocation();S.Elapsed=0.;S.PartTravel=0.;S.HeroTravel=0.;S.bReturned=false;
        for(auto& Part:R.Parts)if(auto* A=Part.Actor.Get())
        {
            TInlineComponentArray<UPrimitiveComponent*> Components(A);
            for(auto* C:Components){Part.Collision.Emplace(C,C->GetCollisionEnabled());C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
        }
        CancelMiniMapTravel();StretchOwner.Reset();StretchFlightOwner.Reset();bShowStretchMarker=false;bRoofHintReachable=false;
        H->Target=nullptr;H->bCharging=false;H->Charge=0.;
        H->GetCharacterMovement()->StopMovementImmediately();H->GetCharacterMovement()->DisableMovement();
        H->Notify(R.Name+TEXT(" | Enjoy the ride"));
        return true;
    }
    return false;
}

bool AEBMController::TickRivercrestDryRide(AEBMCharacter& H,float Dt)
{
    CacheRivercrestDryRides();if(!RivercrestDry)return false;auto& S=*RivercrestDry;
    static const bool bQA=FParse::Param(FCommandLine::Get(),TEXT("EBMAllRivercrestDryRidesSmoke"));
    if(bQA&&!S.bSmoke&&GetWorld()->GetTimeSeconds()>3.)
    {
        S.bSmoke=true;int32 Pass=0;
        for(auto& R:S.Rides)
        {
            bool Good=false;
            if(auto* G=R.Gate.Get();G&&!R.Parts.IsEmpty())
            {
                FVector Start;
                if(SafeFloor(H,G->GetActorLocation(),Start))
                {
                    H.SetActorLocation(Start,false,nullptr,ETeleportType::TeleportPhysics);
                    H.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
                    const bool Board=TryRivercrestDryRide(G)&&S.Active!=INDEX_NONE;
                    const bool Seated=Board&&S.SeatedMesh.IsValid()&&!H.GetMesh()->IsVisible();
                    if(Board)
                    {
                        for(int32 I=0;I<1700&&S.Active!=INDEX_NONE;++I)TickRivercrestDryRide(H,.05f);
                        Good=Seated&&!S.SeatedMesh.IsValid()&&H.GetMesh()->IsVisible()&&S.Active==INDEX_NONE&&S.HeroTravel>25.&&S.PartTravel>20.&&S.bReturned&&
                            H.GetCharacterMovement()->IsMovingOnGround();
                        if(S.Active!=INDEX_NONE){RestoreWalkingMesh(H,S);RestoreParts(R);S.Active=INDEX_NONE;S.Hero.Reset();H.GetCharacterMovement()->SetMovementMode(MOVE_Walking);}
                    }
                }
            }
            Pass+=Good;
            UE_LOG(LogTemp,Display,TEXT("EBM_DRY_RIDE_%s id=%s profile=%s parts=%d"),Good?TEXT("PASS"):TEXT("FAIL"),*R.Id,*R.Mode,R.Parts.Num());
        }
        const bool All=S.Markers>=14&&Pass==S.Markers;
        UE_LOG(LogTemp,Display,TEXT("EBM_DRY_RIDES_%s passed=%d tagged=%d decoded=%d"),All?TEXT("PASS"):TEXT("FAIL"),Pass,S.Markers,S.Rides.Num());
        FPlatformMisc::RequestExitWithStatus(false,All?0:79);
        return true;
    }
    if(!S.Rides.IsValidIndex(S.Active))return false;
    auto& R=S.Rides[S.Active];
    if(S.Hero.Get()!=&H){if(auto* Previous=S.Hero.Get())RestoreWalkingMesh(*Previous,S);RestoreParts(R);S.Active=INDEX_NONE;return false;}
    bMiniMapExpanded=false;
    S.Elapsed=FMath::Min(S.Elapsed+FMath::Clamp(double(Dt),0.,.075),R.Duration);
    if(S.Elapsed>=R.Duration)
    {
        FVector Safe;
        S.bReturned=SafeFloor(H,R.Exit,Safe);
        // Try adjacent station paving and the verified departure point. If
        // ground disappeared entirely, release the ride into the existing
        // safe-ground recovery UI rather than trapping the player in a seat.
        bool bSafe=S.bReturned;
        if(!bSafe)
            for(const double Radius:{85.,160.,250.})
            {
                for(const FVector& Dir:{FVector::ForwardVector,-FVector::ForwardVector,FVector::RightVector,-FVector::RightVector})
                    if(SafeFloor(H,R.Exit+Radius*Dir,Safe)){bSafe=true;break;}
                if(bSafe)break;
            }
        if(!bSafe)bSafe=SafeFloor(H,S.Board-FVector(0,0,H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),Safe);
        RestoreParts(R);
        if(!bSafe)
        {
            RestoreWalkingMesh(H,S);
            S.Active=INDEX_NONE;S.Hero.Reset();
            H.HoldAfterWorldFall();
            H.Notify(TEXT("Ride exit blocked. Return to safe ground."));
            return true;
        }
        H.SetActorLocation(Safe,false,nullptr,ETeleportType::TeleportPhysics);
        H.GetCharacterMovement()->StopMovementImmediately();H.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        RestoreWalkingMesh(H,S);
        H.LastStableGround=Safe;H.Notify(R.Name+TEXT(" | Ride complete"));
        S.Active=INDEX_NONE;S.Hero.Reset();return true;
    }
    FVector Pivot,Shift;FQuat Spin;
    RideFrame(R,S.Elapsed/R.Duration,Pivot,Shift,Spin);
    const auto MapPoint=[&](const FVector& X){return Pivot+Shift+Spin.RotateVector(X-Pivot);};
    for(auto& Part:R.Parts)if(auto* A=Part.Actor.Get())
    {
        const FVector At=MapPoint(Part.Home.GetLocation());
        const FQuat Rot=Part.bUpright?Part.Home.GetRotation():Spin*Part.Home.GetRotation();
        A->SetActorTransform(FTransform(Rot,At,Part.Home.GetScale3D()),false,nullptr,ETeleportType::TeleportPhysics);
        S.PartTravel=FMath::Max(S.PartTravel,FVector::Dist(At,Part.Home.GetLocation())+10.*Spin.AngularDistance(FQuat::Identity));
    }
    if(!R.Path.IsEmpty())
    {
        const double At=R.Distance.Last()*S3(S.Elapsed/R.Duration);
        const FVector Tangent=Sample(R,At+105.)-Sample(R,At-105.);
        if(!Tangent.IsNearlyZero())H.SetActorRotation(FRotator(0.,Tangent.Rotation().Yaw,0.));
    }
    else if(R.Mode==TEXT("spin"))
    {
        const FVector Facing=Spin.RotateVector((R.Seat-R.Pivot).GetSafeNormal2D());
        if(!Facing.IsNearlyZero())H.SetActorRotation(FRotator(0.,Facing.Rotation().Yaw,0.));
    }
    // Wheel gondolas stay upright and keep the rider's boarding yaw.
    const FVector Seat=MapPoint(R.Seat);
    S.HeroTravel=FMath::Max(S.HeroTravel,FVector::Dist(Seat,R.Seat));
    H.SetActorLocation(Seat+FVector(0,0,H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3.),
        false,nullptr,ETeleportType::TeleportPhysics);
    return true;
}