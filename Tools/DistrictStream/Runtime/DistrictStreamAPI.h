#pragma once

#include "CoreMinimal.h"

class UWorld;

// Game-thread presentation service. No deferred movement, economic transactions
// or actor ownership. Only the existing caller is allowed to commit a journey.
namespace EBMDS
{
    enum class EIntent : uint8 { Stretch, Route, Stop, Atlas, Count };

    // D01 / D02 are distinct from H01. Do not alias a package string.
    inline FVector2D XY(const FVector& P) { return FVector2D(P.X, P.Y); }
    bool Pilot(const UWorld* W);
    bool Service(const UWorld* W);
    bool Phone(const UWorld* W);
    void Prime(UWorld* W, FVector2D XY, EIntent Intent);
    void Clear(UWorld* W, EIntent Intent);

    enum class EAtlasState : uint8 { Check, Ready, Expired };
    // Caller captures only weak actor pointers and its original confirmed pin.
    void AwaitPin(UWorld* W, FVector2D Point, TFunction<bool(EAtlasState)> Callback);

    // Only for discontinuous travel. True outside the pilot. The caller must
    // still run its own fresh ground, water, overlap, authority and fare checks.
    bool CanArrive(UWorld* W, FVector2D Destination, EIntent Intent);
}
