#include "EBMGuardMoves.h"
#include "../EBMWorld.h"
#include "../Storybook/EBMStorybook.h"

namespace EBMGuardSchool
{
static constexpr const TCHAR* Page=TEXT("guardcard");
static constexpr const TCHAR* Prize=TEXT("prize");
struct FPattern
{
    const TCHAR* Key;
    const TCHAR* Title;
    const TCHAR* Help;
};

static constexpr FPattern Cards[]={
    {TEXT("patrol"),TEXT("Patrol"),TEXT("Leave the circle or jump when the glove comes forward.")},
    {TEXT("runner"),TEXT("Runner"),TEXT("Step to the side of the long narrow stripe.")},
    {TEXT("warden"),TEXT("Warden"),TEXT("Jump the wide sweep or move clear of the short edge.")}
};

static bool Accept(const FEBMProgressPage& P,const EBMJourney::FInventory&)
{
    int32 Count=0;
    for(const auto& Card:Cards) Count+=P.Read(Card.Key)==1?1:0;
    const bool Gift=P.Read(Prize)==1;
    return Count>0 && (!Gift || Count==3) && P.Values.Num()==Count+(Gift?1:0);
}

static EBMJourney::FRegistration Rule({Page,1,Accept});

bool Record(AEBMCharacter& H,AEBMNode& N,ERole Role,const FGuid& Session)
{
    const int32 I=int32(Role);
    if(!Enabled() || I<0 || I>=int32(UE_ARRAY_COUNT(Cards)) || !Session.IsValid() ||
       !H.HasAuthority() || !N.HasAuthority() || H.GetWorld()!=N.GetWorld() ||
       H.GetNetMode()!=NM_Standalone || !H.IsLocallyControlled() || H.IsHidden() ||
       H.Bands<=0 || H.GetAttachParentActor() || !H.GetActorEnableCollision() ||
       !H.Aggro.Contains(&N) || N.bDepleted || N.HP<=0 || N.IsHidden() ||
       N.Kind!=EEBMKind::Enemy || !N.WithinHome(H.GetActorLocation()) ||
       N.ActorHasTag(TEXT("EBM_CALDERWICK_COMBAT")) || N.ActorHasTag(TEXT("EBM_FIELD_FREIGHT_BOSS"))) return false;
    auto* Run=UEBMJourney::Find(H);
    if(!Run || !Run->Writable() || Run->Ticket().Session!=Session ||
       Run->Get(Page,Cards[I].Key)) return false;
    EBMJourney::FChange Tx(H);
    if(!Tx.Claim(Page,Cards[I].Key) || !Tx.Commit()) return false;
    H.Notify(FString(Cards[I].Title)+TEXT(" stamp! Check Guard school in your book."));
    return true;
}

static bool Filled(const UEBMJourney& Run)
{
    for(const auto& Card:Cards) if(Run.Get(Page,Card.Key)!=1) return false;
    return true;
}

static void Display(const EBMBook::FContext& C,const FString& Section,EBMBook::FView& V)
{
    V.Tag=TEXT("GUARD SCHOOL");
    V.Heading=TEXT("Read the warning");
    if(!Enabled()){V.Text=TEXT("This lesson is resting.");return;}
    if(!Section.IsEmpty())
    {
        for(const auto& Card:Cards)
        {
            if(Section!=Card.Key) continue;
            V.Heading=Card.Title;
            V.Text=Card.Help;
            V.Hint=TEXT("A wall or step can turn the shape into a circle. Trust the mark on the ground.");
            V.Detail=C.Session.Get(Page,Card.Key)?TEXT("Stamp earned"):
                TEXT("A special hit while they wind up can earn this stamp too.");
        }
        return;
    }
    for(const auto& Card:Cards)
    {
        const FString Status=C.Session.Get(Page,Card.Key)?TEXT("Stamped"):TEXT("Learn");
        V.Link(Card.Key,Status+TEXT("   /   ")+Card.Title);
    }
    V.Text=TEXT("Dodge as a guard strikes or land a special during the warning.");
    V.Hint=TEXT("Find patrols, runners and wardens in the freight district. Step away to end a fight.");
    V.Detail=TEXT("Three stamps earn two healing bundles at your tent.");
    if(Filled(C.Session))
    {
        if(C.Session.Get(Page,Prize)) V.Detail=TEXT("All three stamps and the camp prize collected.");
        else if(C.At(EBMBook::EStation::Tent))
            V.Offer(TEXT("collect"),TEXT("Collect two healing bundles"));
        else V.Detail=C.Route(EBMBook::EStation::Tent);
    }
}

static FString Use(const EBMBook::FContext& C,const FString& Section,const FString& Action)
{
    if(!Enabled() || Action!=TEXT("collect") || !Section.IsEmpty() ||
       C.Session.Get(Page,Prize) || !Filled(C.Session) || !C.At(EBMBook::EStation::Tent))
        return TEXT("Visit your tent with the three stamps.");
    EBMJourney::FChange Tx(C.Hero);
    if(!Tx.Claim(Page,Prize) || !Tx.Give(TEXT("Healing bundle"),2) || !Tx.Commit()) return Tx.Reason();
    return TEXT("Two healing bundles are safe in your backpack.");
}

static EBMBook::FRegister Chapter({Page,TEXT("Guard school"),62,Display,Use});
}

