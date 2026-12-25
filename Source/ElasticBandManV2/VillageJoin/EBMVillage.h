#pragma once
#include "../EBMWorld.h"
#include "../HomeKeys/EBMHomeKeys.h"
#include "../TrailFriends/EBMTrailFriends.h"
#include "../FestivalBox/EBMFestivalBox.h"

// Attach to the current local character, after the #145 neighbour install.
// The existing controller predicate is read-only. It does not enable swing.
namespace EBMVillage
{
inline void Install(AEBMCharacter& H)
{
    if(!H.HasAuthority() || H.GetNetMode()!=NM_Standalone) return;
    UEBMHomeKeys::Install(H);
    UEBMTrailFriends::Install(H,[](AEBMCharacter& Rider)
    {
        return !Rider.bGrappling && AEBMController::CanFreeSwing(Rider);
    });
    UEBMFestivalBox::Install(H);
}
}

