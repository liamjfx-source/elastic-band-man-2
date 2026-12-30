#pragma once
#include "CoreMinimal.h"
#include "BTERecords.h"
#include "../Core/BTEScreen.h"

class APlayerController;
struct FBTEFlow
{
    bte::World Game;
    bte::Director Pad;
    bte::ui::Layout Layout;
    bte::ui::Glass Touch;
    FBTERecords Book;
    bte::ui::Intro Label;
    FString Hold;
    bool bTitle=false,bRunning=false,bInitialFrame=false,bShowCursor=false;
    bool bWaitForRelease=false;
    double Debounce=0;
    int32 Room=-1;
    uint32 TitleHeld=0;
    bte::Input Poll(APlayerController& Controller,float Delta);
    void Refresh(const FString& Caption);
};
