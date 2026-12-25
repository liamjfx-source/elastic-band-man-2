#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

namespace EBMCoach
{
// Populated only by the read-only commissioning pass. No per-wheel strings
// are allocated by a normal ride.
struct FBlock
{
    FVector Point=FVector::ZeroVector;
    const TCHAR* Why=TEXT("route");
    TWeakObjectPtr<const AActor> Floor;
    void Sample(const FVector& Position,const TCHAR* Reason,const AActor* Surface=nullptr)
    {
        Point=Position;
        Why=Reason;
        Floor=Surface;
    }
};
}

