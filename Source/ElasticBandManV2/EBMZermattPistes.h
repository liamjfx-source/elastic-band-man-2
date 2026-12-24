#pragma once
#include "CoreMinimal.h"
class UWorld;
namespace EBMZermatt {
struct FPisteMapSegment {FVector A,B;FString Ref,Name;FName Category;bool bStart=false;};
bool InstallPistes(UWorld& World);
bool IsPisteSnow(const UWorld* World,const FVector& At);
const TArray<FPisteMapSegment>& PisteMap(const UWorld* World);
void BeginPisteSmoke(UWorld& World);
}
