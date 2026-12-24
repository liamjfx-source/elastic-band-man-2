#pragma once

#include "CoreMinimal.h"
#include "EBMWoodlandGuideRules.h"
#include "EBMBackpackRules.h"

class AActor;
class UWorld;
class AEBMCharacter;
class AEBMController;
class AEBMNode;
class APlayerStart;
class SWidget;
namespace EBMProfiles { struct FCard; }

namespace EBMWoodlandGuide
{
struct FTarget
{
    TWeakObjectPtr<AEBMNode> Node;
    EDestination Destination = EDestination::None;
};

struct FView
{
    FGoal Goal{Lesson::Move, EHint::Walk};
    EBMAdventure::Journal Book;
    FString Title;
    FString Instruction;
    FString Detail;
    FString Status;
    FString Milestone;
    FString Direction;
    EBMBackpack::EDrill Practice = EBMBackpack::EDrill::Count;
    FString PackPrompt;
    FString PinLine;
    FString LevelUp;
    bool bTracking = false;
    uint32 Revision = 0;
    bool bAxeEquipped = false;
    TWeakObjectPtr<AActor> Destination;
    bool bInReach = false;
    bool bClear = false;
    bool bVisible = false;
    bool bComplete = false;
};

// A per-adventure view of #25's journal, the actual bag and the runtime
// bindings. Owns neither input nor gameplay. All object references are weak.
class FRuntime final
{
public:
    explicit FRuntime(AEBMCharacter& Player);
    void Refresh(AEBMCharacter& Player, const FProgress& Progress, const EBMProfiles::FCard& Slot,
                 bool bCanShow, bool bForce = false);
    FLaunchWitness Launch;
    EBMBackpack::FTraining Training;
    FView View;

private:
    void Bind(UWorld& World);
    void FindDestination(AEBMCharacter& Player, double Now);
    void Describe(const AEBMCharacter& Player, const FSituation& State, const FProgress& Progress);
    TArray<FTarget> Targets;
    TWeakObjectPtr<APlayerStart> Camp;
    double LastBind = -100.0;
    double NextUpdate = 0.0;
    double CelebrateUntil = -1.0;
    double FinishedUntil = -1.0;
    double ReadyTime = -1.0;
    bool bInitial = true;
    bool bWaitingForRespawn = false;
    bool bLastVisible = false;
    bool bLastCanShow = false;
    double LevelUntil = -1.0;
    int32 LastLevels[EBMProgression::SkillCount]{};
};

const TCHAR* LessonTitle(Lesson Step);
TSharedRef<SWidget> MakeTracker(TSharedRef<FRuntime> Guide, AEBMController& Controller);
}
