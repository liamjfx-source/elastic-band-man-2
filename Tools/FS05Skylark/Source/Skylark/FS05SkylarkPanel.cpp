#include "FS05SkylarkRuntime.h"
#include "FS05SkylarkCar.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"
#include <cmath>

namespace FS05SkyRuntime
{
void FPanel::Scan(const FSurvey& Map, FSpace& Probe, const Motion& State, double Seconds)
{
    Refresh-=Seconds;
    if (Refresh>0.) return;
    Refresh=.35;
    Free.Reset();
    Destination=INDEX_NONE;
    double Best=0.;
    int32 Rank=4;
    for (int32 I=0; I<Map.Bays.Num(); ++I)
    {
        const auto& Bay=Map.Bays[I];
        Flight Check;
        if (!Check.park(Bay.parked(),Map.Region,Key(I),Probe)) continue;
        Free.Add(I);
        const auto Course=bearing(State.pose,Bay.floor);
        double Score=Course.range+FMath::Abs(Course.vertical)*.5;
        // Guide the first flight to a different deck. Keep the original
        // pad marked too, so the pilot can always elect to turn back.
        const bool bHome=Origin==I;
        const bool bDifferent=Map.Bays.IsValidIndex(Origin) &&
            FMath::Abs(Map.Bays[Origin].floor.z-Bay.floor.z)>=350.;
        const int32 Priority=bHome ? 2 : (bDifferent ? 0 : 1);
        if (Priority<Rank || (Priority==Rank && Score<Best))
        {
            Destination=I;
            Best=Score;
            Rank=Priority;
        }
        if (State.underneath==Key(I) && State.airborne() && (!bHome || State.climb<0.))
        {
            Destination=I;
            Rank=-1;
        }
    }
}

namespace PanelArt
{
static const FLinearColor Ink(.015f,.036f,.070f,.91f);
static const FLinearColor Sea(.04f,.83f,.72f,1.f);
static const FLinearColor Sun(1.f,.72f,.19f,1.f);
static const FLinearColor Snow(.95f,.98f,1.f,1.f);

struct FPaint
{
    UCanvas& Canvas;
    UFont* Font;
    Rect Safe;

    void Tile(Rect Area, FLinearColor Color) const
    {
        FCanvasTileItem Item(FVector2D(Area.x,Area.y),FVector2D(Area.width,Area.height),Color);
        Item.BlendMode=SE_BLEND_Translucent;
        Canvas.DrawItem(Item);
    }

    void Print(const FString& Label, Rect Area, FLinearColor Color) const
    {
        if (Label.IsEmpty() || Area.width<8. || Area.height<5.) return;
        const auto Size=Canvas.K2_TextSize(Font,Label,FVector2D(1.,1.));
        if (Size.X<=0 || Size.Y<=0) return;
        const double Scale=FMath::Min((Area.width-6.)/Size.X,Area.height*.79/Size.Y);
        const FVector2D Center(Area.x+Area.width*.5,Area.y+Area.height*.5);
        Canvas.K2_DrawText(Font,Label,Center,FVector2D(Scale,Scale),Color,0.f,
                           FLinearColor::Transparent,FVector2D::ZeroVector,true,true,false,Ink);
    }

    void Marker(APlayerController& PC, const FFS05SkyPad& Pad, bool bTarget, double Unit,
                double Top, double Bottom) const
    {
        FVector2D At;
        if (!PC.ProjectWorldLocationToScreen(Pad.Floor+FVector(0.,0.,35.),At,true) ||
            !Safe.contains(At.X,At.Y) || At.X<Safe.x+Unit || At.X>Safe.x+Safe.width-Unit ||
            At.Y<Top+Unit*2. || At.Y>Bottom-Unit) return;
        const double Radius=Unit*(bTarget?.79:.54);
        const FLinearColor Color=bTarget ? Sun : Sea;
        const auto P=[&](int32 K)
        {
            const double A=double(K)*.392699081698724;
            return At+FVector2D(FMath::Cos(A),FMath::Sin(A)*.56)*Radius;
        };
        for (int32 K=0; K<16; ++K)
        {
            Canvas.K2_DrawLine(P(K),P(K+1),float(Unit*.26),Ink);
            Canvas.K2_DrawLine(P(K),P(K+1),float(Unit*.13),Color);
        }
        if (!bTarget) return;
        const double Width=FMath::Min(Unit*7.,Safe.width*.46);
        const double X=FMath::Clamp(At.X-Width*.5,Safe.x,Safe.x+Safe.width-Width);
        Rect Banner{X,At.Y-Unit*1.9,Width,Unit};
        Tile(Banner,Ink);
        Print(Pad.Name,Banner,Sun);
    }
};

static FString AdviceLine(Advice Tip, Device DeviceType, bool bTouch)
{
    FString Help=UTF8_TO_TCHAR(Flight::message(Tip));
    if (!bTouch)
    {
        const bool bPad=DeviceType==Device::Xbox;
        Help.ReplaceInline(TEXT("Rise"),bPad?TEXT("RB"):TEXT("Space"),ESearchCase::CaseSensitive);
        Help.ReplaceInline(TEXT("Lower"),bPad?TEXT("LB"):TEXT("Ctrl"),ESearchCase::CaseSensitive);
    }
    return Help;
}
} // namespace PanelArt

void FPanel::Draw(UCanvas& Canvas, APlayerController& PC, const FSurvey& Map,
                  const TArray<FSlot>& Cars, int32 Current) const
{
    using namespace PanelArt;
    const bool bSeated=Cars.IsValidIndex(Current);
    if (bSuspended || !Zones.valid || !GEngine || Zones.seated!=bSeated ||
        (!bSeated && !Cars.IsValidIndex(Prompt) && !Walk.found)) return;
    auto* Font=GEngine->GetMediumFont();
    const Rect S=Zones.safe;
    if (!Font || S.x+S.width>Canvas.SizeX+1. || S.y+S.height>Canvas.SizeY+1.) return;
    FPaint Paint{Canvas,Font,S};
    const double Unit=FMath::Clamp(FMath::Min(S.height/21.,S.width/28.),16.,44.);
    const auto ActiveDevice=bShowTouch?Device::Touch:(bShowPad?Device::Xbox:Controls.device());
    const FString Keys=UTF8_TO_TCHAR(Reader::bindings(ActiveDevice,bSeated));
    if (!bSeated && !Cars.IsValidIndex(Prompt))
    {
        // Never paint a tappable Get in control until the physical approach
        // and host eligibility checks both succeed.
        const FString Turn=UTF8_TO_TCHAR(Walk.arrow.direction());
        const FString Label=FString::Printf(TEXT("Flying car    %s    %d m"),*Turn,
            FMath::Max(1,FMath::RoundToInt(Walk.arrow.range*.01)));
        const double Width=FMath::Min(S.width*.56,Unit*10.);
        const Rect Area{S.x+(S.width-Width)*.5,S.y+Unit*.55,Width,Unit*1.28};
        Paint.Tile(Area,Ink);
        Paint.Print(Label,Area,Sea);
        FVector2D At;
        if (PC.ProjectWorldLocationToScreen(Vector(Walk.car)+FVector(0.,0.,160.),At,true) &&
            At.X>S.x+Unit && At.X<S.x+S.width-Unit && At.Y>S.y+Unit*3. &&
            At.Y<S.y+S.height-Unit*2.)
        {
            for (const double Side:{-1.,1.})
            {
                const auto End=At+FVector2D(Unit*.42*Side,-Unit*.39);
                Canvas.K2_DrawLine(At,End,float(Unit*.29),Ink);
                Canvas.K2_DrawLine(At,End,float(Unit*.16),Sea);
            }
        }
        return;
    }
    if (!bSeated)
    {
        const double W=FMath::Min(S.width*.84,Unit*15.);
        const Rect Box{S.x+(S.width-W)*.5,S.y+Unit*.5,W,Unit*2.3};
        Paint.Tile(Box,Ink);
        Paint.Print(TEXT("SKYLARK   /   FLYING CAR"),{Box.x,Box.y,W,Unit},Sea);
        Paint.Print(Denied>0. ? FString(TEXT("Seat unavailable. Try again.")) : Keys,
                    {Box.x,Box.y+Unit,W,Unit*1.18},Snow);
    }
    else
    {
        const auto& Drive=Cars[Current].Drive;
        const auto& M=Drive.motion();
        const bool bSmall=S.width<600.;
        const double Left=S.x+Unit*.32;
        const double Right=bShowTouch ? Zones.pads[7].box.x-Unit*.25 : S.x+S.width-Unit*.32;
        const double Width=FMath::Min(Right-Left,Unit*(bSmall ? 23. : 31.));
        const double X=Left+(Right-Left-Width)*.5;
        const double Y=S.y+Unit*.25;
        const double H=Unit*3.36;
        const double Limit=bShowTouch?Zones.pads[0].box.y:S.y+S.height-Unit*1.95;
        for (const int32 I:Free)
            if (I!=Destination && Map.Pads.IsValidIndex(I))
                Paint.Marker(PC,Map.Pads[I],false,Unit,Y+H,Limit);
        if (Free.Contains(Destination) && Map.Pads.IsValidIndex(Destination))
            Paint.Marker(PC,Map.Pads[Destination],true,Unit,Y+H,Limit);
        Paint.Tile({X,Y,Width,H},Ink);
        const int32 Speed=FMath::RoundToInt(FMath::Abs(M.speed)*.036);
        const int32 Power=FMath::RoundToInt(M.charge);
        const FString Summary=FString::Printf(TEXT("%s    %d km/h    %s %d%%"),
            M.airborne()?TEXT("FLY"):TEXT("DRIVE"),Speed,M.charge<1.?TEXT("Reserve"):TEXT("Power"),Power);
        Paint.Print(Summary,{X,Y,Width,Unit},M.charge<12.?Sun:Sea);
        FString Tip=AdviceLine(Drive.tip(),ActiveDevice,bShowTouch);
        if (M.airborne() && bPromptLower &&
            (Drive.tip()==Advice::Fly || Drive.tip()==Advice::Align || Drive.tip()==Advice::OverPad))
        {
            const TCHAR* Lower=bShowTouch ? TEXT("Lower") :
                (ActiveDevice==Device::Xbox ? TEXT("LB") : TEXT("Ctrl"));
            Tip=bApproach ? FString::Printf(TEXT("Slowing. Keep holding %s and forward."),Lower) :
                            FString::Printf(TEXT("Hold %s and forward to slow and land."),Lower);
        }
        if (bMissed && M.airborne()) Tip=TEXT("Too fast. Let go, turn round and try again.");
        Paint.Print(Tip,{X,Y+Unit,Width,Unit*1.1},Snow);
        FString Guide=TEXT("No clear pad in view");
        if (Map.Pads.IsValidIndex(Destination))
        {
            const auto B=bearing(M.pose,Map.Bays[Destination].floor);
            const auto& Name=Map.Pads[Destination].Name;
            const FString Turn=UTF8_TO_TCHAR(B.direction());
            Guide=FString::Printf(TEXT("%s   %s %d m   %s"),*Name,*Turn,
                    FMath::RoundToInt(B.range*.01),B.vertical>95.?TEXT("Rise"):
                    (B.vertical< -95.?TEXT("Below"):TEXT("Level")));
        }
        Paint.Print(Guide,{X,Y+2.1*Unit,Width,Unit},Sun);
        if (M.charge>0.) Paint.Tile({X,Y+H-Unit*.12,Width*M.charge*.01,Unit*.12},Sea);
        if (!bShowTouch)
        {
            const auto W=FMath::Min(S.width-Unit,Unit*37.);
            const Rect Help{S.x+(S.width-W)*.5,S.y+S.height-Unit*1.6,W,Unit*1.28};
            Paint.Tile(Help,Ink);
            Paint.Print(Keys,Help,Snow);
        }
    }
    if (bShowTouch)
        for (const auto& Zone:Zones.pads)
        {
            if (Zone.action==Button::None) continue;
            const bool bHeld=Controls.lit(Zone.action);
            const auto Color=Zone.action==Button::Exit || Zone.action==Button::Brake ? Sun : Sea;
            const auto Box=Zone.box;
            Paint.Tile(Box,bHeld ? Color : Ink);
            Paint.Tile({Box.x,Box.y,Box.width,Box.height*.055},Color);
            Paint.Print(UTF8_TO_TCHAR(Zone.label()),
                {Box.x,Box.y+Box.height*.29,Box.width,Box.height*.42},bHeld ? Ink : Snow);
        }
}
} // namespace FS05SkyRuntime
