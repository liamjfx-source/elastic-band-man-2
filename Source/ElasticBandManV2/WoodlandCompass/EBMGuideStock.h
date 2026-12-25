#pragma once

#include "CoreMinimal.h"

class AEBMCharacter;

namespace EBMCompass
{
// Transient comparison for the final Reload lesson. Do not compare position,
// camera or regenerating energy. Walking back to camp must remain possible.
// There is deliberately no Apply operation or persistent storage here.
struct FGuideStock
{
    void Remember(const AEBMCharacter& Hero);
    bool Changed(const AEBMCharacter& Hero) const;
private:
    TMap<FString,int32> Items;
    TArray<int64> Skills;
    int32 Money=0,Loose=0,Bundles=0,Bands=0;
    bool Equipped=false;
};
}

