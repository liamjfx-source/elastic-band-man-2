#if __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h")
#include "EBMWorkshop.h"
#include "EBMOpeningHours.h"
#include "../EBMProgression.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace EBMWorkshop
{
using EBMJourney::FChange;
using EBMBook::EStation;
namespace Detail
{
bool At(AEBMCharacter& H,EStation Station)
{
    auto* N=EBMBook::Bound(H,Station);
    return N && EBMBook::Beside(H,*N);
}

// Bank fractions, never round away a level's benefit. No XP for bonus units.
int32 Extra(FChange& Tx,const TCHAR* Key,int32 BasisPoints,int32 Times=1)
{
    const int64 Sum=Tx.Get(Page,Key)+int64(BasisPoints)*Times;
    Tx.Set(Page,Key,Sum%10000);
    return int32(Sum/10000);
}

int32 Benefit(const AEBMCharacter& H,EEBMSkill Skill)
{
    return EBMProgression::EfficiencyBonusBasisPoints(H.Level(Skill));
}
}

bool Open(UWorld* W){return EBMLocalTime::Read(W).Open(7*60,21*60);}

FString NameOf(EEBMSkill Skill)
{
    switch(Skill)
    {
        case EEBMSkill::Construction:return TEXT("Construction");
        case EEBMSkill::Salvaging:return TEXT("Salvaging");
        default:return TEXT("Crafting");
    }
}

FString Cost(const FRecipe& Plan,const AEBMCharacter& Hero)
{
    FString Line;
    for(const auto& Part:Plan.Inputs)
    {
        if(!Part.Name) continue;
        if(!Line.IsEmpty()) Line+=TEXT("     ");
        Line+=FString::Printf(TEXT("%s %d / %d"),Part.Name,Hero.Inventory.FindRef(Part.Name),Part.Units);
    }
    return Line;
}

FString Make(AEBMCharacter& H,const FRecipe& Plan,int32 Batches)
{
    if(Recipe(Plan.Id)!=&Plan || (Batches!=1 && Batches!=5) || !Detail::At(H,EStation::Bench))
        return TEXT("Use this recipe at the workbench.");
    FChange Tx(H);
    for(const auto& Material:Plan.Inputs)
        if(Material.Name) Tx.Use(Material.Name,Material.Units*Batches);
    const TCHAR* Track=Plan.Skill==EEBMSkill::Construction?TEXT("build"):
                        Plan.Skill==EEBMSkill::Salvaging?TEXT("sort"):TEXT("craft");
    const int32 Spare=Detail::Extra(Tx,Track,Detail::Benefit(H,Plan.Skill)/4,Batches);
    const int32 Units=Batches*Plan.Amount+Spare;
    Tx.Give(Plan.Output,Units);
    Tx.Train(Plan.Skill,Batches*Plan.XP);
    Tx.Emit(TEXT("Craft"),Plan.Output,Units);
    if(!Tx.Commit()) return Tx.Reason();
    return FString::Printf(TEXT("Made %d %s.%s You practised %s."),Units,Plan.Output,
        Spare?TEXT(" Your skill made extra."):TEXT(""),*NameOf(Plan.Skill));
}

FString Trade(AEBMCharacter& H,const FStock& Good,int32 Units,bool Buy)
{
    if(Product(Good.Id)!=&Good || (Units!=1 && Units!=5 && Units!=10) ||
       !Detail::At(H,EStation::Shop) || !Open(H.GetWorld()))
        return TEXT("Visit the open counter from 07:00 to 21:00.");
    const int32 Price=Buy?Good.Buy:Good.Sell;
    if(Price<=0 || Units>MAX_int32/Price) return TEXT("This counter cannot do that trade.");
    const int32 Total=Price*Units;
    FChange Tx(H);
    if(Buy)
    {
        Tx.Spend(Total);
        Tx.Give(Good.Name,Units);
    }
    else
    {
        if(FString(Good.Name)==Lamp && Tx.Get(Page,TEXT("light")) && Tx.Items(Lamp)==Units)
            return TEXT("Switch off your lantern before selling the last one.");
        Tx.Use(Good.Name,Units);
        Tx.Pay(Total);
    }
    Tx.Emit(Buy?TEXT("Buy"):TEXT("Sell"),Good.Name,Units);
    if(!Tx.Commit()) return Tx.Reason();
    return FString::Printf(TEXT("%s %d %s for \u00a3%d. You have \u00a3%d."),Buy?TEXT("Bought"):TEXT("Sold"),
                           Units,Good.Name,Total,H.Money);
}

FString Deliver(AEBMCharacter& H,const FOrder& Job)
{
    if(Order(Job.Id)!=&Job || !Detail::At(H,Job.Place)) return TEXT("Bring the order to the customer.");
    if(Job.Place==EStation::Shop && !Open(H.GetWorld())) return TEXT("Come back after 07:00.");
    FChange Tx(H);
    Tx.Claim(Page,FString(TEXT("job."))+Job.Id);
    Tx.Use(Job.Need.Name,Job.Need.Units);
    Tx.Pay(Job.Pay);
    Tx.Emit(TEXT("Delivery"),Job.Id);
    if(!Tx.Commit()) return Tx.Reason();
    return FString::Printf(TEXT("%s paid you \u00a3%d. Thank you!"),Job.Client,Job.Pay);
}

static UPointLightComponent* Light(AEBMCharacter& H,bool Create)
{
    const FName Id(TEXT("EBM_WORKSHOP_LANTERN"));
    TInlineComponentArray<UPointLightComponent*> Items(&H);
    for(auto* L:Items) if(IsValid(L) && L->ComponentHasTag(Id)) return L;
    if(!Create || !H.GetRootComponent() || !H.GetWorld()) return nullptr;
    auto* L=NewObject<UPointLightComponent>(&H,NAME_None,RF_Transient);
    if(!L) return nullptr;
    L->ComponentTags.Add(Id);
    H.AddInstanceComponent(L);
    L->SetupAttachment(H.GetRootComponent());
    L->SetRelativeLocation(FVector(34.,-19.,23.));
    L->SetMobility(EComponentMobility::Movable);
    L->SetVisibility(false);
    L->SetLightColor(FLinearColor(1.f,.77f,.43f));
    L->SetIntensity(450.f);
    L->SetAttenuationRadius(385.f);
    L->SetCastShadows(false);
    L->RegisterComponent();
    if(!L->IsRegistered()){L->DestroyComponent();return nullptr;}
    return L;
}

void RefreshLight(AEBMCharacter& H)
{
    auto* Run=UEBMJourney::Find(H);
    const bool On=Run && H.Inventory.FindRef(Lamp)>0 && Run->Get(Page,TEXT("light"))==1;
    if(auto* L=Light(H,On)) L->SetVisibility(On);
}

FString ToggleLight(AEBMCharacter& H)
{
    if(!EBMBook::Ready(H) || H.Inventory.FindRef(Lamp)<1) return TEXT("Bring your field lantern.");
    FChange Tx(H);
    const bool On=!Tx.Get(Page,TEXT("light"));
    if(On && !Light(H,true)) return TEXT("The lantern is unavailable here.");
    Tx.Set(Page,TEXT("light"),On?1:0);
    if(!Tx.Commit()) return Tx.Reason();
    RefreshLight(H);
    return On?TEXT("Lantern on."):TEXT("Lantern off.");
}

int32 FilteredDamage(const AEBMCharacter& H,int32 N)
{
    if(N<=1 || !UEBMJourney::Find(H) || H.Inventory.FindRef(Collar)<=0) return N;
    return FMath::Max(1,int32((int64(N)*2+1)/3));
}

float NextInterval(const AEBMCharacter& H,const AEBMNode* Node,float Previous)
{
    if(!IsValid(Node) || !UEBMJourney::Find(H) || Previous<=0.f) return Previous;
    const bool Salvage=Node->Kind==EEBMKind::Scrap;
    const bool Rock=Node->Kind==EEBMKind::Rock;
    if(!Rock && !Salvage && Node->Kind!=EEBMKind::Tree) return Previous;
    const bool Tool=(Rock && H.Inventory.FindRef(Sieve)>0) || (Salvage && H.Inventory.FindRef(Magnet)>0);
    const int32 Skill=Detail::Benefit(H,Salvage?EEBMSkill::Salvaging:EEBMSkill::Gathering);
    return Previous/(1.f+Skill*.00004f+(Tool?.25f:0.f));
}

void Gathered(AEBMCharacter& H,const AEBMNode& Node)
{
    // The owner has already placed exactly one base item and awarded its
    // ordinary XP. A failed bonus leaves that committed action untouched.
    if(!UEBMJourney::Find(H) || !IsValid(&Node) || Node.GetWorld()!=H.GetWorld() ||
       H.Target.Get()!=&Node || Node.bDepleted || Node.HP<=0) return;
    const bool Scrap=Node.Kind==EEBMKind::Scrap, Rock=Node.Kind==EEBMKind::Rock;
    if(!Scrap && !Rock && Node.Kind!=EEBMKind::Tree) return;
    const TCHAR* Base=Scrap?TEXT("Scrap metal"):Rock?TEXT("Stone"):TEXT("Logs");
    const TCHAR* Key=Scrap?TEXT("scrap"):Rock?TEXT("stone"):TEXT("wood");
    FChange Tx(H);
    if(!Tx.Ready()) return;
    const int32 Rank=Detail::Benefit(H,Scrap?EEBMSkill::Salvaging:EEBMSkill::Gathering);
    const int32 Extra=Detail::Extra(Tx,Key,Rank);
    const TCHAR* Found=nullptr;
    if(Scrap && Detail::Extra(Tx,TEXT("parts"),Tx.Items(Magnet)>0?8500:5000))
    {
        constexpr const TCHAR* Parts[]={TEXT("Rubber"),TEXT("Plastic"),TEXT("Rubber"),
                                        TEXT("Electronics"),TEXT("Plastic"),TEXT("Rubber")};
        const int32 I=int32(Tx.Get(Page,TEXT("cycle")));
        Found=Parts[I];
        Tx.Set(Page,TEXT("cycle"),(I+1)%int32(UE_ARRAY_COUNT(Parts)));
    }
    if(Rock && Detail::Extra(Tx,TEXT("glass"),Tx.Items(Sieve)>0?7000:3000)) Found=TEXT("Glass");
    if(Extra) Tx.Give(Base,Extra);
    if(Found) Tx.Give(Found);
    Tx.Emit(TEXT("Gather"),Base,1+Extra);
    if(Found) Tx.Emit(TEXT("Find"),Found);
    if(!Tx.Commit()) return;
    if(Found) H.Notify(FString::Printf(TEXT("+%d %s. You also found %s."),1+Extra,Base,Found));
    else if(Extra) H.Notify(FString::Printf(TEXT("+%d %s with your skill."),1+Extra,Base));
}
}
#endif
