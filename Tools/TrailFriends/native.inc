// In the duplicate EBMWorld.cpp with #123 and Dot's #135 service guards.
// At the includes:
#include "TrailFriends/EBMTrailFriends.h"

// Immediately after Super::BeginPlay in AEBMCharacter::BeginPlay, beside
// the one existing UEBMNeighbours::Install call. The #135 predicate is
// a passive query. Never enable the held swing flag for these companions.
UEBMTrailFriends::Install(*this,[](AEBMCharacter& H)
{
    return !H.bGrappling && AEBMController::CanFreeSwing(H);
});

