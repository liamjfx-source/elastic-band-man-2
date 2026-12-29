#pragma once
#include "EBMRiverSignal.h"
#include "../EBMWorld.h"
#include "../Workshop/EBMWorkshop.h"
#include "../CombatKit/EBMCombatKit.h"

class UStaticMeshComponent;
class UPrimitiveComponent;

namespace EBMRiver
{
constexpr const TCHAR* Page=TEXT("river");
constexpr const TCHAR* Keys[]={TEXT("lab"),TEXT("works"),TEXT("found")};

struct FSite
{
    // The published host's tagged markers and witness geometry must agree.
    // Coordinates are measured only in each host's own frame.
    TWeakObjectPtr<AActor> Gate,Lab,Arrival;
    FTransform Works=FTransform::Identity,Below=FTransform::Identity;
    TWeakObjectPtr<UStaticMeshComponent> Light,Retainer;
    FTransform Surface=FTransform::Identity,Slab=FTransform::Identity;
    TWeakObjectPtr<UPrimitiveComponent> Support[3];
    FVector At[3]{};
    bool Find(AEBMCharacter& H);
    bool Live() const;
    bool Standing(const AEBMCharacter& H,int32 Index,double Radius) const;
    bool OnSump(const AEBMCharacter& H) const;
    double Distance(const AEBMCharacter& H) const;
};

enum EPart : int32
{
    BaseA,BaseB,TurnA,TurnB,BankA,BankB,Hot,Cool,Fish,Tail,PartCount
};

struct FScene
{
    TWeakObjectPtr<AActor> Root;
    TWeakObjectPtr<UStaticMeshComponent> Parts[PartCount];
    bool Create(AEBMCharacter& H,const FSite& Site);
    void Close();
    bool Valid() const;
    void Paint(const FSite& Site,const UEBMJourney& Run,double Now,int32 Working,double Progress,double Alert);
};

struct FWork
{
    FSite Place;
    FScene Scene;
    TSharedPtr<EBMBook::FRegister> Story;
    TWeakObjectPtr<AEBMCharacter> Player;
    FGuid Session;
    double NextBind=0.,Exposure=0.,Notice=0.,Held=0.,Retry=0.,Sleep=0.;
    int32 Holding=INDEX_NONE;
    bool Warned=false,InRange=false;
    void Clear();
    void Step(AEBMCharacter& H,UEBMJourney& Run,double Now,double Dt);
    void Earn(AEBMCharacter& H,UEBMJourney& Run,int32 I,double Now);
    bool Current(const AEBMCharacter& H,const UEBMJourney& Run) const;
    TSharedPtr<EBMBook::FRegister> Chapter();
};
}

