#pragma once

#include "CoreMinimal.h"

class AEBMCharacter;

namespace EBMVisit
{
// A short-lived authority to pay once on this trip. It cannot be saved or
// transferred to another profile, even on reload of the same character.
struct FFare
{
    bool Begin(AEBMCharacter& H,int32 Pounds);
    bool Current(const AEBMCharacter& H,int32 Pounds) const;
    bool Settle(AEBMCharacter& H,int32 Pounds);
    void Forget(){*this=FFare{};}

private:
    TWeakObjectPtr<AEBMCharacter> Rider;
    FGuid Session;
    uint64 Revision=0;
    int32 Quoted=0;
    int32 Balance=0;
};
}

