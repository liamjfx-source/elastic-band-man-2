#pragma once

#include "../EBMWorld.h"
#include "../MeridianTaxi/EBMSkyTaxi.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace EBMPassage
{
inline bool Captured(const APlayerController& PC)
{
    return UEBMSkyTaxiService::Captures(PC);
}
bool Available(APlayerController& PC,AEBMCharacter& H);
bool Use(APlayerController& PC,AEBMCharacter& H);
bool Route(APlayerController& PC,bool Allowed,float Dt);
}

