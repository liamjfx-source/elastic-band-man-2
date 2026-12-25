#pragma once
#include "../EBMWorld.h"
#include "../Workshop/EBMWorkshop.h"
#include "../Checkpoint/EBMCheckpoint.h"
#include "../FieldBook/EBMFieldBook.h"
#include "../CombatKit/EBMCombatKit.h"
#include "../Neighbours/EBMNeighbours.h"

// No new tick, input, damage or save owner. These functions join the sites
// that several features would otherwise need to patch independently.
namespace EBMJoined
{
enum class EBook : int32 { All=0, Equipment, Recipes, Finds, Shop, Friends, Orders };

inline bool Open(EBMBook::FPanel& Panel,int32 Index)
{
    Panel=EBMBook::FPanel{};
    if(Index==INDEX_NONE || Index==int32(EBook::All)) return true;
    const TCHAR* Pages[]={TEXT(""),TEXT("kit"),TEXT("bench"),TEXT("finds"),
                           TEXT("counter"),TEXT("friends"),TEXT("orders")};
    return Index>0 && Index<int32(UE_ARRAY_COUNT(Pages)) && Panel.OpenSection(Pages[Index]);
}
inline FString Risk(const AEBMCharacter& H)
{
    const int64 Count=EBMField::AtRisk(H);
    return Count?FString::Printf(TEXT("%lld loose keepsake%s. Visit the shop before you lose them."),
            (long long)Count,Count==1?TEXT(""):TEXT("s")):FString();
}
inline FString Ahead(const AEBMCharacter& H)
{
    const auto* Run=UEBMJourney::Find(H);
    if(!Run) return {};
    if(!Run->Writable()) return TEXT("Read only. Switch to a writable adventure before taking part.");
    if(H.AdventureLoot || H.AdventureBundles || EBMField::AtRisk(H))
        return TEXT("Carrying loose finds? The shop keeps them safe. Saving alone leaves them at risk.");
    if(!Run->Get(TEXT("letter"),TEXT("open")))
        return TEXT("There is a folded bird under your pillow. Start The returned letter at your tent.");
    if(!Run->Get(TEXT("letter"),TEXT("end")))
        return TEXT("Your letter is waiting. Choose The returned letter for your next clue.");
    if(H.FindComponentByClass<UEBMNeighbours>() && !Run->Get(TEXT("friends"),TEXT("lantern")))
        return TEXT("Nell, Tom and Rui can help you light up camp. Check the neighbours' rounds.");
    return TEXT("Try the order board, revisit a boss or build something at the bench.");
}

// Called in the existing eligible melee block, after the range and sight
// checks. False keeps the telegraph alive. On true the host consumes the
// normal attack window and applies exactly the returned amount.
inline bool EnemyContact(AEBMCharacter& H,AEBMNode& N,double Now,int32& Incoming)
{
    if(!UEBMCheckpoint::Release(H,N,Now,Incoming)) return false;
    Incoming=EBMKit::Worn(H).Protect(Incoming,EBMKit::Contact(N));
    return true;
}
inline void Freight(AEBMNode& N,const FString& SpawnName)
{
    if(N.Kind!=EEBMKind::Enemy) return;
    if(N.Level==10 && N.Label.Equals(TEXT("Prototype Overseer"),ESearchCase::CaseSensitive))
        N.Tags.AddUnique(TEXT("EBM_FIELD_FREIGHT_BOSS"));
    UEBMCheckpoint::Install(N,SpawnName);
}
struct FLoss
{
    const int64 Keepsakes;
    const bool Safe;
    explicit FLoss(AEBMCharacter& H):Keepsakes(EBMField::AtRisk(H)),Safe(EBMField::Recovery(H)) {}
};
}

