// Include at file scope beside the existing UEBMStartMenu::OpenHudGuide.
#include "EBMKitePost.h"

bool UEBMStartMenu::OpenH01Shop(AEBMController& Controller)
{
    auto* Player=Cast<AEBMCharacter>(Controller.GetPawn());
    auto* Menu=Player?TutorialOwner(*Player):nullptr;
    if(!Menu || Menu->Local.Get()!=&Controller || Menu->Hero.Get()!=Player ||
       Menu->Page!=EPage::Playing || !Menu->Active.Readable() || !Menu->CanPause() ||
       (Menu->Bridge.Busy && Menu->Bridge.Busy(Controller,*Player))) return false;
    const FString Address=UEBMKitePost::Counter(*Player);
    if(Address.IsEmpty() || !Menu->Story.OpenKiteCounter(Address)) return false;

    // Keep the native pause/cursor, the same story widget and its guarded
    // confirmation. Opening the page never purchases or accepts an order.
    if(!Menu->Open(EPage::Pause)) return false;
    Menu->StorySource=EPage::Pause;
    Menu->Display(EPage::Stories);
    return true;
}

