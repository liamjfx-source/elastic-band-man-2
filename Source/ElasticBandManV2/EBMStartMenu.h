#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineBaseTypes.h"
#include "EBMProfileStore.h"
#include "EBMBackpack.h"
#include "EBMWoodlandGuideRules.h"
#include "EBMStartMenu.generated.h"

class AEBMController;
struct FKeyEvent;
class SBox;
class SButton;
class SEditableTextBox;
class UTextRenderComponent;
class SWidget;
class UGameViewportClient;
namespace EBMWoodlandGuide { class FRuntime; }
namespace EBMElasticAction { struct FArtwork; }

// The Windows game also has a tutorial, equipment, map and ride controllers.
// Its adapter supplies non-capturing callbacks without copying its private world.
struct FEBMMenuHooks
{
    bool (*OtherUI)(AEBMController&, AEBMCharacter&) = nullptr;
    bool (*Busy)(AEBMController&, AEBMCharacter&) = nullptr;
    void (*Read)(AEBMController&, AEBMCharacter&, EBMLocalSave::FPreferences&) = nullptr;
    void (*Apply)(AEBMController&, AEBMCharacter&, const EBMLocalSave::FPreferences&, int32) = nullptr;
    void (*Saved)(AEBMCharacter&) = nullptr;
    void (*SetGuide)(AEBMCharacter&, bool) = nullptr;
    bool (*Lessons)(AEBMCharacter&, EBMWoodlandGuide::FProgress&) = nullptr;
    void (*ConfirmLaunch)(AEBMCharacter&) = nullptr;
    bool (*ToggleAxe)(AEBMCharacter&) = nullptr;
};

// A single local controller owns both the menu and the displayed save revision.
// Only the opt-in standalone Woodland game creates an instance.
UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMStartMenu final : public UActorComponent
{
    GENERATED_BODY()

public:
    UEBMStartMenu();
    static bool Enabled(const UWorld* World);
    static bool HasTutorial(const AEBMCharacter& Player);
    static bool AwaitLaunch(AEBMCharacter& Player);
    static bool Route(AEBMController& Controller, AEBMCharacter& Player,
                      const FEBMMenuHooks& Hooks = FEBMMenuHooks{});
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    enum class EPage : uint8
    {
        Starting, Title, Slots, Colours, Playing, Pause, Journal, Checklist, Drills, Backpack, Help, Reload, Return, Quit, Off
    };
    enum class EAction : uint8
    {
        Pause, Resume, NewGame, Continue, Slots, Slot, Colour, EditName, Create, Save, Reload,
        Return, Guide, Journal, Checklist, Drills, Practise, Help, Quit, Accept, SaveAndLeave, Back,
        Backpack, PackTab, PackItem, PackPage, PackSkill, PackPin, PackCompare, PackAxe, PackHeal, PackReady
    };

    UPROPERTY(Transient) TObjectPtr<AEBMCharacter> Hero;
    UPROPERTY(Transient) TObjectPtr<UTextRenderComponent> PlayerNameTag;
    UPROPERTY(Transient) TObjectPtr<AEBMController> Local;
    UPROPERTY(Transient) TObjectPtr<UGameViewportClient> Viewport;
    FEBMMenuHooks Bridge;
    TSharedPtr<EBMWoodlandGuide::FRuntime> Guide;
    EPage Page = EPage::Starting;
    EPage ColourSource = EPage::Title;
    EPage PackSource = EPage::Pause;
    EBMBackpack::FPanel Pack;
    EBMProfiles::FCard Cards[EBMProfiles::Count];
    EBMProfiles::FCard Active;
    EBMLocalSave::FPreferences Settings;
    int32 NewSlot = INDEX_NONE;
    int32 Selection = 0;
    double WaitUntil = 0.0;
    bool bOwnsPause = false;
    bool bGuideVisible = true;
    bool bCursorBefore = false;
    bool bHideBefore = false;
    EMouseCaptureMode CaptureBefore = EMouseCaptureMode::NoCapture;
    EMouseLockMode LockBefore = EMouseLockMode::DoNotLock;
    bool bBlockRelease = false;
    bool bHandling = false;
    uint32 Generation = 0;
    FString Message;
    FString DraftPlayerName;
    TSharedPtr<SEditableTextBox> NameField;
    TSharedPtr<SBox> Layer;
    TSharedPtr<EBMElasticAction::FArtwork> TitleArt;
    bool bTitlePadHints = true;
    TArray<TWeakPtr<SButton>> Choices;

    bool Step();
    void UpdatePlayerNameTag();
    void UpdateGuide(bool bForce);
    void Practise(int32 Hint);
    void OpenBackpack(int32 TabIndex);
    void PackAction(EAction Action, int32 Value);
    TSharedRef<SWidget> MakeBackpack(TSharedPtr<SButton>& Focus, bool bPortrait);
    bool CanPause() const;
    bool Open(EPage Next);
    bool Leave();
    void Detach();
    void Display(EPage Next, const FString& Status = FString());
    void Back();
    void Handle(EAction Action, int32 Value = INDEX_NONE);
    void Enter(const EBMProfiles::FCard& Card, bool bNew);
    bool SaveActive(FString& Result);
    void SelectSlot(int32 Number);
    void RefreshCards();
    int32 FirstFree() const;
    int32 Latest() const;
    void Rebuild();
    TSharedRef<SWidget> MakeTitle(TSharedPtr<SButton>& Focus, bool bPortrait);
    bool Shortcut(const FKeyEvent& Event);
    static const TCHAR* ColourName(int32 Index);
};
