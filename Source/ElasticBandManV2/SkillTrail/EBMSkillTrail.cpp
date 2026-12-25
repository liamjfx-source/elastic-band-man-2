#include "EBMSkillTrail.h"
#if __has_include("../Workshop/EBMWorkshop.h") && __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h") && __has_include("../EBMBackpack.h") && __has_include("../CombatKit/EBMCombatKit.h")
#include "../EBMBackpack.h"
#include "../Workshop/EBMWorkshop.h"
#include "../CombatKit/EBMCombatKit.h"
#include "../EBMAdventureRules.h"
#include "../EBMProgression.h"

namespace EBMSkillTrail
{
namespace Paths
{
constexpr int32 PerChapter=1000;

static int32 Token(EPage Page,int32 Index)
{
    if(Index<0 || Index>=PerChapter) return INDEX_NONE;
    return First+int32(Page)*PerChapter+Index;
}

static FJump Work(const EBMWorkshop::FRecipe& Plan,int32 Index,const FBatch& Batch)
{
    if(Batch.Units<1) return {};
    const FString Word=Batch.bReady?TEXT("Can make"):TEXT("Parts");
    return {Token(EPage::Plan,Index),FString::Printf(TEXT("%s   /   %s"),*Word,Plan.Output)};
}

static FJump Named(const AEBMCharacter& H,const TCHAR* Id)
{
    const auto Plans=EBMWorkshop::Recipes();
    for(int32 I=0;I<Plans.Num();++I)
        if(FString(Id)==Plans[I].Id) return Work(Plans[I],I,Preview(H,Plans[I],1));
    return {};
}

// Prefer a recipe that can be made now. Within that group favour uses
// of this material and unfinished orders. Keep tied results stable.
static FJump Suggest(const AEBMCharacter& H,const FString& Material,int32 Skill,
                     FString& Advice,int32 Avoid=INDEX_NONE)
{
    const auto* Run=UEBMJourney::Find(H);
    if(!Run) return {};
    const auto Plans=EBMWorkshop::Recipes();
    int32 Best=-1;
    FJump Link;
    for(int32 I=0;I<Plans.Num();++I)
    {
        const auto& Plan=Plans[I];
        if(Skill>=0 && Skill!=int32(Plan.Skill)) continue;
        const bool Recipe=Material==Plan.Output;
        bool Ingredient=false;
        for(const auto& Need:Plan.Inputs)
            if(Need.Name && Material==Need.Name) Ingredient=true;
        if(!Material.IsEmpty() && !Recipe && !Ingredient) continue;
        if(Token(EPage::Plan,I)==Avoid) continue;
        const auto Batch=Preview(H,Plan,1);
        if(Batch.Units<=0) continue;
        int32 Score=(Batch.bReady?100:0)+(Ingredient?20:0);
        for(const auto& Job:EBMWorkshop::Orders())
            if(FString(Plan.Output)==Job.Need.Name &&
               H.Inventory.FindRef(Job.Need.Name)<Job.Need.Units &&
               !Run->Get(EBMWorkshop::Page,FString(TEXT("job."))+Job.Id)) Score+=12;
        if(Score<=Best) continue;
        Link=Work(Plan,I,Batch);
        Best=Score;
        Advice=Batch.bReady
            ? FString::Printf(TEXT("Materials ready for %d %s. Use the bench."),Batch.Units,Plan.Output)
            : FString::Printf(TEXT("For %s, find %s."),Plan.Output,*Batch.Missing);
    }
    return Link;
}

static FString ToGo(int64 XP,int32 PerAction,const TCHAR* One,const TCHAR* Many)
{
    if(XP<=0 || PerAction<1) return TEXT("Maximum level reached.");
    const int32 Left=int32((XP+PerAction-1)/PerAction);
    return FString::Printf(TEXT("Next level in %d %s."),Left,Left==1?One:Many);
}

static const TCHAR* Launcher(EBMKit::ELauncher L)
{
    switch(L)
    {
    case EBMKit::ELauncher::Kite: return TEXT("Kite loop");
    case EBMKit::ELauncher::Hammer: return TEXT("Hammer loop");
    case EBMKit::ELauncher::Shuttle: return TEXT("Shuttle loop");
    default:return TEXT("Band ping");
    }
}
}

void Refresh(EBMBackpack::FPanel& Pack,const AEBMCharacter& Hero)
{
    // Called when Slate rebuilds its snapshot, never inside a click on the old
    // snapshot. Sorted names bind the new button indices for that generation.
    TArray<FString> Current;
    for(const auto& Pair:Hero.Inventory) if(Pair.Value>0) Current.Add(Pair.Key);
    Current.Sort();
    const FString Anchor=Pack.Keys.IsValidIndex(Pack.Offset)?Pack.Keys[Pack.Offset]:FString{};
    const int32 Chosen=Pack.Selected.IsEmpty()?INDEX_NONE:Current.Find(Pack.Selected);
    if(Chosen==INDEX_NONE) Pack.Selected.Reset();
    int32 Focus=Chosen;
    if(Focus==INDEX_NONE && !Anchor.IsEmpty()) Focus=Current.Find(Anchor);
    if(Focus==INDEX_NONE) Focus=FMath::Clamp(Pack.Offset,0,FMath::Max(0,Current.Num()-1));
    Pack.Offset=(Focus/EBMBackpack::PageSize)*EBMBackpack::PageSize;
    Pack.Keys=MoveTemp(Current);
}

bool Resolve(int32 Value,FString& Chapter,FString& Topic)
{
    using namespace Paths;
    Chapter.Reset();
    Topic.Reset();
    if(Value<First || Value>=First+3*PerChapter) return false;
    const int32 I=(Value-First)%PerChapter;
    switch(EPage((Value-First)/PerChapter))
    {
    case EPage::Plan:
    {
        const auto Items=EBMWorkshop::Recipes();
        if(I>=Items.Num() || EBMWorkshop::Recipe(Items[I].Id)!=&Items[I]) return false;
        Chapter=TEXT("bench"); Topic=Items[I].Id;
        break;
    }
    case EPage::Counter:
    {
        const auto Items=EBMWorkshop::Stock();
        if(I>=Items.Num() || EBMWorkshop::Product(Items[I].Id)!=&Items[I]) return false;
        Chapter=TEXT("counter"); Topic=Items[I].Id;
        break;
    }
    case EPage::Order:
    {
        const auto Items=EBMWorkshop::Orders();
        if(I>=Items.Num() || EBMWorkshop::Order(Items[I].Id)!=&Items[I]) return false;
        Chapter=TEXT("orders"); Topic=Items[I].Id;
        break;
    }
    default:return false;
    }
    return !Topic.IsEmpty();
}

FGuide Inspect(const AEBMCharacter& H,const FString& Name)
{
    FGuide G;
    const auto* Run=UEBMJourney::Find(H);
    if(!Run || Name.IsEmpty() || H.Inventory.FindRef(Name)<1) return G;
    const auto Plans=EBMWorkshop::Orders();
    for(int32 I=0;I<Plans.Num();++I)
    {
        const auto& J=Plans[I];
        if(Name==J.Need.Name && !Run->Get(EBMWorkshop::Page,FString(TEXT("job."))+J.Id))
        {
            const int32 Need=J.Need.Units-H.Inventory.FindRef(Name);
            G.Effect=Need>0?FString::Printf(TEXT("Find %d more for %s."),Need,J.Client)
                           :FString::Printf(TEXT("%s needs these. The order pays \u00a3%d."),J.Client,J.Pay);
            G.Primary={Paths::Token(EPage::Order,I),TEXT("View order")};
            break;
        }
    }
    const auto Goods=EBMWorkshop::Stock();
    for(int32 I=0;I<Goods.Num();++I)
    {
        const auto& Item=Goods[I];
        if(Name!=Item.Name || Item.Sell<=0) continue;
        G.Secondary={Paths::Token(EPage::Counter,I),FString::Printf(TEXT("Sell price   /   \u00a3%d each"),Item.Sell)};
        break;
    }
    if(!G.Primary.Valid()) G.Primary=Paths::Suggest(H,Name,INDEX_NONE,G.Effect);
    return G;
}

FString Ping(const AEBMCharacter& H)
{
    const auto Gear=EBMKit::Worn(H);
    const int32 Rank=H.Level(EEBMSkill::Elasticity);
    return FString::Printf(TEXT("%s   /   Normal hit up to %d   /   %.2f s"),
        Paths::Launcher(Gear.Launcher),EBMProgression::MaxHit(Rank)+Gear.Power,
        Gear.Interval(EBMCombat::AttackInterval(Rank),false));
}

FString Tools(const AEBMCharacter& H)
{
    return FString::Printf(TEXT("Rocks   %s     /     Scrap   %s"),
        H.Inventory.FindRef(EBMWorkshop::Sieve)>0?TEXT("Sieve ready"):TEXT("By hand"),
        H.Inventory.FindRef(EBMWorkshop::Magnet)>0?TEXT("Magnet ready"):TEXT("By hand"));
}

FString Total(const AEBMCharacter& H)
{
    if(H.XP.Num()!=EBMProgression::SkillCount) return {};
    int32 Level=0;
    for(int64 XP:H.XP) Level+=EBMProgression::LevelForXp(XP);
    return FString::Printf(TEXT("Total level   %d / %d"),Level,
        EBMProgression::MaxLevel*EBMProgression::SkillCount);
}

FGuide Study(const AEBMCharacter& H,int32 Index,bool AxeEquipped)
{
    FGuide G;
    if(!UEBMJourney::Find(H) || Index<0 || Index>=EBMProgression::SkillCount || !H.XP.IsValidIndex(Index)) return G;
    const auto Skill=EEBMSkill(Index);
    const auto Bar=EBMAdventure::Progress(H.XP[Index]);
    const int32 Rank=Bar.Level;
    const bool Capped=Rank==EBMProgression::MaxLevel;
    const int32 Following=FMath::Min(Rank+1,EBMProgression::MaxLevel);
    switch(Skill)
    {
    case EEBMSkill::Elasticity:
        G.Lesson=TEXT("Earn 4 XP for each point of damage you deal. Misses earn nothing.");
        G.Effect=Ping(H);
        G.Next=Paths::ToGo(Bar.ToNext,4,TEXT("point of damage"),TEXT("points of damage"));
        if(!Capped)
            G.Next+=FString::Printf(TEXT(" Base hit up to %d. Reach %.2f m."),
                EBMProgression::MaxHit(Following),EBMProgression::AttackRangeCm(Following)*.01);
        break;
    case EEBMSkill::Capacity:
        G.Lesson=TEXT("More bands let you take more knocks. Earn 1 XP per point of damage you deal.");
        G.Effect=FString::Printf(TEXT("%d bands now. You can hold %d."),H.Bands,H.MaxBands());
        G.Next=Paths::ToGo(Bar.ToNext,1,TEXT("point of damage"),TEXT("points of damage"));
        if(!Capped)
            G.Next+=FString::Printf(TEXT(" Then hold %d bands."),EBMProgression::MaxBands(Following));
        break;
    case EEBMSkill::Gathering:
    case EEBMSkill::Salvaging:
    {
        const bool Scrap=Skill==EEBMSkill::Salvaging;
        const TCHAR* Tool=Scrap?EBMWorkshop::Magnet:EBMWorkshop::Sieve;
        const bool Wearing=H.Inventory.FindRef(Tool)>0;
        G.Lesson=Scrap?TEXT("Gather scrap for 12 XP a time. Sort two scrap at the bench for 14 more.")
            :AxeEquipped?TEXT("Axe equipped. Collect logs faster. Logs and stone earn 12 XP a time.")
                        :TEXT("Logs and stone earn 12 XP a time. Equip an axe for faster logging.");
        const double RateNow=EBMProgression::EfficiencyBonusBasisPoints(Rank)/100.;
        G.Effect=FString::Printf(TEXT("%s   /   %s   /   +%.1f%% extra material over time"),
            Tool,Wearing?TEXT("Active"):TEXT("Make at bench"),RateNow);
        G.Next=Paths::ToGo(Bar.ToNext,12,TEXT("pickup"),TEXT("pickups"));
        if(!Capped)
            G.Next+=FString::Printf(TEXT(" Next bonus +%.1f%%."),EBMProgression::EfficiencyBonusBasisPoints(Following)/100.);
        if(!Wearing) G.Primary=Paths::Named(H,Scrap?TEXT("magnet"):TEXT("sieve"));
        if(Scrap) G.Secondary=Paths::Named(H,TEXT("metal"));
        break;
    }
    case EEBMSkill::Crafting:
    case EEBMSkill::Construction:
    {
        G.Lesson=Skill==EEBMSkill::Crafting?
            TEXT("Mill a log for 10 XP or make an axe for 50 XP. Try these workshop recipes too."):
            TEXT("Build a stool or grab rail at the bench. Take it to a customer or sell it.");
        G.Effect=FString::Printf(TEXT("Workshop bonus   +%.2f%% over time. Progress adds up."),Rate(Rank)/100.);
        FString FirstTip,OtherTip;
        G.Primary=Paths::Suggest(H,FString(),Index,FirstTip);
        G.Secondary=Paths::Suggest(H,FString(),Index,OtherTip,G.Primary.Id);
        G.Next=Capped?TEXT("Maximum level reached."):FString::Printf(TEXT("Next bonus +%.2f%%."),Rate(Following)/100.);
        if(!FirstTip.IsEmpty()) G.Next+=FString(TEXT(" "))+FirstTip;
        break;
    }
    default:break;
    }
    return G;
}
}
#endif

