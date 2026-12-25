#include "EBMCityFare.h"
#include "../EBMWorld.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#if __has_include("../Journey/EBMJourney.h")
#include "../Journey/EBMJourney.h"
#define EBM_VISIT_JOURNEY 1
#endif

namespace EBMVisit
{
static bool NamedGame()
{
#if defined(EBM_VISIT_JOURNEY)
    return EBMJourney::Enabled();
#else
    // A missing profile module must never enable an untracked payment.
    return FParse::Param(FCommandLine::Get(),TEXT("EBMJourneys"));
#endif
}

bool FFare::Begin(AEBMCharacter& H,int32 Pounds)
{
    Forget();
    if(Pounds<=0 || H.Money<Pounds) return false;
    if(NamedGame())
    {
#if defined(EBM_VISIT_JOURNEY)
        auto* Q=UEBMJourney::Find(H);
        if(!Q || !Q->Writable()) return false;
        const auto Ticket=Q->Ticket();
        Session=Ticket.Session;
        Revision=Ticket.Revision;
#else
        return false;
#endif
    }
    Quoted=Pounds;
    Balance=H.Money;
    Rider=&H;
    if(Current(H,Pounds)) return true;
    Forget();
    return false;
}

bool FFare::Current(const AEBMCharacter& H,int32 Pounds) const
{
    if(!IsInGameThread() || Rider.Get()!=&H || H.Bands<=0 ||
       Quoted<=0 || Quoted!=Pounds || Balance!=H.Money || H.Money<Pounds ||
       !H.GetWorld() || H.GetWorld()->GetNetMode()!=NM_Standalone ||
       !H.HasAuthority() || !H.IsLocallyControlled()) return false;
    if(!NamedGame()) return !Session.IsValid();
#if defined(EBM_VISIT_JOURNEY)
    const auto* Q=UEBMJourney::Find(H);
    return Q && Q->Writable() && Session.IsValid() &&
           Session==Q->Ticket().Session && Revision==Q->Ticket().Revision;
#else
    return false;
#endif
}

bool FFare::Settle(AEBMCharacter& H,int32 Pounds)
{
    const bool Pay=Current(H,Pounds) && !H.GetAttachParentActor() && !H.IsHidden() &&
        H.GetActorEnableCollision() && H.IsActorTickEnabled();
    // Consume before any event, contact callback or arrival notification.
    Forget();
    if(!Pay) return false;
    if(NamedGame())
    {
#if defined(EBM_VISIT_JOURNEY)
        EBMJourney::FChange Step(H);
        return Step.Spend(Pounds) && Step.Commit();
#else
        return false;
#endif
    }
    H.Money-=Pounds; // Existing standalone #109 wallet without named saves.
    return true;
}
}

#if defined(EBM_VISIT_JOURNEY)
#undef EBM_VISIT_JOURNEY
#endif

