#if __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h")
#include "EBMWorkshop.h"

namespace EBMWorkshop
{
using EBMBook::EStation;
constexpr FStock Goods[]={
    {TEXT("log"),TEXT("Logs"),0,1,nullptr},
    {TEXT("wood"),TEXT("Timber"),0,2,nullptr},
    {TEXT("stone"),TEXT("Stone"),0,2,nullptr},
    {TEXT("scrap"),TEXT("Scrap metal"),0,2,nullptr},
    {TEXT("aid"),TEXT("Healing bundle"),2,1,nullptr},
    {TEXT("metal"),TEXT("Metal"),9,5,TEXT("Sort two pieces of scrap metal at the bench. Use in tools and fittings.")},
    {TEXT("rubber"),TEXT("Rubber"),4,2,TEXT("Salvage it at scrap piles or buy it. Makes healing bundles and filters.")},
    {TEXT("plastic"),TEXT("Plastic"),5,2,TEXT("Sort a discarded casing at a scrap pile. Use in a lantern or phone.")},
    {TEXT("glass"),TEXT("Glass"),6,3,TEXT("Clean glass found among the stones. A sieve helps you find it.")},
    {TEXT("fabric"),TEXT("Fabric"),3,1,TEXT("Cloth from the shop. Use to wrap spare bands or cover a stool.")},
    {TEXT("circuit"),TEXT("Electronics"),12,6,TEXT("A rare working circuit. Use a salvage magnet at scrap piles.")},
    {TEXT("sieve"),Sieve,0,8,TEXT("Keep one in your bag. Sort rocks faster and recover more glass. Never wears out.")},
    {TEXT("magnet"),Magnet,0,12,TEXT("Keep one in your bag. It speeds up salvaging and finds more parts. Never wears out.")},
    {TEXT("lamp"),Lamp,0,16,TEXT("Switch this light on or off from Workshop. It stays with your hero.")},
    {TEXT("collar"),Collar,0,8,TEXT("A reusable filter. Carry one to reduce chemical exposure in Calderwick.")},
    {TEXT("stool"),TEXT("Folding stool"),0,7,TEXT("A small piece of furniture made at the bench. Deliver or sell it.")},
    {TEXT("rail"),TEXT("Grab rail"),0,8,TEXT("A smooth handrail. The clinic needs two of them.")},
    {TEXT("phone"),TEXT("Repaired phone"),0,16,TEXT("A working phone built from reusable parts. Sell at the counter.")},
    {TEXT("clock"),TEXT("Wall clock"),0,15,TEXT("A timber clock with a clear face. Deliver it to the mill or sell it.")}
};
constexpr FRecipe Plans[]={
    {TEXT("metal"),TEXT("Metal"),1,EEBMSkill::Salvaging,14,{{TEXT("Scrap metal"),2}}},
    {TEXT("aid"),TEXT("Healing bundle"),3,EEBMSkill::Crafting,14,{{TEXT("Rubber"),1},{TEXT("Fabric"),1}}},
    {TEXT("sieve"),Sieve,1,EEBMSkill::Crafting,25,{{TEXT("Timber"),1},{TEXT("Metal"),1}}},
    {TEXT("magnet"),Magnet,1,EEBMSkill::Crafting,28,{{TEXT("Metal"),1},{TEXT("Electronics"),1}}},
    {TEXT("lamp"),Lamp,1,EEBMSkill::Crafting,38,{{TEXT("Metal"),1},{TEXT("Plastic"),1},{TEXT("Electronics"),1}}},
    {TEXT("collar"),Collar,1,EEBMSkill::Crafting,19,{{TEXT("Rubber"),1},{TEXT("Glass"),1},{TEXT("Fabric"),1}}},
    {TEXT("stool"),TEXT("Folding stool"),1,EEBMSkill::Construction,24,{{TEXT("Timber"),2},{TEXT("Fabric"),1}}},
    {TEXT("rail"),TEXT("Grab rail"),1,EEBMSkill::Construction,27,{{TEXT("Timber"),2},{TEXT("Metal"),1}}},
    {TEXT("phone"),TEXT("Repaired phone"),1,EEBMSkill::Crafting,40,{{TEXT("Plastic"),1},{TEXT("Glass"),1},{TEXT("Electronics"),1}}},
    {TEXT("clock"),TEXT("Wall clock"),1,EEBMSkill::Crafting,37,{{TEXT("Timber"),1},{TEXT("Glass"),1},{TEXT("Electronics"),1}}}
};
constexpr FOrder Requests[]={
    {TEXT("seat"),EStation::Tent,TEXT("The camp cook"),TEXT("The little ones cannot reach the picnic table. Could you make a stool?"),{TEXT("Folding stool"),1},14},
    {TEXT("steps"),EStation::Clinic,TEXT("The physiotherapist"),TEXT("We need a matching pair for the practice steps."),{TEXT("Grab rail"),2},28},
    {TEXT("time"),EStation::Mill,TEXT("The sawyer"),TEXT("We keep missing the bus. Could you bring a clock for the sawmill?"),{TEXT("Wall clock"),1},24},
    {TEXT("call"),EStation::Shop,TEXT("The shopkeeper"),TEXT("Our delivery driver needs to call home. Bring a working phone."),{TEXT("Repaired phone"),1},27}
};

TConstArrayView<FStock> Stock(){return MakeArrayView(Goods);}
TConstArrayView<FRecipe> Recipes(){return MakeArrayView(Plans);}
TConstArrayView<FOrder> Orders(){return MakeArrayView(Requests);}
const FStock* Product(const FString& Id)
{
    for(const auto& G:Goods) if(Id==G.Id) return &G;
    return nullptr;
}
const FRecipe* Recipe(const FString& Id)
{
    for(const auto& R:Plans) if(Id==R.Id) return &R;
    return nullptr;
}
const FOrder* Order(const FString& Id)
{
    for(const auto& J:Requests) if(Id==J.Id) return &J;
    return nullptr;
}

static const TCHAR* Describe(const FString& Item)
{
    for(const auto& G:Goods) if(Item.Equals(G.Name,ESearchCase::CaseSensitive)) return G.Help;
    return nullptr;
}

static bool Check(const FEBMProgressPage& P,const EBMJourney::FInventory& Bag)
{
    for(const auto& V:P.Values)
    {
        if(V.Key==TEXT("light"))
        {
            if(V.Value!=1 || Bag.FindRef(Lamp)<1) return false;
        }
        else if(V.Key==TEXT("wood") || V.Key==TEXT("stone") ||
                V.Key==TEXT("scrap") || V.Key==TEXT("parts") || V.Key==TEXT("glass") ||
                V.Key==TEXT("craft") || V.Key==TEXT("build") || V.Key==TEXT("sort"))
        {
            if(V.Value>=10000) return false;
        }
        else if(V.Key==TEXT("cycle"))
        {
            if(V.Value>=6) return false;
        }
        else if(V.Key.StartsWith(TEXT("job."),ESearchCase::CaseSensitive))
        {
            const auto* J=Order(V.Key.Mid(4));
            if(!J || V.Value!=1 || V.Key!=FString(TEXT("job."))+J->Id) return false;
        }
        else return false;
    }
    return true;
}
static EBMJourney::FRegistration Rule({Page,1,&Check,&Describe,nullptr});
}
#endif
