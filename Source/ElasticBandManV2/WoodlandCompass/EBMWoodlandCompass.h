#pragma once
#include "CoreMinimal.h"

class AHUD;
class AEBMCharacter;
class AEBMController;
namespace EBMWoodlandGuide { struct FView; }

namespace EBMCompass
{
// The current HUD still owns its bounds, clicks, card fill and priority.
// Never keep a pointer to a tutorial view across a menu action or a frame.
bool Enabled();
bool Owns(const AEBMCharacter& Hero);
bool Visible(const AEBMCharacter& Hero);
void Draw(AHUD& HUD,AEBMController& PC,const AEBMCharacter& Hero,
          const EBMWoodlandGuide::FView& View,float X,float Y,float W,float H,float Scale);
}

