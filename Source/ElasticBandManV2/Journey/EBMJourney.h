#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EBMJourney.generated.h"

class AEBMCharacter;
enum class EEBMSkill : uint8;

// Value-only additions to the named adventure's existing UE save object.
// No UObject paths, addresses, running times, spawned actors or player locations.
USTRUCT()
struct ELASTICBANDMANV2_API FEBMProgressPage
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) FString Domain;
    UPROPERTY(SaveGame) int32 Version=0;
    UPROPERTY(SaveGame) TMap<FString,int64> Values;

    int64 Read(const FString& Name) const {return Values.FindRef(Name);}
};

USTRUCT()
struct ELASTICBANDMANV2_API FEBMProgressBook
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) int32 Version=0;
    UPROPERTY(SaveGame) TArray<FEBMProgressPage> Pages;

    const FEBMProgressPage* Find(const FString& Name) const;
    int64 Read(const FString& Domain,const FString& Name) const;
    bool Same(const FEBMProgressBook& Other) const;
    bool EmptyLegacy() const {return Version==0 && Pages.IsEmpty();}
    bool Accepts(const TMap<FString,int32>& Inventory) const;
};

namespace EBMJourney
{
constexpr int32 Format=2;
constexpr int32 Revision=1;
bool Enabled();

class FChange;
using FInventory=TMap<FString,int32>;

// Only from an accepted native interaction on the game thread. No input,
// timer or HUD can issue a reward through the presentation layer.
struct FFact
{
    FString Verb;
    FString Subject;
    int32 Count=1;
};

// Each compiled feature owns its exact page schema and any extra item keys.
// Check must reject unknown fields and impossible combinations. Describe
// returns nullptr for a product outside the feature. Listen may only stage
// data on the supplied change. It must not affect the world or write files.
struct FDomain
{
    const TCHAR* Key=nullptr;
    int32 Version=0;
    bool (*Check)(const FEBMProgressPage&,const FInventory&)=nullptr;
    const TCHAR* (*Describe)(const FString&)=nullptr;
    void (*Listen)(FChange&,const FFact&)=nullptr;
};

class ELASTICBANDMANV2_API FRegistration
{
    FDomain Rule;
public:
    explicit FRegistration(FDomain In);
    ~FRegistration();
    FRegistration(const FRegistration&)=delete;
    FRegistration& operator=(const FRegistration&)=delete;
};

const TCHAR* Description(const FString& Key);
bool Product(const FString& Key);
bool CanCarry(const FString& Key);
bool ValidBag(const FInventory& Inventory);

// A reload invalidates all prior prompts, delayed callbacks and offer handles,
// even if it happened on the same pawn at the same disk sequence.
struct FStamp
{
    FGuid Session;
    uint64 Revision=0;
    bool Matches(const FStamp& Other) const
    {
        return Session.IsValid() && Session==Other.Session && Revision==Other.Revision;
    }
};

struct FBody
{
    FInventory Inventory;
    TArray<int64> XP;
    int32 Cash=0,LooseCash=0,LooseBundles=0,Bands=0;
    float Energy=0.f;
    explicit FBody(const AEBMCharacter& Player);
    bool Matches(const AEBMCharacter& Player) const;
    bool Valid() const;
};
}

UCLASS()
class ELASTICBANDMANV2_API UEBMJourney final : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    static UEBMJourney* WorldOf(const AEBMCharacter& Player);
    static UEBMJourney* Find(const AEBMCharacter& Player);
    bool Owns(const AEBMCharacter& Player,int32 Number,const FGuid& Id,int64 Sequence) const;
    bool Writable() const {return bWritable && !bCommitting && Stamp.Session.IsValid();}
    bool Dirty() const {return bDirty;}
    EBMJourney::FStamp Ticket() const {return Stamp;}
    const FEBMProgressBook& Book() const {return Current;}
    int64 Get(const FString& Domain,const FString& Name) const {return Current.Read(Domain,Name);}

    // Called only from the profile store after a complete read or A/B readback.
    void Start(AEBMCharacter& Player,int32 Number,FGuid Id,int64 Sequence,
               bool bCanWrite,const FEBMProgressBook& Data);
    void Stored(FGuid Id,int64 Sequence);
    void Deinitialize() override;

private:
    friend class EBMJourney::FChange;
    TWeakObjectPtr<AEBMCharacter> Bound;
    EBMJourney::FStamp Stamp;
    FEBMProgressBook Current;
    int32 Slot=INDEX_NONE;
    FGuid Adventure;
    int64 Disk=0;
    bool bWritable=false;
    bool bDirty=false;
    bool bCommitting=false;
};

namespace EBMJourney
{
// A proposed edit is ephemeral. Failure poisons the entire proposal. No
// partial spend, duplicate redemption, mixed save or undo-on-write-error.
class ELASTICBANDMANV2_API FChange
{
    TWeakObjectPtr<AEBMCharacter> Bound;
    TWeakObjectPtr<UEBMJourney> Run;
    FStamp Ticket;
    FBody Before,After;
    FEBMProgressBook Next;
    TArray<FFact> Events;
    FString Issue;
    bool bFinished=false,bDispatch=false;

public:
    explicit FChange(AEBMCharacter& Player);
    FChange(const FChange&)=delete;
    FChange& operator=(const FChange&)=delete;
    const AEBMCharacter* Hero() const {return Bound.Get();}
    bool Ready() const {return !bFinished && Issue.IsEmpty();}
    const FString& Reason() const {return Issue;}
    bool Reject(const FString& Message);
    int32 Cash() const {return After.Cash;}
    int32 Items(const FString& Name) const {return After.Inventory.FindRef(Name);}
    int32 AtRisk() const {return After.LooseCash;}
    int32 BundlesAtRisk() const {return After.LooseBundles;}
    int64 Get(const FString& Domain,const FString& Name) const {return Next.Read(Domain,Name);}
    bool Set(const FString& Domain,const FString& Name,int64 Value);
    bool Claim(const FString& Domain,const FString& Name);
    bool Increase(const FString& Domain,const FString& Name,int64 Delta);
    bool Give(const FString& Name,int32 Count=1);
    bool Use(const FString& Name,int32 Count=1);
    bool Spend(int32 Pounds);
    bool Pay(int32 Pounds);
    bool Risk(int32 Pounds,int32 Bundles);
    bool Secure();
    bool Train(EEBMSkill Skill,int32 Amount);
    bool Emit(const FString& Verb,const FString& Subject,int32 Count=1);
    bool Commit();
};
}

