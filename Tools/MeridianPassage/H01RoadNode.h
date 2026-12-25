#pragma once
#include "CoreMinimal.h"
#if __has_include("../Meridian/EBMMeridianCar.h")
#include "../Meridian/EBMMeridianCar.h"
#else
// Only the plain #104 road row, for donors without the optional driving module.
struct FMeridianRoadNode
{
    FVector Point=FVector::ZeroVector;
    int32 Next[6]={-1,-1,-1,-1,-1,-1};
};
#endif
