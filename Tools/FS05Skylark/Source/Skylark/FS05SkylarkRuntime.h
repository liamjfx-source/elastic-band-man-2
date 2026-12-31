#pragma once
#include "FS05SkylarkSpace.h"
#include "SkylarkControls.h"

class AFS05SkylarkCar;

namespace FS05SkyRuntime
{
struct FSlot
{
    TWeakObjectPtr<AFS05SkylarkCar> Actor;
    Flight Drive;
};

struct FReturn
{
    FTransform Foot = FTransform::Identity;
    FTransform Anchor = FTransform::Identity;
    TWeakObjectPtr<AActor> ViewTarget;
    FRotator Aim = FRotator::ZeroRotator;
    double Radius = 0, HalfHeight = 0;
    bool bInputHeld = false;
};

struct FPanel
{
    Layout Zones;
    Reader Controls;
    WalkGuide Walk;
    TArray<int32> Free;
    int32 Prompt = INDEX_NONE;
    int32 Destination = INDEX_NONE;
    int32 Origin = INDEX_NONE;
    double Refresh = 0;
    double Denied = 0;
    bool bShowTouch = false;
    bool bShowPad = false;
    bool bApproach = false;
    bool bPromptLower = false;
    bool bMissed = false;
    bool bSuspended = true;

    void Scan(const FSurvey& Map, FSpace& Probe, const Motion& State, double Seconds);
    void Draw(UCanvas& Canvas, APlayerController& PC, const FSurvey& Map,
              const TArray<FSlot>& Cars, int32 Current) const;
};
} // namespace FS05SkyRuntime
