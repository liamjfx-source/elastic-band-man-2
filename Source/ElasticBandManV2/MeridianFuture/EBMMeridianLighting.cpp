#include "EBMMeridianLighting.h"
#include "../Environment/EBMDayNightCycle.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

namespace MeridianOptics
{
    constexpr double CellCm=4800.;
    FIntVector Cell(const FVector& P)
    {
        return FIntVector(FMath::FloorToInt(P.X/CellCm),
                          FMath::FloorToInt(P.Y/CellCm),
                          FMath::FloorToInt(P.Z/CellCm));
    }

    double Dusk(double Hour)
    {
        static const EBMDayNight::Room Schedule=[](){
            EBMDayNight::Room R;
            EBMDayNight::ReadRoom("ebm_night=public.meridianfuture",R);
            return R;
        }();
        return EBMDayNight::Window(Schedule,Hour);
    }
}

AEBMMeridianLighting::AEBMMeridianLighting()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    PrimaryActorTick.TickGroup=TG_PostUpdateWork;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Surveyed datum")));
}

void AEBMMeridianLighting::BeginPlay()
{
    Super::BeginPlay();
    if(!bEnableBeams || GetNetMode()==NM_DedicatedServer ||
       !GetActorScale3D().Equals(FVector::OneVector,.0001) ||
       MountsCm.IsEmpty() || MountsCm.Num()>30000 || MountsCm.Num()!=Channels.Num()) return;

    for(int32 I=0;I<MountsCm.Num();++I)
    {
        const FVector& P=MountsCm[I];
        const FLinearColor C=Channels[I];
        if(P.ContainsNaN() || FMath::Abs(P.X)>300000 || FMath::Abs(P.Y)>130000 ||
           P.Z<0 || P.Z>46000 || !FMath::IsFinite(C.R) || !FMath::IsFinite(C.G) ||
           !FMath::IsFinite(C.B) || !(C.A==0.f || C.A==1.f || C.A==2.f))
        {
            Cells.Reset();
            return;
        }
        Cells.FindOrAdd(MeridianOptics::Cell(P)).Add(I);
    }
    // Mobile defaults to emissive detail only. A measured mobile renderer
    // can opt in later without changing the architecture or surface lights.
#if PLATFORM_ANDROID || PLATFORM_IOS
    constexpr int32 Count=0;
#else
    const int32 Count=
        FMath::Clamp(BeamBudget,0,bReduced?4:24);
#endif
    for(int32 I=0;I<Count;++I)
    {
        USpotLightComponent* Beam=NewObject<USpotLightComponent>(this,NAME_None,RF_Transient);
        Beam->SetupAttachment(GetRootComponent());
        Beam->SetMobility(EComponentMobility::Movable);
        Beam->SetRelativeRotation(FRotator(-90.,0.,0.));
        Beam->SetCastShadows(false);
        Beam->SetVisibility(false);
        Beam->SetIntensityUnits(ELightUnits::Lumens);
        Beam->SetIntensity(0.f);
        Beam->SetSourceRadius(13.f);
        Beam->SetSoftSourceRadius(18.f);
        Beam->SetInnerConeAngle(28.f);
        Beam->RegisterComponent();
        Beams.Add(Beam);
        Slots.AddDefaulted();
    }
    SetActorTickEnabled(!Slots.IsEmpty());
}

void AEBMMeridianLighting::AttachBeam(int32 Index,int32 Source)
{
    USpotLightComponent* Beam=Beams[Index].Get();
    const FLinearColor Circuit=Channels[Source];
    const bool bStreet=Circuit.A==0.f;
    const bool bRoom=Circuit.A==2.f;
    const FLinearColor Accent(Circuit.R,Circuit.G,Circuit.B);
    const FLinearColor Base=bRoom ? FLinearColor(1.f,.81f,.61f) :
        (bStreet ? FLinearColor(.78f,.92f,1.f) : FLinearColor(1.f,.93f,.84f));
    Beam->SetVisibility(false);
    Beam->SetIntensity(0.f);
    Beam->SetRelativeLocation(MountsCm[Source]);
    Beam->SetLightColor(FMath::Lerp(Base,Accent,bRoom?.06f:.23f),true);
    Beam->SetAttenuationRadius(bStreet?1190.f:(bRoom?615.f:514.f));
    Beam->SetOuterConeAngle(bStreet?59.f:(bRoom?49.f:43.f));
    Slots[Index].Mount=Source;
}

void AEBMMeridianLighting::Select(const FVector& Eye,double Hour)
{
    const double Night=MeridianOptics::Dusk(Hour);
    Nearby.Reset();
    const FIntVector Centre=MeridianOptics::Cell(Eye);
    for(int32 X=-1;X<=1;++X)
    for(int32 Y=-1;Y<=1;++Y)
    for(int32 Z=-1;Z<=1;++Z)
    {
        const auto* Sources=Cells.Find(Centre+FIntVector(X,Y,Z));
        if(!Sources) continue;
        for(const int32 I:*Sources)
        {
            const float Kind=Channels[I].A;
            const bool bStreet=Kind==0.f;
            const bool bRoom=Kind==2.f;
            const double Distance=FVector::Dist(Eye,MountsCm[I]);
            const double Range=bStreet?4780.:(bRoom?2190.:2970.);
            const double Level=bRoom?.65+.35*Night:(bStreet?Night:.15+.85*Night);
            const double Weight=EBMDayNight::DistanceWeight(Distance,Range)*Level;
            if(Weight<=.001) continue;
            const double Lumens=bStreet?5200.:(bRoom?2380.:1520.);
            // Weight real doorways slightly ahead of a similarly close row of poles.
            Nearby.Add(FLampChoice{I,Distance*(Kind==1.f?.82:1.)/FMath::Sqrt(Level),
                                    static_cast<float>(Lumens*Weight)});
        }
    }
    Nearby.Sort([](const FLampChoice& A,const FLampChoice& B){
        return A.Rank==B.Rank ? A.Mount<B.Mount : A.Rank<B.Rank;
    });
    const int32 Limit=FMath::Min(Nearby.Num(),Slots.Num());
    for(FSlot& S:Slots) S.Target=0.f;
    // Retain ownership of fading lamps. Do not recycle a bright beam to a
    // different point or jump a light through the intervening buildings.
    for(int32 K=0;K<Limit;++K)
    {
        const auto& C=Nearby[K];
        int32 Index=Slots.IndexOfByPredicate([&](const FSlot& S){return S.Mount==C.Mount;});
        if(Index==INDEX_NONE)
        {
            Index=Slots.IndexOfByPredicate([](const FSlot& S){return S.Mount==INDEX_NONE;});
            if(Index==INDEX_NONE) continue;
            AttachBeam(Index,C.Mount);
        }
        Slots[Index].Target=C.Intensity;
    }
}

void AEBMMeridianLighting::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const double Now=GetWorld()->GetTimeSeconds();
    if(Now>=NextScan)
    {
        NextScan=Now+(bReduced?.25:.1);
        APlayerController* PC=GetWorld()->GetFirstPlayerController();
        FVector View;
        FRotator Look;
        if(PC && PC->IsLocalController())
        {
            PC->GetPlayerViewPoint(View,Look);
            const FVector Eye=GetActorTransform().InverseTransformPosition(View);
            if(!Clock.IsValid() && Now>=NextClockSearch &&
               Eye.X>=-6000 && Eye.X<=270000 && FMath::Abs(Eye.Y)<=111000)
            {
                NextClockSearch=Now+3.;
                for(TActorIterator<AEBMDayNightCycle> It(GetWorld());It;++It)
                {
                    if(It->IsActorTickEnabled()){Clock=*It;break;}
                }
            }
            if(Clock.IsValid() && !Clock->IsActorTickEnabled()) Clock.Reset();
            Select(Eye,Clock.IsValid()?Clock->GetHour():12.);
        }
        else for(FSlot& S:Slots) S.Target=0.f;
    }
    for(int32 I=0;I<Slots.Num();++I)
    {
        FSlot& S=Slots[I];
        if(S.Mount==INDEX_NONE) continue;
        USpotLightComponent* Beam=Beams[I].Get();
        S.Current=FMath::FInterpConstantTo(S.Current,S.Target,DeltaSeconds,15800.f);
        Beam->SetIntensity(S.Current);
        Beam->SetVisibility(S.Current>0.f);
        if(S.Target==0.f && S.Current==0.f) S.Mount=INDEX_NONE;
    }
}

void AEBMMeridianLighting::EndPlay(const EEndPlayReason::Type Reason)
{
    for(auto& Beam:Beams) if(IsValid(Beam.Get())) Beam->DestroyComponent();
    Slots.Reset();
    Beams.Reset();
    Cells.Reset();
    Clock.Reset();
    Super::EndPlay(Reason);
}

