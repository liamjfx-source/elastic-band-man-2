#include "EBMJourney.h"
#include "../EBMWorld.h"
#include "../EBMSaveRules.h"
#include "../EBMRecovery.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMJourney
{
namespace Internal
{
TArray<const FDomain*>& Domains()
{
    static TArray<const FDomain*> Rules;
    return Rules;
}

bool Identifier(const FString& S)
{
    if(S.IsEmpty() || S.Len()>96) return false;
    for(TCHAR C:S)
    {
        if((C>='a' && C<='z') || (C>='A' && C<='Z') || (C>='0' && C<='9') ||
           C=='.' || C=='_' || C=='-') continue;
        return false;
    }
    return true;
}

const FDomain* Rule(const FString& Name)
{
    const FDomain* Found=nullptr;
    for(const auto* R:Domains())
    {
        if(!R || !R->Key || !Name.Equals(R->Key,ESearchCase::CaseSensitive)) continue;
        if(Found || !R->Check || R->Version<=0) return nullptr;
        Found=R;
    }
    return Found;
}

template<class T>
bool SameMap(const TMap<FString,T>& A,const TMap<FString,T>& B)
{
    if(A.Num()!=B.Num()) return false;
    for(const auto& Item:A)
    {
        const T* V=B.Find(Item.Key);
        if(!V || *V!=Item.Value) return false;
    }
    return true;
}
}

FRegistration::FRegistration(FDomain In):Rule(In)
{
    Internal::Domains().Add(&Rule);
}
FRegistration::~FRegistration()
{
    Internal::Domains().RemoveSingle(&Rule);
}

bool Enabled()
{
    static const bool bUse=FParse::Param(FCommandLine::Get(),TEXT("EBMJourneys")) &&
                           FParse::Param(FCommandLine::Get(),TEXT("EBMStartMenu"));
    return bUse;
}

const TCHAR* Description(const FString& Key)
{
    if(Key.IsEmpty() || Key.Len()>80 || EBMSaveRules::KnownItem(*Key,Key.Len())) return nullptr;
    const TCHAR* Result=nullptr;
    for(const auto* D:Internal::Domains())
    {
        if(!D || !D->Describe) continue;
        if(const TCHAR* Help=D->Describe(Key))
        {
            if(Result || !D->Key || Internal::Rule(D->Key)!=D) return nullptr;
            Result=Help;
        }
    }
    return Result;
}

bool Product(const FString& Key) {return Description(Key)!=nullptr;}
bool CanCarry(const FString& Key)
{
    return EBMSaveRules::KnownItem(*Key,Key.Len()) || (Enabled() && Product(Key));
}

bool ValidBag(const FInventory& Inventory)
{
    for(const auto& Pair:Inventory)
        if(Pair.Value<=0 || !CanCarry(Pair.Key)) return false;
    const int32 Rent=Inventory.FindRef(TEXT("Rental ski kit"));
    const int32 Own=Inventory.FindRef(TEXT("Owned ski kit"));
    return Rent<=1 && Own<=1 && (!Rent || !Own);
}
}

const FEBMProgressPage* FEBMProgressBook::Find(const FString& Name) const
{
    return Pages.FindByPredicate([&](const FEBMProgressPage& P){return P.Domain.Equals(Name,ESearchCase::CaseSensitive);});
}

int64 FEBMProgressBook::Read(const FString& Domain,const FString& Name) const
{
    const auto* P=Find(Domain);
    return P?P->Read(Name):0;
}

bool FEBMProgressBook::Same(const FEBMProgressBook& Other) const
{
    if(Version!=Other.Version || Pages.Num()!=Other.Pages.Num()) return false;
    for(const auto& P:Pages)
    {
        const auto* B=Other.Find(P.Domain);
        if(!B || B->Version!=P.Version || !EBMJourney::Internal::SameMap(P.Values,B->Values)) return false;
    }
    return true;
}

bool FEBMProgressBook::Accepts(const TMap<FString,int32>& Inventory) const
{
    using namespace EBMJourney;
    if(Version!=Revision || !ValidBag(Inventory) || Pages.Num()>64) return false;
    TSet<FString> Seen;
    for(const auto& P:Pages)
    {
        if(!Internal::Identifier(P.Domain) || Seen.Contains(P.Domain) ||
           P.Values.IsEmpty() || P.Values.Num()>4096) return false;
        Seen.Add(P.Domain);
        const auto* Policy=Internal::Rule(P.Domain);
        if(!Policy || Policy->Version!=P.Version) return false;
        for(const auto& V:P.Values)
            if(V.Value<=0 || !Internal::Identifier(V.Key)) return false;
        if(!Policy->Check(P,Inventory)) return false;
    }
    return true;
}

UEBMJourney* UEBMJourney::WorldOf(const AEBMCharacter& Player)
{
    if(!IsInGameThread() || !EBMJourney::Enabled()) return nullptr;
    auto* W=Player.GetWorld();
    if(!W || W->GetNetMode()!=NM_Standalone || !Player.HasAuthority() ||
       !Player.IsLocallyControlled() || W->GetNumPlayerControllers()!=1) return nullptr;
    return W->GetSubsystem<UEBMJourney>();
}

UEBMJourney* UEBMJourney::Find(const AEBMCharacter& Player)
{
    auto* Session=WorldOf(Player);
    return Session && Session->Bound.Get()==&Player && Session->Stamp.Session.IsValid()?Session:nullptr;
}

bool UEBMJourney::Owns(const AEBMCharacter& Player,int32 Number,const FGuid& Id,int64 Sequence) const
{
    return Bound.Get()==&Player && Stamp.Session.IsValid() &&
        Slot==Number && Adventure==Id && Disk==Sequence;
}

void UEBMJourney::Start(AEBMCharacter& Player,int32 Number,FGuid Id,int64 Sequence,
                        bool bCanWrite,const FEBMProgressBook& Data)
{
    Bound=&Player;
    Slot=Number;
    Adventure=Id;
    Disk=Sequence;
    Current=Data;
    Stamp={FGuid::NewGuid(),1};
    bWritable=bCanWrite;
    bDirty=false;
    bCommitting=false;
}

void UEBMJourney::Stored(FGuid Id,int64 Sequence)
{
    Adventure=Id;
    Disk=Sequence;
    ++Stamp.Revision;
    bDirty=false;
    if(Sequence==MAX_int64) bWritable=false;
}

void UEBMJourney::Deinitialize()
{
    Bound.Reset();
    Stamp={};
    Current={};
    bWritable=false;
    Super::Deinitialize();
}

namespace EBMJourney
{
FBody::FBody(const AEBMCharacter& H)
    : Inventory(H.Inventory),XP(H.XP),Cash(H.Money),LooseCash(H.AdventureLoot),
      LooseBundles(H.AdventureBundles),Bands(H.Bands),Energy(H.Special) {}

bool FBody::Matches(const AEBMCharacter& H) const
{
    return H.XP==XP && H.Money==Cash && H.AdventureLoot==LooseCash &&
           H.AdventureBundles==LooseBundles && H.Bands==Bands &&
           H.Special==Energy && Internal::SameMap(H.Inventory,Inventory);
}

bool FBody::Valid() const
{
    if(XP.Num()!=EBMProgression::SkillCount || !ValidBag(Inventory)) return false;
    EBMProgression::Xp Values[EBMProgression::SkillCount]{};
    for(int32 K=0;K<XP.Num();++K) Values[K]=XP[K];
    return EBMSaveRules::ValidFields(EBMSaveRules::Version,1,Values,XP.Num(),Bands,
                                     Cash,LooseCash,LooseBundles,Energy);
}

FChange::FChange(AEBMCharacter& Player)
    : Bound(&Player),Run(UEBMJourney::Find(Player)),Before(Player),After(Before)
{
    auto* Q=Run.Get();
    if(!Q || !Q->Writable())
    {
        Reject(TEXT("Choose a writable adventure first."));
        return;
    }
    Ticket=Q->Ticket();
    Next=Q->Book();
    if(!Before.Valid() || !Next.Accepts(Before.Inventory))
        Reject(TEXT("Your saved items need their matching game version."));
}

bool FChange::Reject(const FString& Message)
{
    if(Issue.IsEmpty()) Issue=Message.IsEmpty()?FString(TEXT("That action is unavailable.")):Message;
    return false;
}

bool FChange::Set(const FString& Domain,const FString& Name,int64 Value)
{
    if(!Ready()) return false;
    const auto* Rule=Internal::Rule(Domain);
    if(!Rule || !Internal::Identifier(Name) || Value<0)
        return Reject(TEXT("This adventure needs the matching activity."));
    const int32 I=Next.Pages.IndexOfByPredicate([&](const FEBMProgressPage& P)
    {
        return P.Domain.Equals(Domain,ESearchCase::CaseSensitive);
    });
    if(!Value)
    {
        if(I==INDEX_NONE) return true;
        Next.Pages[I].Values.Remove(Name);
        if(Next.Pages[I].Values.IsEmpty()) Next.Pages.RemoveAt(I);
        return true;
    }
    auto& Page=I==INDEX_NONE?Next.Pages.AddDefaulted_GetRef():Next.Pages[I];
    Page.Domain=Domain;
    Page.Version=Rule->Version;
    Page.Values.Add(Name,Value);
    return true;
}

bool FChange::Claim(const FString& Domain,const FString& Name)
{
    if(Get(Domain,Name)) return Reject(TEXT("Already collected in this adventure."));
    return Set(Domain,Name,1);
}

bool FChange::Increase(const FString& Domain,const FString& Name,int64 Delta)
{
    const int64 Old=Get(Domain,Name);
    if(Delta<=0 || Old>MAX_int64-Delta) return Reject(TEXT("This total cannot go higher."));
    return Set(Domain,Name,Old+Delta);
}

bool FChange::Give(const FString& Name,int32 Count)
{
    if(!Ready()) return false;
    const int32 Old=Items(Name);
    if(!CanCarry(Name) || Count<=0 || Old>MAX_int32-Count)
        return Reject(TEXT("That item cannot be added safely."));
    After.Inventory.Add(Name,Old+Count);
    return true;
}

bool FChange::Use(const FString& Name,int32 Count)
{
    if(!Ready()) return false;
    const int32 Old=Items(Name);
    if(Count<=0 || Old<Count || !CanCarry(Name))
        return Reject(FString::Printf(TEXT("You need %d %s."),Count,*Name));
    // The legacy equipped flag lives on the menu bridge. A recipe must
    // not consume the last axe and leave that retained flag impossible.
    if(Name==TEXT("Basic axe") && Old==Count)
        return Reject(TEXT("Keep your last axe."));
    if(Old==Count) After.Inventory.Remove(Name);
    else After.Inventory.Add(Name,Old-Count);
    return true;
}

bool FChange::Spend(int32 Pounds)
{
    if(!Ready()) return false;
    if(Pounds<=0 || After.Cash<Pounds) return Reject(TEXT("You need more pounds."));
    After.Cash-=Pounds;
    return true;
}

bool FChange::Pay(int32 Pounds)
{
    if(!Ready()) return false;
    if(Pounds<=0 || After.Cash>MAX_int32-Pounds)
        return Reject(TEXT("There is no room for that payment."));
    After.Cash+=Pounds;
    return true;
}

bool FChange::Risk(int32 Pounds,int32 Bundles)
{
    if(!Ready()) return false;
    if(Pounds<0 || Bundles<0 || After.LooseCash>MAX_int32-Pounds ||
       After.LooseBundles>MAX_int32-Bundles) return Reject(TEXT("Secure your loot at the shop first."));
    After.LooseCash+=Pounds;
    After.LooseBundles+=Bundles;
    return true;
}

bool FChange::Secure()
{
    if(!Ready()) return false;
    const FString Bundle=TEXT("Healing bundle");
    const auto R=EBMRecovery::Secure(After.Cash,After.LooseCash,Items(Bundle),After.LooseBundles);
    if(!R.Success) return Reject(TEXT("Those rewards cannot be stored safely."));
    After.Cash=R.Money;
    if(R.Bundles) After.Inventory.Add(Bundle,R.Bundles);
    After.LooseCash=After.LooseBundles=0;
    return true;
}

bool FChange::Train(EEBMSkill Skill,int32 Amount)
{
    if(!Ready()) return false;
    const int32 Index=static_cast<int32>(Skill);
    if(!After.XP.IsValidIndex(Index) || Amount<=0 ||
       Skill==EEBMSkill::Elasticity || Skill==EEBMSkill::Capacity)
        return Reject(TEXT("Use the normal hit action for combat training."));
    After.XP[Index]=EBMProgression::AwardXp(After.XP[Index],Amount);
    return true;
}

bool FChange::Emit(const FString& Verb,const FString& Subject,int32 Count)
{
    if(!Ready()) return false;
    if(bDispatch || !Internal::Identifier(Verb) || Subject.IsEmpty() || Subject.Len()>96 ||
       Count<=0 || Events.Num()>=32)
        return Reject(TEXT("This interaction needs to be tried again."));
    Events.Add(FFact{Verb,Subject,Count});
    return true;
}

bool FChange::Commit()
{
    if(!Ready()) return false;
    auto* P=Bound.Get();
    auto* Q=Run.Get();
    auto Fresh=[&](){
        return IsValid(P) && IsValid(Q) && UEBMJourney::Find(*P)==Q &&
            Ticket.Matches(Q->Ticket()) && Before.Matches(*P) && P->Bands>0;
    };
    if(bDispatch || !Fresh() || !Q->Writable() || Ticket.Revision==MAX_uint64)
        return Reject(TEXT("Your adventure changed. Open this action again."));
    TGuardValue<bool> Guard(Q->bCommitting,true);
    {
        TGuardValue<bool> Deliver(bDispatch,true);
        for(const FFact& Fact:Events)
        {
            for(const auto* R:Internal::Domains())
            {
                if(!R || !R->Listen) continue;
                R->Listen(*this,Fact);
                if(!Ready()) return false;
            }
        }
    }
    if(!Fresh() || !After.Valid() || !Next.Accepts(After.Inventory))
        return Reject(TEXT("Nothing changed. This action could not be stored safely."));
    bFinished=true;
    if(After.Matches(*P) && Next.Same(Q->Current)) return true;
    // All conditions were checked before the first assignment. No external
    // calls or notifications between publishing the bag and the flags.
    P->Inventory=MoveTemp(After.Inventory);
    P->XP=MoveTemp(After.XP);
    P->Money=After.Cash;
    P->AdventureLoot=After.LooseCash;
    P->AdventureBundles=After.LooseBundles;
    P->Bands=After.Bands;
    P->Special=After.Energy;
    Q->Current=MoveTemp(Next);
    ++Q->Stamp.Revision;
    Q->bDirty=true;
    return true;
}
}

