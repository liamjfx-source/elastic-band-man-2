// Staged against the project's existing UnifiedAtlas. Every template marker
// below expands from the checked source on the local build machine.
// @atlas_includes
namespace R48VillagePlot
{
// @atlas_colours
using Pixel=R48GateGuide::Pixel;
using Frame=R48GateGuide::Frame;
using Gate=R48Transfer::Gate;
using Route=R48Transfer::Route;
using View=EBMAtlas::FView;

static const Route* walk(UWorld* World)
{
    const auto* Link=UR48TransferInstance::Active(World);
    if(!Link || !Link->Transit || Link->Transit->Trip.Stage!=R48Transfer::Phase::Village ||
       !Link->Transit->Walk.Ready || Link->Transit->Walk.Count<2)return nullptr;
    return &Link->Transit->Walk;
}

static Pixel pixel(P At){return {At.X,At.Y};}
static P screen(Pixel At){return {At.x,At.y};}
static Frame frame(const View& V){return {pixel(V.TL),pixel(V.BR)};}
static P xy(R48Walk::Point At){return {At.X,At.Y};}
static R48GateGuide::Markers pins(const Route& Walk,const View& V)
{
    return R48GateGuide::locate(Walk,frame(V),[&](R48Walk::Point W){return pixel(V.Plot(xy(W)));});
}

static P railButton(const FEBMMiniMapOverview& O)
{
    return {O.Width<650.?O.Left+38.:O.Left+O.Width-244.,O.Top+(O.Width<650.?68.:28.)};
}
static bool hitRail(const FEBMMiniMapOverview& O,P At)
{
    const auto Delta=At-railButton(O);
    return O.Width>=292. && FMath::Abs(Delta.X)<=20. && FMath::Abs(Delta.Y)<=17.;
}
}

// @atlas_camera

void AR48TransferController::FocusRailway()
{
    using namespace R48VillagePlot;
    const auto* Walk=walk(GetWorld());
    if(!bMiniMapExpanded || !Walk)return;
    ResetUnifiedAtlas();
    int32 W=0,H=0;
    GetViewportSize(W,H);
    if(W<=0 || H<=0)return;
    const FEBMMiniMapOverview O(W,H);
    const View Whole(O,GetWorld(),AtlasCenter,1.);
    const auto Fit=R48GateGuide::focus(*Walk,frame(Whole),Whole.Base);
    if(!Fit.ok)return;
    AtlasCenter=P(Fit.x,Fit.y);
    AtlasZoom=Fit.zoom;
    AtlasPin.Reset();
    AtlasPinLabel.Reset();
    AtlasNotice=TEXT("R48  /  T or B at either entrance  /  Steep walk  /  Direct at ski hire");
}

void AR48TransferController::ClickUnifiedAtlas(FVector2D Click,const FEBMMiniMapOverview& O)
{
    using namespace R48VillagePlot;
    if(!bMiniMapExpanded)return;
    if(!bAtlasInitialized)ResetUnifiedAtlas();
    const View V(O,GetWorld(),AtlasCenter,AtlasZoom);
    if(O.IsClose(Click)){bMiniMapExpanded=false;return;}
    if(V.OnControl(O,Click,0)){ZoomUnifiedAtlas(1.,V.Mid);return;}
    if(V.OnControl(O,Click,1)){ZoomUnifiedAtlas(-1.,V.Mid);return;}
    if(V.OnControl(O,Click,2)){ResetUnifiedAtlas(true);return;}
    if(V.OnControl(O,Click,3)){ResetUnifiedAtlas();return;}
    if(hitRail(O,Click)){FocusRailway();return;}
    if(!V.OnMap(Click))return;
    if(AtlasPin.IsSet() && P::DistSquared(Click,V.Plot(AtlasPin.GetValue()))<144.)
    {
        AtlasPin.Reset();
        AtlasPinLabel.Reset();
        AtlasNotice.Reset();
        return;
    }
    if(const auto* Walk=walk(GetWorld()))
    {
        const auto Markers=pins(*Walk,V);
        const auto Hit=Markers.pick(pixel(Click));
        if(Hit!=Gate::Neither)
        {
            if(Markers.merged()){FocusRailway();return;}
            AtlasPin=xy(Walk->Path[Hit==Gate::Hire?0:Walk->Count-1]);
            AtlasPinLabel=Hit==Gate::Hire ? TEXT("R48  /  Ski hire"):TEXT("R48  /  Outside");
            AtlasNotice=AtlasPinLabel+TEXT("    /    Close the map and walk to the entrance");
            return;
        }
    }
    // Retain visual landmark pins. Empty ground does nothing. No movement,
    // ticket sale, level travel or developer teleport is available here.
    const FEBMCityMapFeature* Chosen=nullptr;
    double Best=18.*18.;
    for(const auto& F:EBMCityCartography::Get(GetWorld()))
    {
        if(F.Kind!=Kind::Landmark)continue;
        const double D=P::DistSquared(Click,V.Plot(XY(F.Center)));
        if(D<Best){Best=D;Chosen=&F;}
    }
    if(!Chosen)return;
    AtlasPin=XY(Chosen->Center);
    AtlasPinLabel=Chosen->Label;
    AtlasNotice=AtlasPinLabel+TEXT("    /    Visual pin only");
}

bool AR48TransferController::HandleAtlas(float Seconds,bool bAtGate)
{
    using namespace R48VillagePlot;
    using Action=EBMRailTickets::MenuAction;
    auto* Link=UR48TransferInstance::Active(GetWorld());
    if(!Link || !Link->Transit)return false;
    auto& Data=*Link->Transit;
    const auto Key=EBMRailTickets::menuAction(bMiniMapExpanded,bAtGate,true,
        WasInputKeyJustPressed(EKeys::M) || WasInputKeyJustPressed(EKeys::Gamepad_Special_Left),
        WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right),WasInputKeyJustPressed(EKeys::T));
    if(Key==Action::Open || Key==Action::Close)
    {
        Data.Pointer.cancel();
        Data.bFinger=false;
        bMiniMapExpanded=Key==Action::Open;
        if(bMiniMapExpanded && !bAtlasInitialized)ResetUnifiedAtlas();
        if(auto* Visitor=Cast<ACharacter>(GetPawn()))Visitor->StopJumping();
        return true;
    }
    if(!bMiniMapExpanded)return false;
    int32 W=0,H=0;
    GetViewportSize(W,H);
    if(W<1 || H<1){Data.Pointer.cancel();return true;}
    const FEBMMiniMapOverview O(W,H);
    const View V(O,GetWorld(),AtlasCenter,AtlasZoom);
    const float SX=GetInputAnalogKeyState(EKeys::Gamepad_RightX);
    const float SY=GetInputAnalogKeyState(EKeys::Gamepad_RightY);
    if(FMath::Abs(SX)>.18f || FMath::Abs(SY)>.18f)PanUnifiedAtlas(P(-SX,SY)*(Seconds*520.));
    if(WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right))ZoomUnifiedAtlas(1.,V.Mid);
    if(WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left))ZoomUnifiedAtlas(-1.,V.Mid);
    if(WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up))ResetUnifiedAtlas(true);
    if(WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down))ResetUnifiedAtlas();
    if(WasInputKeyJustPressed(EKeys::R) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top))
        FocusRailway();
    float X=0.f,Y=0.f;
    bool Touch=false;
    GetInputTouchState(ETouchIndex::Touch1,X,Y,Touch);
    const bool Down=Touch || IsInputKeyDown(EKeys::LeftMouseButton);
    const bool Started=Touch?!Data.bFinger:WasInputKeyJustPressed(EKeys::LeftMouseButton);
    const bool End=!Touch && (Data.bFinger || WasInputKeyJustReleased(EKeys::LeftMouseButton));
    if(End && Data.bFinger)
    {
        X=static_cast<float>(Data.Pointer.last.x);
        Y=static_cast<float>(Data.Pointer.last.y);
    }
    else if(!Touch && !GetMousePosition(X,Y))
    {
        Data.Pointer.cancel();
        Data.bFinger=false;
        return true;
    }
    Data.bFinger=Touch;
    const P At(X,Y);
    const double Wheel=GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    if(!Touch && !FMath::IsNearlyZero(Wheel))ZoomUnifiedAtlas(Wheel,At);
    if(Started && !End)Data.Pointer.press(pixel(At));
    if(Down && !End)
    {
        const bool Pan=Data.Pointer.pressed && V.OnMap(screen(Data.Pointer.origin));
        const auto Delta=Data.Pointer.move(pixel(At));
        if(Pan && (Delta.x!=0. || Delta.y!=0.))PanUnifiedAtlas(screen(Delta));
    }
    else if(End && Data.Pointer.release(pixel(At)))ClickUnifiedAtlas(At,O);
    else if(!Down)Data.Pointer.cancel();
    return true;
}

// @atlas_hud_start
 if(const auto* Path=walk(GetWorld()))
 {
   const auto Projection=[&](R48Walk::Point W){return pixel(V.Plot(xy(W)));};
   R48GateGuide::draw(*Path,frame(V),Projection,
       [&](Pixel A,Pixel B,bool Under)
       {
           DrawLine(static_cast<float>(A.x),static_cast<float>(A.y),
                    static_cast<float>(B.x),static_cast<float>(B.y),
                    Under?Dark:Gold,Under?7.f:3.f);
       });
   const auto Marks=pins(*Path,V);
   if(Marks.visible(Gate::Hire))
   {
       const auto Entrance=screen(Marks.hire);
       Dot(Entrance,Gold,6.);
       Label(Entrance,Marks.merged()?TEXT("R48  /  Transfers"):TEXT("R48  /  Hire"),Gold,1.f);
   }
   if(Marks.visible(Gate::Outside))
   {
       const auto Entrance=screen(Marks.outer);
       Dot(Entrance,Mint,6.);
       Label(Entrance,TEXT("R48  /  Outside"),Mint,1.f);
   }
 }
 // @atlas_hud_end
 const auto Bottom=O.Width<650.?FString(TEXT("R48   /   Pin an entrance   /   M or B to close")):
    PC->AtlasNotice.IsEmpty()?FString(TEXT("R48   /   Focus entrances with R or Y    |    Close with M or B")):
    PC->AtlasNotice;
 DrawText(Bottom,Ink,O.Left+16,O.Top+O.Height-31,Font,.84);
}
