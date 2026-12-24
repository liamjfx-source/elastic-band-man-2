#include "EBMStartMenu.h"

#include "EBMWorld.h"
#include "EBMWoodlandGameMode.h"
#include "EBMWoodlandGuide.h"
#include "UObject/Package.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/PlayerState.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerInput.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "Widgets/Layout/SBox.h"

UEBMStartMenu::UEBMStartMenu()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UEBMStartMenu::Enabled(const UWorld* World)
{
    static const bool Requested = FParse::Param(FCommandLine::Get(), TEXT("EBMStartMenu")) &&
        !FParse::Param(FCommandLine::Get(), TEXT("EBMHeroSmoke")) &&
        !FParse::Param(FCommandLine::Get(), TEXT("EBMSkiPreviewCash")) &&
        !FParse::Param(FCommandLine::Get(), TEXT("EBMAstraScreenshot")) &&
        !FParse::Param(FCommandLine::Get(), TEXT("EBMRailShowcase")) &&
        !FParse::Param(FCommandLine::Get(), TEXT("NullRHI")) && !FApp::IsUnattended();
    return Requested && World && World->WorldType == EWorldType::Game &&
        World->GetNetMode() == NM_Standalone && World->GetAuthGameMode<AEBMWoodlandGameMode>() &&
        World->GetNumPlayerControllers() == 1;
}

bool UEBMStartMenu::Route(AEBMController& Controller, AEBMCharacter& Player, const FEBMMenuHooks& Hooks)
{
    UWorld* World = Controller.GetWorld();
    if (!Enabled(World) || !Controller.IsLocalController()) return false;
    auto* Menu = Controller.FindComponentByClass<UEBMStartMenu>();
    if (!Menu)
    {
        if (!World->HasBegunPlay() || !World->GetGameViewport()) return true;
        Menu = NewObject<UEBMStartMenu>(&Controller);
        Menu->Local = &Controller;
        Menu->Hero = &Player;
        Menu->Viewport = World->GetGameViewport();
        Menu->Bridge = Hooks;
        Menu->WaitUntil = World->GetRealTimeSeconds() + 8.0;
        Controller.AddInstanceComponent(Menu);
        Menu->RegisterComponent();
    }
    if (Menu->Hero != &Player)
    {
        // A new possession is not permission to overwrite the previous hero.
        Menu->Detach();
        return false;
    }
    return Menu->Step();
}

bool UEBMStartMenu::CanPause() const
{
    return IsValid(Local) && IsValid(Hero) && IsValid(Viewport) && Local->GetPawn() == Hero &&
        !Hero->bCharging && !Hero->bGrappling && !UGameplayStatics::IsGamePaused(this) &&
        !(Bridge.OtherUI && Bridge.OtherUI(*Local, *Hero));
}

void UEBMStartMenu::UpdatePlayerNameTag()
{
    if (!IsValid(Hero) || !IsValid(Local) || !Active.Readable()) return;
    const bool Visible = Page == EPage::Playing && (!Bridge.OtherUI || !Bridge.OtherUI(*Local, *Hero));
    if (!PlayerNameTag && Visible)
    {
        PlayerNameTag = NewObject<UTextRenderComponent>(Hero, NAME_None, RF_Transient);
        PlayerNameTag->SetHorizontalAlignment(EHTA_Center);
        PlayerNameTag->SetVerticalAlignment(EVRTA_TextBottom);
        PlayerNameTag->SetTextRenderColor(FColor::White);
        PlayerNameTag->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        PlayerNameTag->SetCastShadow(false);
        PlayerNameTag->RegisterComponent();
    }
    if (!PlayerNameTag) return;
    PlayerNameTag->SetVisibility(Visible);
    if (!Visible) return;
    const FVector At = Hero->GetActorLocation() + FVector(0, 0, Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.f);
    FVector Camera; FRotator View; Local->GetPlayerViewPoint(Camera, View);
    PlayerNameTag->SetWorldLocationAndRotation(At, (Camera-At).Rotation());
    const float Size = FMath::Clamp(static_cast<float>(FVector::Dist(Camera,At)*.027), 14.f, 40.f);
    if (FMath::Abs(PlayerNameTag->WorldSize - Size) > .5f) PlayerNameTag->SetWorldSize(Size);
    const FText Name = FText::FromString(Active.DisplayName);
    if (!PlayerNameTag->Text.EqualTo(Name)) PlayerNameTag->SetText(Name);
}

bool UEBMStartMenu::Step()
{
    UpdatePlayerNameTag();
    if (Page == EPage::Off) return false;
    if (Page == EPage::Starting)
    {
        // Let gravity settle the original spawn before pausing. Never teleport
        // a player to make an unsupported level appear to be a valid campsite.
        const auto* Move = Hero->GetCharacterMovement();
        const bool Settled = Move && Move->IsMovingOnGround() && Hero->GetVelocity().SizeSquared() < 100.;
        if ((!Settled || !CanPause()) && GetWorld()->GetRealTimeSeconds() < WaitUntil) return true;
        FString Why;
        if (!Settled || !CanPause() || !EBMProfiles::AtRest(*Hero, true, Why) || !Open(EPage::Title))
        {
            Hero->Notify(Why.IsEmpty() ? TEXT("Menu unavailable at this start. No adventure opened.") : Why);
            Detach();
            return false;
        }
        return true;
    }
    if (Page != EPage::Playing) return true;
    UpdateGuide(false);
    if (bBlockRelease)
    {
        bBlockRelease = false;
        return true;
    }
    if (!CanPause()) return false;
    if (Local->WasInputKeyJustPressed(EKeys::Escape) ||
        Local->WasInputKeyJustPressed(EKeys::Gamepad_Special_Right))
        return Open(EPage::Pause);
    // Keep the donor shortcuts, but never let them write to a different pair
    // of files while a menu adventure is open. F7 still needs confirmation.
    const bool QuickSave = Local->WasInputKeyJustPressed(EKeys::F6);
    const bool QuickLoad = Local->WasInputKeyJustPressed(EKeys::F7);
    if (QuickSave || QuickLoad)
    {
        if (Open(EPage::Pause))
        {
            if (QuickSave && QuickLoad) Display(EPage::Pause, TEXT("Use one progress action at a time."));
            else Handle(QuickSave ? EAction::Save : EAction::Reload);
        }
        return true;
    }
    return false;
}

bool UEBMStartMenu::Open(EPage Next)
{
    if (!CanPause() || !Local->SetPause(true)) return false;
    bOwnsPause = true;
    bCursorBefore = Local->bShowMouseCursor;
    CaptureBefore = Viewport->GetMouseCaptureMode();
    LockBefore = Viewport->GetMouseLockMode();
    bHideBefore = Viewport->HideCursorDuringCapture();
    if (!Layer)
    {
        Layer = SNew(SBox).Visibility(EVisibility::SelfHitTestInvisible);
        Viewport->AddViewportWidgetContent(Layer.ToSharedRef(), 70);
    }
    Local->bShowMouseCursor = true;
    if (Local->PlayerInput) Local->PlayerInput->FlushPressedKeys();
    if (Next == EPage::Title) RefreshCards();
    if (Next == EPage::Pause && Bridge.Read)
    {
        // F5 can change guide visibility outside the menu. Do not credit a
        // tutorial save or reload just because the player opened Pause.
        EBMLocalSave::FPreferences Current;
        Bridge.Read(*Local, *Hero, Current);
        bGuideVisible = Current.bTutorialEnabled;
    }
    Display(Next);
    return true;
}

bool UEBMStartMenu::Leave()
{
    if (!bOwnsPause || !IsValid(Local)) return false;
    if (UGameplayStatics::IsGamePaused(this) && !Local->SetPause(false) &&
        UGameplayStatics::IsGamePaused(this)) return false;
    bOwnsPause = false;
    Local->bShowMouseCursor = bCursorBefore;
    if (bCursorBefore)
        Local->SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(LockBefore)
                            .SetHideCursorDuringCapture(bHideBefore));
    else
        Local->SetInputMode(FInputModeGameOnly());
    if (Local->PlayerInput) Local->PlayerInput->FlushPressedKeys();
    if (IsValid(Viewport))
    {
        Viewport->SetMouseCaptureMode(CaptureBefore);
        Viewport->SetMouseLockMode(LockBefore);
        Viewport->SetHideCursorDuringCapture(bHideBefore);
    }
    bBlockRelease = true;
    return true;
}

void UEBMStartMenu::Detach()
{
    if (Page == EPage::Off) return;
    ++Generation;
    if (bOwnsPause && GetWorld() && !GetWorld()->bIsTearingDown) Leave();
    if (IsValid(Viewport) && Layer) Viewport->RemoveViewportWidgetContent(Layer.ToSharedRef());
    Layer.Reset();
    TitleArt.Reset();
    Choices.Reset();
    Guide.Reset();
    NameField.Reset();
    if (PlayerNameTag) { PlayerNameTag->DestroyComponent(); PlayerNameTag=nullptr; }
    Page = EPage::Off;
}

void UEBMStartMenu::EndPlay(const EEndPlayReason::Type Reason)
{
    Detach();
    Super::EndPlay(Reason);
}

void UEBMStartMenu::RefreshCards()
{
    for (int32 I = 0; I < EBMProfiles::Count; ++I) Cards[I] = EBMProfiles::Inspect(I);
}

int32 UEBMStartMenu::FirstFree() const
{
    for (const auto& Card : Cards) if (Card.Empty()) return Card.Number;
    return INDEX_NONE;
}

int32 UEBMStartMenu::Latest() const
{
    int32 Best = INDEX_NONE;
    for (const auto& Card : Cards)
        if (Card.Readable() && (Best == INDEX_NONE || Card.SavedUtcTicks > Cards[Best].SavedUtcTicks))
            Best = Card.Number;
    return Best;
}

const TCHAR* UEBMStartMenu::ColourName(int32 Index)
{
    static const TCHAR* const Names[] = {
        TEXT("Classic"), TEXT("Candy"), TEXT("Ocean"), TEXT("Galaxy"), TEXT("Sunset"), TEXT("Forest")
    };
    static_assert(UE_ARRAY_COUNT(Names) == EBMProfiles::Colours);
    return EBMProfiles::ValidColour(Index) ? Names[Index] : TEXT("Unknown");
}

void UEBMStartMenu::Display(EPage Next, const FString& Status)
{
    Page = Next;
    UpdatePlayerNameTag();
    UpdateGuide(true);
    Message = Status;
    ++Generation;
    Rebuild();
}

void UEBMStartMenu::SelectSlot(int32 Number)
{
    if (!EBMProfiles::ValidNumber(Number)) return;
    const auto& Card = Cards[Number];
    if (Card.Readable()) { Enter(Card, false); return; }
    if (!Card.Empty()) { Display(EPage::Slots, EBMProfiles::Problem(Card)); return; }
    NewSlot = Number;
    DraftPlayerName = EBMProfiles::NormaliseDisplayName(FString(), Number);
    Selection = 0;
    bGuideVisible = true;
    ColourSource = Page;
    Display(EPage::Colours);
}

void UEBMStartMenu::Enter(const EBMProfiles::FCard& Card, bool bNew)
{
    if (Active.Readable() && (bNew || !Active.SameRevision(Card))) return;
    if (Bridge.Busy && Bridge.Busy(*Local, *Hero))
    {
        Display(Page == EPage::Reload ? EPage::Pause : Page, TEXT("Finish your current activity first."));
        return;
    }
    const int32 Colour = bNew ? Selection : Card.Colour;
    if (!EBMProfiles::ValidColour(Colour)) return;
    auto* Mesh = Hero->GetMesh();
    const auto* Asset = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
    // Do not paint the fallback proxy or a different rig. Resolve the actual
    // material before any gameplay mutation or file write.
    if (!Asset || Asset->GetPathName() != TEXT("/Game/Characters/ClassicCoil/SK_Coil.SK_Coil") ||
        Mesh->GetNumMaterials() < 1)
    {
        Display(Page, TEXT("Classic Coil is missing. No progress has changed."));
        return;
    }
    const auto Name = ColourName(Colour);
    const FString Path = FString::Printf(TEXT("/Game/Characters/ClassicCoil/M_%s.M_%s"), Name, Name);
    TStrongObjectPtr<UMaterialInterface> Material(LoadObject<UMaterialInterface>(nullptr, *Path));
    if (!Material.IsValid())
    {
        Display(Page, FString::Printf(TEXT("Missing %s material. No progress has changed."), Name));
        return;
    }

    FString Why;
    auto Selected = Card;
    EBMLocalSave::FPreferences Incoming;
    if (bNew)
    {
        if (Hero->Arm) Incoming.CameraZoom = Hero->Arm->TargetArmLength;
        if (Bridge.Read) Bridge.Read(*Local, *Hero, Incoming);
        if (Bridge.SetGuide) Incoming.bTutorialEnabled = bGuideVisible;
    }
    const bool Ready = bNew ? EBMProfiles::Create(*Hero, Selected, Colour, Incoming, Why, DraftPlayerName)
                            : EBMProfiles::Load(*Hero, Selected, Incoming, Why);
    if (!Ready)
    {
        if (!Active.Readable()) RefreshCards();
        Display(Active.Readable() ? EPage::Pause : EPage::Slots, Why);
        return;
    }
    Active = Selected;
    if (auto* PS = Hero->GetPlayerState()) PS->SetPlayerName(Active.DisplayName);
    Settings = Incoming;
    bGuideVisible = Settings.bTutorialEnabled;
    Mesh->SetMaterial(0, Material.Get());
    if (Hero->Arm) Hero->Arm->TargetArmLength = Settings.CameraZoom;
    if (Bridge.Apply) Bridge.Apply(*Local, *Hero, Settings, Active.Colour);
    // A reload gets a fresh transient view, even if the same pawn survived.
    // In particular, no previous target or pending launch can carry across.
    Guide.Reset();
    EBMWoodlandGuide::FProgress Progress;
    if (Bridge.Lessons && Bridge.Lessons(*Hero, Progress))
    {
        Guide = MakeShared<EBMWoodlandGuide::FRuntime>(*Hero);
        Guide->Training.Restore(Settings.TutorialMilestones);
    }
    if (!Leave()) { Display(EPage::Pause, TEXT("Adventure ready. Select Resume to play.")); return; }
    Display(EPage::Playing);
    Hero->Notify(!Active.Writable() ? EBMProfiles::Problem(Active) :
        bNew ? TEXT("Adventure created. Save progress from the pause menu.") :
        Active.bOlder ? TEXT("Earlier progress loaded. Save to keep a separate menu copy.") :
                        TEXT("Welcome back. Unsecured loot is still at risk."));
}

bool UEBMStartMenu::SaveActive(FString& Result)
{
    if (!Active.Readable() || !Active.Writable()) { Result = EBMProfiles::Problem(Active); return false; }
    if (Bridge.Busy && Bridge.Busy(*Local, *Hero))
    {
        Result = TEXT("Finish your current activity first.");
        return false;
    }
    auto Outgoing = Settings;
    if (Hero->Arm) Outgoing.CameraZoom = Hero->Arm->TargetArmLength;
    if (Bridge.Read) Bridge.Read(*Local, *Hero, Outgoing);
    // Only supplement the existing journal. A failed write/readback leaves
    // the practice attachment dirty and the currently loaded slot intact.
    if (Guide) Outgoing.TutorialMilestones = Guide->Training.ForSave(Outgoing.TutorialMilestones);
    if (!EBMProfiles::Save(*Hero, Active, Outgoing, Result)) return false;
    if (Guide) Guide->Training.Saved();
    Settings = Outgoing;
    if (Bridge.Saved) Bridge.Saved(*Hero);
    Result = FString::Printf(TEXT("Saved to adventure %d. Continue at the tent."), Active.Number + 1);
    return true;
}

void UEBMStartMenu::Back()
{
    switch (Page)
    {
    case EPage::Title: Display(EPage::Quit); break;
    case EPage::Colours: Display(ColourSource); break;
    case EPage::Checklist:
    case EPage::Drills: Display(EPage::Journal); break;
    case EPage::Backpack:
        if (PackSource != EPage::Playing) Display(PackSource);
        else if (Leave()) Display(EPage::Playing);
        else Display(EPage::Backpack, TEXT("The game is still paused. Try Resume again."));
        break;
    case EPage::Pause:
        if (Leave()) Display(EPage::Playing);
        else Display(EPage::Pause, TEXT("The game is still paused. Try Resume again."));
        break;
    default: Display(Active.Readable() ? EPage::Pause : EPage::Title); break;
    }
}

void UEBMStartMenu::Handle(EAction Action, int32 Value)
{
    if (bHandling || Page == EPage::Off || !IsValid(Local) || !IsValid(Hero) ||
        Local->GetPawn() != Hero || !Enabled(GetWorld())) return;
    TGuardValue<bool> Guard(bHandling, true);
    if (Action == EAction::Backpack) { OpenBackpack(Value); return; }
    if (Page == EPage::Playing)
    {
        if (Action == EAction::Pause) Open(EPage::Pause);
        return;
    }
    if (!bOwnsPause) return;
    switch (Action)
    {
    case EAction::Back: Back(); break;
    case EAction::Pause:
        if (Page == EPage::Backpack) Display(EPage::Pause);
        break;
    case EAction::Resume:
        if (Page == EPage::Pause || Page == EPage::Journal || Page == EPage::Backpack)
        {
            if (Leave()) Display(EPage::Playing);
            else Display(Page, TEXT("The game is still paused. Try Resume again."));
        }
        break;
    case EAction::NewGame: if (Page == EPage::Title) SelectSlot(FirstFree()); break;
    case EAction::Continue: if (Page == EPage::Title) SelectSlot(Latest()); break;
    case EAction::Slots:
        if (Page == EPage::Title) { RefreshCards(); Display(EPage::Slots); }
        break;
    case EAction::Slot: if (Page == EPage::Slots) SelectSlot(Value); break;
    case EAction::Colour:
        if (Page == EPage::Colours && EBMProfiles::ValidColour(Value))
        {
            Selection = Value;
            Display(EPage::Colours);
        }
        break;
    case EAction::EditName:
        if (Page == EPage::Colours && NameField) FSlateApplication::Get().SetKeyboardFocus(NameField, EFocusCause::SetDirectly);
        break;
    case EAction::Create:
        if (Page == EPage::Colours && EBMProfiles::ValidNumber(NewSlot)) Enter(Cards[NewSlot], true);
        break;
    case EAction::Save:
        if (Page == EPage::Pause || Page == EPage::Journal)
        {
            FString Result;
            SaveActive(Result);
            Display(EPage::Pause, Result);
        }
        break;
    case EAction::Reload:
        if (Page == EPage::Pause || Page == EPage::Journal) Display(EPage::Reload);
        break;
    case EAction::Return: if (Page == EPage::Pause) Display(EPage::Return); break;
    case EAction::Journal:
        if (Page == EPage::Pause && Guide) Display(EPage::Journal);
        break;
    case EAction::Checklist:
        if (Page == EPage::Journal && Guide) Display(EPage::Checklist);
        break;
    case EAction::Drills:
        if (Guide && Page == EPage::Journal) Display(EPage::Drills);
        break;
    case EAction::PackTab:
    case EAction::PackItem:
    case EAction::PackPage:
    case EAction::PackSkill:
    case EAction::PackPin:
    case EAction::PackCompare:
    case EAction::PackAxe:
    case EAction::PackHeal:
    case EAction::PackReady:
        if (Guide && Page == EPage::Backpack) PackAction(Action, Value);
        break;
    case EAction::Practise:
        if (Page == EPage::Journal && Guide) Practise(Value);
        break;
    case EAction::Guide:
        if (Bridge.SetGuide && (Page == EPage::Colours || Page == EPage::Pause || Page == EPage::Journal))
        {
            bGuideVisible = !bGuideVisible;
            if (Page == EPage::Pause || Page == EPage::Journal) Bridge.SetGuide(*Hero, bGuideVisible);
            Display(Page);
        }
        break;
    case EAction::Help: Display(EPage::Help); break;
    case EAction::Quit: Display(EPage::Quit); break;
    case EAction::SaveAndLeave:
    case EAction::Accept:
        if (Action == EAction::SaveAndLeave)
        {
            if (Page != EPage::Return && Page != EPage::Quit) break;
            FString Result;
            if (!SaveActive(Result))
            {
                // Always take the player back to the safe page. A second tap
                // after a failed save cannot turn into a discard confirmation.
                Display(EPage::Pause, Result);
                break;
            }
        }
        if (Page == EPage::Reload) Enter(Active, false);
        else if (Page == EPage::Return && Active.Readable())
        {
            // A different adventure must get a fresh pawn and world. The
            // standalone engine keeps the current map and its travel options.
            const FName Level(*GetWorld()->GetOutermost()->GetName());
            if (!Leave()) { Display(EPage::Pause, TEXT("Could not leave the current pause.")); break; }
            Display(EPage::Playing);
            UGameplayStatics::OpenLevel(this, Level, false);
        }
        else if (Page == EPage::Quit)
        {
            UKismetSystemLibrary::QuitGame(this, Local, EQuitPreference::Quit, false);
            Display(Active.Readable() ? EPage::Pause : EPage::Title);
        }
        break;
    default: break;
    }
}
