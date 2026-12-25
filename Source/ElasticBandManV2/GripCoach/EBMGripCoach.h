#pragma once
#include "CoreMinimal.h"

class AHUD;
class UFont;
class AEBMCharacter;

namespace EBMGripCoach
{
struct FReading
{
    int32 Hands=0;
    double Span[2]{},Natural[2]{},Pull[2]{},Impulse[2]{};
    double Draw=0.;
    bool bDrawn=false;
};

// Called once by the existing in-game HUD. Units of the sample are cm and cm/s.
void Draw(AHUD& CanvasOwner,AEBMCharacter& Hero,UFont* Font,float Width,float Height);
}
