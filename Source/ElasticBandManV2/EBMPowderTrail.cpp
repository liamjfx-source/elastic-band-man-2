#include "EBMWorld.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DecalComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RotationMatrix.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/UObjectIterator.h"
#include "UnrealClient.h"

bool EBMSkiGearIsWorn(AEBMCharacter& Hero);
bool EBMHasSkiSnow(const AEBMCharacter& Hero);

namespace {
struct FTrackStroke
{
    FTransform Transform;
    double Made=-100.;
};
struct FSkiTrail
{
    TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh;
    TWeakObjectPtr<UStaticMeshComponent> Powder;
    FVector Last=FVector::ZeroVector;
    TArray<FTrackStroke> Strokes;
    double NextFade=0.;
    int32 NextSlot=0;
    bool bContinuous=false;
};
TMap<TWeakObjectPtr<AEBMCharacter>,FSkiTrail> SkiTrails;
constexpr int32 TrackLimit=240;
constexpr double TrackLifetime=17.;
bool HasPowder(const FVector& World);
bool IsSnowHit(const FHitResult& H)
{
    const auto* A=H.GetActor(); const auto* C=H.GetComponent();
    if(!A||!C||H.ImpactNormal.Z<.46)return false;
    for(const TCHAR* Key:{TEXT("EBM_POWDER_PRINT_SURFACE"),TEXT("EBM_ALPINE_LONG_PISTE"),TEXT("EBM_ALPINE_SNOW"),
        TEXT("EBM_ALPINE_SNOW_SURFACE"),TEXT("EBM_SNOW_SURFACE"),TEXT("EBM_ALPINE_SNOWPARK"),
        TEXT("EBM_ALPINE_SKI_ROUTE"),TEXT("EBM_ALPINE_EXTRA_PISTE")})
        if(A->ActorHasTag(FName(Key))||C->ComponentHasTag(FName(Key)))return true;
    int32 Section=INDEX_NONE;
    const auto* Mat=H.FaceIndex!=INDEX_NONE?C->GetMaterialFromCollisionFaceIndex(H.FaceIndex,Section):
                    (C->GetNumMaterials()==1?C->GetMaterial(0):nullptr);
    if(Mat)
    {
        const FString N=Mat->GetName();
        if(!N.Contains(TEXT("Roof"))&&(N.Contains(TEXT("Snow"))||N.Contains(TEXT("Powder"))))return true;
    }
    const auto* Mesh=Cast<UStaticMeshComponent>(C);
    const FString N=Mesh&&Mesh->GetStaticMesh()?Mesh->GetStaticMesh()->GetName():A->GetName();
    return (N.Contains(TEXT("NorthernReachTerrain"))||N.Contains(TEXT("North_Terrain"))||N.Contains(TEXT("NorthernReach_Terrain")))&&
        (HasPowder(H.ImpactPoint)||H.ImpactPoint.Z>7600.);
}
bool SnowSurfaceAt(const AEBMCharacter& Hero,const FVector& Guess,FHitResult& Surface)
{
    auto* W=Hero.GetWorld();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMSnowSupport),true,&Hero);
    Q.bReturnFaceIndex=true;
    FHitResult Support,Render;
    const FVector Up=Guess+FVector(0,0,75.),Down=Guess-FVector(0,0,220.);
    const bool bSupport=W->LineTraceSingleByProfile(Support,Up,Down,TEXT("Pawn"),Q)&&Support.ImpactNormal.Z>.46;
    if(bSupport&&W->LineTraceSingleByChannel(Render,Up,Down,ECC_GameTraceChannel8,Q)&&
        IsSnowHit(Render)&&Render.ImpactPoint.Z>=Support.ImpactPoint.Z-3.&&Render.ImpactPoint.Z<=Support.ImpactPoint.Z+38.)
    {Surface=Render;return true;}
    if(bSupport&&IsSnowHit(Support)){Surface=Support;return true;}
    return false;
}
bool SkiTrackSurface(AEBMCharacter& Hero,FSkiTrail&,const FVector& Guess,FVector& Ground)
{
    FHitResult Hit;
    if(!SnowSurfaceAt(Hero,Guess,Hit))return false;
    Ground=Hit.ImpactPoint+Hit.ImpactNormal*1.65;
    return true;
}
void UpdateSkiTracks(AEBMCharacter& Hero,bool bSkiing)
{
    auto* World=Hero.GetWorld();
    const TWeakObjectPtr<AEBMCharacter> Key(&Hero);
    auto* Existing=SkiTrails.Find(Key);
    if(!bSkiing&&!Existing)return;
    auto& S=Existing?*Existing:SkiTrails.FindOrAdd(Key);
    const double Now=World->GetTimeSeconds();
    auto* ISM=S.Mesh.Get();
    if(ISM&&Now>=S.NextFade)
    {
        S.NextFade=Now+.22;
        bool bDirty=false;
        for(int32 I=0;I<S.Strokes.Num();++I)
        {
            const double Age=Now-S.Strokes[I].Made;
            if(Age<10.5||Age>TrackLifetime+.25)continue;
            auto Pose=S.Strokes[I].Transform;
            auto Scale=Pose.GetScale3D();
            Scale.Y*=FMath::Max(.001,FMath::Clamp((TrackLifetime-Age)/6.5,0.,1.));
            if(Age>=TrackLifetime){Scale=FVector(.001);S.Strokes[I].Made=-100.;}
            Pose.SetScale3D(Scale);
            bDirty|=ISM->UpdateInstanceTransform(I,Pose,true,false,true);
        }
        if(bDirty)ISM->MarkRenderStateDirty();
    }
    const auto* Move=Hero.GetCharacterMovement();
    if(!bSkiing||!Move||!Move->IsMovingOnGround()||!EBMHasSkiSnow(Hero)||Hero.GetVelocity().SizeSquared2D()<FMath::Square(65.))
    {S.bContinuous=false;return;}
    const FVector Current=Hero.GetActorLocation();
    const double Dist=FVector::Dist2D(S.Last,Current);
    if(!S.bContinuous||Dist>265.){S.bContinuous=true;S.Last=Current;return;}
    if(Dist<75.)return;
    const FVector Previous=S.Last;
    S.Last=Current;
    const FVector F=(Current-Previous).GetSafeNormal2D(),Across(-F.Y,F.X,0.);
    FVector Ground[2][2];
    for(int32 I=0;I<2;++I)
    {
        const FVector Offset=Across*(I?14.:-14.);
        if(!SkiTrackSurface(Hero,S,Previous+Offset,Ground[I][0])||!SkiTrackSurface(Hero,S,Current+Offset,Ground[I][1]))return;
    }
    if(!ISM)
    {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        if(!Mesh||!Mat)return;
        ISM=NewObject<UInstancedStaticMeshComponent>(&Hero,NAME_None,RF_Transient);
        if(!ISM)return;
        ISM->SetMobility(EComponentMobility::Movable);
        ISM->SetStaticMesh(Mesh);ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        ISM->SetCanEverAffectNavigation(false);ISM->SetCastShadow(false);
        ISM->ComponentTags.Add(TEXT("EBM_SKI_TRACK_GROOVES"));
        Hero.AddInstanceComponent(ISM);
        ISM->RegisterComponent();
        if(auto* MID=ISM->CreateDynamicMaterialInstance(0,Mat))MID->SetVectorParameterValue(TEXT("Color"),FLinearColor(.50,.61,.69,1.));
        S.Mesh=ISM;
    }
    for(int32 I=0;I<2;++I)
    {
        const FVector A=Ground[I][0],B=Ground[I][1],D=B-A;
        if(FMath::Abs(D.Z)>140.)continue;
        const auto Pose=FTransform(D.Rotation(),(A+B)*.5,FVector((D.Size()+5.)/100.,.062,.012));
        int32 Slot;
        if(S.Strokes.Num()<TrackLimit){Slot=ISM->AddInstance(Pose,true);if(Slot==INDEX_NONE)continue;S.Strokes.SetNum(Slot+1);}
        else {Slot=S.NextSlot;S.NextSlot=(S.NextSlot+1)%TrackLimit;ISM->UpdateInstanceTransform(Slot,Pose,true,false,true);}
        S.Strokes[Slot]={Pose,Now};
    }
    ISM->MarkRenderStateDirty();
    if(FParse::Param(FCommandLine::Get(),TEXT("EBMSkiTracksSmoke"))&&S.Strokes.Num()>=12&&S.Strokes.Num()<=14)
        UE_LOG(LogTemp,Display,TEXT("EBM_SKI_TRACKS_PASS paired_grooves=%d transient_seconds=%.0f"),S.Strokes.Num()/2,TrackLifetime);
}
struct FPowderStep {
    FVector Last=FVector::ZeroVector;
    double Distance=0.;
    bool bFirst=true, bRight=false;
    int32 Drawn=0;
};
TMap<TWeakObjectPtr<AEBMCharacter>,FPowderStep> Steps;
struct FPowderFootmark {
    TWeakObjectPtr<UStaticMeshComponent> Shape;
    TWeakObjectPtr<UMaterialInstanceDynamic> Material;
    double Started=0;
};
TArray<FPowderFootmark> Footmarks;
void UpdateFootmarks(double Now)
{
    for(int32 I=Footmarks.Num()-1; I>=0; --I)
    {
        auto& E=Footmarks[I];
        auto* Shape=E.Shape.Get(); double Age=Now-E.Started;
        if(!Shape||Age>=15.)
        {
            if(Shape)Shape->DestroyComponent();
            Footmarks.RemoveAtSwap(I);
        }
        else if(Age>8.)if(auto* MID=E.Material.Get())
            MID->SetScalarParameterValue(TEXT("PrintOpacity"),.68f*(1.f-float((Age-8.)/7.)));
    }
}
double Ellipse(double X,double Y,double CX,double CY,double A,double B)
{
    return FMath::Sqrt(FMath::Square((X-CX)/A)+FMath::Square((Y-CY)/B));
}
bool HasPowder(const FVector& World)
{
    const double X=World.X,Y=World.Y;
    if(Y<58900||Y>92700||X<-49200||X>11100||World.Z<1430)return false;
    const double W=FMath::Min3(Ellipse(X,Y,-2800,66200,13400,11900),Ellipse(X,Y,-19400,73100,22300,14400),Ellipse(X,Y,-31900,77000,16000,15600))
        +.042*FMath::Sin(X/1880+Y/2240)+.027*FMath::Cos(Y/1375-X/1330);
    if(W>.94)return false;
    if(FMath::Abs(X-4500)<870&&FMath::Abs(Y-59520)<985)return false;
    if(FMath::Abs(X-700)<465&&FMath::Abs(Y-61100)<775)return false;
    return true;
}
void TestPowder(AEBMCharacter& P)
{
    static const bool AnySnow=FParse::Param(FCommandLine::Get(),TEXT("EBMAnySnowFootprintsSmoke"));
    static const bool Enabled=AnySnow||FParse::Param(FCommandLine::Get(),TEXT("EBMPowderTrailSmoke"));
    if(!Enabled)return;
    auto* W=P.GetWorld();
    auto* Move=P.GetCharacterMovement();
    const float Now=W->GetTimeSeconds();
    static float Start=-1.;
    static double Distance=0.;
    static FVector Last;
    static bool Captured=false;
    static TArray<TWeakObjectPtr<UStaticMeshComponent>> Samples;
    if(Start<0.&&Move->IsMovingOnGround()&&(AnySnow?EBMHasSkiSnow(P):HasPowder(P.GetActorLocation()))){
        Start=Now;Last=P.GetActorLocation();
    }
    if(Start<0.){
        if(Now>10.){UE_LOG(LogTemp,Error,TEXT("EBM_POWDER_SMOKE never_grounded"));FPlatformMisc::RequestExitWithStatus(false,71);}
        return;
    }
    const float T=Now-Start;
    if(T<3.6f)
    {
        P.bRunning=true;
        Move->MaxWalkSpeed=700.;
        const FVector Heading=AnySnow ? P.GetControlRotation().Vector().GetSafeNormal2D() : FVector(.20,.98,0);
        P.AddMovementInput(Heading,1.f,true);
        Distance+=FVector::Dist2D(P.GetActorLocation(),Last);
        Last=P.GetActorLocation();
    }
    else P.bRunning=false;
    if(T>2.2f&&!Captured)
    {
        for(TObjectIterator<UStaticMeshComponent> It;It;++It)
            if(It->IsRegistered()&&It->GetWorld()==W&&It->ComponentHasTag(TEXT("EBM_TRANSIENT_SNOW_PRINT")))Samples.Add(*It);
        Captured=true;
        FScreenshotRequest::RequestScreenshot(false,true);
        UE_LOG(LogTemp,Display,TEXT("EBM_POWDER_SMOKE captured prints=%d distance_cm=%.0f"),Samples.Num(),Distance);
    }
    if(T>20.f)
    {
        int32 Remaining=0;
        for(const auto& It:Samples)if(It.IsValid()&&It->IsRegistered())++Remaining;
        const bool Pass=Samples.Num()>=5&&Distance>550.&&Remaining==0;
        UE_LOG(LogTemp,Display,TEXT("EBM_POWDER_SMOKE %s prints=%d distance_cm=%.0f remaining=%d any_snow=%d"),Pass?TEXT("PASS"):TEXT("FAIL"),Samples.Num(),Distance,Remaining,AnySnow);
        FPlatformMisc::RequestExitWithStatus(false,Pass?0:72);
    }
}

}
bool EBMHasSkiSnow(const AEBMCharacter& Hero)
{
    const auto* M=Hero.GetCharacterMovement();
    if(!M||!M->IsMovingOnGround()||!Hero.GetWorld())return false;
    if(IsSnowHit(M->CurrentFloor.HitResult))return true;
    FHitResult Surface;
    return SnowSurfaceAt(Hero,Hero.GetActorLocation()-
        FVector(0.,0.,Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),Surface);
}

// The render skin ignores Pawn. Keep its independent query channel and correct
// the camera only: changing world collisions can create lips across pistes.
void EBMUpdateSnowCamera(AEBMCharacter& Hero,const FRotator& Look,float Dt)
{
    auto* W=Hero.GetWorld();
    auto* Arm=Hero.Arm.Get();
    if(!W||!Arm||!W->GetMapName().Contains(TEXT("AlpineSkiTrade")))return;
    const FVector Start=Hero.GetActorLocation()+Arm->TargetOffset-FVector(0.,0.,Arm->TargetOffset.Z);
    const FVector End=Start-Look.Vector()*Arm->TargetArmLength;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMSnowCamera),true,&Hero);
    FHitResult Collision;
    double Required=0.;
    for(double T:{.40,.65,.86,1.})
    {
        const FVector At=FMath::Lerp(Start,End,T);
        const bool bVisual=W->LineTraceSingleByChannel(Collision,At+FVector(0,0,500),At-FVector(0,0,70),
            ECC_GameTraceChannel8,Query)&&IsSnowHit(Collision);
        if(!bVisual&&(!W->LineTraceSingleByProfile(Collision,At+FVector(0,0,500),At-FVector(0,0,70),TEXT("Pawn"),Query)
           ||!IsSnowHit(Collision)))continue;
        Required=FMath::Max(Required,Collision.ImpactPoint.Z+26.-At.Z);
    }
    const double Was=Arm->TargetOffset.Z;
    Arm->TargetOffset.Z=Required>Was?FMath::Min(Required,420.):
         FMath::FInterpTo(Was,Required,double(Dt),11.);
    static double NextLog=0.;
    if(Required>Was+10.&&W->GetTimeSeconds()>NextLog&&FParse::Param(FCommandLine::Get(),TEXT("EBMSnowSurfaceLog")))
    {
        NextLog=W->GetTimeSeconds()+1.;
        UE_LOG(LogTemp,Display,TEXT("EBM_SNOW_CAMERA clearance_cm=%.1f boom_raise_cm=%.1f"),Required,Arm->TargetOffset.Z);
    }
}
void EBMPowderTrailTick(AEBMCharacter& P)
{
    auto* World=P.GetWorld();
    if(!World||!P.IsLocallyControlled()||!World->GetOutermost()->GetName().Contains(TEXT("AlpineSkiTrade")))return;
    UpdateFootmarks(World->GetTimeSeconds());
    const bool bSkiing=EBMSkiGearIsWorn(P);
    UpdateSkiTracks(P,bSkiing);
    if(bSkiing)
    {
        if(auto* S=Steps.Find(TWeakObjectPtr<AEBMCharacter>(&P))){S->bFirst=true;S->Distance=0.;}
        return;
    }
    TestPowder(P);
    const FVector Where=P.GetActorLocation();
    auto* Movement=P.GetCharacterMovement();
    TWeakObjectPtr<AEBMCharacter> Key(&P);
    if(!Movement||!Movement->IsMovingOnGround()||P.RoofPhase!=AEBMCharacter::ERoofPhase::None||P.bGrappling||P.GetVelocity().SizeSquared2D()<45.f*45.f)
    {
        if(auto* S=Steps.Find(Key)){S->bFirst=true;S->Distance=0.;}
        return;
    }
    FPowderStep& State=Steps.FindOrAdd(Key);
    if(State.bFirst){State.bFirst=false;State.Last=Where;return;}
    const FVector Change=Where-State.Last;
    State.Last=Where;
    const double D=Change.Size2D();
    if(D>260.){State.Distance=0.;return;}
    State.Distance+=D;
    if(State.Distance< (P.bRunning?82.:60.) || D<.1)return;
    State.Distance=0.;
    const FVector Front=Change.GetSafeNormal2D(),Side(-Front.Y,Front.X,0);
    State.bRight=!State.bRight;
    const FVector Foot=Where+Side*(State.bRight?12.:-12.);
    const double Half=P.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FHitResult Hit;
    if(!SnowSurfaceAt(P,Foot-FVector(0,0,Half),Hit))return;
    static TWeakObjectPtr<UStaticMesh> Soles[2];
    static TWeakObjectPtr<UMaterialInterface> Cached;
    auto* Material=Cached.Get();
    if(!Material){
        Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/BlackwaterSports/SkiHire/M_HighRidgeSoleCompression.M_HighRidgeSoleCompression"));
        Cached=Material;
    }
    const int32 SideIndex=State.bRight?1:0;
    auto* Mesh=Soles[SideIndex].Get();
    if(!Mesh){
        Mesh=LoadObject<UStaticMesh>(nullptr,State.bRight?TEXT("/Game/Generated/BlackwaterSports/SkiHire/SM_HighRidgeElasticSoleR.SM_HighRidgeElasticSoleR"):TEXT("/Game/Generated/BlackwaterSports/SkiHire/SM_HighRidgeElasticSoleL.SM_HighRidgeElasticSoleL"));
        Soles[SideIndex]=Mesh;
    }
    if(!Material||!Mesh)return;
    if(Footmarks.Num()>=72){
        if(auto* Old=Footmarks[0].Shape.Get())Old->DestroyComponent();
        Footmarks.RemoveAt(0);
    }
    auto* Print=NewObject<UStaticMeshComponent>(&P,NAME_None,RF_Transient);
    if(!Print)return;
    Print->SetMobility(EComponentMobility::Movable);Print->SetStaticMesh(Mesh);
    Print->SetCollisionEnabled(ECollisionEnabled::NoCollision);Print->SetCastShadow(false);
    Print->SetCanEverAffectNavigation(false);
    Print->ComponentTags.AddUnique(TEXT("EBM_TRANSIENT_SNOW_PRINT"));
    auto* MID=Print->CreateDynamicMaterialInstance(0,Material);
    Print->SetWorldLocationAndRotation(Hit.ImpactPoint+Hit.ImpactNormal*4.5,FRotationMatrix::MakeFromZX(Hit.ImpactNormal,Front).Rotator());
    Print->RegisterComponent(); Print->SetVisibility(true); Print->SetHiddenInGame(false); Print->UpdateBounds();
    Footmarks.Add({Print,MID,World->GetTimeSeconds()});
    if(FParse::Param(FCommandLine::Get(),TEXT("EBMPowderTrailLog"))&&++State.Drawn<=10)
        UE_LOG(LogTemp,Display,TEXT("EBM_POWDER_TRAIL print=%d lifetime_seconds=15 foot=%s surface=%s"),State.Drawn,State.bRight?TEXT("right"):TEXT("left"),*GetNameSafe(Hit.GetActor()));
}


