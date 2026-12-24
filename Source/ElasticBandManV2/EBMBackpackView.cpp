#include "EBMStartMenu.h"

#include "EBMBackpack.h"
#include "EBMWoodlandGuide.h"
#include "EBMWorld.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace EBMBackpack
{
namespace
{
const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(5, 12, 54));
const FLinearColor Cobalt = FLinearColor::FromSRGBColor(FColor(12, 55, 201));
const FLinearColor Tile = FLinearColor::FromSRGBColor(FColor(23, 42, 104));
const FLinearColor Gold = FLinearColor::FromSRGBColor(FColor(255, 229, 18));
const FLinearColor Coral = FLinearColor::FromSRGBColor(FColor(255, 79, 68));
const FLinearColor Frost = FLinearColor::FromSRGBColor(FColor(207, 226, 255));
const FLinearColor Mint = FLinearColor::FromSRGBColor(FColor(92, 255, 206));
const FLinearColor Snow = FLinearColor::White;

enum class ESymbol : uint8 { None, Pack, Log, Timber, Rock, Scrap, Axe, Heal, Bolt, Shield, Hammer, House, Loot };

ESymbol ItemIcon(const FString& Key)
{
    if (Key == TEXT("Logs")) return ESymbol::Log;
    if (Key == TEXT("Timber")) return ESymbol::Timber;
    if (Key == TEXT("Stone")) return ESymbol::Rock;
    if (Key == TEXT("Scrap metal")) return ESymbol::Scrap;
    if (Key == TEXT("Basic axe")) return ESymbol::Axe;
    if (Key == TEXT("Healing bundle")) return ESymbol::Heal;
    return ESymbol::Pack;
}

const TCHAR* ItemUse(const FString& Key)
{
    if (Key == TEXT("Logs")) return TEXT("Take these to the sawmill. Each log becomes two timber.");
    if (Key == TEXT("Timber")) return TEXT("Bring two timber and three scrap metal to the bench for an axe.");
    if (Key == TEXT("Stone")) return TEXT("Collected from rocks. Gathering earns XP. The starter axe needs no stone.");
    if (Key == TEXT("Scrap metal")) return TEXT("Three pieces make the axe head. Collect scrap to train Salvaging.");
    if (Key == TEXT("Basic axe")) return TEXT("Equip it in Gear to gather logs faster. It stays in your pack.");
    if (Key == TEXT("Healing bundle")) return TEXT("A secured bundle. Heal in Gear when you are hurt. Loose bundles go first.");
    if (Key == TEXT("Rental ski kit")) return TEXT("Hired skis, boots and poles. Your refundable deposit remains held until you return the kit.");
    if (Key == TEXT("Owned ski kit")) return TEXT("Your purchased skis, boots and poles. They stay in this adventure\'s inventory.");
    return TEXT("Extra item. The Woodland save cannot store this item yet.");
}

// Original 36-unit line icons. Every one is paired with a text label.
class SStackMark final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SStackMark) : _Symbol(ESymbol::Pack) {}
        SLATE_ARGUMENT(ESymbol, Symbol)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        switch (Args._Symbol)
        {
        case ESymbol::Log:
            Paths = {{{5,16},{21,5},{28,6},{33,12},{32,19},{16,30},{8,30},{3,24},{5,16}},
                     {{5,16},{13,15},{18,20},{16,30}},{{9,21},{12,20},{13,24},{9,25},{9,21}},
                     {{18,14},{26,9}}};
            break;
        case ESymbol::Timber:
            Paths = {{{3,10},{32,5},{33,14},{4,19},{3,10}},{{4,23},{32,18},{33,27},{5,32},{4,23}},
                     {{10,13},{20,11}},{{17,25},{25,24}}};
            break;
        case ESymbol::Rock:
            Paths = {{{3,24},{8,11},{21,4},{30,11},{34,24},{26,31},{10,31},{3,24}},
                     {{8,11},{16,17},{30,11}},{{16,17},{13,27}},{{16,17},{26,31}}};
            break;
        case ESymbol::Scrap:
            Paths = {{{4,11},{17,4},{31,11},{31,25},{18,32},{4,25},{4,11}},
                     {{11,15},{18,11},{25,15},{25,22},{18,25},{11,22},{11,15}}};
            break;
        case ESymbol::Axe:
            Paths = {{{4,29},{23,5},{28,9},{9,33},{4,29}},{{10,6},{17,4},{23,6}},
                     {{26,12},{32,18},{29,26},{25,21},{17,16}},{{10,6},{16,12}}};
            break;
        case ESymbol::Heal:
            Paths = {{{13,4},{23,4},{23,13},{32,13},{32,23},{23,23},{23,32},{13,32},{13,23},
                      {4,23},{4,13},{13,13},{13,4}}};
            break;
        case ESymbol::Bolt:
            Paths = {{{21,3},{6,21},{16,21},{13,33},{30,13},{20,13},{21,3}}};
            break;
        case ESymbol::Shield:
            Paths = {{{18,3},{31,8},{29,21},{24,28},{18,33},{12,28},{7,21},{5,8},{18,3}},
                     {{11,17},{16,22},{25,12}}};
            break;
        case ESymbol::Hammer:
            Paths = {{{4,28},{18,14},{22,18},{8,32},{4,28}},{{11,8},{16,3},{23,6},{33,16},
                      {27,22},{11,8}}};
            break;
        case ESymbol::House:
            Paths = {{{2,17},{18,4},{34,17}},{{7,14},{7,31},{14,31},{14,21},{22,21},
                      {22,31},{29,31},{29,14}}};
            break;
        case ESymbol::Loot:
            Paths = {{{3,12},{9,5},{27,5},{33,12},{18,32},{3,12}},{{3,12},{33,12}},
                     {{14,6},{11,12},{18,32},{25,12},{22,6}}};
            break;
        default:
            Paths = {{{5,15},{10,9},{26,9},{31,15},{31,29},{27,33},{9,33},{5,29},{5,15}},
                     {{13,9},{13,4},{23,4},{23,9}},{{10,21},{26,21},{26,28},{10,28},{10,21}},
                     {{11,15},{25,15}}};
            break;
        }
    }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(36.f, 36.f); }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
                          FSlateWindowElementList& List, int32 LayerId, const FWidgetStyle&, bool Enabled) const override
    {
        for (const auto& Path : Paths)
            FSlateDrawElement::MakeLines(List, LayerId, Geometry.ToPaintGeometry(), Path,
                ESlateDrawEffect::None, Enabled ? Gold : Frost, true, 2.6f);
        return LayerId;
    }
private:
    TArray<TArray<FVector2f>> Paths;
};

const FSlateBrush* Frame()
{
    static const FSlateRoundedBoxBrush Shape(Snow, 12.f);
    return &Shape;
}

TSharedRef<STextBlock> Copy(const FString& Text, int32 Size, FLinearColor Tint, bool Strong = true)
{
    return SNew(STextBlock).Text(FText::FromString(Text)).ColorAndOpacity(Tint)
        .Font(FCoreStyle::GetDefaultFontStyle(Strong ? "Bold" : "Regular", Size));
}

TSharedRef<SWidget> Fitted(const FString& Text, int32 Size, FLinearColor Tint)
{
    return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
        .HAlign(HAlign_Left).VAlign(VAlign_Center)[Copy(Text, Size, Tint)];
}

FButtonStyle TileStyle(FLinearColor Base)
{
    FButtonStyle Result;
    Result.SetNormal(FSlateRoundedBoxBrush(Base, 10.f))
          .SetHovered(FSlateRoundedBoxBrush(FLinearColor(.034f, .113f, .590f), 10.f))
          .SetPressed(FSlateRoundedBoxBrush(Ink, 10.f))
          .SetDisabled(FSlateRoundedBoxBrush(FLinearColor(.025f, .032f, .078f), 10.f))
          .SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f, 2.f, 0.f, 0.f));
    return Result;
}

TSharedRef<SWidget> Meter(float Fraction)
{
    const auto Bar = SNew(SHorizontalBox);
    const float Fill = FMath::Clamp(Fraction, 0.f, 1.f);
    if (Fill > 0.f) Bar->AddSlot().FillWidth(Fill)
        [SNew(SBorder).Padding(0.f).BorderImage(Frame()).BorderBackgroundColor(Mint)];
    if (Fill < 1.f) Bar->AddSlot().FillWidth(1.f - Fill)
        [SNew(SBorder).Padding(0.f).BorderImage(Frame()).BorderBackgroundColor(Ink)];
    return SNew(SBox).HeightOverride(6.f)[Bar];
}
}
}

TSharedRef<SWidget> UEBMStartMenu::MakeBackpack(TSharedPtr<SButton>& Focus, bool bPortrait)
{
    using namespace EBMBackpack;
    const TWeakObjectPtr<UEBMStartMenu> Weak(this);
    const uint32 Epoch = Generation;
    const auto Stock = ReadStock(*Hero);
    const auto& Training = Guide->Training;
    const auto& View = Guide->View;
    const float Width = bPortrait ? 478.f : 794.f;
    const auto Stack = SNew(SVerticalBox);
    auto Row = [&](const TSharedRef<SWidget>& Widget, float Gap = 6.f)
    {
        Stack->AddSlot().AutoHeight().Padding(0.f, Gap, 0.f, 0.f)[Widget];
    };
    auto Note = [&](const FString& Text, FLinearColor Tint = Frost)
    {
        const auto Block = Copy(Text, 14, Tint, false);
        Block->SetWrapTextAt(Width - 50.f);
        Row(Block, 5.f);
    };
    auto Key = [&](const FString& Text, EAction Action, int32 Value = INDEX_NONE,
                   bool Enabled = true, bool Selected = false, ESymbol Symbol = ESymbol::None,
                   const FString& Detail = FString(), float Progress = -1.f) -> TSharedRef<SWidget>
    {
        static const FButtonStyle Plain = TileStyle(Tile);
        static const FButtonStyle ActiveTile = TileStyle(Cobalt);
        const bool Tab = Action == EAction::PackTab;
        const auto Caption = SNew(SVerticalBox);
        Caption->AddSlot().AutoHeight()[Fitted(Text, Tab && bPortrait ? 13 : 16, Selected ? Gold : Snow)];
        if (!Detail.IsEmpty())
            Caption->AddSlot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)[Fitted(Detail, 13, Frost)];
        if (Progress >= 0.f)
            Caption->AddSlot().AutoHeight().Padding(0.f, 5.f, 0.f, 0.f)[Meter(Progress)];
        const auto Contents = SNew(SHorizontalBox);
        if (Symbol != ESymbol::None)
            Contents->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
                [SNew(SStackMark).Symbol(Symbol)];
        Contents->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)[Caption];
        const auto Button = SNew(SButton).ButtonStyle(Selected ? &ActiveTile : &Plain)
            .HAlign(Tab ? HAlign_Center : HAlign_Fill).VAlign(VAlign_Center)
            .ContentPadding(FMargin(Tab ? 5.f : 12.f, Tab ? 8.f : 9.f))
            .IsEnabled(Enabled).IsFocusable(Enabled)
            .OnClicked_Lambda([Weak, Epoch, Action, Value]()
            {
                if (Weak.IsValid() && Weak->Generation == Epoch) Weak->Handle(Action, Value);
                return FReply::Handled();
            })[Contents];
        Choices.Add(Button);
        if (Enabled && (!Focus || (Selected && (Tab || Action == EAction::PackItem ||
            Action == EAction::PackSkill || Action == EAction::PackCompare || Action == EAction::PackPin))))
            Focus = Button;
        const TWeakPtr<SButton> Watch = Button;
        return SNew(SBorder).BorderImage(Frame()).Padding(3.f)
            .BorderBackgroundColor_Lambda([Watch]()
            {
                const auto Target = Watch.Pin();
                return FSlateColor(Target && Target->HasAnyUserFocus().IsSet() ? Gold : FLinearColor::Transparent);
            })[SNew(SBox).MinDesiredHeight(bPortrait ? 49.f : 40.f)[Button]];
    };
    auto Pair = [&](const TSharedRef<SWidget>& Left, const TSharedRef<SWidget>& Right)
    {
        Row(SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 3.f, 0.f)[Left]
            + SHorizontalBox::Slot().FillWidth(1.f).Padding(3.f, 0.f, 0.f, 0.f)[Right], 3.f);
    };

    Row(SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
          [SNew(SStackMark).Symbol(ESymbol::Pack)]
        + SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
          [Fitted(TEXT("BACKPACK"), bPortrait ? 21 : 27, Snow)]
        + SHorizontalBox::Slot().FillWidth(1.1f).VAlign(VAlign_Center)
          [Fitted(FString::Printf(TEXT("£%d    /    Bands %d of %d"), Stock.Wallet, Stock.Health, Stock.Maximum), 15, Gold)], 0.f);
    const auto Stripe = SNew(SHorizontalBox);
    for (const auto& Tint : {Coral, Gold, Cobalt})
        Stripe->AddSlot().FillWidth(1.f)[SNew(SBorder).Padding(0.f).BorderImage(Frame()).BorderBackgroundColor(Tint)];
    Row(SNew(SBox).HeightOverride(4.f)[Stripe], 10.f);

    const auto Tabs = SNew(SHorizontalBox);
    for (int32 I = 0; I < TabCount; ++I)
    {
        const auto Tab = static_cast<ETab>(I);
        Tabs->AddSlot().FillWidth(1.f)[Key(TabName(Tab), EAction::PackTab, I, true, Tab == Pack.Tab)];
    }
    Row(Tabs);
    if (!Message.IsEmpty()) Note(Message, Gold);
    else if (bGuideVisible)
    {
        using EBMWoodlandGuide::EHint;
        const EHint Hint = View.Goal.Hint;
        if (Pack.Tab == ETab::Gear && PackSource != EPage::Drills &&
            (Hint == EHint::Heal || Hint == EHint::Equip))
            Note(View.Instruction, Gold);
        else
        {
            for (int32 I = 0; I < DrillCount; ++I)
            {
                const auto Drill = static_cast<EDrill>(I);
                if (TabFor(Drill) == Pack.Tab && !Training.Has(Drill) &&
                    (View.Practice == Drill || PackSource == EPage::Drills))
                    Note(DrillPrompt(Drill), Gold);
            }
        }
    }

    switch (Pack.Tab)
    {
    case ETab::Items:
    {
        if (Pack.Keys.IsEmpty())
        {
            Row(Copy(TEXT("Your pack is empty"), 20, Snow), 16.f);
            Note(TEXT("Look for a fallen log near camp. Select it to gather, then come back and inspect it."));
        }
        const int32 End = Pack.Offset + FMath::Min(PageSize, Pack.Keys.Num() - Pack.Offset);
        for (int32 I = Pack.Offset; I < End; I += 2)
        {
            const auto StackButton = [&](int32 Index)
            {
                const FString& Item = Pack.Keys[Index];
                const int32 Count = Hero->Inventory.FindRef(Item);
                return Key(Item, EAction::PackItem, Index, Count > 0, Item == Pack.Selected, ItemIcon(Item),
                    FString::Printf(TEXT("Quantity   %d"), Count));
            };
            const auto Left = StackButton(I);
            if (I + 1 < End) Pair(Left, StackButton(I + 1));
            else Row(Left);
        }
        if (Pack.Keys.Num() > PageSize)
        {
            const auto Prev = Key(TEXT("Previous"), EAction::PackPage, Pack.Offset - PageSize, Pack.Offset > 0);
            Pair(Prev, Key(TEXT("Next"), EAction::PackPage, End, End < Pack.Keys.Num()));
        }
        if (!Pack.Selected.IsEmpty())
        {
            const auto& Item = Pack.Selected;
            Note(ItemUse(Item), Mint);
            const ETab Next = Item == TEXT("Healing bundle") || Item == TEXT("Basic axe") ||
                Item == TEXT("Rental ski kit") || Item == TEXT("Owned ski kit") ? ETab::Gear :
                Item == TEXT("Stone") ? ETab::Skills : ETab::Recipes;
            if (EBMSaveRules::KnownItem(*Item, Item.Len()))
                Row(Key(FString(TEXT("Open ")) + TabName(Next), EAction::PackTab, static_cast<int32>(Next)));
        }
        if (Stock.Bag.AtRisk) Note(TEXT("Loose rewards are in Loot. The shop can secure them."), Gold);
        break;
    }
    case ETab::Gear:
    {
        const bool Equipped = View.bAxeEquipped;
        const bool Owned = Stock.Bag.Axes > 0;
        const int32 Level = Hero->Level(EEBMSkill::Gathering);
        const float Hand = static_cast<float>(EBMAdventure::JobSeconds(EBMAdventure::Work::Logs, Level, false));
        const float Tool = static_cast<float>(EBMAdventure::JobSeconds(EBMAdventure::Work::Logs, Level, true));
        Row(Key(Equipped ? TEXT("Put axe away") : TEXT("Equip axe"), EAction::PackAxe, Equipped ? 0 : 1,
            Owned && Bridge.ToggleAxe, Equipped, ESymbol::Axe, Owned ?
            FString::Printf(TEXT("Basic axe   /   %d owned   /   %s"), Stock.Bag.Axes,
                Equipped ? TEXT("Equipped") : TEXT("In your pack")) : FString(TEXT("Make one at the Woodland workbench"))));
        Note(FString::Printf(TEXT("Wood gathering interval   %.2f s by hand, %.2f s with the axe."), Hand, Tool));
        const int32 Elastic = Hero->Level(EEBMSkill::Elasticity);
        Row(Key(TEXT("Ready band ping"), EAction::PackReady, INDEX_NONE,
            !IsValid(Hero->Target.Get()) && !Hero->PendingSpecial.IsValid(), Hero->Mode == TEXT("Combat"), ESymbol::Bolt,
            FString::Printf(TEXT("Built in   /   Max hit %d   /   Range %.2f m"), EBMProgression::MaxHit(Elastic),
                EBMProgression::AttackRangeCm(Elastic) / 100.0)));
        Note(TEXT("Ready returns you to play. Select an enemy to ping. Move away to stop. Your axe stays equipped."));
        const auto Recovery = Stock.Heal();
        const FString HealText = Recovery.Success ?
            FString::Printf(TEXT("Use bundle   /   Restore %d bands"), Recovery.Bands - Stock.Health) :
            Stock.Health >= Stock.Maximum ? TEXT("Bands full") : TEXT("No bundle available");
        Row(Key(HealText, EAction::PackHeal, INDEX_NONE, Recovery.Success, false, ESymbol::Heal,
            FString::Printf(TEXT("Loose   %d     Secured   %d"), Stock.Loose, Stock.Safe)));
        Note(TEXT("A bundle restores up to 25 bands. Loose bundles go first. Equip or heal to resume play."));
        const EBMSkiEquipment::Kit SkiGear{Hero->Inventory.FindRef(TEXT("Rental ski kit")), Hero->Inventory.FindRef(TEXT("Owned ski kit"))};
        if (SkiGear.HasKit()) {
            Row(Copy(SkiGear.Owned ? TEXT("Owned ski equipment") : TEXT("Rental ski equipment"), 18, Snow));
            Note(SkiGear.Owned ? TEXT("Skis, boots and poles are yours; fit them outdoors at the ski area.") :
                TEXT("Skis, boots and poles are on hire; return the set to a participating ski counter."), Mint);
        }
        break;
    }
    case ETab::Recipes:
    {
        const auto& Bag = Stock.Bag;
        const auto Mill = Stock.Mill();
        const bool TimberPin = Training.Tracking == EPin::Timber;
        const bool AxePin = Training.Tracking == EPin::Axe;
        Row(Copy(TEXT("Sawmill"), 18, Snow));
        Note(TEXT("One log makes two timber. The mill processes every log you bring."));
        Row(Key(TimberPin ? TEXT("Unpin timber") : TEXT("Track timber"), EAction::PackPin,
            static_cast<int32>(TimberPin ? EPin::None : EPin::Timber), true, TimberPin,
            ESymbol::Timber, PlanLine(Stock, EPin::Timber)));
        if (Mill.Status == EBMInventory::Outcome::Success)
            Note(FString::Printf(TEXT("After milling   %d timber in your pack"), Mill.Timber), Mint);
        Row(Copy(TEXT("Workbench"), 18, Snow), 12.f);
        Note(FString::Printf(TEXT("Basic axe   /   Timber %d of 2    Scrap metal %d of 3"), Bag.Timber, Bag.Scrap));
        Row(Key(AxePin ? TEXT("Unpin basic axe") : TEXT("Track basic axe"), EAction::PackPin,
            static_cast<int32>(AxePin ? EPin::None : EPin::Axe), true, AxePin, ESymbol::Axe, PlanLine(Stock, EPin::Axe)));
        Note(TEXT("A pin shows your ingredients in play. Use the actual station to spend materials and earn Crafting XP."));
        break;
    }
    case ETab::Skills:
    {
        static const ESymbol Marks[] = {ESymbol::Bolt, ESymbol::Shield, ESymbol::Log,
            ESymbol::Scrap, ESymbol::Hammer, ESymbol::House};
        static_assert(UE_ARRAY_COUNT(Marks) == EBMProgression::SkillCount);
        const auto SkillButton = [&](int32 I)
        {
            const int64 XP = Hero->XP.IsValidIndex(I) ? Hero->XP[I] : 0;
            const auto Bar = EBMAdventure::Progress(XP);
            const auto Caption = FString::Printf(TEXT("%s   %d"), SkillName(I), Bar.Level);
            const auto Status = Bar.ToNext > 0 ?
                FString::Printf(TEXT("%d XP   /   %d to next"), static_cast<int32>(XP), static_cast<int32>(Bar.ToNext)) :
                FString(TEXT("Maximum level"));
            return Key(Caption, EAction::PackSkill, I, Hero->XP.IsValidIndex(I), I == Pack.Skill,
                Marks[I], Status, static_cast<float>(Bar.Current) / static_cast<float>(Bar.Span));
        };
        for (int32 I = 0; I < EBMProgression::SkillCount; I += 2)
        {
            const auto Left = SkillButton(I);
            Pair(Left, SkillButton(I + 1));
        }
        if (Hero->XP.IsValidIndex(Pack.Skill))
        {
            const auto Bar = EBMAdventure::Progress(Hero->XP[Pack.Skill]);
            Note(HowToTrain(Pack.Skill));
            Note(FString::Printf(TEXT("Level %d    %s"), Bar.Level, *Benefit(Pack.Skill, Bar.Level)), Mint);
            if (Bar.Level < EBMProgression::MaxLevel)
                Note(FString::Printf(TEXT("Next   %d    %s"), Bar.Level + 1, *Benefit(Pack.Skill, Bar.Level + 1)), Gold);
        }
        else Note(TEXT("Select a skill to learn how to train it. The bar shows progress through your level."));
        break;
    }
    case ETab::Loot:
    {
        Row(Copy(TEXT("Secured"), 18, Mint));
        Note(FString::Printf(TEXT("Wallet   £%d     Bundles   %d"), Stock.Wallet, Stock.Safe));
        Row(Copy(TEXT("At risk"), 18, Gold));
        Note(FString::Printf(TEXT("Valuables   £%d     Loose bundles   %d"), Stock.Loot, Stock.Loose));
        Row(Key(Pack.bCompare ? TEXT("Hide comparison") : TEXT("Compare shop and hospital"),
            EAction::PackCompare, INDEX_NONE, true, Pack.bCompare, ESymbol::Loot));
        if (Pack.bCompare)
        {
            const auto Shop = Stock.Shop();
            const auto Recovery = Stock.Hospital();
            if (Shop.Success)
                Note(FString::Printf(TEXT("After the shop   £%d and %d secured bundles."), Shop.Money, Shop.Bundles), Mint);
            else Note(TEXT("The shop cannot fit the whole haul. Nothing is sold."), Gold);
            Note(FString::Printf(TEXT("At hospital   Pay £%d, lose £%d in loot and %d loose bundles. Keep £%d and %d secured bundles."),
                Recovery.Paid, Recovery.LostMoney, Recovery.LostBundles, Recovery.Money, Stock.Safe));
        }
        Note(TEXT("Escape pursuit, then use the Woodland shop. Saving alone leaves loose loot at risk. Your XP and equipment stay with you."));
        break;
    }
    default: break;
    }

    if (bGuideVisible)
    {
        const auto Footer = FString::Printf(TEXT("Practice   %d / %d     %s"), Training.Completed(), DrillCount,
            !Active.Writable() ? TEXT("Read only") : Training.Dirty() ? TEXT("Save from Pause to keep new practice") :
            TEXT("Starter guide"));
        Row(Fitted(Footer, 13, Mint), 9.f);
    }
    const auto Return = Key(PackSource == EPage::Drills ? TEXT("Back to practice") :
        PackSource == EPage::Playing ? TEXT("Go to Pause") : TEXT("Back"),
        PackSource == EPage::Playing ? EAction::Pause : EAction::Back);
    Pair(Return, Key(TEXT("Resume"), EAction::Resume));
    if (!bPortrait) Row(Copy(TEXT("1 - 5 or LB / RB   Tabs     Arrows / D-pad   Move     Enter / A   Select     Esc / B   Back"), 12, Frost));
    return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.002f, .004f, .027f, .88f)).Padding(12.f)
        [SNew(SSafeZone)
         [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
          [SNew(SBox).WidthOverride(Width)
           [SNew(SBorder).BorderImage(Frame()).BorderBackgroundColor(Ink).Padding(20.f)[Stack]]]]];
}
