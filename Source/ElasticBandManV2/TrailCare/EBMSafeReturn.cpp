#include "EBMTrailCare.h"
#if __has_include("../FieldBook/EBMFieldBook.h") && __has_include("../Storybook/EBMStorybook.h")
#include "../EBMWorld.h"
#include "../FieldBook/EBMFieldBook.h"
#include "../Storybook/EBMStorybook.h"

namespace EBMTrailCare
{
using EBMBook::FContext;
using EBMBook::FView;
using EBMBook::EStation;

static bool HasLoose(const AEBMCharacter& H)
{
    return H.AdventureLoot>0 || H.AdventureBundles>0 || EBMField::AtRisk(H)>0;
}

static FString Amounts(int64 Money,int64 Bundles,int64 Keepsakes)
{
    return FString::Printf(TEXT("\u00a3%lld   /   Bundles %lld   /   Keepsakes %lld"),
        (long long)Money,(long long)Bundles,(long long)Keepsakes);
}

static FString Loose(const AEBMCharacter& H)
{
    return Amounts(H.AdventureLoot,H.AdventureBundles,EBMField::AtRisk(H));
}

static bool Counter(const FContext& C)
{
    const auto& H=C.Hero;
    if(!Enabled() || !C.Session.Writable() || UEBMJourney::Find(H)!=&C.Session ||
       H.GetNetMode()!=NM_Standalone || !H.IsLocallyControlled() || !H.HasAuthority() ||
       !EBMBook::Ready(H) || !AEBMController::CanFreeSwing(C.Hero)) return false;
    auto* Shop=EBMBook::Bound(C.Hero,EStation::Shop);
    return Shop && EBMBook::Beside(C.Hero,*Shop,280.);
}

void Offer(const FContext& C,FView& V)
{
    if(!Enabled() || !HasLoose(C.Hero)) return;
    if(Counter(C)) V.Offer(SecureId,TEXT("Secure all   /   ")+Loose(C.Hero));
    else if(C.At(EStation::Shop)) V.Hint=TEXT("Step closer to the shop and finish your action.");
}

FString Keep(const FContext& C)
{
    if(!Counter(C) || !HasLoose(C.Hero)) return TEXT("Check your finds and stand at the shop again.");
    const FString Goods=Loose(C.Hero);
    const bool Starter=C.Hero.AdventureLoot>0 || C.Hero.AdventureBundles>0;
    if(!EBMField::StashAtCounter(C.Hero))
        return TEXT("The shop could not store everything. Your finds are still with you.");
    if(Starter) C.Hero.RecordStarter(EBMAdventure::Lesson::Secure);
    return TEXT("Safe now   /   ")+Goods;
}

static void Show(const FContext& C,const FString& Topic,FView& V)
{
    const auto& H=C.Hero;
    const auto Get=[&](const TCHAR* K){return C.Session.Get(Page,K);};
    V.Tag=TEXT("WOODLAND   /   KEEPING FINDS SAFE");
    if(Topic==TEXT("visit") && Get(TEXT("capacity")))
    {
        V.Heading=TEXT("Last hospital visit");
        V.Text=FString::Printf(TEXT("You paid \u00a3%lld. Your wallet had \u00a3%lld left. You kept your levels, experience and gear."),
            (long long)Get(TEXT("fee")),(long long)(Get(TEXT("wallet"))-Get(TEXT("fee"))));
        V.Detail=TEXT("Lost from your loose finds\n")+Amounts(Get(TEXT("cashLost")),Get(TEXT("bundlesLost")),Get(TEXT("missing")));
        V.Hint=TEXT("Take battle finds to the shop before the next tough fight.");
        return;
    }
    if(Topic==TEXT("shop") && Get(TEXT("stored")))
    {
        V.Heading=TEXT("Last shop drop");
        V.Text=TEXT("The shop moved these into your wallet and bag. You can spend the money and use the bundles.");
        V.Detail=Amounts(Get(TEXT("pounds")),Get(TEXT("bundles")),Get(TEXT("kept")));
        V.Hint=TEXT("This is a receipt. Your backpack shows what you have now.");
        return;
    }
    if(Topic==TEXT("health"))
    {
        V.Heading=FString::Printf(TEXT("Bands   %d / %d"),H.Bands,H.MaxBands());
        const int32 Safe=H.Inventory.FindRef(TEXT("Healing bundle"));
        const auto Heal=EBMRecovery::Heal(H.Bands,H.MaxBands(),Safe,H.AdventureBundles);
        if(Heal.Success)
            V.Text=FString::Printf(TEXT("Use Heal in Gear to restore %d bands. The next bundle comes from %s."),
                Heal.Bands-H.Bands,H.AdventureBundles?TEXT("your loose finds"):TEXT("your bag"));
        else if(H.Bands>=H.MaxBands()) V.Text=TEXT("All your bands are in place. Keep bundles for when you get hurt.");
        else V.Text=TEXT("Walk over a loose band or visit the clinic. Use the clinic when nobody is chasing you.");
        V.Detail=FString::Printf(TEXT("Bundles in your bag   %d      Loose   %d"),Safe,H.AdventureBundles);
        V.Hint=C.Route(EStation::Clinic);
        return;
    }
    const bool Risk=HasLoose(H);
    const auto Bill=EBMRecovery::OnDeath(H.Money,H.AdventureLoot,H.AdventureBundles,H.Level(EEBMSkill::Capacity));
    V.Heading=Risk?TEXT("Still loose   /   ")+Loose(H):FString(TEXT("Your finds are safe"));
    V.Text=Risk?TEXT("Visit the shop to secure loose finds, even after closing. Saving alone leaves them at risk."):
        TEXT("After a fight, take your finds to the shop. The shop can keep them safe at any hour.");
    V.Detail=FString::Printf(TEXT("If you run out of bands now, you lose loose finds and pay \u00a3%d. Your gear and levels stay."),Bill.Paid);
    V.Hint=Risk?C.Route(EStation::Shop):FString::Printf(TEXT("Wallet   \u00a3%d      Bands   %d / %d"),H.Money,H.Bands,H.MaxBands());
    Offer(C,V);
    V.Link(TEXT("health"),TEXT("How to heal"));
    if(Get(TEXT("stored"))) V.Link(TEXT("shop"),TEXT("Last shop drop"));
    if(Get(TEXT("capacity"))) V.Link(TEXT("visit"),TEXT("Last hospital visit"));
}

static FString Use(const FContext& C,const FString& Topic,const FString& Id)
{
    if(Topic.IsEmpty() && Id==SecureId) return Keep(C);
    return TEXT("Read the page again.");
}

static EBMBook::FRegister Chapter({Page,TEXT("Keep finds safe   /   Health"),58,&Show,&Use});
}
#endif
