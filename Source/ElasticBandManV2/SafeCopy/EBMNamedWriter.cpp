#include "EBMNamedWriter.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace EBMSafeCopy
{
static bool bNamedWriteInProgress=false; // game thread only

FNamedWriter::FNamedWriter()
{
    if(!IsInGameThread() || bNamedWriteInProgress) return;
#if PLATFORM_WINDOWS
    // No blocking the UI or retaining a lock file after a crash. Every
    // caller reopens both slots inside this scope, including abandonment.
    auto Handle=::CreateMutexW(nullptr,false,L"Local\\EBM_V2_Offline_Named_Profiles_01");
    if(!Handle) return;
    const auto State=::WaitForSingleObject(Handle,0);
    if(State!=WAIT_OBJECT_0 && State!=WAIT_ABANDONED_0)
    {
        ::CloseHandle(Handle);
        return;
    }
    HeldMutex=Handle;
#endif
    bNamedWriteInProgress=bHeld=true;
}

FNamedWriter::~FNamedWriter()
{
    if(!bHeld) return;
#if PLATFORM_WINDOWS
    ::ReleaseMutex(HeldMutex);
    ::CloseHandle(HeldMutex);
#endif
    bNamedWriteInProgress=false;
}
}
