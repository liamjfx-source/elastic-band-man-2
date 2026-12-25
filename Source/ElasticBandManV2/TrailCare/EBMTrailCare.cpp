#include "EBMTrailCare.h"
#if __has_include("../FieldBook/EBMFieldBook.h") && __has_include("../Storybook/EBMStorybook.h")
#include "../EBMWorld.h"
#include "../Storybook/EBMStorybook.h"
#include "../FieldBook/EBMFieldBook.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMTrailCare
{
bool Enabled()
{
    static const bool Flag=FParse::Param(FCommandLine::Get(),TEXT("EBMTrailCare"));
    return Flag && EBMJourney::Enabled();
}

namespace Record
{
// At most two small receipts per saved adventure. Retain the last shop
// receipt across a visit and vice versa. There is no redeem operation.
static bool Check(const FEBMProgressPage& P,const EBMJourney::FInventory&)
{
    int32 Known=0;
    const auto Read=[&](const TCHAR* Name)
    {
        const int64 N=P.Read(Name);
        Known+=int32(N>0);
        return N;
    };
    const int64 Stored=Read(TEXT("stored")),Pounds=Read(TEXT("pounds"));
    const int64 Bundles=Read(TEXT("bundles")),Kept=Read(TEXT("kept"));
    const int64 Capacity=Read(TEXT("capacity")),Amount=Read(TEXT("wallet")),Fee=Read(TEXT("fee"));
    const int64 Quote=Read(TEXT("quoted"));
    const int64 CashLost=Read(TEXT("cashLost")),BundlesLost=Read(TEXT("bundlesLost")),Missing=Read(TEXT("missing"));
    if(!Known || Known!=P.Values.Num() || Stored>1 || Capacity>EBMProgression::MaxLevel ||
       Pounds>MAX_int32 || Bundles>MAX_int32 || Amount>MAX_int32 ||
       CashLost>MAX_int32 || BundlesLost>MAX_int32 ||
       Kept>14LL*MAX_int32 || Missing>14LL*MAX_int32) return false;
    if(bool(Stored)!=bool(Pounds || Bundles || Kept)) return false;
    if(!Capacity) return !Amount && !Fee && !Quote && !CashLost && !BundlesLost && !Missing;
    // Historical prices survive later balance changes. No price stored
    // here is ever used to charge, discount or issue money to the player.
    return Quote<=MAX_int32 && FMath::Min(Quote,Amount)==Fee;
}

static EBMJourney::FRegistration Receipt({Page,1,&Check,nullptr,nullptr,nullptr});
}

void Deposit(EBMJourney::FChange& T,int64 Keepsakes)
{
    if(!Enabled() || !T.Ready() || (!T.AtRisk() && !T.BundlesAtRisk() && !Keepsakes)) return;
    T.Set(Page,TEXT("stored"),1);
    T.Set(Page,TEXT("pounds"),T.AtRisk());
    T.Set(Page,TEXT("bundles"),T.BundlesAtRisk());
    T.Set(Page,TEXT("kept"),Keepsakes);
}
}

namespace EBMJourney
{
// Narrow access to the unpublished FBody copy, implemented in this file
// only. Never consume or add one of the player's secured bundles to make
// the arithmetic work, even with a full stack or a full wallet.
struct FTrailDischarge
{
    static bool Apply(AEBMCharacter& H,const EBMRecovery::DeathResult& Invoice,int64 Keepsakes)
    {
        if(!H.HasAuthority() || H.GetNetMode()!=NM_Standalone || H.Bands!=H.MaxBands()) return false;
        FChange T(H);
        if(!T.Ready()) return false;
        const int32 Level=H.Level(EEBMSkill::Capacity);
        const auto Current=EBMRecovery::OnDeath(T.Cash(),T.AtRisk(),T.BundlesAtRisk(),Level);
        if(Invoice.Money!=Current.Money || Invoice.Paid!=Current.Paid ||
           Invoice.LostMoney!=Current.LostMoney || Invoice.LostBundles!=Current.LostBundles ||
           Invoice.Bands!=Current.Bands || Current.Bands!=H.Bands) return false;

        const auto* Page=EBMTrailCare::Page;
        T.Set(Page,TEXT("capacity"),Level);
        T.Set(Page,TEXT("wallet"),T.Cash());
        T.Set(Page,TEXT("fee"),Current.Paid);
        T.Set(Page,TEXT("quoted"),EBMRecovery::Fee(Level));
        T.Set(Page,TEXT("cashLost"),Current.LostMoney);
        T.Set(Page,TEXT("bundlesLost"),Current.LostBundles);
        T.Set(Page,TEXT("missing"),Keepsakes);
        if(Current.Paid) T.Spend(Current.Paid);
        T.After.LooseCash=0;
        T.After.LooseBundles=0;
        if(T.Cash()!=Current.Money || !EBMField::StageLoss(T,Keepsakes)) return false;
        return T.Commit();
    }
};
}

namespace EBMTrailCare
{
FVisit Recover(AEBMCharacter& H,const EBMRecovery::DeathResult& Result)
{
    // This is the one call in the native zero-band block, after cancel,
    // before pursuit cleanup and the existing hospital position resolver.
    if(!H.HasAuthority() || H.Bands>0) return {};
    const int64 Count=EBMField::AtRisk(H);
    auto* Session=UEBMJourney::Find(H);
    if(!Enabled() || !Session || H.GetNetMode()!=NM_Standalone)
    {
        H.Money=Result.Money;
        H.AdventureLoot=0;
        H.AdventureBundles=0;
        H.Bands=Result.Bands;
        return {Count,EBMField::Recovery(H)};
    }
    // Recovery itself must always take place. FChange accepts live bodies
    // only. Restore health here, leaving every financial field untouched
    // until the complete receipt and all loose-item removals can publish.
    H.Bands=H.MaxBands();
    EBMField::ClearDrops(H);
    const bool Accepted=EBMJourney::FTrailDischarge::Apply(H,Result,Count);
    if(!Accepted) Session->ProtectUntilReload();
    return {Count,Accepted};
}
}
#endif
