#include "EBMCombatKit.h"
#include "../EBMWorld.h"
#if __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h") && __has_include("../Workshop/EBMWorkshop.h")
#include "../Workshop/EBMWorkshop.h"
#define EBM_WEARABLES 1
#endif

namespace EBMKit
{
double FStats::Interval(double Native,bool Special) const
{
    if(Launcher==ELauncher::Standard) return Native;
    const int32 Quick=Special && Launcher==ELauncher::Shuttle?10+Effective/5:0;
    return FMath::Max(.28,Native*double(100-Speed-Quick)/100.);
}

EBMCombat::Strike FStats::Roll(int32 Level,int32 Defence,int32 Remaining,
                              int32 ToHit,int32 ToCrit,int32 Damage,bool Special) const
{
    const int32 Max=EBMProgression::MaxHit(Level);
    if(Launcher==ELauncher::Standard)
        return EBMCombat::Resolve(Level,Defence,Remaining,ToHit,ToCrit,Damage,Special);
    if(Remaining<=0 || ToHit<1 || ToHit>100 || ToCrit<1 || ToCrit>100 || Damage<1 || Damage>Max) return {};
    // Preserve the native resolver and the original three rolls. Bonuses
    // can convert a near miss. No second attack, reroll or energy bar.
    const int32 Base=EBMCombat::AccuracyPercent(Level,Defence);
    const int32 Aim=Special && Launcher==ELauncher::Kite?100:FMath::Min(98,Base+Accuracy);
    const int32 Crit=EBMCombat::CriticalPercent(Level);
    if(ToHit<=Aim) ToHit=FMath::Min(Base,ToHit);
    if(ToCrit<=Crit+Critical) ToCrit=FMath::Min(Crit,ToCrit);
    if(Special && Launcher==ELauncher::Hammer)
        Damage=FMath::Max(Damage,Max*(30+Effective/2)/100);
    auto Hit=EBMCombat::Resolve(Level,Defence,Remaining,ToHit,ToCrit,Damage,Special);
    if(Hit.damage>0)
        Hit.damage=FMath::Min(Remaining,Hit.damage+Power*(Special?2:1));
    return Hit;
}

int32 FStats::Protect(int32 Incoming,EType Type) const
{
    const int32 Rating=Type==EType::Chemical?Chemical:Type==EType::Electrical?Electrical:
                       Type==EType::Heat?Heat:Type==EType::Cold?Cold:Guard;
    if(Incoming<=1 || Rating<=0) return Incoming;
    const int64 Saved=(int64(Incoming)*FMath::Min(65,Rating)+50)/100;
    return FMath::Max(1,Incoming-int32(Saved));
}

EType Contact(const AEBMNode& N)
{
    if(N.ActorHasTag(TEXT("EBM_HIT_COLD"))) return EType::Cold;
    if(N.ActorHasTag(TEXT("EBM_HIT_ELECTRIC"))) return EType::Electrical;
    if(N.ActorHasTag(TEXT("EBM_HIT_CHEMICAL"))) return EType::Chemical;
    if(N.ActorHasTag(TEXT("EBM_HIT_HEAT"))) return EType::Heat;
    return EType::Impact;
}
EType Exposure(const FString& Name)
{
    if(Name==TEXT("Chemical spill")) return EType::Chemical;
    if(Name==TEXT("Steam vent") || Name==TEXT("Molten rock") || Name==TEXT("Hot ash") ||
       Name==TEXT("Volcanic impact") || Name==TEXT("The Kiln Heart")) return EType::Heat;
    if(Name==TEXT("Live cable") || Name==TEXT("Coil Marshal")) return EType::Electrical;
    if(Name==TEXT("Freezing mist")) return EType::Cold;
    return EType::Impact;
}

#if defined(EBM_WEARABLES)
namespace Rack
{
using namespace EBMJourney;
using namespace EBMBook;
constexpr const TCHAR* Page=TEXT("kit");
struct FPiece
{
    const TCHAR* Id;
    const TCHAR* Name;
    const TCHAR* Note;
    int32 Learn;
    EBMWorkshop::FNeed Need[3];
};
constexpr FPiece List[]={
    {TEXT("kite"),TEXT("Kite loop"),TEXT("Steady shot. Your special lands on a valid target even with a poor accuracy roll."),
     12,{{TEXT("Scrap metal"),2},{TEXT("Rubber"),1}}},
    {TEXT("hammer"),TEXT("Hammer loop"),TEXT("Heavier, slower shots. Your special raises a low damage roll before it hits."),
     65,{{TEXT("Metal"),2},{TEXT("Rubber"),2},{TEXT("Glass"),1}}},
    {TEXT("shuttle"),TEXT("Shuttle loop"),TEXT("Fast shots. After a special, your next shot is ready sooner."),
     150,{{TEXT("Metal"),2},{TEXT("Electronics"),1},{TEXT("Rubber"),2}}},
    {TEXT("pad"),TEXT("Padded wrap"),TEXT("A soft outer layer for bumps and ordinary guard hits."),
     8,{{TEXT("Fabric"),2},{TEXT("Rubber"),1}}},
    {TEXT("rain"),TEXT("Storm wrap"),TEXT("Rubber and plastic help with chemical spills and electric attacks."),
     43,{{TEXT("Plastic"),1},{TEXT("Rubber"),2},{TEXT("Fabric"),2}}},
    {TEXT("hill"),TEXT("Summit wrap"),TEXT("An insulated layer that helps against heat and cold."),
     90,{{TEXT("Fabric"),3},{TEXT("Glass"),1},{TEXT("Metal"),1}}}
};
constexpr int32 N=UE_ARRAY_COUNT(List);
const TCHAR* Slot(int32 I){return I<3?TEXT("launcher"):TEXT("wrap");}
const TCHAR* Describe(const FString& Name)
{
    for(const auto& E:List) if(Name.Equals(E.Name,ESearchCase::CaseSensitive)) return E.Note;
    return nullptr;
}
bool Needs(const FInventory& Bag)
{
    for(const auto& E:List) if(Bag.Contains(E.Name)) return true;
    return false;
}
bool Valid(const FEBMProgressPage& P,const FInventory& Bag)
{
    int32 Fields=0;
    for(int32 I=0;I<N;++I)
    {
        const auto& E=List[I];
        const int64 Made=P.Read(E.Id);
        if(Made>1 || Made!=Bag.FindRef(E.Name)) return false;
        if(Made) ++Fields;
    }
    for(int32 I:{0,3})
    {
        const int64 Selected=P.Read(Slot(I));
        if(!Selected) continue;
        if(Selected<I+1 || Selected>I+3 || P.Read(List[Selected-1].Id)!=1) return false;
        ++Fields;
    }
    return Fields==P.Values.Num() && Needs(Bag);
}
int32 Find(const FString& Topic)
{
    for(int32 I=0;I<N;++I) if(Topic==List[I].Id) return I;
    return INDEX_NONE;
}
int32 Wearing(const UEBMJourney& Run,const AEBMCharacter& H,int32 I)
{
    const int64 Number=Run.Get(Page,Slot(I));
    if(Number<I+1 || Number>I+3) return INDEX_NONE;
    const auto& E=List[Number-1];
    return Run.Get(Page,E.Id)==1 && H.Inventory.FindRef(E.Name)==1?int32(Number-1):INDEX_NONE;
}
int32 Rating(const AEBMCharacter& H,int32 I)
{
    const int32 Level=H.Level(I<3?EEBMSkill::Elasticity:EEBMSkill::Capacity);
    return 20+80*FMath::Min(Level,List[I].Learn)/List[I].Learn;
}
FStats Piece(const AEBMCharacter& H,int32 I)
{
    FStats S;
    if(I<0 || I>=N) return S;
    const int32 Percent=Rating(H,I);
    auto Score=[Percent](int32 Max){return FMath::Max(1,(Max*Percent+50)/100);};
    if(I<3){S.Launcher=ELauncher(I+1);S.Effective=Percent;}
    switch(I)
    {
    case 0: S.Accuracy=Score(14); S.Critical=Score(3); break;
    case 1: S.Power=Score(10); S.Critical=Score(7); S.Speed=-12; break;
    case 2: S.Power=Score(3); S.Speed=Score(19); S.Accuracy=Score(6); break;
    case 3: S.Guard=Score(38); S.Cold=Score(10); break;
    case 4: S.Guard=Score(12); S.Chemical=Score(37); S.Electrical=Score(52); break;
    case 5: S.Guard=Score(18); S.Heat=Score(44); S.Cold=Score(53); break;
    }
    return S;
}
FString Compare(const AEBMCharacter& H,int32 I,int32 Current)
{
    const FStats A=Piece(H,Current),B=Piece(H,I);
    auto Pair=[](const TCHAR* Name,int32 Old,int32 New)
    {
        const TCHAR* Arrow=New>Old?TEXT("\u2191"):New<Old?TEXT("\u2193"):TEXT("=");
        return FString::Printf(TEXT("%s %d %s %d"),Name,Old,Arrow,New);
    };
    if(I<3)
        return Pair(TEXT("Power"),A.Power,B.Power)+TEXT("   ")+Pair(TEXT("Aim"),A.Accuracy,B.Accuracy)+
            TEXT("\n")+Pair(TEXT("Speed"),A.Speed,B.Speed)+TEXT("   ")+Pair(TEXT("Critical"),A.Critical,B.Critical);
    return Pair(TEXT("Guard"),A.Guard,B.Guard)+TEXT("   ")+Pair(TEXT("Spill"),A.Chemical,B.Chemical)+
        TEXT("   ")+Pair(TEXT("Shock"),A.Electrical,B.Electrical)+TEXT("\n")+
        Pair(TEXT("Heat"),A.Heat,B.Heat)+TEXT("   ")+Pair(TEXT("Cold"),A.Cold,B.Cold);
}
FString Cost(const AEBMCharacter& H,const FPiece& E)
{
    FString S;
    for(const auto& Need:E.Need)
    {
        if(!Need.Name) continue;
        if(!S.IsEmpty()) S+=TEXT("   ");
        S+=FString::Printf(TEXT("%s %d/%d"),Need.Name,H.Inventory.FindRef(Need.Name),Need.Units);
    }
    return S;
}

void Show(const FContext& C,const FString& Topic,FView& V)
{
    const auto& H=C.Hero;
    const int32 Main=Wearing(C.Session,H,0),Body=Wearing(C.Session,H,3);
    const int32 I=Find(Topic);
    if(I<0)
    {
        V.Tag=TEXT("EQUIPMENT   /   BATTLE");
        V.Heading=FString(Main>=0?List[Main].Name:TEXT("Classic bands"))+TEXT(" + ")+
            (Body>=0?List[Body].Name:TEXT("No wrap"));
        V.Text=TEXT("Wear one loop and one wrap. You can use them at any level. They never wear out.");
        V.Hint=TEXT("Compare the bonus you have now with the new bonus. Up is better. Guard and resistance are percentages.");
        V.Detail=C.Route(EStation::Bench);
        for(int32 K=0;K<N;++K)
            V.Link(List[K].Id,FString(List[K].Name)+
                  ((K==Main || K==Body)?TEXT("   /   Worn"):H.Inventory.FindRef(List[K].Name)?TEXT("   /   In bag"):TEXT("   /   Recipe")));
        return;
    }
    const auto& E=List[I];
    const int32 Old=I<3?Main:Body;
    V.Tag=FString::Printf(TEXT("%s   /   %d%%   /   FULL AT LEVEL %d"),
        I<3?TEXT("ELASTICITY"):TEXT("BAND CAPACITY"),Rating(H,I),E.Learn);
    V.Heading=E.Name;
    V.Text=E.Note;
    V.Detail=Compare(H,I,Old);
    if(!H.Inventory.FindRef(E.Name))
    {
        V.Hint=Cost(H,E);
        if(C.At(EStation::Bench)) V.Offer(TEXT("make"),TEXT("Make one at the bench"),true);
        else V.Hint+=TEXT("\n")+C.Route(EStation::Bench);
    }
    else if(Old==I) V.Offer(TEXT("off"),TEXT("Take off and keep in bag"));
    else V.Offer(TEXT("on"),TEXT("Wear this"));
}

FString Use(const FContext& C,const FString& Topic,const FString& Action)
{
    const int32 I=Find(Topic);
    if(I<0 || !Ready(C.Hero)) return TEXT("Finish what you are doing first.");
    const auto& E=List[I];
    FChange T(C.Hero);
    if(Action==TEXT("make"))
    {
        if(!C.At(EStation::Bench) || T.Items(E.Name) || T.Get(Page,E.Id))
            return TEXT("Make each piece once at the workbench.");
        for(const auto& Need:E.Need)
            if(Need.Name && T.Items(Need.Name)<Need.Units) return TEXT("Collect the missing materials first.");
        for(const auto& Need:E.Need) if(Need.Name) T.Use(Need.Name,Need.Units);
        T.Claim(Page,E.Id);
        T.Give(E.Name);
        T.Train(EEBMSkill::Crafting,20+I*4);
        T.Emit(TEXT("Craft"),E.Name);
        return T.Commit()?FString(TEXT("Made! Choose Wear to put it on.")):T.Reason();
    }
    const bool On=Action==TEXT("on");
    if((!On && Action!=TEXT("off")) || T.Items(E.Name)!=1 || T.Get(Page,E.Id)!=1 ||
        On==(T.Get(Page,Slot(I))==I+1)) return TEXT("Check what you are wearing.");
    T.Set(Page,Slot(I),On?I+1:0);
    T.Emit(On?TEXT("Equip"):TEXT("Remove"),E.Id);
    if(!T.Commit()) return T.Reason();
    return On?FString(TEXT("Wearing "))+E.Name:FString(TEXT("Back in the bag."));
}
#if defined(EBM_JOURNEY_RECEIPTS_V1)
static FRegistration Rules({Page,1,&Valid,&Describe,nullptr,&Needs});
#else
static FRegistration Rules({Page,1,&Valid,&Describe,nullptr});
#endif
static FRegister Chapter({TEXT("kit"),TEXT("Battle equipment"),80,&Show,&Use});
}
#endif

FStats Worn(const AEBMCharacter& H)
{
#if defined(EBM_WEARABLES)
    auto* Run=UEBMJourney::Find(H);
    if(Run)
    {
        FStats S=Rack::Piece(H,Rack::Wearing(*Run,H,0));
        const FStats Coat=Rack::Piece(H,Rack::Wearing(*Run,H,3));
        S.Guard=Coat.Guard;
        S.Chemical=Coat.Chemical;
        S.Electrical=Coat.Electrical;
        S.Cold=Coat.Cold;
        S.Heat=Coat.Heat;
        return S;
    }
#endif
    return {};
}
}

#if defined(EBM_WEARABLES)
#undef EBM_WEARABLES
#endif

