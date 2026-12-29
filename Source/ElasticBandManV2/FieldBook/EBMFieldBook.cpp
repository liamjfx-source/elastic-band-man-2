#include "EBMFieldBook.h"

#if __has_include("../Storybook/EBMStorybook.h") && __has_include("../Journey/EBMJourney.h")
#include "../Storybook/EBMStorybook.h"
#include "../EBMWorld.h"
#include "../EBMRecovery.h"
#include "EBMLooseBand.h"
#include "EngineUtils.h"

#if defined(EBM_JOURNEY_RECEIPTS_V1)
namespace EBMField
{
namespace Log
{
using namespace EBMJourney;
using namespace EBMBook;
constexpr const TCHAR* Page=TEXT("field");
struct FEncounter
{
    const TCHAR* Key;
    const TCHAR* Name;
    int32 Level;
    const TCHAR* Find;
    const TCHAR* Note;
    bool Calderwick=true;
};

// Names and ranks follow the existing combat rows. A display name on a
// scenery prop, route label or untagged enemy never registers a boss.
constexpr FEncounter Roster[]={
    {TEXT("prototype"),TEXT("Prototype Overseer"),10,TEXT("Prototype prism"),TEXT("A tiny city appears in the glass when you turn it."),false},
    {TEXT("radio"),TEXT("The Broadcaster"),8,TEXT("Radio pin"),TEXT("A lapel pin in the shape of three little waves.")},
    {TEXT("clock"),TEXT("The Timekeeper"),13,TEXT("Silver minute hand"),TEXT("The hand points to a minute the clock forgot.")},
    {TEXT("coil"),TEXT("Coil Marshal"),16,TEXT("Marshal spring"),TEXT("Someone tied a green ribbon to the last loop.")},
    {TEXT("ash"),TEXT("The Ash Surveyor"),20,TEXT("Ash compass"),TEXT("Fine grey dust traces the path up the fell.")},
    {TEXT("zero"),TEXT("Director Zero"),25,TEXT("Number zero"),TEXT("The first badge issued by the laboratory.")},
    {TEXT("store"),TEXT("Quartermaster"),5,TEXT("Stores token"),TEXT("The back reads 'One hot lunch, any shift'.")},
    {TEXT("sluice"),TEXT("Drain Keeper"),7,TEXT("Blue valve key"),TEXT("A tiny souvenir. The working keys were much larger.")},
    {TEXT("rail"),TEXT("Night Conductor"),9,TEXT("Last train ticket"),TEXT("This ticket is punched all the way home.")},
    {TEXT("archive"),TEXT("Chief Registrar"),12,TEXT("Copper bookmark"),TEXT("The corner is folded at the page for lost names.")},
    {TEXT("judge"),TEXT("The Adjudicator"),14,TEXT("Balance charm"),TEXT("Two tiny pans hang level on a fine wire.")},
    {TEXT("glass"),TEXT("The Conservator"),16,TEXT("Glass fern"),TEXT("Light runs along each little leaf.")},
    {TEXT("brass"),TEXT("Brass Collector"),18,TEXT("Brass skylark"),TEXT("A wind-up bird with a missing wing.")},
    {TEXT("kiln"),TEXT("The Kiln Heart"),23,TEXT("Kiln star"),TEXT("A little red star fired in the last working kiln.")}
};

FString Key(const TCHAR* Part,const FEncounter& E)
{
    return FString(Part)+TEXT(".")+E.Key;
}
const TCHAR* Describe(const FString& Name)
{
    for(const auto& E:Roster)
        if(Name.Equals(E.Find,ESearchCase::CaseSensitive)) return E.Note;
    return nullptr;
}
bool HoldsFind(const FInventory& Bag)
{
    for(const auto& E:Roster) if(Bag.Contains(E.Find)) return true;
    return false;
}

bool Check(const FEBMProgressPage& P,const FInventory& Bag)
{
    int32 Known=0;
    auto Read=[&](const FString& K)
    {
        const int64 V=P.Read(K);
        if(V) ++Known;
        return V;
    };
    const int64 Total=Read(TEXT("wins"));
    if(Total<=0) return false;
    int64 Left=Total;
    for(const auto& E:Roster)
    {
        const int64 Wins=Read(Key(TEXT("wins"),E));
        const int64 Finds=Read(Key(TEXT("found"),E));
        const int64 Loose=Read(Key(TEXT("loose"),E));
        const int64 Kept=Read(Key(TEXT("kept"),E));
        const int64 Wait=Read(Key(TEXT("wait"),E));
        if(Wins>Left || Finds>Wins || Loose>Finds || Kept>Finds-Loose ||
           Loose>MAX_int32 || Kept>MAX_int32-Loose || Wait>7 || Wait>Wins-Finds ||
           (!Finds && Wait!=Wins) || (Wins-Wait)/8+((Wins-Wait)%8!=0)>Finds ||
           Kept!=Bag.FindRef(E.Find)) return false;
        Left-=Wins;
    }
    return Known==P.Values.Num();
}

const FEncounter* Identify(const AEBMNode& N)
{
    for(const auto& E:Roster)
    {
        if(N.Level!=E.Level || !N.Label.Equals(E.Name,ESearchCase::CaseSensitive)) continue;
        if(N.ActorHasTag(E.Calderwick?TEXT("EBM_CALDERWICK_COMBAT"):TEXT("EBM_FIELD_FREIGHT_BOSS")))
            return &E;
    }
    return nullptr;
}

void Show(const FContext& C,const FString& Topic,FView& V)
{
    const auto& Run=C.Session;
    V.Tag=TEXT("FIELD BOOK   /   COLLECTION");
    int32 Seen=0,Safe=0;
    for(const auto& E:Roster)
    {
        auto Get=[&](const TCHAR* Part){return Run.Get(Page,Key(Part,E));};
        const int64 Kept=Get(TEXT("kept")), Loose=Get(TEXT("loose")), Wins=Get(TEXT("wins"));
        if(Topic==E.Key)
        {
            V.Heading=E.Name;
            V.Tag=FString::Printf(TEXT("LEVEL %d   /   %lld WINS"),E.Level,(long long)Wins);
            V.Text=Get(TEXT("found"))?FString(E.Find)+TEXT("\n")+E.Note:
                FString(TEXT("Look for the ")) + E.Find + TEXT(". Each win gives you another chance.");
            V.Hint=FString::Printf(TEXT("Found %lld    At risk %lld    Safe %lld"),
                (long long)Get(TEXT("found")),(long long)Loose,(long long)Kept);
            V.Detail=Loose?C.Route(EStation::Shop):FString::Printf(
                TEXT("One chance in six. A find is certain within %lld more wins."),(long long)(8-Get(TEXT("wait"))));
            return;
        }
        if(Wins) ++Seen;
        if(Kept) ++Safe;
        V.Link(E.Key,FString(E.Name)+(Loose?TEXT("   /   At risk"):Kept?TEXT("   /   Safe"):Wins?TEXT("   /   Met"):TEXT("")));
    }
    V.Heading=TEXT("Your collection");
    V.Text=FString::Printf(TEXT("%lld wins in all. Bosses beaten %d/%d. Different keepsakes safe %d/%d."),
        (long long)Run.Get(Page,TEXT("wins")),Seen,int32(UE_ARRAY_COUNT(Roster)),Safe,int32(UE_ARRAY_COUNT(Roster)));
    V.Hint=FString::Printf(TEXT("At risk   GBP %d, %d bundles, %lld keepsakes"),C.Hero.AdventureLoot,
        C.Hero.AdventureBundles,(long long)AtRisk(C.Hero));
    V.Detail=TEXT("Use the shop to keep finds safe. Hospital recovery loses loose finds. Your record stays.");
}
FString ReadOnly(const FContext&,const FString&,const FString&)
{
    return TEXT("Use the shop to secure your finds.");
}
static FRegistration Rules({Page,1,&Check,&Describe,nullptr,&HoldsFind});
static FRegister Chapter({TEXT("finds"),TEXT("Field collection"),60,&Show,&ReadOnly});
}

int64 AtRisk(const AEBMCharacter& Hero)
{
    const auto* Run=UEBMJourney::Find(Hero);
    int64 Total=0;
    if(Run) for(const auto& E:Log::Roster) Total+=Run->Get(Log::Page,Log::Key(TEXT("loose"),E));
    return Total;
}

FString Defeat(AEBMCharacter& Hero,AEBMNode& N)
{
    using namespace Log;
    auto* Run=UEBMJourney::Find(Hero);
    if(!Run || !Run->Writable() || Hero.Target.Get()!=&N || !Hero.Aggro.Contains(&N) ||
       !N.HasAuthority() || N.GetWorld()!=Hero.GetWorld() || N.Kind!=EEBMKind::Enemy ||
       !N.bDepleted || N.HP!=0 || N.MaxHP<=0 || N.ActorHasTag(TEXT("EBM_FIELD_LOGGED"))) return {};
    N.Tags.AddUnique(TEXT("EBM_FIELD_LOGGED"));
    FChange T(Hero);
    T.Increase(Page,TEXT("wins"),1);
    const auto* Boss=Identify(N);
    FString Note;
    if(Boss)
    {
        const auto& E=*Boss;
        T.Increase(Page,Key(TEXT("wins"),E),1);
        const FString Wait=Key(TEXT("wait"),E);
        if(T.Get(Page,Wait)>=7 || FMath::RandRange(1,6)==1)
        {
            T.Set(Page,Wait,0);
            T.Increase(Page,Key(TEXT("found"),E),1);
            T.Increase(Page,Key(TEXT("loose"),E),1);
            Note=FString(E.Find)+TEXT(" found! Visit the shop to keep it.");
        }
        else T.Increase(Page,Wait,1);
    }
    T.Emit(TEXT("Defeat"),Boss?Boss->Key:TEXT("guard"));
    if(!T.Commit()) return TEXT("Normal battle rewards only. Field book unavailable.");
    AEBMLooseBand::Drop(Hero,N,Run->Ticket().Session);
    return Note;
}

bool Stash(AEBMCharacter& Hero)
{
    using namespace Log;
    if(!Hero.HasAuthority() || !Hero.Aggro.IsEmpty() || !IsValid(Hero.Target.Get()) ||
       Hero.Target->Kind!=EEBMKind::Shop) return false;
    if(!Enabled())
    {
        const auto R=EBMRecovery::Secure(Hero.Money,Hero.AdventureLoot,
                                        Hero.Inventory.FindRef(TEXT("Healing bundle")),Hero.AdventureBundles);
        if(!R.Success) return false;
        Hero.Money=R.Money;
        if(R.Bundles>0) Hero.Inventory.Add(TEXT("Healing bundle"),R.Bundles);
        Hero.AdventureLoot=Hero.AdventureBundles=0;
        return true;
    }
    FChange T(Hero);
    if(!T.Secure()) return false;
    for(const auto& E:Roster)
    {
        const FString K=Key(TEXT("loose"),E);
        const int64 N=T.Get(Page,K);
        if(!N) continue;
        if(N>MAX_int32 || !T.Give(E.Find,int32(N))) return false;
        T.Increase(Page,Key(TEXT("kept"),E),N);
        T.Set(Page,K,0);
        T.Emit(TEXT("Keep"),E.Key,int32(N));
    }
    return T.Commit();
}

bool Recovery(AEBMCharacter& Hero)
{
    using namespace Log;
    auto* Run=UEBMJourney::Find(Hero);
    if(!Run) return true;
    for(TActorIterator<AEBMLooseBand> It(Hero.GetWorld());It;++It)
        if(It->GetOwner()==&Hero) It->Destroy();
    if(!AtRisk(Hero)) return true;
    FChange T(Hero);
    for(const auto& E:Roster) T.Set(Page,Key(TEXT("loose"),E),0);
    if(T.Commit()) return true;
    Run->ProtectUntilReload();
    return false;
}
}
#endif
#endif
