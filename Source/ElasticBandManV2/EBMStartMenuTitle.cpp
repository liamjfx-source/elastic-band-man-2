#include "EBMStartMenu.h"

#include "Brushes/SlateNoResource.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace EBMElasticAction
{
constexpr int32 ArtWidth = 1672;
constexpr int32 ArtHeight = 941;
constexpr float MenuWidth = 416.f;

const FLinearColor Blue = FLinearColor::FromSRGBColor(FColor(0, 30, 174));
const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(4, 9, 54));
const FLinearColor Yellow = FLinearColor::FromSRGBColor(FColor(255, 229, 18));
const FLinearColor White = FLinearColor::White;
const FLinearColor Muted = FLinearColor::FromSRGBColor(FColor(168, 189, 239));

// Loaded only for the opt-in menu. The component caches one title texture
// while browsing saves and colours. The image also owns it until Slate detaches.
struct FArtwork
{
    TStrongObjectPtr<UTexture2D> Texture;
    FSlateBrush Brush;

    FArtwork()
    {
        const FString File = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("EBMMenu/ElasticAction.png"));
        UTexture2D* Loaded = FPaths::FileExists(File) ? FImageUtils::ImportFileAsTexture2D(File) : nullptr;
        if (!IsValid(Loaded) || Loaded->GetSizeX() != ArtWidth || Loaded->GetSizeY() != ArtHeight)
        {
            UE_LOG(LogTemp, Warning, TEXT("Elastic action title art missing or incompatible. Using the text title."));
            return;
        }
        Texture.Reset(Loaded);
        Brush.SetResourceObject(Loaded);
        Brush.ImageSize = FVector2f(ArtWidth, ArtHeight);
        Brush.DrawAs = ESlateBrushDrawType::Image;
    }
};

static TSharedRef<STextBlock> TitleLabel(const FString& Copy, int32 Size, FLinearColor Colour)
{
    return SNew(STextBlock).Text(FText::FromString(Copy)).ColorAndOpacity(Colour)
        .Font(FCoreStyle::GetDefaultFontStyle("Bold", Size));
}

static TSharedRef<SWidget> Fit(const TSharedRef<SWidget>& Child)
{
    return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
        .HAlign(HAlign_Left).VAlign(VAlign_Center)[Child];
}

static const FSlateBrush* Pill()
{
    static const FSlateRoundedBoxBrush Shape(White, 15.f);
    return &Shape;
}

// Vector marks avoid a dependency on controller, tent or arrow font glyphs.
class SMark final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SMark) : _Tent(false) {}
        SLATE_ARGUMENT(bool, Tent)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        if (Args._Tent)
        {
            Lines = { {2, 31}, {22, 3}, {42, 31}, {2, 31} };
            Detail = { {18, 31}, {22, 20}, {26, 31} };
            Tint = White;
        }
        else
        {
            Lines = { {7, 4}, {27, 17}, {7, 30}, {7, 4} };
            Detail = { {11, 11}, {11, 23}, {19, 17}, {11, 14} };
            Tint = Ink;
        }
        bTent = Args._Tent;
    }

    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(bTent ? 44.f : 32.f, 34.f); }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
                          FSlateWindowElementList& List, int32 LayerId, const FWidgetStyle&, bool) const override
    {
        const auto Draw = [&](const TArray<FVector2f>& Points)
        {
            FSlateDrawElement::MakeLines(List, LayerId, Geometry.ToPaintGeometry(), Points,
                ESlateDrawEffect::None, Tint, true, bTent ? 3.f : 6.f);
        };
        Draw(Lines);
        Draw(Detail);
        return LayerId;
    }
private:
    TArray<FVector2f> Lines, Detail;
    FLinearColor Tint;
    bool bTent = false;
};

static TSharedRef<SWidget> Location()
{
    return SNew(SBorder).BorderImage(Pill()).BorderBackgroundColor(White).Padding(3.f)
        [SNew(SBorder).BorderImage(Pill()).BorderBackgroundColor(Ink).Padding(FMargin(18.f, 6.f))
         [SNew(SHorizontalBox)
          + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
            [SNew(SMark).Tent(true)]
          + SHorizontalBox::Slot().FillWidth(1.f)
            [Fit(TitleLabel(TEXT("WOODLAND   /   BASE CAMP"), 20, White))]]];
}

#if PLATFORM_DESKTOP
static TSharedRef<SWidget> PadLegend()
{
    static const FSlateRoundedBoxBrush Circle(White, 23.f);
    auto Icon = [](const TCHAR* Letter, FColor Colour)
    {
        return SNew(SBox).WidthOverride(43.f).HeightOverride(43.f)
            [SNew(SBorder).BorderImage(&Circle).BorderBackgroundColor(White).Padding(3.f)
             [SNew(SBorder).BorderImage(&Circle).BorderBackgroundColor(FLinearColor::FromSRGBColor(Colour))
              .Padding(0.f).HAlign(HAlign_Center).VAlign(VAlign_Center)[TitleLabel(Letter, 20, White)]]];
    };
    return SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Icon(TEXT("A"), FColor(0, 128, 50))]
        + SHorizontalBox::Slot().AutoWidth().Padding(12.f, 0.f, 32.f, 0.f).VAlign(VAlign_Center)
          [TitleLabel(TEXT("Select"), 22, White)]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Icon(TEXT("B"), FColor(209, 12, 27))]
        + SHorizontalBox::Slot().AutoWidth().Padding(12.f, 0.f, 0.f, 0.f).VAlign(VAlign_Center)
          [TitleLabel(TEXT("Back"), 22, White)];
}

#endif

static TSharedRef<SButton> Choice(const TCHAR* Name, bool Available, FOnClicked Click)
{
    static const FButtonStyle Flat = []()
    {
        FButtonStyle Result;
        Result.SetNormal(FSlateNoResource()).SetHovered(FSlateNoResource())
              .SetPressed(FSlateNoResource()).SetDisabled(FSlateNoResource())
              .SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f, 2.f, 0.f, 0.f));
        return Result;
    }();
    const auto Button = SNew(SButton).ButtonStyle(&Flat).ContentPadding(0.f)
        .HAlign(HAlign_Fill).VAlign(VAlign_Fill).IsEnabled(Available).IsFocusable(Available)
        .OnClicked(Click);
    const TWeakPtr<SButton> Observer = Button;
    const auto Selected = [Observer]()
    {
        const auto Key = Observer.Pin();
        return Key && Key->IsEnabled() && (Key->HasAnyUserFocus().IsSet() || Key->IsPressed());
    };
    Button->SetContent(
        SNew(SBorder).BorderImage(Pill()).Padding(FMargin(24.f, 0.f, 16.f, 0.f))
        .BorderBackgroundColor_Lambda([Selected]() { return FSlateColor(Selected() ? Yellow : FLinearColor::Transparent); })
        [SNew(SHorizontalBox)
         + SHorizontalBox::Slot().FillWidth(1.f)
           [Fit(SNew(STextBlock).Text(FText::FromString(Name))
                .Font(FCoreStyle::GetDefaultFontStyle("BoldItalic", 34))
                .ColorAndOpacity_Lambda([Selected, Available]()
                {
                    return FSlateColor(!Available ? Muted : Selected() ? Ink : White);
                }))]
         + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f, 0.f, 0.f)
           [SNew(SMark).Visibility_Lambda([Selected]()
            {
                return Selected() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
            })]]);
    return Button;
}

// One set of live buttons in both orientations. Changing aspect during a
// pause resizes the design surface without throwing away Slate focus.
class STitleLayout final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(STitleLayout) : _Portrait(false) {}
        SLATE_ARGUMENT(bool, Portrait)
        SLATE_ARGUMENT(TSharedPtr<FArtwork>, Art)
        SLATE_DEFAULT_SLOT(FArguments, Content)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        const auto Art = Args._Art;
        TSharedPtr<SWidget> Backdrop;
        if (Art && Art->Texture.IsValid())
        {
            Backdrop = SNew(SImage).Image_Lambda([Art]() -> const FSlateBrush* { return &Art->Brush; });
        }
        else
        {
            // Leave the title and every control legible if the art was omitted.
            Backdrop = SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                [SNew(SBox).WidthOverride(ArtWidth).HeightOverride(ArtHeight)
                 .HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(42.f)
                 [SNew(SVerticalBox)
                  + SVerticalBox::Slot().AutoHeight()[TitleLabel(TEXT("ELASTIC"), 78, White)]
                  + SVerticalBox::Slot().AutoHeight()[TitleLabel(TEXT("BAND MAN"), 78, Yellow)]]];
        }
        ChildSlot
        [
            SNew(SBorder).Padding(0.f).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Ink)
            [SNew(SSafeZone)
             [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
               [SAssignNew(Board, SBox)
                [SNew(SBorder).Padding(0.f).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Blue)
                 [SNew(SOverlay)
                  + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
                    [SAssignNew(Scene, SBox).Visibility(EVisibility::HitTestInvisible)[Backdrop.ToSharedRef()]]
                  + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
                    [SAssignNew(Actions, SBox)[Args._Content.Widget]]
                  + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
                    [SAssignNew(Badge, SBox).Visibility(EVisibility::HitTestInvisible)
                     [SNew(SBox).WidthOverride(426.f).HeightOverride(56.f)[Location()]]]
                 ]]]
            ]]
        ];
        ArrangeTitle(Args._Portrait);
    }

    virtual void Tick(const FGeometry& Geometry, const double Now, const float Dt) override
    {
        SCompoundWidget::Tick(Geometry, Now, Dt);
        const FVector2D Size = Geometry.GetLocalSize();
        if (Size.X > 0 && Size.Y > 0 && (Size.X < Size.Y) != bPortrait) ArrangeTitle(!bPortrait);
    }

private:
    TSharedPtr<SBox> Board, Scene, Actions, Badge;
    bool bPortrait = false;

    void ArrangeTitle(bool Portrait)
    {
        bPortrait = Portrait;
        const float Width = Portrait ? 470.f : static_cast<float>(ArtWidth);
        Board->SetWidthOverride(Width);
        Board->SetHeightOverride(Portrait ? 908.f : static_cast<float>(ArtHeight));
        Scene->SetWidthOverride(Width);
        Scene->SetHeightOverride(Width * ArtHeight / ArtWidth);
        Actions->SetPadding(Portrait ? FMargin(27.f, 279.f, 0.f, 0.f) : FMargin(22.f, 350.f, 0.f, 0.f));
        Badge->SetPadding(Portrait ? FMargin(22.f, 837.f, 0.f, 0.f) : FMargin(1220.f, 844.f, 0.f, 0.f));
    }
};
}

TSharedRef<SWidget> UEBMStartMenu::MakeTitle(TSharedPtr<SButton>& Focus, bool bPortrait)
{
    using namespace EBMElasticAction;
    const TWeakObjectPtr<UEBMStartMenu> Weak(this);
    const uint32 Epoch = Generation;
    const int32 Recent = Latest();
    const int32 EmptySlot = FirstFree();
    const auto Options = SNew(SVerticalBox);
    // The four touch rows fill the same space as the five desktop rows.
    constexpr float RowHeight = PLATFORM_DESKTOP ? 63.f : 79.25f;
    auto Add = [&](const TCHAR* Name, EAction Action, bool Available = true)
    {
        const auto Button = Choice(Name, Available, FOnClicked::CreateLambda([Weak, Epoch, Action]()
        {
            if (Weak.IsValid() && Weak->Generation == Epoch) Weak->Handle(Action);
            return FReply::Handled();
        }));
        Choices.Add(Button);
        if (Available && !Focus) Focus = Button;
        Options->AddSlot().AutoHeight().Padding(0.f, 1.f)[SNew(SBox).HeightOverride(RowHeight)[Button]];
    };
    Add(TEXT("Continue"), EAction::Continue, Recent != INDEX_NONE);
    Add(TEXT("New game"), EAction::NewGame, EmptySlot != INDEX_NONE);
    Add(TEXT("All adventures"), EAction::Slots);
    Add(TEXT("How saves work"), EAction::Help);
#if PLATFORM_DESKTOP
    Add(TEXT("Quit game"), EAction::Quit);
#endif

    const auto Details = SNew(SVerticalBox);
    auto Line = [&](const FString& Text, int32 Size, FLinearColor Tint)
    {
        Details->AddSlot().AutoHeight()[Fit(TitleLabel(Text, Size, Tint))];
    };
    if (Recent != INDEX_NONE)
    {
        const auto& Card = Cards[Recent];
        Line(FString::Printf(TEXT("Adventure %d   /   %s"), Recent + 1, ColourName(Card.Colour)), 22, White);
        Line(FString::Printf(TEXT("Total level %d   /   £%d"), Card.TotalLevel, Card.Pounds), 22, White);
        if (!Card.Writable()) Line(EBMProfiles::Problem(Card), 16, Yellow);
        else if (Card.bOlder) Line(TEXT("Earlier save"), 16, Yellow);
        if (EmptySlot == INDEX_NONE) Line(TEXT("No empty slots"), 16, Yellow);
    }
    else if (EmptySlot != INDEX_NONE)
    {
        Line(FString::Printf(TEXT("Adventure %d   /   New game"), EmptySlot + 1), 21, White);
        Line(TEXT("Choose your colours to begin."), 17, White);
    }
    else
    {
        Line(TEXT("No available slots"), 22, Yellow);
        Line(TEXT("Check All adventures for details."), 17, White);
    }
    if (!Message.IsEmpty())
    {
        const auto Warning = TitleLabel(Message, 17, Yellow);
        Warning->SetWrapTextAt(MenuWidth - 38.f);
        Details->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[Warning];
    }

    const auto Hints = SNew(SOverlay);
#if PLATFORM_DESKTOP
    Hints->AddSlot().VAlign(VAlign_Center)
        [SNew(SBox).Visibility_Lambda([Weak]()
         {
             return Weak.IsValid() && Weak->bTitlePadHints ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
         })[Fit(PadLegend())]];
    Hints->AddSlot().VAlign(VAlign_Center)
        [SNew(SBox).Visibility_Lambda([Weak]()
         {
             return Weak.IsValid() && !Weak->bTitlePadHints ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
         })[Fit(TitleLabel(TEXT("Enter   Select      Esc   Back"), 19, White))]];
#else
    Hints->AddSlot().VAlign(VAlign_Center)[Fit(TitleLabel(TEXT("Tap a choice to select"), 19, White))];
#endif
    if (!TitleArt) TitleArt = MakeShared<FArtwork>();
    return SNew(STitleLayout).Portrait(bPortrait).Art(TitleArt)
        [SNew(SBox).WidthOverride(MenuWidth)
         [SNew(SVerticalBox)
          + SVerticalBox::Slot().AutoHeight()[Options]
          + SVerticalBox::Slot().AutoHeight().Padding(19.f, 18.f, 0.f, 7.f)
            [SNew(SBox).HeightOverride(3.f)
             [SNew(SBorder).Padding(0.f).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(White)]]
          + SVerticalBox::Slot().AutoHeight().Padding(23.f, 0.f, 12.f, 0.f)
            [SNew(SBox).HeightOverride(136.f).VAlign(VAlign_Top)[Fit(Details)]]
          + SVerticalBox::Slot().AutoHeight().Padding(19.f, 6.f, 72.f, 0.f)
            [SNew(SBox).HeightOverride(48.f)[Hints]]]];
}
