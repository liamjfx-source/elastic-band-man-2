// Add once with the native adventure includes in EBMWorld.cpp.
#include "KitePost/EBMKitePost.h"

// Inside AEBMCharacter::BeginPlay after Super, beside UEBMNeighbours::Install.
UEBMKitePost::Install(*this);
