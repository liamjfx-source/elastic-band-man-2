#include "EBMReclaimTable.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#if __has_include("../Workshop/EBMWorkshop.h") && __has_include("../Journey/EBMJourney.h")
#include "EBMReclaimDisplay.h"
#define EBM_RECLAIM_BOOK 1

namespace EBMReclaim
{
void Pulse(AEBMCharacter& H,int32 Lane,int32 Batches,bool Home)
{
    if(UWorld* W=H.GetWorld())
        if(auto* Table=W->GetSubsystem<UEBMReclaimTable>()) Table->Start(H,Lane,Batches,Home);
}
}
#endif

bool UEBMReclaimTable::ShouldCreateSubsystem(UObject* Outer) const
{
#if defined(EBM_RECLAIM_BOOK)
    auto* W=Cast<UWorld>(Outer);
    return W && W->IsGameWorld() && EBMReclaim::Enabled() && Super::ShouldCreateSubsystem(Outer);
#else
    return false;
#endif
}

void UEBMReclaimTable::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
#if defined(EBM_RECLAIM_BOOK)
    Work=MakeShared<EBMReclaim::FDisplay>();
    Work->Chapter=MakeShared<EBMBook::FRegister>(EBMBook::FSection{
        EBMReclaim::Page,TEXT("Furnace and recycling"),24,&EBMReclaim::Show,&EBMReclaim::Use});
#endif
}

void UEBMReclaimTable::Deinitialize()
{
#if defined(EBM_RECLAIM_BOOK)
    if(Work) Work->Close();
    Work.Reset();
#endif
    Super::Deinitialize();
}

void UEBMReclaimTable::Tick(float Dt)
{
    Super::Tick(Dt);
#if defined(EBM_RECLAIM_BOOK)
    UWorld* W=GetWorld();
    if(!W || !Work || W->IsPaused()) return;
    APlayerController* PC=W->GetFirstPlayerController();
    auto* H=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    auto* Run=IsValid(H)?UEBMJourney::Find(*H):nullptr;
    if(!Run)
    {
        if(Work->Session.IsValid()) Work->Close();
        return;
    }
    Work->Step(*H,*Run,W->GetTimeSeconds());
#endif
}

void UEBMReclaimTable::Start(AEBMCharacter& H,int32 Lane,int32 Batches,bool Home)
{
#if defined(EBM_RECLAIM_BOOK)
    auto* Run=UEBMJourney::Find(H);
    if(!Run || !Work || H.GetWorld()!=GetWorld() || (Lane!=0 && Lane!=1) ||
       (Batches!=0 && Batches!=1 && Batches!=5)) return;
    // Book opens paused. Set up a visual receipt that runs after resume.
    // A later confirmed action can replace it. It cannot mint or spend.
    const double Now=H.GetWorld()->GetTimeSeconds();
    Work->Scan=0.;
    Work->Step(H,*Run,Now);
    if(!Work->Alive() || Work->AtHome!=Home || Work->Session!=Run->Ticket().Session) return;
    Work->Selected=Lane;
    Work->Count=Batches;
    Work->Stamp=Now;
    Work->Playing=true;
    Work->Animate(Now);
#endif
}

TStatId UEBMReclaimTable::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UEBMReclaimTable,STATGROUP_Tickables);
}
#if defined(EBM_RECLAIM_BOOK)
#undef EBM_RECLAIM_BOOK
#endif

