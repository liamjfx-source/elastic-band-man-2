#include "EBMWoodlandCompass.h"
#if __has_include("../EBMWoodlandGuide.h") && __has_include("../EBMStartMenu.h")
#include "EBMGuideStock.h"
#include "../EBMWorld.h"
#include "../EBMWoodlandGuide.h"
#include "../EBMStartMenu.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/HUD.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMCompass
{
using EBMWoodlandGuide::EDestination;
using EBMWoodlandGuide::EHint;
using EBMWoodlandGuide::FView;

void FGuideStock::Remember(const AEBMCharacter& H)
{
    Items=H.Inventory;
    Skills=H.XP;
    Money=H.Money;
    Loose=H.AdventureLoot;
    Bundles=H.AdventureBundles;
    Bands=H.Bands;
    Equipped=H.bStarterAxe;
}

bool FGuideStock::Changed(const AEBMCharacter& H) const
{
    if(Money!=H.Money || Loose!=H.AdventureLoot || Bundles!=H.AdventureBundles ||
       Equipped!=H.bStarterAxe || Bands!=H.Bands || Skills!=H.XP ||
       Items.Num()!=H.Inventory.Num()) return true;
    for(const auto& Pair:Items)
    {
        const int32* Count=H.Inventory.Find(Pair.Key);
        if(!Count || *Count!=Pair.Value) return true;
    }
    return false;
}

bool Enabled()
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("EBMWoodlandCompass"));
    return On;
}

bool Owns(const AEBMCharacter& Hero)
{
    return Enabled() && UEBMStartMenu::HasTutorial(Hero);
}

bool Visible(const AEBMCharacter& Hero)
{
    if(!Owns(Hero)) return Hero.AdventureEnabled() && Hero.bStarterGuide;
    return UEBMStartMenu::HudGuide(Hero)!=nullptr;
}

namespace
{
const FLinearColor Sea(.12f,.29f,.33f), Mint(.47f,1.f,.83f), Gold(1.f,.82f,.38f),
                   White(.96f,.98f,.99f), Sky(.58f,.85f,1.f);

FString ShortAction(const AEBMCharacter& H,const FView& V)
{
    const bool UseY=AEBMController::GTALayoutEnabled();
    const auto* Goal=V.Destination.Get();
    if(V.Goal.Hint==EHint::KeepBundle) return TEXT("Keep your bundle");
    if(V.Goal.Destination!=EDestination::None && !Goal)
        return V.Status.IsEmpty()?FString(TEXT("Waiting for a marker")):V.Status;
    if(V.bInReach && !V.bClear) return TEXT("Find a clear side");
    if(V.bInReach && V.bClear && Goal && H.Target.Get()==Goal)
        return V.Goal.Destination==EDestination::Experiment?
            TEXT("Keep in reach"):TEXT("Stay still to work");
    if(V.bInReach && V.bClear && V.Goal.Destination!=EDestination::Experiment)
        return UseY?TEXT("Select or press Y"):TEXT("Select or press X");
    switch(V.Goal.Hint)
    {
    case EHint::Walk: return TEXT("Walk from your tent");
    case EHint::Launch: return H.bCharging?TEXT("Release Jump"):TEXT("Hold Jump, let go");
    case EHint::GatherLog: return TEXT("Find a fallen log");
    case EHint::GatherScrap:
        return FString::Printf(TEXT("Scrap metal  %d/3"),FMath::Clamp(H.Inventory.FindRef(TEXT("Scrap metal")),0,3));
    case EHint::Process: return TEXT("Take logs to the mill");
    case EHint::Craft: return TEXT("Use the workbench");
    case EHint::Equip: return V.bAxeEquipped?TEXT("Stow, then equip"):TEXT("Gear > Equip axe");
    case EHint::FirstHit:
    case EHint::Defeat:
    case EHint::FightAgain: return V.bInReach?TEXT("Select the enemy"):TEXT("Find the Experiment");
    case EHint::Escape: return TEXT("Run to safety");
    case EHint::Sell: return TEXT("Visit the shop");
    case EHint::Heal: return TEXT("Gear > Use bundle");
    case EHint::KeepBundle: return TEXT("Keep your bundle");
    case EHint::ReadOnly: return TEXT("Read-only save");
    case EHint::UnsupportedPack: return TEXT("Check your items");
    case EHint::Settle: return TEXT("Stand still on land");
    case EHint::Save: return TEXT("Pause > Save");
    case EHint::ReturnToCamp: return TEXT("Back to the tent");
    case EHint::Reload: return TEXT("Pause > Reload");
    case EHint::Finished: return TEXT("Woodland complete");
    default: return V.Title;
    }
}

struct FBearing
{
    FVector2D Axis=FVector2D::ZeroVector;
    FString Label;
    bool TooHigh=false;
    bool Valid=false;
};

// Direction relative to the live camera. Pitch, zoom and the direction the
// hero faces cannot reverse left and right. This never chooses another actor.
FBearing Bearing(AEBMController& PC,const AEBMCharacter& Hero,const FView& V)
{
    FBearing Result;
    if(!V.bVisible || V.Goal.Destination==EDestination::None ||
       V.Goal.Hint==EHint::KeepBundle) return Result;
    const auto* Actor=V.Destination.Get();
    if(!IsValid(Actor) || Actor->GetWorld()!=Hero.GetWorld()) return Result;
    if(const auto* Node=Cast<AEBMNode>(Actor); Node && (Node->bDepleted || Node->IsHidden()))
        return Result;
    const FVector D=Actor->GetActorLocation()-Hero.GetActorLocation();
    if(D.ContainsNaN()) return Result;
    if(V.bInReach)
    {
        Result.Label=V.bClear?TEXT("In reach"):TEXT("Blocked");
        return Result;
    }
    if(D.Size2D()<140. && FMath::Abs(D.Z)>280.)
    {
        Result.Label=D.Z>0.?TEXT("Above"):TEXT("Below");
        Result.TooHigh=true;
        return Result;
    }
    if(D.Size2D()<70.) {Result.Label=TEXT("Here");return Result;}
    FVector Eye;
    FRotator Look;
    PC.GetPlayerViewPoint(Eye,Look);
    if(Look.ContainsNaN()) return Result;
    const FVector Front=FRotator(0.,Look.Yaw,0.).Vector();
    const FVector Right=FVector::CrossProduct(FVector::UpVector,Front);
    Result.Axis=FVector2D(FVector::DotProduct(D,Right),-FVector::DotProduct(D,Front)).GetSafeNormal();
    Result.Valid=!Result.Axis.IsNearlyZero();
    if(Result.Valid)
    {
        const double M=D.Size()*.01;
        Result.Label=M>=1000.?FString::Printf(TEXT("%.1f km"),M*.001):
            FString::Printf(TEXT("%d m"),FMath::Max(1,FMath::RoundToInt(M)));
    }
    return Result;
}

void Icon(AHUD& HUD,const FView& V,const FBearing& B,FVector2D Centre,float S)
{
    const bool Blocked=V.bVisible && V.bInReach && !V.bClear;
    const bool Ready=V.bVisible && ((V.bInReach && V.bClear) || V.bComplete);
    const FLinearColor Main=Blocked?Gold:Mint;
    auto Stroke=[&](FVector2D A,FVector2D C,float Size,const FLinearColor& Ink)
    {
        A=Centre+A*S; C=Centre+C*S;
        HUD.DrawLine(A.X,A.Y,C.X,C.Y,Ink,FMath::Max(1.f,Size*S));
    };
    auto OnRing=[](int I)
    {
        const double T=2.*UE_DOUBLE_PI*I/36.;
        return FVector2D(17.*FMath::Sin(T),-17.*FMath::Cos(T));
    };
    const int32 N=V.bVisible?FMath::Clamp(V.Book.Completed()*36/int32(EBMAdventure::Lesson::Count),0,36):0;
    for(int I=0;I<36;++I) Stroke(OnRing(I),OnRing(I+1),2.4f,I<N?Gold:Sea);
    if(B.Valid)
    {
        const FVector2D R(-B.Axis.Y,B.Axis.X);
        Stroke(B.Axis*11.,R*7.-B.Axis*4.,3.1f,Main);
        Stroke(B.Axis*11.,R*-7.-B.Axis*4.,3.1f,Main);
        Stroke(B.Axis*7.,B.Axis*-10.,3.1f,Main);
    }
    else if(Blocked || B.TooHigh)
    {
        Stroke({0,-9},{0,2},3.3f,Gold);
        Stroke({0,6},{0,9},3.3f,Gold);
    }
    else if(Ready)
    {
        Stroke({-9,0},{-3,7},3.2f,Mint);
        Stroke({-3,7},{9,-8},3.2f,Mint);
    }
    else
    {
        // Open pages for a lesson or manually pinned recipe.
        for(double Sign:{-1.,1.})
        {
            Stroke({0,-5},{Sign*10.,-8},2.f,Sky);
            Stroke({Sign*10.,-8},{Sign*10.,5},2.f,Sky);
            Stroke({Sign*10.,5},{0,8},2.f,Sky);
        }
        Stroke({0,-5},{0,8},2.f,Sky);
    }
}
}

void Draw(AHUD& HUD,AEBMController& PC,const AEBMCharacter& Hero,
          const FView& View,float X,float Y,float W,float H,float S)
{
    UFont* Face=GEngine?GEngine->GetSmallFont():nullptr;
    if(!Face || H<=0.f || S<=0.f || W<100.f || !PC.IsLocalController() ||
       PC.GetPawn()!=&Hero || (!View.bVisible && !View.bTracking)) return;
    const FBearing B=Bearing(PC,Hero,View);
    const bool Compact=W<240.f;
    const float Side=(Compact?42.f:52.f)*S;
    const float Width=W-Side-8.f*S;
    const bool Pin=View.bTracking && !View.PinLine.IsEmpty();
    Icon(HUD,View,B,{X+Side*.5f+1.f,Y+H*.5f},S*(Compact?.84f:1.f));

    auto Row=[&](FString Line,float Top,float Band,float Preferred,const FLinearColor& Ink)
    {
        if(Line.IsEmpty() || Width<24.f) return;
        Line.ReplaceInline(TEXT("   "),TEXT(" "));
        float Size=Preferred*S,TextWidth=0,TextHeight=0;
        HUD.GetTextSize(Line,TextWidth,TextHeight,Face,Size);
        if(TextHeight>Band) Size*=Band/TextHeight;
        if(TextWidth>Width)
            Size=FMath::Min(Size,FMath::Max(.72f*S,Preferred*S*Width/TextWidth));
        HUD.GetTextSize(Line,TextWidth,TextHeight,Face,Size);
        if(TextWidth>Width)
        {
            int32 Lo=0,Hi=Line.Len();
            while(Lo<Hi)
            {
                const int32 Mid=(Lo+Hi+1)/2;
                HUD.GetTextSize(Line.Left(Mid)+TEXT("..."),TextWidth,TextHeight,Face,Size);
                if(TextWidth<=Width) Lo=Mid;
                else Hi=Mid-1;
            }
            if(!Lo) return;
            Line=Line.Left(Lo)+TEXT("...");
            HUD.GetTextSize(Line,TextWidth,TextHeight,Face,Size);
        }
        HUD.DrawText(Line,Ink,X+Side,Y+Top+(Band-TextHeight)*.5f,Face,Size);
    };
    if(!View.bVisible)
    {
        Row(TEXT("Pinned recipe"),3*S,16*S,.93f,Sky);
        Row(View.PinLine,20*S,22*S,1.07f,White);
        Row(TEXT("Open Recipes"),43*S,19*S,.91f,Mint);
        return;
    }

    const FString Count=FString::Printf(TEXT("%d/%d"),View.Book.Completed(),int32(EBMAdventure::Lesson::Count));
    const FString Goal=B.Label.IsEmpty()?(Compact?FString(TEXT("Guide")):View.Title):
        (Compact?B.Label:View.Title+TEXT("   /   ")+B.Label);
    const bool Missing=View.Goal.Destination!=EDestination::None && !View.Destination.IsValid();
    FString Action=ShortAction(Hero,View);
    if(!Compact && !View.Instruction.IsEmpty() && !Missing)
    {
        float Measure=0,Height=0;
        HUD.GetTextSize(View.Instruction,Measure,Height,Face,.89f*S);
        if(Measure<=Width) Action=View.Instruction;
    }
    FString Note;
    if(!View.LevelUp.IsEmpty()) Note=View.LevelUp;
    else if(!View.Milestone.IsEmpty()) Note=FString(TEXT("Done / "))+View.Milestone;
    else if(Pin) Note=View.PinLine;
    else if(!View.Status.IsEmpty() && !Missing) Note=View.Status;
    else Note=Compact?TEXT("Open guide"):TEXT("Open the starter guide");
    Row(Count+TEXT("   /   ")+Goal,3*S,17*S,.92f,Mint);
    Row(Action,20*S,23*S,1.13f,White);
    Row(Note,44*S,18*S,.91f,Pin || !View.Milestone.IsEmpty()?Gold:Sky);
}
}
#endif

