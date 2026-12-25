#pragma once
#include "CoreMinimal.h"

class AEBMCharacter;
class AEBMNode;

namespace EBMField
{
    // At the existing authority-side defeat, shop and hospital sites only.
    FString Defeat(AEBMCharacter& Hero,AEBMNode& Opponent);
    bool Stash(AEBMCharacter& Hero);
    bool Recovery(AEBMCharacter& Hero);
    int64 AtRisk(const AEBMCharacter& Hero);
}

