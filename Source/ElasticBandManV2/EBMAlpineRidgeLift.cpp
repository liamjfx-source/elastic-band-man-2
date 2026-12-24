#include "EBMWorld.h"
#include "Animation/AnimSequence.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextRenderActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

bool EBMTestSkiFit(AEBMCharacter&,AEBMController&);
namespace {
struct FLiftRun
{
    FVector Lower,Upper,LowerWalk,UpperWalk;
    TWeakObjectPtr<AActor> LowerPrompt,UpperPrompt;
    TWeakObjectPtr<AEBMCharacter> Rider;
    TWeakObjectPtr<AStaticMeshActor> Carrier;
    TArray<TWeakObjectPtr<AStaticMeshActor>> EmptyChairs;
    double Started=0,Travel=31.,Rise=0.,Hook=105.;
    bool bVillage=false;
    double SummitYaw=0.;
    int32 Direction=1;
    FString Route;
    bool bOriginalMeshVisible=true;
    TWeakObjectPtr<UPoseableMeshComponent> SeatedMesh;
};
TMap<TWeakObjectPtr<UWorld>,FLiftRun> Runs;
TMap<TWeakObjectPtr<UWorld>,TArray<FLiftRun>> Supplements;
bool SeatLiftHero(AEBMCharacter& Hero,FLiftRun& S)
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
    const FVector Adjust(-8.-HipLocal.X,-HipLocal.Y,-46.-HipLocal.Z);
    Relative.AddToTranslation(Adjust);
    Pose->SetRelativeTransform(Relative);
    S.bOriginalMeshVisible=Mesh->IsVisible();
    S.SeatedMesh=Pose;
    Mesh->SetVisibility(false,false);
    return true;
}

void RestoreLiftHero(AEBMCharacter& Hero,FLiftRun& S)
{
    if(auto* Pose=S.SeatedMesh.Get())
    {
        Pose->DestroyComponent();
        S.SeatedMesh.Reset();
        if(auto* Mesh=Hero.GetMesh())Mesh->SetVisibility(S.bOriginalMeshVisible,false);
    }
}

const FName LiftTag(TEXT("EBM_RIDGE_LIFT_BOARD"));
bool AlpineWorld(const UWorld* World)
{
    return World && World->IsGameWorld() && World->GetNetMode()==NM_Standalone &&
          World->GetOutermost()->GetName().Contains(TEXT("AlpineSkiTrade"));
}
bool Ground(UWorld& W,const AActor* Ignore,double X,double Y,FVector& Out)
{
    FHitResult Hit;
    const FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMRidgeChairGround),true,Ignore);
    const double Expected=X < -22000. ? (Y>71000. ? 13778. : 13981.) : (X < -8000. ? 5415. : 4210.);
    if (!W.LineTraceSingleByProfile(Hit,FVector(X,Y,Expected+155.),FVector(X,Y,Expected-550.),TEXT("Pawn"),Q)
        || Hit.ImpactNormal.Z<.63) return false;
    Out=Hit.ImpactPoint;
    return true;
}
double EaseAtStations(double U)
{
    constexpr double Edge=.08;
    if(U<Edge)return U*U/(2.*Edge*(1.-Edge));
    if(U>1.-Edge){const double V=1.-U;return 1.-V*V/(2.*Edge*(1.-Edge));}
    return (U-.5*Edge)/(1.-Edge);
}
FVector Track(const FLiftRun& S,double T,double Lane)
{
    const FVector D=(S.Upper-S.Lower).GetSafeNormal2D();
    const double Z=S.bVillage?S.Rise*FMath::Sin(UE_PI*T):35.-105.*FMath::Sin(UE_PI*T);
    return FMath::Lerp(S.Lower,S.Upper,T)+FVector(-D.Y,D.X,0.)*(135.*Lane)+FVector(0,0,Z);
}
FRotator ChairFacing(const FLiftRun& S,int32 Direction)
{
    return FRotator(0,(S.Upper-S.Lower).Rotation().Yaw+(Direction==1?90.:-90.),0);
}
FVector ChairOrigin(const FLiftRun& S,double T,double Lane)
{
    return Track(S,T,Lane)-FVector(0,0,S.Hook);
}
bool VillageFloor(UWorld& W,const FVector& Marker,FVector& Out)
{
    FHitResult Hit;
    const FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMVillageLiftGround),true);
    if(!W.LineTraceSingleByProfile(Hit,Marker+FVector(0,0,120),Marker-FVector(0,0,285),TEXT("Pawn"),Q)
       ||Hit.ImpactNormal.Z<.67)return false;
    Out=Hit.ImpactPoint;
    return true;
}
void BuildVillageRope(UWorld& W,const FLiftRun& S)
{
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(!Cube)return;
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));
    auto Beam=[&](const FVector& A,const FVector& B,double Width)
    {
        FActorSpawnParameters P;P.ObjectFlags|=RF_Transient;
        P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Actor=W.SpawnActor<AStaticMeshActor>((A+B)*.5,(B-A).Rotation(),P);
        if(!Actor)return;
        auto* C=Actor->GetStaticMeshComponent();
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Cube);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(Material)C->SetMaterial(0,Material);
        Actor->SetActorScale3D(FVector(FVector::Dist(A,B)*.01+.012,Width*.01,Width*.01));
        C->SetCastShadow(Width>10.);
    };
    for(int32 Lane:{-1,1})
        for(int32 I=0;I<36;++I)Beam(Track(S,I/36.,Lane),Track(S,(I+1)/36.,Lane),5.);
    for(int32 I=0;I<=8;++I)
    {
        const double T=I/8.;
        const FVector Centre=Track(S,T,0.);
        FHitResult Hit;const FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMVillageLiftPylon),true);
        if(!W.LineTraceSingleByProfile(Hit,Centre,Centre-FVector(0,0,50000.),TEXT("Pawn"),Q))continue;
        Beam(Hit.ImpactPoint,Centre,60.);
        Beam(Track(S,T,-1.45),Track(S,T,1.45),28.);
    }
}
AStaticMeshActor* MakeChair(UWorld& W,UStaticMesh* Mesh,const FVector& Centre,const FRotator& Facing)
{
    if(!Mesh)return nullptr;
    FActorSpawnParameters P;P.ObjectFlags|=RF_Transient;
    P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Chair=W.SpawnActor<AStaticMeshActor>(Centre,Facing,P);
    if(!Chair)return nullptr;
    auto* C=Chair->GetStaticMeshComponent();
    C->SetMobility(EComponentMobility::Movable);
    C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    const double Height=2.*Mesh->GetBounds().BoxExtent.Z;
    if(Height>.01)Chair->SetActorScale3D(FVector(215./Height));
    return Chair;
}
AActor* MakeMarker(UWorld& W,const FVector& GroundPoint,const FString& Text,float Yaw)
{
    FActorSpawnParameters P;P.ObjectFlags|=RF_Transient;
    P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Sign=W.SpawnActor<ATextRenderActor>(GroundPoint+FVector(0,0,178),FRotator(0,Yaw,0),P);
    if(!Sign)return nullptr;
    Sign->Tags.Add(LiftTag);
    auto* C=Sign->GetTextRender();
    C->SetText(FText::FromString(Text));C->SetWorldSize(23.f);
    C->SetHorizontalAlignment(EHTA_Center);
    C->SetTextRenderColor(FColor(152,255,224));
    return Sign;
}
FLiftRun* Config(UWorld* W)
{
    if(!AlpineWorld(W))return nullptr;
    const TWeakObjectPtr<UWorld> Key(W);
    if(auto* S=Runs.Find(Key))return S;
    for(auto I=Runs.CreateIterator();I;++I)if(!I.Key().IsValid())I.RemoveCurrent();
    FVector A,B,AWalk,BWalk;
    FLiftRun S;
    AActor* Village=nullptr;AActor* Summit=nullptr;
    for(TActorIterator<AActor> I(W);I;++I)
    {
        if(I->ActorHasTag(TEXT("EBM_ALPINE_VILLAGE_LIFT_BASE")))Village=*I;
        else if(I->ActorHasTag(TEXT("EBM_ALPINE_VILLAGE_LIFT_SUMMIT")))Summit=*I;
        if(Village&&Summit)break;
    }
    if(Village&&Summit&&VillageFloor(*W,Village->GetActorLocation(),AWalk)&&VillageFloor(*W,Summit->GetActorLocation(),BWalk))
    {
        S.bVillage=true;
        S.SummitYaw=Summit->GetActorRotation().Yaw;
        const FVector D=(BWalk-AWalk).GetSafeNormal2D();
        const FVector Across(-D.Y,D.X,0.);
        S.Lower=AWalk+Across*310.+FVector(0,0,259.);
        S.Upper=BWalk+Across*310.+FVector(0,0,259.);
        S.Travel=FMath::Clamp(FVector::Dist(S.Lower,S.Upper)/820.,24.,115.);
        const FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMVillageLiftClearance),true);
        for(int32 I=2;I<39;++I)
        {
            const double T=I/40.;
            for(double Lane:{-135.,0.,135.})
            {
                const FVector P=FMath::Lerp(S.Lower,S.Upper,T)+Across*Lane;
                FHitResult Hit;
                if(W->LineTraceSingleByProfile(Hit,P+FVector(0,0,18000),P-FVector(0,0,3000),TEXT("Pawn"),Q))
                    S.Rise=FMath::Max(S.Rise,(Hit.ImpactPoint.Z-P.Z+365.)/FMath::Sin(UE_PI*T));
            }
        }
    }
    else
    {
        if(!Ground(*W,nullptr,-10100,70200,A)||!Ground(*W,nullptr,-29800,71200,B)||
           !Ground(*W,nullptr,-10100,69680,AWalk)||!Ground(*W,nullptr,-29800,70600,BWalk))return nullptr;
        S.Lower=A+FVector(0,0,830);S.Upper=B+FVector(0,0,830);
    }
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Generated/BlackwaterSports/SkiChair/SkiChair/StaticMeshes/SkiChair.SkiChair"));
    if(!Mesh)return nullptr;
    const auto Bounds=Mesh->GetBounds();
    S.Hook=(Bounds.Origin.Z+Bounds.BoxExtent.Z)*215./FMath::Max(2.*Bounds.BoxExtent.Z,1.);
    S.LowerWalk=AWalk;S.UpperWalk=BWalk;
    const float SignYaw=(AWalk-BWalk).Rotation().Yaw;
    S.LowerPrompt=MakeMarker(*W,AWalk,S.bVillage?TEXT("VILLAGE EXPRESS / TO SUMMIT"):TEXT("RIDGE CHAIRLIFT / UPHILL"),SignYaw);
    S.UpperPrompt=MakeMarker(*W,BWalk,S.bVillage?TEXT("SUMMIT / RETURN TO SKI HIRE"):TEXT("HIGH RIDGE / RETURN LIFT"),SignYaw+180.f);
    if(S.bVillage)BuildVillageRope(*W,S);
    for(int32 I=0;I<5;++I)S.EmptyChairs.Add(MakeChair(*W,Mesh,ChairOrigin(S,.12+I*.16,(I%2)?-1:1),ChairFacing(S,(I%2)?-1:1)));
    S.Carrier=MakeChair(*W,Mesh,ChairOrigin(S,0.,1),ChairFacing(S,1));
    if(!S.Carrier.IsValid())return nullptr;
    S.Carrier->SetActorHiddenInGame(true);
    TArray<AStaticMeshActor*> Old;
    for(TActorIterator<AStaticMeshActor> I(W);I;++I)
    {
        auto* C=I->GetStaticMeshComponent();
        if(C&&C->GetStaticMesh()==Mesh&& FMath::Abs(I->GetActorLocation().Y-70700.)<1300. &&
           I->GetActorLocation().X>-29900.&&I->GetActorLocation().X< -10000. &&
           !I->HasAnyFlags(RF_Transient))Old.Add(*I);
    }
    for(auto* O:Old)O->SetActorHiddenInGame(true);
    for(TActorIterator<ATextRenderActor> I(W);I;++I)
        if(I->GetTextRender()->Text.ToString().Contains(TEXT("SCENERY PREVIEW"))) I->SetActorHiddenInGame(true);
    UE_LOG(LogTemp,Display,TEXT("EBM_RIDGE_LIFT ready lower=%s upper=%s chairs=%d"),*AWalk.ToCompactString(),*BWalk.ToCompactString(),S.EmptyChairs.Num());
    return &Runs.Add(Key,MoveTemp(S));
}
TArray<FLiftRun>& ExtraLifts(UWorld& W)
{
    const TWeakObjectPtr<UWorld> Key(&W);
    for(auto I=Supplements.CreateIterator();I;++I)if(!I.Key().IsValid())I.RemoveCurrent();
    if(auto* Cached=Supplements.Find(Key))return *Cached;
    auto& Extra=Supplements.Add(Key);
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Generated/BlackwaterSports/SkiChair/SkiChair/StaticMeshes/SkiChair.SkiChair"));
    if(!Mesh)return Extra;
    for(const TCHAR* Id:{TEXT("MEADOW"),TEXT("PARK")})
    {
        const FString Route(Id);
        const FName Low(*(TEXT("EBM_EXTRA_LIFT_BASE_")+Route)), High(*(TEXT("EBM_EXTRA_LIFT_SUMMIT_")+Route));
        AActor* A=nullptr; AActor* B=nullptr;
        for(TActorIterator<AActor> I(&W);I;++I) {
            if(I->ActorHasTag(Low))A=*I;
            if(I->ActorHasTag(High))B=*I;
        }
        FLiftRun L;
        if(!A||!B||!VillageFloor(W,A->GetActorLocation(),L.LowerWalk)||
           !VillageFloor(W,B->GetActorLocation(),L.UpperWalk)||L.UpperWalk.Z-L.LowerWalk.Z<200.)continue;
        const FVector D=(L.UpperWalk-L.LowerWalk).GetSafeNormal2D();
        const FVector Side(-D.Y,D.X,0.);
        L.bVillage=true; L.Route=Route; L.SummitYaw=B->GetActorRotation().Yaw;
        L.Lower=L.LowerWalk+Side*310.+FVector(0,0,259.);
        L.Upper=L.UpperWalk+Side*310.+FVector(0,0,259.);
        L.Travel=FMath::Clamp(FVector::Dist(L.Lower,L.Upper)/720.,18.,95.);
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMExtraLiftClearance),true);
        for(int32 I=2;I<39;++I)for(double Offset:{-135.,0.,135.})
        {
            const double T=I/40.;
            const FVector P=FMath::Lerp(L.Lower,L.Upper,T)+Side*Offset;
            FHitResult Hit;
            if(W.LineTraceSingleByProfile(Hit,P+FVector(0,0,18000),P-FVector(0,0,3000),TEXT("Pawn"),Q))
                L.Rise=FMath::Max(L.Rise,(Hit.ImpactPoint.Z-P.Z+365.)/FMath::Sin(UE_PI*T));
        }
        if(L.Rise>7800.)continue;
        const auto Bounds=Mesh->GetBounds();
        L.Hook=(Bounds.Origin.Z+Bounds.BoxExtent.Z)*215./FMath::Max(2.*Bounds.BoxExtent.Z,1.);
        L.Carrier=MakeChair(W,Mesh,ChairOrigin(L,0.,1),ChairFacing(L,1));
        if(!L.Carrier.IsValid())continue;
        L.Carrier->SetActorHiddenInGame(true);
        const float Yaw=(L.LowerWalk-L.UpperWalk).Rotation().Yaw;
        const FString Display=Route==TEXT("MEADOW")?TEXT("MEADOW BEGINNER CHAIR"):TEXT("PARK RIDGE CHAIR");
        L.LowerPrompt=MakeMarker(W,L.LowerWalk,Display+TEXT(" / UPHILL"),Yaw);
        L.UpperPrompt=MakeMarker(W,L.UpperWalk,Display+TEXT(" / RETURN"),Yaw+180.);
        BuildVillageRope(W,L);
        for(int32 J=0;J<4;++J)L.EmptyChairs.Add(MakeChair(W,Mesh,ChairOrigin(L,.12+J*.2,(J%2)?-1:1),ChairFacing(L,(J%2)?-1:1)));
        UE_LOG(LogTemp,Display,TEXT("EBM_EXTRA_LIFT_READY %s lower=%s upper=%s"),*Route,*L.LowerWalk.ToCompactString(),*L.UpperWalk.ToCompactString());
        Extra.Add(MoveTemp(L));
    }
    return Extra;
}
TArray<FLiftRun*> ActiveLifts(UWorld* W)
{
    TArray<FLiftRun*> L;
    if(!AlpineWorld(W))return L;
    if(auto* Legacy=Config(W))L.Add(Legacy);
    for(auto& R:ExtraLifts(*W))L.Add(&R);
    return L;
}
bool HasKit(const AEBMCharacter& Hero)
{
    return Hero.Inventory.FindRef(TEXT("Rental ski kit"))>0 || Hero.Inventory.FindRef(TEXT("Owned ski kit"))>0;
}
}

namespace
{
struct FPisteSmoke
{
    TArray<FVector> Points;
    TWeakObjectPtr<AEBMCharacter> Rider;
    int32 Progress=0;
    double Start=0.;
    bool bDone=false;
};
FPisteSmoke PisteSmoke;
bool StartLongDescent(AEBMCharacter& Hero,AEBMController& PC,const FLiftRun& S)
{
    PisteSmoke=FPisteSmoke{};
    TArray<FString> Lines;
    if(!FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectSavedDir()/TEXT("AlpineLongPisteRoute.tsv"))))return false;
    for(const FString& Line:Lines)
    {
        TArray<FString> Cols;Line.ParseIntoArrayWS(Cols);
        if(Cols.Num()!=3)return false;
        PisteSmoke.Points.Emplace(FCString::Atod(*Cols[0]),FCString::Atod(*Cols[1]),FCString::Atod(*Cols[2]));
    }
    if(PisteSmoke.Points.Num()<100)return false;
    PC.SetControlRotation(FRotator(-17.,S.SummitYaw,0));
    if(!EBMTestSkiFit(Hero,PC))return false;
    PisteSmoke.Rider=&Hero;
    PisteSmoke.Start=Hero.GetWorld()->GetTimeSeconds();
    return true;
}
}
void EBMDriveLongPisteSmoke(AEBMCharacter& Hero,float& Forward,float& Right,bool& Brake)
{
    if(PisteSmoke.Rider.Get()!=&Hero||PisteSmoke.bDone)return;
    const auto P=Hero.GetActorLocation();
    const double Age=Hero.GetWorld()->GetTimeSeconds()-PisteSmoke.Start;
    static int32 LastWhole=-1; const int32 Whole=FMath::FloorToInt(Age); if(Whole!=LastWhole){LastWhole=Whole; UE_LOG(LogTemp,Display,TEXT("EBM_LONG_DESCENT_TICK s=%d p=%s speed=%.1f mode=%d point=%d"),Whole,*P.ToCompactString(),Hero.GetVelocity().Size2D(),int32(Hero.GetCharacterMovement()->MovementMode),PisteSmoke.Progress);}
    int32 Best=PisteSmoke.Progress;
    double Closest=FVector::DistSquared2D(P,PisteSmoke.Points[Best]);
    for(int32 I=Best+1;I<FMath::Min(PisteSmoke.Progress+22,PisteSmoke.Points.Num());++I)
    {
        const double D=FVector::DistSquared2D(P,PisteSmoke.Points[I]);
        if(D<Closest){Closest=D;Best=I;}
    }
    PisteSmoke.Progress=Best;
    if(Best>=PisteSmoke.Points.Num()-10||Age>125.||Closest>FMath::Square(1500.))
    {
        const bool bOK=Best>=PisteSmoke.Points.Num()-10&&Age>=60.&&Age<=120.;
        UE_LOG(LogTemp,Display,TEXT("EBM_LONG_DESCENT_%s seconds=%.2f points=%d/%d distance_to_course_cm=%.1f"),
            bOK?TEXT("PASS"):TEXT("FAIL"),Age,Best,PisteSmoke.Points.Num(),FMath::Sqrt(Closest));
        PisteSmoke.bDone=true;
        Brake=true;Forward=0.f;Right=0.f;
        return;
    }
    const FVector Goal=PisteSmoke.Points[FMath::Min(Best+5,PisteSmoke.Points.Num()-1)];
    const auto Heading=Hero.GetActorRotation().Yaw;
    const auto Error=FMath::FindDeltaAngleDegrees(Heading,(Goal-P).Rotation().Yaw);
    Right=static_cast<float>(FMath::Clamp(Error/22.,-1.,1.));
    Brake=FMath::Abs(Error)>39.&&Hero.GetVelocity().Size2D()>480.;
    Forward=Brake?0.f:1.f;
}

bool EBMIsRidgePassenger(const AEBMCharacter& Hero)
{
    const TWeakObjectPtr<UWorld> Key(Hero.GetWorld());
    if(const auto* S=Runs.Find(Key);S&&S->Rider.Get()==&Hero)return true;
    if(const auto* R=Supplements.Find(Key))for(const auto& S:*R)if(S.Rider.Get()==&Hero)return true;
    return false;
}
AActor* EBMRidgeLiftPrompt(AEBMController& PC)
{
    AActor* P=PC.GetPawn();
    if(!P||!AlpineWorld(PC.GetWorld()))return nullptr;
    AActor* Best=nullptr;double D=FMath::Square(410.);
    for(auto* S:ActiveLifts(PC.GetWorld()))
    for(auto* Sign:{S->LowerPrompt.Get(),S->UpperPrompt.Get()})
    {
        if(!Sign||S->Rider.IsValid())continue;
        const FVector Delta=Sign->GetActorLocation()-P->GetActorLocation();
        if(FMath::Abs(Delta.Z)>260.)continue;
        if(Delta.SizeSquared2D()<D){D=Delta.SizeSquared2D();Best=Sign;}
    }
    return Best;
}
bool EBMTryRidgeLift(AEBMController& PC,AActor* Expected)
{
    auto* Hero=Cast<AEBMCharacter>(PC.GetPawn());
    auto* Sign=EBMRidgeLiftPrompt(PC);
    if(!Hero||!Sign||(Expected&&Expected!=Sign)||!Hero->HasAuthority())return false;
    if(!HasKit(*Hero)){Hero->Notify(TEXT("Hire skis and boots from the village first"));return true;}
    if(Hero->bGrappling||Hero->RoofPhase!=AEBMCharacter::ERoofPhase::None||!Hero->GetCharacterMovement()->IsMovingOnGround())return true;
    if(EBMIsRidgePassenger(*Hero))return true;
    FLiftRun* S=nullptr;
    for(auto* Candidate:ActiveLifts(PC.GetWorld()))
        if(Sign==Candidate->LowerPrompt.Get()||Sign==Candidate->UpperPrompt.Get()){S=Candidate;break;}
    if(!S||!S->Carrier.IsValid())return false;
    if(!SeatLiftHero(*Hero,*S)){Hero->Notify(TEXT("Chair seat unavailable"));return true;}
    S->Direction=Sign==S->LowerPrompt.Get()?1:-1;
    S->Rider=Hero;S->Started=PC.GetWorld()->GetTimeSeconds();
    auto* Chair=S->Carrier.Get();
    const double Origin=S->Direction==1?0.:1.;
    Chair->SetActorLocationAndRotation(ChairOrigin(*S,Origin,S->Direction),ChairFacing(*S,S->Direction),false,nullptr,ETeleportType::None);
    Chair->SetActorHiddenInGame(false);
    PC.CancelMiniMapTravel();PC.StretchOwner.Reset();PC.StretchFlightOwner.Reset();
    PC.bShowStretchMarker=false;Hero->bCharging=false;Hero->Charge=0;
    Hero->GetCharacterMovement()->StopMovementImmediately();
    Hero->GetCharacterMovement()->DisableMovement();
    Hero->SetBase(static_cast<UPrimitiveComponent*>(nullptr));
    Hero->SetActorRotation(ChairFacing(*S,S->Direction));
    Hero->SetActorLocation(Track(*S,Origin,S->Direction)-FVector(0,0,122.),false,nullptr,ETeleportType::TeleportPhysics);
    Hero->AttachToActor(Chair,FAttachmentTransformRules::KeepWorldTransform);
    Hero->Target=nullptr;
    if(Hero->Arm)Hero->Arm->AddTickPrerequisiteActor(Hero);
    Hero->Notify(S->Direction==1?TEXT("Chairlift to High Ridge"):TEXT("Chairlift to village"));
    UE_LOG(LogTemp,Display,TEXT("EBM_RIDGE_LIFT boarded direction=%d route=%s seated=%d"),S->Direction,*S->Route,S->SeatedMesh.IsValid());
    return true;
}
static void TickOneLift(AEBMCharacter& Hero,UWorld* W,FLiftRun* S)
{
    const double Now=W->GetTimeSeconds();
    const bool bRiding=S->Rider.Get()==&Hero;
    const double U=bRiding?FMath::Clamp((Now-S->Started)/S->Travel,0.,1.):0.;
    const double E=EaseAtStations(U);
    const double T=S->Direction==1?E:1.-E;
    const FVector RidePosition=ChairOrigin(*S,T,S->Direction);
    for(int32 I=0;I<S->EmptyChairs.Num();++I)
        if(auto* Empty=S->EmptyChairs[I].Get())
        {
            const double Cycle=FMath::Fmod(Now/(2.*S->Travel+3.)+I*.2,1.)*2.;
            const int32 Lane=Cycle<1.?1:-1;
            const double At=Cycle<1.?Cycle:2.-Cycle;
            const FVector Pos=ChairOrigin(*S,At,Lane);
            Empty->SetActorLocationAndRotation(Pos,ChairFacing(*S,Lane),false,nullptr,ETeleportType::None);
            Empty->SetActorHiddenInGame(bRiding&&FVector::DistSquared(Pos,RidePosition)<FMath::Square(540.));
        }
    if(!bRiding){
        if(!S->Rider.IsValid())if(auto* Idle=S->Carrier.Get())Idle->SetActorHiddenInGame(true);
        return;
    }
    auto* Chair=S->Carrier.Get();
    if(Chair)Chair->SetActorLocation(RidePosition,false,nullptr,ETeleportType::None);
    if(U>=1.||!Chair)
    {
        FVector Drop=(S->Direction==1?S->UpperWalk:S->LowerWalk)+FVector(0,0,Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+12.);
        RestoreLiftHero(Hero,*S);
        Hero.DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
        if(Hero.Arm)Hero.Arm->RemoveTickPrerequisiteActor(&Hero);
        const FRotator Facing(0,S->bVillage&&S->Direction==1?S->SummitYaw:(S->LowerWalk-S->UpperWalk).Rotation().Yaw,0);
        Hero.SetActorRotation(Facing);
        if(auto* PC=Cast<AEBMController>(Hero.GetController()))PC->SetControlRotation(FRotator(-22.,Facing.Yaw,0.));
        if(W->FindTeleportSpot(&Hero,Drop,Facing))
            Hero.SetActorLocation(Drop,false,nullptr,ETeleportType::TeleportPhysics);
        else Hero.SetActorLocation(Drop+FVector(0,0,90),false,nullptr,ETeleportType::TeleportPhysics);
        Hero.GetCharacterMovement()->SetMovementMode(MOVE_Falling);
        S->Rider.Reset();
        if(Chair)Chair->SetActorHiddenInGame(true);
        Hero.Notify(S->Direction==1?TEXT("Summit | Follow the marked run back to ski hire"):TEXT("Back at the lower lift station"));
        UE_LOG(LogTemp,Display,TEXT("EBM_RIDGE_LIFT disembarked %s route=%s walking_mesh=%d"),*Hero.GetActorLocation().ToCompactString(),*S->Route,Hero.GetMesh()->IsVisible());
    }
}
void EBMRidgeLiftTick(AEBMCharacter& Hero)
{
    for(auto* L:ActiveLifts(Hero.GetWorld()))TickOneLift(Hero,Hero.GetWorld(),L);
}
void EBMSkiAttendant(AEBMCharacter& Hero)
{
    UWorld* W=Hero.GetWorld();
    if(!AlpineWorld(W))return;
    for(TActorIterator<ASkeletalMeshActor> I(W);I;++I)
        if(I->ActorHasTag(TEXT("EBM_SKI_ATTENDANT")))return;
    AActor* Counter=nullptr;
    for(TActorIterator<AStaticMeshActor> I(W);I;++I)
        if(I->ActorHasTag(TEXT("EBM_SKI_RENT"))){Counter=*I;break;}
    if(!Counter)return;
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
    auto* Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
    if(!Mesh)return;
    FActorSpawnParameters S;S.ObjectFlags|=RF_Transient;S.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector CounterPos=Counter->GetActorLocation();
    auto* NPC=W->SpawnActor<ASkeletalMeshActor>(CounterPos+FVector(117,25,-126),FRotator(0,180,0),S);
    if(!NPC)return;
    NPC->Tags.Add(TEXT("EBM_SKI_ATTENDANT"));
    NPC->SetActorEnableCollision(false);
    auto* C=NPC->GetSkeletalMeshComponent();C->SetSkeletalMesh(Mesh);
    if(Idle&&Idle->GetSkeleton()==Mesh->GetSkeleton())C->PlayAnimation(Idle,true);
    UE_LOG(LogTemp,Display,TEXT("EBM_SKI_ATTENDANT ready"));
}
void EBMRidgeLiftSmoke(AEBMCharacter& Hero)
{
    FString Chosen;
    FParse::Value(FCommandLine::Get(),TEXT("EBMExtraLiftSmoke="),Chosen);
    if(!AlpineWorld(Hero.GetWorld()) || (Chosen.IsEmpty()&&!FParse::Param(FCommandLine::Get(),TEXT("EBMRidgeLiftSmoke"))))return;
    FTimerHandle H;
    Hero.GetWorldTimerManager().SetTimer(H,FTimerDelegate::CreateWeakLambda(&Hero,[&Hero,Chosen]
    {
        auto* PC=Cast<AEBMController>(Hero.GetController());
        FLiftRun* S=nullptr;
        if(Chosen.IsEmpty())S=Config(Hero.GetWorld());
        else for(auto* Run:ActiveLifts(Hero.GetWorld()))if(Run->Route.Equals(Chosen,ESearchCase::IgnoreCase)){S=Run;break;}
        if(!PC||!S){UE_LOG(LogTemp,Error,TEXT("EBM_RIDGE_LIFT_SMOKE_FAIL endpoints absent"));return;}
        AActor* Counter=nullptr;
        for(TActorIterator<AStaticMeshActor> I(Hero.GetWorld());I;++I)
            if(I->ActorHasTag(TEXT("EBM_SKI_RENT"))){Counter=*I;break;}
        if(!Counter){UE_LOG(LogTemp,Error,TEXT("EBM_SKI_CIRCUIT_FAIL missing attendant counter"));return;}
        Hero.Money=50;
        const FVector Facing=Counter->GetActorRightVector();
        Hero.SetActorLocation(Counter->GetActorLocation()-Facing*92-FVector(0,0,23),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(Facing.Rotation());
        PC->BuildingInteractPressed();
        const bool bIssued=HasKit(Hero)&&Hero.Money==34;
        if(!bIssued){UE_LOG(LogTemp,Error,TEXT("EBM_SKI_CIRCUIT_FAIL hire not issued"));return;}
        Hero.SetActorLocation(S->LowerWalk+FVector(0,0,Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3),false,nullptr,ETeleportType::TeleportPhysics);
        Hero.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        S->Travel=3.;
        const bool bBoard=EBMTryRidgeLift(*PC,S->LowerPrompt.Get())&&EBMIsRidgePassenger(Hero);
        if(!bBoard){UE_LOG(LogTemp,Error,TEXT("EBM_RIDGE_LIFT_SMOKE_FAIL could not board"));return;}
        FTimerHandle Mid,End;
        Hero.GetWorldTimerManager().SetTimer(Mid,FTimerDelegate::CreateWeakLambda(&Hero,[&Hero,S]
        {
            const double Span=FVector::Dist2D(S->Lower,S->Upper);
            const bool bMid=EBMIsRidgePassenger(Hero)&&FVector::Dist2D(Hero.GetActorLocation(),S->Lower)>.21*Span&&
                FVector::Dist2D(Hero.GetActorLocation(),S->Upper)>.21*Span&&Hero.GetAttachParentActor()==S->Carrier.Get()
                &&S->SeatedMesh.IsValid()&&!Hero.GetMesh()->IsVisible();
            UE_LOG(LogTemp,Display,TEXT("EBM_RIDGE_LIFT midair=%d seated=%d route=%s"),bMid,S->SeatedMesh.IsValid(),*S->Route);
        }),1.35f,false);
        Hero.GetWorldTimerManager().SetTimer(End,FTimerDelegate::CreateWeakLambda(&Hero,[&Hero,S,PC]
        {
            const bool bTop=!EBMIsRidgePassenger(Hero)&&FVector::DistSquared2D(Hero.GetActorLocation(),S->UpperWalk)<FMath::Square(160.)&&HasKit(Hero)
                &&!S->SeatedMesh.IsValid()&&Hero.GetMesh()->IsVisible();
            UE_LOG(LogTemp,Display,TEXT("EBM_RIDGE_LIFT_SMOKE_%s"),bTop?TEXT("PASS"):TEXT("FAIL"));
            if(!bTop||!S->Route.IsEmpty())return;
            if(S->bVillage&&FParse::Param(FCommandLine::Get(),TEXT("EBMLongPisteDescentSmoke")))
            {
                if(!StartLongDescent(Hero,*PC,*S))UE_LOG(LogTemp,Error,TEXT("EBM_LONG_DESCENT_FAIL could not fit at the summit or load course"));
                return;
            }
            if(S->bVillage)
            {
                const bool bFit=EBMTestSkiFit(Hero,*PC);
                FTimerHandle Glide;
                Hero.GetWorldTimerManager().SetTimer(Glide,FTimerDelegate::CreateWeakLambda(&Hero,[&Hero,S,bFit]
                {
                    const double Distance=FVector::Dist2D(S->UpperWalk,Hero.GetActorLocation());
                    UE_LOG(LogTemp,Display,TEXT("EBM_LONG_PISTE_START_%s distance_cm=%.1f"),
                        bFit&&Distance>50.&&HasKit(Hero)?TEXT("PASS"):TEXT("FAIL"),Distance);
                }),2.5f,false);
                return;
            }
            FVector Snow;
            if(!Ground(*Hero.GetWorld(),&Hero,-4900,69100,Snow))return;
            TArray<UStaticMeshComponent*> Components;
            Hero.GetComponents(Components);
            const int32 Carry=Components.FilterByPredicate([](UStaticMeshComponent* C){return C&&C->ComponentHasTag(TEXT("EBM_SKI_KIT_VISUAL"))&&C->IsVisible();}).Num();
            const FVector Start=Snow+FVector(0,0,Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3.);
            Hero.SetActorLocation(Start,false,nullptr,ETeleportType::TeleportPhysics);
            Hero.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            PC->SetControlRotation(FRotator(-12,-63,0));
            const bool bFit=EBMTestSkiFit(Hero,*PC);
            FTimerHandle Glide;
            Hero.GetWorldTimerManager().SetTimer(Glide,FTimerDelegate::CreateWeakLambda(&Hero,[&Hero,Start,bFit,Carry]
            {
                const double Distance=FVector::Dist2D(Start,Hero.GetActorLocation());
                UE_LOG(LogTemp,Display,TEXT("EBM_SKI_CIRCUIT_%s carry=%d equipped=%d glide_cm=%.1f"),
                    Carry>=8 && bFit && Distance>50. && HasKit(Hero)?TEXT("PASS"):TEXT("FAIL"),Carry,bFit,Distance);
            }),2.6f,false);
        }),3.7f,false);
    }),3.f,false);
}



