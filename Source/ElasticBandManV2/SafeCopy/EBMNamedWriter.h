#pragma once
#include "CoreMinimal.h"

namespace EBMSafeCopy
{
// Serialise named writes in this process. Windows previews can also
// share a save directory, so cooperate across those processes.
class FNamedWriter final
{
    bool bHeld=false;
#if PLATFORM_WINDOWS
    void* HeldMutex=nullptr;
#endif
public:
    FNamedWriter();
    ~FNamedWriter();
    FNamedWriter(const FNamedWriter&)=delete;
    FNamedWriter& operator=(const FNamedWriter&)=delete;
    bool Held() const {return bHeld;}
};
}
