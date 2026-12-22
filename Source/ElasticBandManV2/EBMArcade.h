#pragma once
#include "CoreMinimal.h"
class AActor;
class AEBMController;
class AEBMHUD;
class UFont;
namespace EBMArcade
{
AActor* Prompt(AEBMController& PC);
bool Active(const AEBMController& PC);
bool Use(AEBMController& PC, AActor* Hit=nullptr);
bool Tick(AEBMController& PC);
bool Draw(AEBMHUD& HUD,float W,float H,UFont* Font);
}
