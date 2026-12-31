#pragma once
#include "CoreMinimal.h"
#include "../Core/BTEVector.h"
namespace BTEUnits
{
inline FVector Point(bte::V P){return {P.x*100.,P.y*100.,P.z*100.};}
inline FVector Normal(bte::V P){return {P.x,P.y,P.z};}
inline FColor Pigment(uint32 Value){return FColor(uint8(Value>>16),uint8(Value>>8),uint8(Value),255);}
inline FLinearColor Light(uint32 Value){return FLinearColor::FromSRGBColor(Pigment(Value));}
inline FString Text(const std::string& S){return FString(UTF8_TO_TCHAR(S.c_str()));}
inline FString Text(const char* S){return FString(UTF8_TO_TCHAR(S));}
}
