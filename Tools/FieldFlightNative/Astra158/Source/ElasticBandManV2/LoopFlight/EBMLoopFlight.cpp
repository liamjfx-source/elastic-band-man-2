#include "EBMLoopFlight.h"
#include "Components/SplineMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#if __has_include("../CombatKit/EBMCombatKit.h") && __has_include("../Journey/EBMJourney.h")
#include "EBMLoopMotion.h"
#include "../EBMWorld.h"
#include "../EBMCoilAnim.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#define EBM_FLIGHT_HOST 1
#endif

UEBMLoopFlight::UEBMLoopFlight()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=false;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

void UEBMLoopFlight::Clear()
{
    SetComponentTickEnabled(false);
    Drawing.Reset();
    for(auto& S:Pieces)
        if(IsValid(S.Get()) && S->IsVisible()) S->SetVisibility(false);
}

#if defined(EBM_FLIGHT_HOST)
namespace EBMLoopFlight
{
static bool Enabled()
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("EBMLoopFlight")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("EBMNoStretchPose"));
    return On && AEBMController::UnifiedStretchEnabled();
}
}

bool UEBMLoopFlight::Prepare(AEBMCharacter& H,UStaticMesh* Model,int32 Count)
{
    if(!IsValid(Model) || !H.GetRootComponent() || (Count!=4 && Count!=8)) return false;
    while(Pieces.Num()<Count)
    {
        auto* Part=NewObject<USplineMeshComponent>(&H,NAME_None,RF_Transient);
        H.AddInstanceComponent(Part);
        Part->SetupAttachment(H.GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetAbsolute(true,true,true);
        Part->SetRelativeTransform(FTransform::Identity);
        Part->SetWorldLocation(H.GetActorLocation());
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCastShadow(false);
        Part->SetVisibility(false);
        Part->SetForwardAxis(ESplineMeshAxis::X,false);
        Part->SetStaticMesh(Model);
        Part->RegisterComponent();
        if(!Part->IsRegistered()){Part->DestroyComponent();return false;}
        Pieces.Add(Part);
    }
    for(int32 I=0;I<Count;++I)
    {
        auto* S=Pieces[I].Get();
        if(!IsValid(S) || !S->IsRegistered()) return false;
        if(S->GetStaticMesh()!=Model) S->SetStaticMesh(Model);
        if(S->GetStaticMesh()!=Model) return false;
    }
    return true;
}

bool UEBMLoopFlight::Accepted(AEBMCharacter& H,const EBMCombat::Strike& Result,EBMKit::ELauncher Style)
{
    if(!IsInGameThread() || !EBMLoopFlight::Enabled() || !IsValid(&H) ||
       !H.GetWorld() || !H.GetMesh() || !UEBMCoilAnim::Find(H)) return false;
    auto* C=H.FindComponentByClass<UEBMLoopFlight>();
    if(C) C->Clear();
    auto Shot=MakeShared<EBMLoopFlight::FShot>();
    if(!Shot->Begin(H,Result,Style)) return false;

    if(!C)
    {
        C=NewObject<UEBMLoopFlight>(&H,NAME_None,RF_Transient);
        H.AddInstanceComponent(C);
        C->RegisterComponent();
        if(!C->IsRegistered()){C->DestroyComponent();return false;}
        C->AddTickPrerequisiteComponent(H.GetMesh());
    }
    // Resolve only the chosen strip and only once per pawn. A missing
    // package in a cook cannot cause a sync load on every automatic shot.
    const FName Key(Shot->Model());
    if(!C->Strips.Contains(Key))
    {
        const FString Path=FString::Printf(TEXT("/Game/Generated/LoopFlight/L01/SM_%s.SM_%s"),
            Shot->Model(),Shot->Model());
        auto* Found=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        auto* Rubber=IsValid(Found)?Found->GetMaterial(0):nullptr;
        if(!IsValid(Rubber) || Found->GetPathName()!=Path ||
           Rubber->GetPathName()!=TEXT("/Game/Generated/LoopFlight/L01/M_Meridian_Opaque.M_Meridian_Opaque"))
            Found=nullptr;
        C->Strips.Add(Key,Found);
    }
    UStaticMesh* Model=C->Strips.FindRef(Key).Get();
    if(!IsValid(Model)) return false;
    const int32 Count=!Shot->bSimple && (Shot->bSpecial || Shot->bCritical)?8:4;
    if(!C->Prepare(H,Model,Count)) return false;
    C->Drawing=Shot;
    C->SetComponentTickEnabled(true);
    return true;
}

void UEBMLoopFlight::Cancel(AEBMCharacter& H)
{
    if(EBMLoopFlight::Enabled())
        if(auto* C=H.FindComponentByClass<UEBMLoopFlight>()) C->Clear();
}
#endif

void UEBMLoopFlight::TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Group,Tick);
#if defined(EBM_FLIGHT_HOST)
    auto* H=Cast<AEBMCharacter>(GetOwner());
    EBMLoopFlight::FDisplay V;
    if(!Drawing || !IsValid(H) || !Drawing->Frame(*H,V) || !V.Draw(Pieces,Drawing->Origin))
        Clear();
#endif
}

void UEBMLoopFlight::EndPlay(const EEndPlayReason::Type Why)
{
    Clear();
    if(Why!=EEndPlayReason::Destroyed && Why!=EEndPlayReason::Quit)
        for(auto& S:Pieces) if(IsValid(S.Get())) S->DestroyComponent();
    Pieces.Reset();
    Strips.Reset();
    Super::EndPlay(Why);
}
#if defined(EBM_FLIGHT_HOST)
#undef EBM_FLIGHT_HOST
#endif
