#include "EBMWoodlandGuide.h"

#include "EBMWorld.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace EBMWoodlandGuide
{
namespace
{
const FLinearColor Ink(.005f, .017f, .039f, .955f);
const FLinearColor Neutral(.082f, .157f, .211f);
const FLinearColor Cream(.94f, .975f, 1.f);
const FLinearColor Cyan(.22f, .845f, 1.f);
const FLinearColor Lemon(1.f, .736f, .13f);
const FLinearColor Mint(.42f, .995f, .70f);

const FSlateBrush* GuideBrush()
{
    static const FSlateRoundedBoxBrush Brush(FLinearColor::White, 11.f);
    return &Brush;
}

struct FPanelBounds
{
    float Right = 0.f;
    float Top = 0.f;
    float Bottom = 0.f;
};

// Project just one actor every frame, independently of the 8 Hz lesson card.
// This layer has no collision, input handling, world actors or travel actions.
class SBearing final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SBearing) {}
        SLATE_ARGUMENT(TSharedPtr<FPanelBounds>, Bounds)
        SLATE_ARGUMENT(TSharedPtr<FRuntime>, Data)
        SLATE_ARGUMENT(TWeakObjectPtr<AEBMController>, Controller)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        Data = Args._Data;
        Controller = Args._Controller;
        Bounds = Args._Bounds;
        ForceVolatile(true);
    }

    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
                          FSlateWindowElementList& List, int32 LayerId,
                          const FWidgetStyle&, bool) const override
    {
        auto* PC = Controller.Get();
        const auto* Actor = Data ? Data->View.Destination.Get() : nullptr;
        if (!PC || !Actor || !Data->View.bVisible || Actor->GetWorld() != PC->GetWorld()) return LayerId;
        const APawn* Pawn = PC->GetPawn();
        if (!Pawn) return LayerId;
        if (const auto* Node = Cast<AEBMNode>(Actor); Node && Node->bDepleted) return LayerId;
        const FVector2D Size = Geometry.GetLocalSize();
        const float W = static_cast<float>(Size.X), H = static_cast<float>(Size.Y);
        int32 PixelsX = 0, PixelsY = 0;
        PC->GetViewportSize(PixelsX, PixelsY);
        if (W < 168 || H < 160 || PixelsX <= 0 || PixelsY <= 0) return LayerId;
        const float Rise = Data->View.Goal.Destination == EDestination::Experiment ? 135.f : 83.f;
        const FVector Destination = Actor->GetActorLocation();
        FVector2D Screen;
        const bool InFront = PC->ProjectWorldLocationToScreen(Destination + FVector(0, 0, Rise), Screen, true);
        const FVector2f Centre(W * .5f, H * .5f);
        const FVector2f Projected = InFront ?
            FVector2f(static_cast<float>(Screen.X / PixelsX) * W, static_cast<float>(Screen.Y / PixelsY) * H)
            : Centre;
        // Keep the bearing away from the atlas, thumb controls and bottom bar.
        const float HalfW = W * .415f, HalfH = H * .265f;
        bool OnScreen = InFront && FMath::Abs(Projected.X - Centre.X) <= HalfW &&
            FMath::Abs(Projected.Y - Centre.Y) <= HalfH;
        FVector2f Pin = Projected;
        FVector2f Direction(0.f, 1.f);
        if (!OnScreen)
        {
            if (InFront) Direction = (Projected - Centre).GetSafeNormal();
            else
            {
                FVector Camera;
                FRotator Orientation;
                PC->GetPlayerViewPoint(Camera, Orientation);
                const FRotator Yaw(0., Orientation.Yaw, 0.);
                const FVector Local = Yaw.UnrotateVector(Destination - Pawn->GetActorLocation());
                Direction = FVector2f(static_cast<float>(Local.Y), static_cast<float>(-Local.X)).GetSafeNormal();
                if (Direction.IsNearlyZero()) Direction = FVector2f(0.f, 1.f);
            }
            const float Factor = FMath::Max(FMath::Abs(Direction.X) / HalfW, FMath::Abs(Direction.Y) / HalfH);
            Pin = Centre + Direction / FMath::Max(Factor, .00001f);
        }

        // A marker hidden by its own card is as unhelpful as an off-screen
        // marker. Put a pointer just outside the card, including in portrait.
        const FVector2f OriginalPin = Pin;
        if (Bounds && Pin.X < Bounds->Right + 18.f &&
            Pin.Y > Bounds->Top - 18.f && Pin.Y < Bounds->Bottom + 18.f)
        {
            if (Bounds->Right + 30.f < W * .72f)
                Pin.X = Bounds->Right + 26.f;
            else Pin.Y = FMath::Min(H - 26.f, Bounds->Bottom + 26.f);
        }
        if (Pin.X > W * .75f && Pin.Y < H * .36f) Pin.Y = H * .36f;
        if (!Pin.Equals(OriginalPin, .5f))
        {
            const FVector2f Aim = InFront ? Projected : OriginalPin + Direction * W;
            Direction = (Aim - Pin).GetSafeNormal();
            if (Direction.IsNearlyZero()) Direction = FVector2f(0.f, -1.f);
            OnScreen = false;
        }
        const FVector2f Side(-Direction.Y, Direction.X);
        const FLinearColor Tint = Data->View.bInReach && Data->View.bClear ? Mint : Lemon;
        const auto Stroke = [&](int32 Offset, const TArray<FVector2f>& Points, const FLinearColor& Colour, float Thickness)
        {
            FSlateDrawElement::MakeLines(List, LayerId + Offset, Geometry.ToPaintGeometry(),
                Points, ESlateDrawEffect::None, Colour, true, Thickness);
        };
        // A closed diamond locates the object. An open double chevron is a
        // bearing only. Both silhouettes stay legible on snow and dark foliage.
        TArray<FVector2f> Shape;
        if (OnScreen)
        {
            Shape = {Pin + Direction * 15.f, Pin - Side * 11.f, Pin - Direction * 15.f,
                     Pin + Side * 11.f, Pin + Direction * 15.f};
        }
        else
        {
            Shape = {Pin - Direction * 6.f - Side * 11.f, Pin + Direction * 5.f,
                     Pin - Direction * 6.f + Side * 11.f};
        }
        Stroke(0, Shape, Ink, 8.f);
        Stroke(1, Shape, Tint, 4.f);
        if (OnScreen)
        {
            const TArray<FVector2f> Dot{Pin - Direction * 3.f, Pin + Direction * 3.f};
            Stroke(2, Dot, Ink, 9.f);
            Stroke(3, Dot, Cream, 4.f);
        }
        else
        {
            for (auto& Point : Shape) Point -= Direction * 10.f;
            Stroke(2, Shape, Ink, 7.f);
            Stroke(3, Shape, Cyan, 3.f);
        }
        return LayerId + 3;
    }
private:
    TSharedPtr<FPanelBounds> Bounds;
    TSharedPtr<FRuntime> Data;
    TWeakObjectPtr<AEBMController> Controller;
};

class SGuideTracker final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SGuideTracker) {}
        SLATE_ARGUMENT(TSharedPtr<FRuntime>, Data)
        SLATE_ARGUMENT(TWeakObjectPtr<AEBMController>, Controller)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        Data = Args._Data;
        Controller = Args._Controller;
        Bounds = MakeShared<FPanelBounds>();
        auto Text = [](int32 Size, FLinearColor Tint, bool Strong = false)
        {
            return SNew(STextBlock).ColorAndOpacity(Tint)
                .Font(FCoreStyle::GetDefaultFontStyle(Strong ? "Bold" : "Regular", Size));
        };
        Counter = Text(11, Cyan, true);
        Distance = Text(11, Lemon, true);
        Goal = Text(16, Cream, true);
        Hint = Text(12, Cream);
        Status = Text(11, Cyan, true);
        Reward = Text(11, Mint, true);
        Coach = Text(11, Lemon, true);
        Pin = Text(12, Cyan, true);
        Steps = SNew(SHorizontalBox);
        for (int32 I = 0; I < static_cast<int32>(Lesson::Count); ++I)
        {
            const auto Bar = SNew(SBorder).Padding(0.f).BorderImage(GuideBrush());
            Cells.Add(Bar);
            Steps->AddSlot().FillWidth(1.f).Padding(1.f, 0.f)[SNew(SBox).HeightOverride(4.f)[Bar]];
        }
        ChildSlot
        [
            SNew(SOverlay)
            + SOverlay::Slot()[SNew(SBearing).Bounds(Bounds).Data(Data).Controller(Controller)]
            + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(12.f, 0.f)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()[SAssignNew(Offset, SBox).HeightOverride(158.f)]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SAssignNew(Panel, SBox).WidthOverride(338.f)
                    [
                        SNew(SBorder).BorderImage(GuideBrush()).BorderBackgroundColor(Ink).Padding(14.f, 11.f)
                        [
                            SNew(SVerticalBox)
                            + SVerticalBox::Slot().AutoHeight()
                            [
                                SNew(SHorizontalBox)
                                + SHorizontalBox::Slot().FillWidth(1.f)[Counter.ToSharedRef()]
                                + SHorizontalBox::Slot().AutoWidth()[Distance.ToSharedRef()]
                            ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0.f, 7.f, 0.f, 7.f)[Steps.ToSharedRef()]
                            + SVerticalBox::Slot().AutoHeight()[Goal.ToSharedRef()]
                            + SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f)[Hint.ToSharedRef()]
                            + SVerticalBox::Slot().AutoHeight()[Status.ToSharedRef()]
                            + SVerticalBox::Slot().AutoHeight()[Reward.ToSharedRef()]
                            + SVerticalBox::Slot().AutoHeight()[Pin.ToSharedRef()]
                            + SVerticalBox::Slot().AutoHeight()[Coach.ToSharedRef()]
                        ]
                    ]
                ]
            ]
        ];
        Sync();
    }

    virtual void Tick(const FGeometry& Geometry, const double Now, const float Dt) override
    {
        SCompoundWidget::Tick(Geometry, Now, Dt);
        const FVector2D Size = Geometry.GetLocalSize();
        if (!Size.Equals(PreviousSize, 1.) && Size.X > 90 && Size.Y > 90)
        {
            PreviousSize = Size;
            const bool Tall = Size.X < Size.Y;
            const float W = static_cast<float>(Size.X);
            const float H = static_cast<float>(Size.Y);
            const float Width = FMath::Min(W - 24.f, Tall ? 352.f : FMath::Clamp(W * .28f, 274.f, 392.f));
            Bounds->Right = Width + 12.f;
            Bounds->Top = FMath::Min(H * .36f, Tall ? FMath::Clamp(H * .215f, 150.f, 232.f) :
                FMath::Clamp(H * .225f, 143.f, 192.f));
            Offset->SetHeightOverride(Bounds->Top);
            Panel->SetWidthOverride(Width);
            for (const auto& Field : {Hint, Goal, Status, Reward, Coach, Pin}) Field->SetWrapTextAt(Width - 30.f);
        }
        Bounds->Bottom = Bounds->Top + static_cast<float>(Panel->GetDesiredSize().Y);
        if (Data && Data->View.Revision != Seen) Sync();
    }
private:
    void Sync()
    {
        if (!Data) return;
        const auto& View = Data->View;
        Seen = View.Revision;
        const auto Update = [](const TSharedPtr<STextBlock>& Field, const FString& Text)
        {
            if (Field->GetText().ToString() != Text) Field->SetText(FText::FromString(Text));
            Field->SetVisibility(Text.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
        };
        Update(Pin, View.PinLine);
        Steps->SetVisibility(View.bVisible ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
        if (!View.bVisible)
        {
            for (const auto& Field : {Counter, Distance, Goal, Hint, Status, Reward, Coach}) Update(Field, FString());
            return;
        }
        Update(Counter, FString::Printf(TEXT("WOODLAND    %d / %d"), View.Book.Completed(), Cells.Num()));
        Update(Distance, View.Direction);
        Update(Goal, View.Title);
        Update(Hint, View.Instruction);
        Update(Status, View.Status);
        Update(Reward, !View.LevelUp.IsEmpty() ? View.LevelUp :
            View.Milestone.IsEmpty() ? FString() : FString(TEXT("Done    ")) + View.Milestone);
        Update(Coach, View.PackPrompt);
        for (int32 I = 0; I < Cells.Num(); ++I)
        {
            const auto Step = static_cast<Lesson>(I);
            Cells[I]->SetBorderBackgroundColor(Step == View.Goal.Step ? Lemon : View.Book.Has(Step) ? Mint : Neutral);
        }
    }

    TSharedPtr<FRuntime> Data;
    TWeakObjectPtr<AEBMController> Controller;
    TSharedPtr<FPanelBounds> Bounds;
    TSharedPtr<SBox> Offset, Panel;
    TSharedPtr<STextBlock> Counter, Distance, Goal, Hint, Status, Reward, Coach, Pin;
    TSharedPtr<SHorizontalBox> Steps;
    TArray<TSharedPtr<SBorder>> Cells;
    FVector2D PreviousSize = FVector2D::ZeroVector;
    uint32 Seen = 0;
};
}

TSharedRef<SWidget> MakeTracker(TSharedRef<FRuntime> Guide, AEBMController& Controller)
{
    return SNew(SGuideTracker).Data(Guide).Controller(TWeakObjectPtr<AEBMController>(&Controller))
        .Visibility_Lambda([Guide]()
        {
            return (Guide->View.bVisible || Guide->View.bTracking) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
        });
}
}
