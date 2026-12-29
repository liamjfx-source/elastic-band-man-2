#include "EBMRiverSignal.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#if __has_include("../Workshop/EBMWorkshop.h") && __has_include("../CombatKit/EBMCombatKit.h") && __has_include("../Journey/EBMJourney.h")
#define EBM_RIVER_JOINED 1
#include "EBMRiverWork.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/StaticMeshComponent.h"

namespace EBMRiver
{
static constexpr double Dwell=1.2;
static constexpr double Warning=1.5;
static constexpr int32 Loss=12;

void FWork::Clear()
{
    Story.Reset();
    Scene.Close();
    Place=FSite{};
    Player.Reset();
    Session.Invalidate();
    Exposure=Notice=Held=Retry=Sleep=0.;
    Holding=INDEX_NONE;
    Warned=InRange=false;
}

bool FWork::Current(const AEBMCharacter& H,const UEBMJourney& Run) const
{
    return Player.Get()==&H && Session.IsValid() && Session==Run.Ticket().Session &&
           Scene.Valid() && Place.Live();
}

void FWork::Earn(AEBMCharacter& H,UEBMJourney& Run,int32 I,double Now)
{
    if(I<0 || I>=3 || !Current(H,Run) || !EBMBook::Ready(H) || !Place.Standing(H,I,61.) ||
       Run.Get(Page,Keys[I]) || !Run.Get(Page,TEXT("open"))) return;
    if(!Scene.Parts[I==2?Fish:(TurnA+I)]->IsVisible()) return;
    if(I==2 && (!Run.Get(Page,Keys[0]) || !Run.Get(Page,Keys[1]) || !Place.OnSump(H))) return;
    EBMJourney::FChange T(H);
    T.Claim(Page,Keys[I]);
    if(I==2)
    {
        // The tin fish is a story record. The actual salvage money and
        // bundles follow the existing shop and hospital rules.
        T.Risk(18,2);
        T.Emit(TEXT("Rescue"),TEXT("Penny"));
    }
    const bool Safe=T.Get(Page,Keys[0]) && T.Get(Page,Keys[1]);
    if(!T.Commit())
    {
        Retry=Now+4.;
        H.Notify(T.Reason());
        return;
    }
    Notice=Now+5.;
    if(I==2) H.Notify(TEXT("Penny is free! Secure \u00a318 and 2 loose bundles at the shop."));
    else if(Safe) H.Notify(TEXT("Both pumps are safe. Stand on the silver fish to free Penny."));
    else H.Notify(I==0?TEXT("Lab signal sent. Find the wheel beside the red tank at Flooded Works."):
                           TEXT("Pump turned. Find the second wheel in B1 Research."));
}

void FWork::Step(AEBMCharacter& H,UEBMJourney& Run,double Now,double Dt)
{
    if(Session!=Run.Ticket().Session || Player.Get()!=&H)
    {
        Clear();
        Session=Run.Ticket().Session;
        Player=&H;
        NextBind=Now;
    }
    if(!Story)
    {
        if(Now<NextBind) return;
        NextBind=Now+15.;
        if(!Place.Find(H)) return;
        if(!Scene.Create(H,Place))
        {
            Scene.Close();
            NextBind=Now+90.;
            UE_LOG(LogTemp,Warning,TEXT("River Signal art unavailable. Flooded Works stays visual only."));
            return;
        }
        Story=Chapter();
        Scene.Paint(Place,Run,Now,INDEX_NONE,0.,0.);
    }
    if(Now<Sleep) return;
    if(!Current(H,Run)){Clear();return;}
    const double Distance=Place.Distance(H);
    const bool Active=Distance<3100. && H.Bands>0 && H.IsActorTickEnabled() &&
        !H.IsHidden() && H.GetActorEnableCollision() && AEBMController::CanFreeSwing(H);
    if(!Active || !Run.Writable())
    {
        if(InRange) Scene.Paint(Place,Run,Now,INDEX_NONE,0.,0.);
        InRange=Warned=false;
        Held=Exposure=0.;
        Holding=INDEX_NONE;
        Sleep=Now+(Distance>15000.?.45:.085);
        return;
    }
    InRange=true;
    Sleep=0.;
    const bool Started=Run.Get(Page,TEXT("open"))!=0;
    const bool Safe=Run.Get(Page,Keys[0]) && Run.Get(Page,Keys[1]);
    const bool Found=Run.Get(Page,Keys[2])!=0;

    if(!Safe && Place.OnSump(H))
    {
        Held=0.;
        Holding=INDEX_NONE;
        if(!Warned)
        {
            Warned=true;
            Exposure=0.;
            H.Notify(TEXT("Red water! Jump out before the warning ends."));
        }
        else Exposure+=Dt;
        const double Charge=FMath::Clamp(Exposure/Warning,0.,1.);
        Scene.Paint(Place,Run,Now,Holding,0.,Charge);
        if(!Scene.Parts[Hot].IsValid() || !Scene.Parts[Hot]->IsVisible())
        {
            Exposure=0.;
            Warned=false;
            return;
        }
        if(Exposure>=Warning)
        {
            Exposure=0.;
            // No catch-up hits during a hitch. Only one source is evaluated
            // here. Existing enemy and boss attacks retain their owners.
            const int32 Filtered=EBMWorkshop::FilteredDamage(H,Loss);
            const int32 Hit=FMath::Min(H.Bands,EBMKit::Worn(H).Protect(Filtered,EBMKit::EType::Chemical));
            H.Bands=FMath::Max(0,H.Bands-Hit);
            if(H.Bands==0)
            {
                Warned=false;
                H.Recover();
                return;
            }
            H.Notify(FString::Printf(TEXT("Lost %d bands. Jump off the red surface."),Hit));
        }
        return;
    }

    Exposure=0.;
    Warned=false;
    if(!Found && Now>=Notice && Distance<610.)
    {
        const bool InLab=FVector::Dist(H.GetActorLocation(),Place.At[0])<610.;
        const bool DoneHere=Run.Get(Page,Keys[InLab?0:1])!=0;
        if(!Started) H.Notify(TEXT("Open the Adventure Book to find Penny the tin fish. Avoid red water."));
        else if(Safe && !InLab) H.Notify(TEXT("The silver fish is safe to reach. Stand still on it."));
        else if(!DoneHere) H.Notify(TEXT("Stand still on the blue wheel when the guards have gone."));
        Notice=Now+15.;
    }
    int32 Wanted=INDEX_NONE;
    if(Started && !Found && Now>=Retry && EBMBook::Ready(H))
    {
        for(int32 I=0;I<(Safe?3:2);++I)
            if(!Run.Get(Page,Keys[I]) && Place.Standing(H,I,61.)){Wanted=I;break;}
    }
    if(Holding!=Wanted){Holding=Wanted;Held=0.;}
    else if(Wanted!=INDEX_NONE) Held+=Dt;
    if(Held>=Dwell && Wanted!=INDEX_NONE)
    {
        Earn(H,Run,Wanted,Now);
        Holding=INDEX_NONE;
        Held=0.;
    }
    Scene.Paint(Place,Run,Now,Holding,Held/Dwell,0.);
}
}
#endif

bool UEBMRiverSignal::ShouldCreateSubsystem(UObject* Outer) const
{
#if defined(EBM_RIVER_JOINED)
    const auto* W=Cast<UWorld>(Outer);
    return W && W->IsGameWorld() && Super::ShouldCreateSubsystem(Outer) &&
           EBMJourney::Enabled() && FParse::Param(FCommandLine::Get(),TEXT("EBMRiverSignal"));
#else
    return false;
#endif
}

void UEBMRiverSignal::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
#if defined(EBM_RIVER_JOINED)
    State=MakeShared<EBMRiver::FWork>();
#endif
}
void UEBMRiverSignal::Tick(float Dt)
{
    Super::Tick(Dt);
#if defined(EBM_RIVER_JOINED)
    auto* W=GetWorld();
    if(!State || !W || W->GetNetMode()!=NM_Standalone || W->IsPaused() || !FMath::IsFinite(Dt) || Dt<=0.f) return;
    auto* PC=W->GetFirstPlayerController();
    auto* H=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    auto* Run=IsValid(H)?UEBMJourney::Find(*H):nullptr;
    if(!Run)
    {
        if(State->Session.IsValid()) State->Clear();
        return;
    }
    State->Step(*H,*Run,W->GetTimeSeconds(),FMath::Min(.1,double(Dt)));
#endif
}
void UEBMRiverSignal::Deinitialize()
{
#if defined(EBM_RIVER_JOINED)
    if(State) State->Clear();
    State.Reset();
#endif
    Super::Deinitialize();
}
TStatId UEBMRiverSignal::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UEBMRiverSignal,STATGROUP_Tickables);
}
#if defined(EBM_RIVER_JOINED)
#undef EBM_RIVER_JOINED
#endif

