#pragma once
#include "EBMGoodTurn.h"
#include "../EBMWorld.h"
#include "../Storybook/EBMStorybook.h"
#include "Engine/StaticMeshActor.h"

namespace EBMCivic
{
using EBMBook::EStation;
using EBMJourney::FChange;
constexpr const TCHAR* Domain=TEXT("cyclepost");
constexpr EStation Local[]={EStation::Mill,EStation::Shop,EStation::Clinic};
constexpr const TCHAR* Labels[]={
    TEXT("Woodland mill"),TEXT("Woodland shop"),TEXT("Woodland clinic"),
    TEXT("Relay Works"),TEXT("Rain Market"),TEXT("Lumen Clinic"),
    TEXT("Pearl Exchange"),TEXT("Kite Harbour"),TEXT("Helios Observatory")
};
constexpr int32 Village=UE_ARRAY_COUNT(Local);
constexpr int32 Total=UE_ARRAY_COUNT(Labels);
constexpr int32 Town=Total-Village;
constexpr int32 All=(1<<Total)-1;
constexpr int32 First=(1<<Village)-1;
constexpr int32 Second=All^First;
constexpr int32 RepairFee=3;
constexpr const TCHAR* Assets[]={TEXT("Rest"),TEXT("Lit"),TEXT("Broken"),
    TEXT("RestEmpty"),TEXT("LitEmpty"),TEXT("BrokenEmpty")};
constexpr bool Valid(int32 I) {return I>=0 && I<Total;}

struct FReport
{
    int32 Lamps=0,Damage=0,Bell=0;
    template<class T> explicit FReport(const T& State)
        : Lamps(int32(State.Get(Domain,TEXT("lamps")))),
          Damage(int32(State.Get(Domain,TEXT("damage")))),
          Bell(int32(State.Get(Domain,TEXT("bell")))) {}
    bool Chipped(int32 I) const {return Valid(I) && (Damage&(1<<I));}
    bool Empty(int32 I) const {return Valid(I) && Bell==I+1;}
    bool Lit(int32 I) const {return Valid(I) && (Lamps&(1<<I));}
    int32 Model(int32 I) const {return (Empty(I)?3:0)+(Chipped(I)?2:Lit(I)?1:0);}
    static int32 Count(int32 Mask)
    {
        int32 N=0;
        for(int32 I=0;I<Total;++I) N+=(Mask>>I)&1;
        return N;
    }
    int32 Level() const {return FMath::Min(3,Count(Damage)+int32(Bell!=0));}
    int32 Fee() const {return Count(Damage)*RepairFee;}
};

struct FPost
{
    TWeakObjectPtr<AStaticMeshActor> Cabinet;
    TWeakObjectPtr<AActor> Owner;
    TWeakObjectPtr<UPrimitiveComponent> Support;
    FVector Foot=FVector::ZeroVector;
    FTransform Anchor=FTransform::Identity;
    double Next=0.;
    int32 Look=INDEX_NONE;
    bool Noticed=false;

    void Clear();
    bool Visible(AEBMCharacter& Hero) const;
    bool Place(AEBMCharacter& Hero,AActor& Base,const FTransform& Frame,int32 Id);
    bool Load(AEBMCharacter& Hero,UStaticMesh& Mesh,int32 Visual);
};

struct FScene
{
    TWeakObjectPtr<AActor> Host;
    FTransform Original=FTransform::Identity;
    UEBMGoodTurn::FAdmit Admit=nullptr;
    TArray<FTransform> Centres;
    FPost Posts[Total];
    FGuid Session;
    bool Admitted() const;
    void Withdraw();
    void Forget();
    bool Current(AEBMCharacter& Hero,int32 Id) const;
    int32 Beside(AEBMCharacter& Hero) const;
    void Refresh(AEBMCharacter& Hero,const UEBMJourney& Book,double Now,const TArray<TObjectPtr<UStaticMesh>>& Library);
};

bool Impact(AEBMCharacter& Hero,int32 Id,FString& Alert);
}

