// In the existing hero and real door owner translation units.
#include "HomeKeys/EBMHomeKeys.h"

// AEBMCharacter::BeginPlay, after Super and the optional neighbours install.
UEBMHomeKeys::Install(*this);

// In the real door registry when the private entrance is bound to its
// interaction owner. Supply the actor that owns the actual door leaf.
UEBMHomeKeys::RegisterEntrance(*DoorActor);

// In every opening path BEFORE starting the existing leaf animation or
// changing blocking. Return handled when locked so no fallback opens it.
// This example uses the owner's true=handled convention. Closing and an
// existing owner's own safety and permission checks remain in place.
if (bOpening && !UEBMHomeKeys::CanOpen(Hero,*DoorActor)) return true;

