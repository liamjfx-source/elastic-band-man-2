#include "EBMStartMenu.h"

#include "EBMWorld.h"
#include "EBMWoodlandGuide.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace EBMStartView
{
const FLinearColor Midnight(.004f, .012f, .027f, .956f);
const FLinearColor Panel(.010f, .031f, .056f);
const FLinearColor Tile(.024f, .069f, .117f);
const FLinearColor Hover(.036f, .130f, .191f);
const FLinearColor Paper(.93f, .971f, 1.f);
const FLinearColor Mist(.61f, .76f, .83f);
const FLinearColor Sun(1.f, .737f, .13f);
const FLinearColor Ice(.22f, .851f, 1.f);
const FLinearColor Mint(.42f, .995f, .70f);

// Same named order and sRGB samples as the original Classic Coil selector.
// Numbers, words and an explicit selection label work without colour vision.
const FColor Bands[EBMProfiles::Colours][3] = {
    {FColor(230,42,35), FColor(250,185,35), FColor(25,115,221)},
    {FColor(240,61,153), FColor(151,89,239), FColor(30,210,218)},
    {FColor(25,190,220), FColor(42,225,167), FColor(65,93,235)},
    {FColor(233,65,190), FColor(125,70,225), FColor(33,161,248)},
    {FColor(242,59,31), FColor(242,140,34), FColor(188,62,222)},
    {FColor(243,141,45), FColor(120,211,54), FColor(22,196,169)}
};

const FSlateBrush* Round()
{
    static const FSlateRoundedBoxBrush Brush(FLinearColor::White, 13.f);
    return &Brush;
}

FButtonStyle MakeStyle(FLinearColor Normal, FLinearColor Hot)
{
    FButtonStyle Style;
    Style.SetNormal(FSlateRoundedBoxBrush(Normal, 10.f))
         .SetHovered(FSlateRoundedBoxBrush(Hot, 10.f))
         .SetPressed(FSlateRoundedBoxBrush(Hot * .78f, 10.f))
         .SetDisabled(FSlateRoundedBoxBrush(FLinearColor(.06f, .085f, .105f), 10.f))
         .SetNormalPadding(FMargin(1.f))
         .SetPressedPadding(FMargin(1.f, 2.f, 1.f, 0.f));
    return Style;
}

TSharedRef<STextBlock> Label(const FString& Text, int32 Size, FLinearColor Colour, bool Bold = false)
{
    return SNew(STextBlock)
        .Text(FText::FromString(Text)).ColorAndOpacity(Colour)
        .Font(FCoreStyle::GetDefaultFontStyle(Bold ? "Bold" : "Regular", Size));
}

// Offset, twisted elastic loops drawn directly in Slate. No texture importer,
// additional material, timer or scene capture is needed for this emblem.
class SLoopMark final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SLoopMark) {}
        SLATE_ARGUMENT(int32, Colour)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Palette = EBMProfiles::ValidColour(Args._Colour) ? Args._Colour : 0;
        for (int32 Band = 0; Band < 3; ++Band)
        {
            for (int32 I = 0; I <= 48; ++I)
            {
                const float T = (2.f * PI * I) / 48.f;
                const float X = FMath::Cos(T);
                const float Y = FMath::Sin(T);
                Lines[Band].Add(FVector2f(36.f + 25.f * X + (Band - 1) * 5.f,
                    29.f + (Band - 1) * 6.f + 10.f * Y - 9.f * X + 3.f * FMath::Sin(T * 2.f)));
            }
        }
    }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(72.f, 58.f); }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
                          FSlateWindowElementList& List, int32 LayerId,
                          const FWidgetStyle&, bool) const override
    {
        for (int32 Band = 0; Band < 3; ++Band)
        {
            const auto Tint = FLinearColor::FromSRGBColor(Bands[Palette][Band]);
            FSlateDrawElement::MakeLines(List, LayerId + Band, Geometry.ToPaintGeometry(),
                Lines[Band], ESlateDrawEffect::None, Tint, true, 5.5f);
        }
        return LayerId + 2;
    }
private:
    int32 Palette = 0;
    TArray<FVector2f> Lines[3];
};

class SMenuSurface final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SMenuSurface) {}
        SLATE_DEFAULT_SLOT(FArguments, Content)
        SLATE_ARGUMENT(TWeakPtr<SButton>, DefaultFocus)
        SLATE_ARGUMENT(TFunction<bool(const FKeyEvent&)>, Keys)
        SLATE_ARGUMENT(TArray<TWeakPtr<SButton>>, PointerRows)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        DefaultFocus = Args._DefaultFocus;
        Keys = Args._Keys;
        PointerRows = Args._PointerRows;
        ChildSlot[Args._Content.Widget];
    }
    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override
    {
        // Blank space must not strand a controller in UI-only mode.
        const auto Fallback = DefaultFocus.Pin();
        if (Fallback) return FReply::Handled().SetUserFocus(Fallback.ToSharedRef(), EFocusCause::Mouse);
        return FReply::Handled();
    }
    // A stationary cursor must not reclaim the yellow bar after D-pad navigation.
    virtual FReply OnMouseMove(const FGeometry&, const FPointerEvent& Event) override
    {
        if (!Event.IsTouchEvent() && !Event.GetCursorDelta().IsNearlyZero())
        {
            for (const auto& Row : PointerRows)
            {
                const auto Button = Row.Pin();
                if (Button && Button->IsEnabled() && Button->IsHovered() && !Button->HasAnyUserFocus().IsSet())
                    return FReply::Handled().SetUserFocus(Button.ToSharedRef(), EFocusCause::Mouse);
            }
        }
        return FReply::Unhandled();
    }
    virtual FReply OnPreviewKeyDown(const FGeometry&, const FKeyEvent& Event) override
    {
        return Keys && Keys(Event) ? FReply::Handled() : FReply::Unhandled();
    }
private:
    TArray<TWeakPtr<SButton>> PointerRows;
    TWeakPtr<SButton> DefaultFocus;
    TFunction<bool(const FKeyEvent&)> Keys;
};
}

bool UEBMStartMenu::Shortcut(const FKeyEvent& Event)
{
    if (!bOwnsPause || !Layer || Choices.IsEmpty()) return false;
    const FKey Key = Event.GetKey();
    if (Page == EPage::Colours && NameField && NameField->HasAnyUserFocusOrFocusedDescendants() && !Key.IsGamepadKey() && Key != EKeys::Tab && Key != EKeys::Escape) return false;
    bTitlePadHints = Key.IsGamepadKey();
    const bool BackKey = Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right ||
                         Key == EKeys::Gamepad_Special_Right || Key == EKeys::Android_Back;
    const bool Confirm = Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom;
    if (Event.IsRepeat() && (BackKey || Confirm)) return true;
    if (BackKey) { Handle(EAction::Back); return true; }
    if (Page == EPage::Backpack)
    {
        using namespace EBMBackpack;
        const FKey Numbers[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five};
        static_assert(UE_ARRAY_COUNT(Numbers) == TabCount);
        for (int32 I = 0; I < TabCount; ++I)
            if (Key == Numbers[I])
            {
                if (!Event.IsRepeat()) Handle(EAction::PackTab, I);
                return true;
            }
        if (Key == EKeys::Gamepad_LeftShoulder || Key == EKeys::Gamepad_RightShoulder)
        {
            const int32 StepBy = Key == EKeys::Gamepad_LeftShoulder ? -1 : 1;
            if (!Event.IsRepeat()) Handle(EAction::PackTab, (static_cast<int32>(Pack.Tab) + StepBy + TabCount) % TabCount);
            return true;
        }
    }
    if (Page == EPage::Colours || Page == EPage::Slots)
    {
        const FKey Keys[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six};
        const int32 Count = Page == EPage::Colours ? EBMProfiles::Colours : EBMProfiles::Count;
        for (int32 I = 0; I < Count; ++I)
            if (Key == Keys[I])
            {
                if (!Event.IsRepeat()) Handle(Page == EPage::Colours ? EAction::Colour : EAction::Slot, I);
                return true;
            }
    }
    const bool Left = Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left;
    const bool Right = Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right;
    const bool Up = Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up;
    const bool Down = Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down;
    if (!Left && !Right && !Up && !Down && Key != EKeys::Tab) return false;
    // Let Slate follow the actual grid, including the final unpaired stack
    // and disabled actions. Tab still cycles the deterministic reading order.
    if (Page == EPage::Backpack && Key != EKeys::Tab) return false;
    int32 Index = 0;
    for (int32 I = 0; I < Choices.Num(); ++I)
    {
        const auto Button = Choices[I].Pin();
        if (Button && Button->HasAnyUserFocus().IsSet()) { Index = I; break; }
    }
    const int32 Delta = (Up || Left || (Key == EKeys::Tab && Event.IsShiftDown())) ? -1 : 1;
    for (int32 Attempt = 0; Attempt < Choices.Num(); ++Attempt)
    {
        const bool Grid = Page == EPage::Colours && Index < EBMProfiles::Colours && (Up || Down);
        Index += Delta * (Grid ? 2 : 1);
        if (Grid && Index < 0) Index = Choices.Num() - 1;
        if (Grid && Index >= EBMProfiles::Colours) Index = EBMProfiles::Colours;
        Index = (Index + Choices.Num()) % Choices.Num();
        const auto Button = Choices[Index].Pin();
        if (Button && Button->IsEnabled())
        {
            FSlateApplication::Get().SetUserFocus(Event.GetUserIndex(), Button.ToSharedRef(), EFocusCause::Navigation);
            break;
        }
    }
    return true;
}

void UEBMStartMenu::Rebuild()
{
    using namespace EBMStartView;
    if (!Layer || !IsValid(Local)) return;
    const TWeakObjectPtr<UEBMStartMenu> Weak(this);
    const uint32 Epoch = Generation;
    Choices.Reset();
    NameField.Reset();
    TSharedPtr<SButton> Focus;
    const bool Modal = Page != EPage::Playing;
    // Retain the loaded PNG across the pre-game pages only.
    if (!Modal || Active.Readable()) TitleArt.Reset();
    TSharedPtr<SWidget> CustomPage;
    int32 X = 0, Y = 0;
    Local->GetViewportSize(X, Y);
    const bool Tall = X < Y;
    const float Width = Tall ? 458.f : 600.f;
    const int32 Mark = Page == EPage::Colours ? Selection : Active.Readable() ? Active.Colour :
                       Latest() != INDEX_NONE ? Cards[Latest()].Colour : 0;
    const auto Stack = SNew(SVerticalBox);
    auto Row = [&](const TSharedRef<SWidget>& Widget, float Space = 0.f)
    {
        Stack->AddSlot().AutoHeight().Padding(0.f, Space, 0.f, 0.f)[Widget];
    };
    auto Paragraph = [&](const FString& Text, FLinearColor Tint, float Space = 8.f)
    {
        const auto Body = Label(Text, 14, Tint);
        Body->SetWrapTextAt(Width - 54.f);
        Row(Body, Space);
    };
    auto Heading = [&](const FString& Tag, const FString& Title)
    {
        Row(SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 13.f, 0.f)
              [SNew(SLoopMark).Colour(Mark)]
            + SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
              [SNew(SVerticalBox)
                  + SVerticalBox::Slot().AutoHeight()[Label(Tag, 12, Ice, true)]
                  + SVerticalBox::Slot().AutoHeight().Padding(0.f, 1.f, 0.f, 0.f)
                    [Label(Title, Tall ? 23 : 27, Paper, true)]]);
    };
    // The page number invalidates stale click and key delegates immediately,
    // including a second event from a touch that Unreal also saw as a mouse.
    auto Button = [&](const FString& Title, EAction Action, int32 Value = INDEX_NONE,
                      bool Primary = false, bool Available = true, const FString& Detail = FString(),
                      int32 Swatch = INDEX_NONE) -> TSharedRef<SWidget>
    {
        static const FButtonStyle Plain = MakeStyle(Tile, Hover);
        static const FButtonStyle Lead = MakeStyle(Sun, FLinearColor(1.f, .89f, .34f));
        static const FButtonStyle Chosen = MakeStyle(Ice, FLinearColor(.5f, .94f, 1.f));
        const bool Selected = Action == EAction::Colour && Value == Selection;
        const bool Bright = (Primary || Selected) && Available;
        const auto Content = SNew(SVerticalBox);
        Content->AddSlot().AutoHeight()[Label(Title, Modal ? 16 : 13, Bright ? Panel : Paper, true)];
        if (!Detail.IsEmpty())
        {
            const auto Caption = Label(Detail, 13, Bright ? Panel : Mist);
            Caption->SetWrapTextAt(Width - 90.f);
            Content->AddSlot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)[Caption];
        }
        if (EBMProfiles::ValidColour(Swatch))
        {
            const auto Chips = SNew(SHorizontalBox);
            for (const FColor& Colour : Bands[Swatch])
            {
                Chips->AddSlot().FillWidth(1.f).Padding(1.f, 0.f)
                    [SNew(SBox).HeightOverride(9.f)
                        [SNew(SBorder).Padding(0.f).BorderImage(Round())
                            .BorderBackgroundColor(FLinearColor::FromSRGBColor(Colour))]];
            }
            Content->AddSlot().AutoHeight().Padding(0.f, 7.f, 0.f, 0.f)[Chips];
        }
        const auto Key = SNew(SButton)
            .ButtonStyle(Selected ? &Chosen : Primary ? &Lead : &Plain)
            .IsEnabled(Available).IsFocusable(Modal)
            .ContentPadding(FMargin(Modal ? 15.f : 12.f, 9.f))
            .HAlign(HAlign_Fill).VAlign(VAlign_Center)
            .OnClicked_Lambda([Weak, Epoch, Action, Value]()
            {
                if (Weak.IsValid() && Weak->Generation == Epoch) Weak->Handle(Action, Value);
                return FReply::Handled();
            })
            [Content];
        if (Modal)
        {
            Choices.Add(Key);
            if (Available && (!Focus || Selected)) Focus = Key;
        }
        const TWeakPtr<SButton> WeakKey = Key;
        return SNew(SBorder).Padding(2.f).BorderImage(Round())
            .BorderBackgroundColor_Lambda([WeakKey]()
            {
                const auto Target = WeakKey.Pin();
                return FSlateColor(Target && Target->HasAnyUserFocus().IsSet() ? Paper : FLinearColor::Transparent);
            })
            [Key];
    };

    if (!Modal)
    {
        const auto Overlay = SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible);
        if (Guide)
            Overlay->AddSlot()[EBMWoodlandGuide::MakeTracker(Guide.ToSharedRef(), *Local)];
        const auto Quick = SNew(SHorizontalBox);
        Quick->AddSlot().AutoWidth()[Button(TEXT("II   Pause"), EAction::Pause)];
        if (Guide)
            Quick->AddSlot().AutoWidth().Padding(4.f, 0.f, 0.f, 0.f)
                [SNew(SBox).Visibility_Lambda([Weak]()
                {
                    return Weak.IsValid() && IsValid(Weak->Local) && IsValid(Weak->Hero) &&
                        (!Weak->Bridge.Busy || !Weak->Bridge.Busy(*Weak->Local, *Weak->Hero))
                        ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
                })[Button(TEXT("Backpack"), EAction::Backpack, INDEX_NONE, true)]];
        Overlay->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 12.f)
            [SNew(SBox).Visibility_Lambda([Weak]()
            {
                return Weak.IsValid() && Weak->CanPause()
                    ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
            })[Quick]];
        Layer->SetContent(Overlay);
        return;
    }

    auto Summary = [&](const EBMProfiles::FCard& Card)
    {
        FString Result = FString::Printf(TEXT("%s   /   Total level %d   /   £%d"),
                                          ColourName(Card.Colour), Card.TotalLevel, Card.Pounds);
        if (Card.bOlder) Result += TEXT("   /   Earlier save");
        else if (Card.SavedUtcTicks > 0)
            Result += FString(TEXT("\n")) + FDateTime(Card.SavedUtcTicks).ToString(TEXT("%d/%m/%Y   %H:%M UTC"));
        if (!Card.Writable()) Result += FString(TEXT("\n")) + EBMProfiles::Problem(Card);
        return Result;
    };
    auto GuideToggle = [&]()
    {
        if (Bridge.SetGuide)
            Row(Button(bGuideVisible ? TEXT("Starter guide     On") : TEXT("Starter guide     Off"),
                       Page == EPage::Pause && Guide ? EAction::Journal : EAction::Guide), 6.f);
    };
    switch (Page)
    {
    case EPage::Title:
        CustomPage = MakeTitle(Focus, Tall);
        break;
    case EPage::Slots:
        Heading(TEXT("LOCAL SAVES    /    01 - 03"), TEXT("All adventures"));
        Paragraph(TEXT("Choose a save to continue or an empty space to begin."), Mist);
        for (const auto& Card : Cards)
        {
            const bool Allowed = Card.Readable() || Card.Empty();
            const FString Title = FString::Printf(TEXT("%d    %s"), Card.Number + 1,
                Card.Empty() ? TEXT("New game") : Card.Readable() ? TEXT("Continue") : TEXT("Unavailable"));
            const FString Detail = Card.Empty() ? TEXT("Empty slot") :
                                   Card.Readable() ? Card.DisplayName + TEXT(" / ") + Summary(Card) : EBMProfiles::Problem(Card);
            if (Allowed) Row(Button(Title, EAction::Slot, Card.Number, false, true, Detail), 8.f);
            else
            {
                Row(Label(Title, 16, Sun, true), 12.f);
                Paragraph(Detail, Mist, 3.f);
            }
        }
        Row(Button(TEXT("Back"), EAction::Back), 10.f);
        break;
    case EPage::Colours:
        Heading(FString::Printf(TEXT("NEW GAME    /    ADVENTURE %d"), NewSlot + 1), TEXT("Choose colours"));
        Paragraph(TEXT("Same hero, same powers. Your colours stay with this adventure."), Mist);
        for (int32 I = 0; I < EBMProfiles::Colours; I += 2)
        {
            const auto Pair = SNew(SHorizontalBox);
            for (int32 J = I; J < I + 2; ++J)
            {
                Pair->AddSlot().FillWidth(1.f).Padding(J == I ? 0.f : 4.f, 0.f, J == I ? 4.f : 0.f, 0.f)
                    [Button(FString::Printf(TEXT("%d    %s"), J + 1, ColourName(J)),
                            EAction::Colour, J, false, true, FString(), J)];
            }
            Row(Pair, 7.f);
        }
        Row(Label(FString::Printf(TEXT("Selected     %s"), ColourName(Selection)), 15, Ice, true), 10.f);
        {
            const auto NameRow = SNew(SHorizontalBox);
            NameRow->AddSlot().AutoWidth().Padding(0,0,8,0)[Button(TEXT("Player name"), EAction::EditName)];
            NameRow->AddSlot().FillWidth(1)[SAssignNew(NameField, SEditableTextBox)
                .Text(FText::FromString(DraftPlayerName))
                .HintText(FText::FromString(TEXT("Choose your name")))
                .OnTextChanged_Lambda([Weak, Epoch](const FText& Value)
                {
                    if (Weak.IsValid() && Weak->Generation == Epoch) Weak->DraftPlayerName = Value.ToString().Left(18);
                })];
            Row(NameRow, 8.f);
        }
        GuideToggle();
        Row(Button(TEXT("Start adventure"), EAction::Create, INDEX_NONE, true), 9.f);
        Row(Button(TEXT("Back"), EAction::Back), 6.f);
        break;
    case EPage::Pause:
        Heading(FString::Printf(TEXT("ADVENTURE %d    /    %s"), Active.Number + 1,
                                ColourName(Active.Colour)), TEXT("Paused"));
        if (!Active.Writable()) Paragraph(EBMProfiles::Problem(Active), Sun);
        else if (Active.bOlder) Paragraph(TEXT("Saving creates a separate copy. Your earlier save stays intact."), Ice);
        else if (Guide && Guide->Training.Dirty())
            Paragraph(TEXT("Your backpack practice has changed. Save before reloading."), Sun);
        else Paragraph(TEXT("Save while standing still. Reload at the tent."), Mist);
        Row(Button(TEXT("Resume"), EAction::Resume, INDEX_NONE, true), 12.f);
        if (Guide) Row(Button(TEXT("Backpack"), EAction::Backpack), 6.f);
        if (Active.Writable()) Row(Button(TEXT("Save progress"), EAction::Save), 6.f);
        Row(Button(TEXT("Reload at camp"), EAction::Reload), 6.f);
        GuideToggle();
        Row(Button(TEXT("How saves work"), EAction::Help), 6.f);
        Row(Button(TEXT("Main menu"), EAction::Return), 6.f);
#if PLATFORM_DESKTOP
        Row(Button(TEXT("Quit game"), EAction::Quit), 6.f);
#endif
        break;
    case EPage::Journal:
    {
        if (!Guide) return;
        using EBMWoodlandGuide::EHint;
        const auto& View = Guide->View;
        const EHint Hint = View.Goal.Hint;
        Heading(FString::Printf(TEXT("WOODLAND    /    %d OF %d"), View.Book.Completed(),
                                static_cast<int32>(EBMAdventure::Lesson::Count)), TEXT("Starter guide"));
        Row(Label(View.Title, 19, View.bComplete ? Mint : Sun, true), 14.f);
        Paragraph(View.Detail, Paper);
        if (!View.Status.IsEmpty()) Paragraph(View.Status, Ice);
        if (!View.Direction.IsEmpty()) Paragraph(FString(TEXT("Objective    ")) + View.Direction, Mist, 3.f);
        Row(Button(TEXT("Resume"), EAction::Resume, INDEX_NONE, true), 13.f);
        if (Hint == EHint::Equip && Bridge.ToggleAxe)
            Row(Button(View.bAxeEquipped ? TEXT("Put axe away and resume") : TEXT("Equip axe and resume"),
                       EAction::Practise, static_cast<int32>(Hint)), 6.f);
        else if (Hint == EHint::Heal)
            Row(Button(TEXT("Use bundle and resume"), EAction::Practise, static_cast<int32>(Hint)), 6.f);
        else if (Hint == EHint::Save && Active.Writable())
            Row(Button(TEXT("Save progress"), EAction::Save), 6.f);
        else if (Hint == EHint::Reload)
            Row(Button(TEXT("Reload at camp"), EAction::Reload), 6.f);
        if (!View.PackPrompt.IsEmpty()) Paragraph(View.PackPrompt, Sun, 7.f);
        Row(Button(FString::Printf(TEXT("Backpack practice     %d / %d"),
            Guide->Training.Completed(), EBMBackpack::DrillCount), EAction::Drills), 6.f);
        Row(Button(TEXT("Lessons and skills"), EAction::Checklist), 6.f);
        Row(Button(bGuideVisible ? TEXT("Show hints in play     On") : TEXT("Show hints in play     Off"),
                   EAction::Guide), 6.f);
        Row(Button(TEXT("Back"), EAction::Back), 6.f);
        break;
    }
    case EPage::Backpack:
        if (!Guide) return;
        CustomPage = MakeBackpack(Focus, Tall);
        break;
    case EPage::Drills:
    {
        if (!Guide) return;
        using namespace EBMBackpack;
        Heading(FString::Printf(TEXT("WOODLAND    /    %d OF %d"), Guide->Training.Completed(), DrillCount),
            TEXT("Backpack practice"));
        Paragraph(TEXT("Pick a lesson to open its tab. Try the action to complete it."), Mist);
        for (int32 I = 0; I < DrillCount; ++I)
        {
            const auto Drill = static_cast<EDrill>(I);
            const bool Done = Guide->Training.Has(Drill);
            const bool Next = Guide->View.Practice == Drill;
            const FString Name = FString(Done ? TEXT("Done    ") : Next ? TEXT("Next    ") : TEXT("")) + DrillName(Drill);
            Row(Button(Name, EAction::Backpack, static_cast<int32>(TabFor(Drill)), Next, true, DrillPrompt(Drill)), 7.f);
        }
        Paragraph(TEXT("Use Gear to equip your axe or heal. Use the shop to keep loose loot safe. Save from Pause."), Ice);
        Row(Button(TEXT("Back to guide"), EAction::Back), 8.f);
        break;
    }
    case EPage::Checklist:
    {
        if (!Guide) return;
        const auto& View = Guide->View;
        Heading(FString::Printf(TEXT("WOODLAND    /    %d OF %d"), View.Book.Completed(),
                                static_cast<int32>(EBMAdventure::Lesson::Count)), TEXT("Your progress"));
        for (int32 I = 0; I < static_cast<int32>(EBMAdventure::Lesson::Count); ++I)
        {
            const auto Step = static_cast<EBMAdventure::Lesson>(I);
            const bool Done = View.Book.Has(Step);
            const bool Next = View.Goal.Step == Step;
            const FLinearColor Tint = Done ? Mint : Next ? Sun : Mist;
            Row(SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 12.f, 0.f)
                    [Label(FString::Printf(TEXT("%02d"), I + 1), 13, Tint, true)]
                + SHorizontalBox::Slot().FillWidth(1.f)
                    [Label(EBMWoodlandGuide::LessonTitle(Step), 13, Paper, Next)]
                + SHorizontalBox::Slot().AutoWidth()
                    [Label(Done ? TEXT("Done") : Next ? TEXT("Next") : TEXT("Open"), 13, Tint, true)],
                I == 0 || I == 2 || I == 7 || I == 11 ? 9.f : 2.f);
        }
        Row(Label(TEXT("SKILL LEVELS"), 12, Ice, true), 14.f);
        for (int32 I = 0; I < EBMProgression::SkillCount; I += 2)
        {
            const auto Pair = SNew(SHorizontalBox);
            for (int32 J = I; J < I + 2; ++J)
            {
                const auto Skill = EBMAdventure::Progress(Hero->XP.IsValidIndex(J) ? Hero->XP[J] : 0);
                const float Fraction = static_cast<float>(double(Skill.Current) / double(Skill.Span));
                const float BarWidth = (Width - 82.f) * .5f;
                Pair->AddSlot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f)
                    [SNew(SVerticalBox)
                     + SVerticalBox::Slot().AutoHeight()
                        [Label(FString::Printf(TEXT("%s   %d"), EBMBackpack::SkillName(J), Skill.Level), 12, Paper)]
                     + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 3.f, 0.f, 0.f)
                        [SNew(SBox).WidthOverride(BarWidth).HeightOverride(4.f)
                         [SNew(SOverlay)
                          + SOverlay::Slot()[SNew(SBorder).Padding(0.f).BorderImage(Round()).BorderBackgroundColor(Hover)]
                          + SOverlay::Slot().HAlign(HAlign_Left)
                            [SNew(SBox).WidthOverride(BarWidth * Fraction)
                             [SNew(SBorder).Padding(0.f).BorderImage(Round()).BorderBackgroundColor(Mint)]]]]];
            }
            Row(Pair, 5.f);
        }
        Row(Button(TEXT("Inspect skill rewards"), EAction::Backpack, static_cast<int32>(EBMBackpack::ETab::Skills)), 10.f);
        Row(Button(TEXT("Back to guide"), EAction::Back, INDEX_NONE, true), 7.f);
        break;
    }
    case EPage::Help:
        Heading(TEXT("FIELD GUIDE    /    PROGRESS"), TEXT("How saves work"));
        Row(Label(TEXT("1    Choose an adventure"), 16, Paper, true), 18.f);
        Paragraph(TEXT("Each adventure has its own colours and progress. Starting a game makes the first save."), Mist);
        Row(Label(TEXT("2    Pause to save"), 16, Paper, true), 16.f);
        Paragraph(TEXT("Finish your action and stand still away from enemies. Use Pause, Escape or Start and choose Save progress. Wait for confirmation."), Mist);
        Row(Label(TEXT("3    Return to camp"), 16, Paper, true), 16.f);
        Paragraph(TEXT("Continue at the tent with your last saved pack, skills and money. Unsecured loot is still at risk. Your exact position is not saved."), Mist);
        Row(Button(TEXT("Back"), EAction::Back, INDEX_NONE, true), 16.f);
        break;
    case EPage::Reload:
    case EPage::Return:
    case EPage::Quit:
    {
        const bool Quit = Page == EPage::Quit;
        const bool Reload = Page == EPage::Reload;
        Heading(TEXT("CONFIRM"), Quit ? TEXT("Quit game?") : Reload ? TEXT("Reload progress?") : TEXT("Main menu?"));
        if (Active.Readable())
        {
            Paragraph(Summary(Active), Paper, 16.f);
            Paragraph(Reload ? TEXT("Stand at the campsite to reload. Your unsaved progress will be lost.") :
                               TEXT("Leaving without saving loses your latest progress."), Sun);
        }
        else Paragraph(TEXT("Leave Elastic Band Man? Your saved adventures will stay here."), Mist);
        Row(Button(TEXT("Cancel"), EAction::Back, INDEX_NONE, true), 16.f);
        if (!Reload && Active.Readable() && Active.Writable())
            Row(Button(Quit ? TEXT("Save and quit") : TEXT("Save and return to menu"), EAction::SaveAndLeave), 7.f);
        const TCHAR* LeaveLabel = !Active.Readable() ? TEXT("Quit game") :
            Quit ? TEXT("Quit without saving") : Reload ? TEXT("Reload last save") : TEXT("Return without saving");
        Row(Button(LeaveLabel, EAction::Accept), 7.f);
        break;
    }
    default: return;
    }
    TSharedPtr<SWidget> Body = CustomPage;
    if (!CustomPage)
    {
        if (!Message.IsEmpty()) Paragraph(Message, Message.StartsWith(TEXT("Saved to")) ? Mint : Sun, 12.f);
        if (!Tall) Row(Label(TEXT("Arrows / D-pad   Move       Enter / A   Select       Esc / B   Back"), 11, Mist), 15.f);
        Body = SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(Midnight).Padding(16.f)
            [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
               [SNew(SBox).WidthOverride(Width)
                   [SNew(SBorder).BorderImage(Round()).BorderBackgroundColor(Panel)
                      .Padding(24.f)[Stack]]]];
    }
    const auto Surface = SNew(SMenuSurface)
        .DefaultFocus(TWeakPtr<SButton>(Focus))
        .PointerRows(CustomPage ? Choices : TArray<TWeakPtr<SButton>>{})
        .Keys([Weak, Epoch](const FKeyEvent& Event)
        {
            return Weak.IsValid() && Weak->Generation == Epoch && Weak->Shortcut(Event);
        })
        [Body.ToSharedRef()];
    Layer->SetContent(Surface);
    FInputModeUIOnly UI;
    UI.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    if (Focus) UI.SetWidgetToFocus(Focus);
    else UI.SetWidgetToFocus(Surface);
    Local->SetInputMode(UI);
}
