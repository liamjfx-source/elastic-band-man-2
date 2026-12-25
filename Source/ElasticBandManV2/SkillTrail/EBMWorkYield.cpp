#include "EBMSkillTrail.h"
#if __has_include("../Workshop/EBMWorkshop.h") && __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h")
#include "../Workshop/EBMWorkshop.h"
#include "../EBMProgression.h"

namespace EBMSkillTrail
{
const TCHAR* Counter(EEBMSkill Skill)
{
    return Skill==EEBMSkill::Construction?TEXT("build"):
           Skill==EEBMSkill::Salvaging?TEXT("sort"):TEXT("craft");
}

int32 Rate(int32 Level)
{
    // Keep #145's integer carry and 1/4 factor, including level 1000.
    return EBMProgression::EfficiencyBonusBasisPoints(Level)/4;
}

FYield Accrue(int64 Before,int32 Points,int32 Count)
{
    if(Before<0 || Before>=10000 || Points<0 || Points>10000 || Count<1 || Count>5)
        return {};
    const int64 Sum=Before+int64(Points)*Count;
    return {int32(Sum/10000),Sum%10000};
}

FBatch Preview(const AEBMCharacter& Hero,const EBMWorkshop::FRecipe& Plan,int32 Count)
{
    FBatch Batch;
    const auto* Run=UEBMJourney::Find(Hero);
    const int32 Index=int32(Plan.Skill);
    if(!Run || !Hero.XP.IsValidIndex(Index) || (Count!=1 && Count!=5) ||
       !Plan.Id || !Plan.Output || Plan.Amount<1 || Plan.Amount>(MAX_int32-5)/Count ||
       Plan.XP<1 || Plan.XP>MAX_int32/Count || EBMWorkshop::Recipe(Plan.Id)!=&Plan) return Batch;
    const FYield Spares=Accrue(Run->Get(EBMWorkshop::Page,Counter(Plan.Skill)),
                                Rate(Hero.Level(Plan.Skill)),Count);
    Batch.Extra=Spares.Extra;
    Batch.Units=Plan.Amount*Count+Batch.Extra;
    const auto XP=EBMProgression::ClampXp(Hero.XP[Index]);
    Batch.XP=int32(EBMProgression::AwardXp(XP,Plan.XP*Count)-XP);
    TMap<FString,int32> Needs;
    for(const auto& Part:Plan.Inputs)
    {
        if(!Part.Name) continue;
        auto& Number=Needs.FindOrAdd(Part.Name);
        if(Part.Units<1 || Part.Units>(MAX_int32-Number)/Count) return {};
        Number+=Part.Units*Count;
    }
    if(Needs.IsEmpty()) return {};
    for(const auto& Material:Needs)
    {
        const int32 Have=Hero.Inventory.FindRef(Material.Key);
        if(Have<0) return {};
        if(Have>=Material.Value) continue;
        if(!Batch.Missing.IsEmpty()) Batch.Missing+=TEXT(", ");
        Batch.Missing+=FString::Printf(TEXT("%d %s"),Material.Value-Have,*Material.Key);
    }
    const int32 Held=Hero.Inventory.FindRef(Plan.Output);
    if(Held<0 || Held>MAX_int32-Batch.Units)
    {
        Batch.Missing=TEXT("a smaller output stack");
        return Batch;
    }
    Batch.bReady=Batch.Missing.IsEmpty();
    return Batch;
}

FString Forecast(const AEBMCharacter& Hero,const EBMWorkshop::FRecipe& Plan,const FBatch& Batch)
{
    if(Batch.Units<=0) return TEXT("Check the recipe again.");
    FString Result=FString::Printf(TEXT("%s   +%d XP"),*EBMWorkshop::NameOf(Plan.Skill),Batch.XP);
    if(Batch.Extra>0)
        Result+=FString::Printf(TEXT("   /   %d extra included"),Batch.Extra);
    if(!Batch.Missing.IsEmpty()) return Result+TEXT("\nStill need ")+Batch.Missing+TEXT(".");
    const int32 Index=int32(Plan.Skill);
    if(Hero.XP.IsValidIndex(Index))
    {
        const int32 Level=EBMProgression::LevelForXp(EBMProgression::AwardXp(Hero.XP[Index],Batch.XP));
        if(Level>Hero.Level(Plan.Skill))
            Result+=FString::Printf(TEXT("   /   Reach level %d"),Level);
    }
    return Result;
}
}
#endif

