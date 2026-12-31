#include "BTEFlow.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Engine/EngineTypes.h"
#include "Misc/DateTime.h"

namespace
{
double Dead(double Raw){return Raw>0.?bte::clamp((Raw-.16)/.84):-bte::clamp((-Raw-.16)/.84);}
}
bte::Input FBTEFlow::Poll(APlayerController& PC,float Dt)
{
    using B=bte::Button;
    using D=bte::Device;
    bte::Input Out;Out.device=Pad.device;
    int32 W=0,H=0;
    PC.GetViewportSize(W,H);Layout.size(W,H);
    bool bInteractive=bTitle||Pad.menu.open||Game.state().leaving();
    auto Held=[&](FKey K){return PC.IsInputKeyDown(K);};
    auto Axis=[&](FKey K){return Dead(PC.GetInputAnalogKeyState(K));};
    auto Key=[&](FKey K,B To){
        if(Held(K))Out.hold(To);
        if(PC.WasInputKeyJustPressed(K))
        {
            Out.press(To);
            Out.device=K.IsGamepadKey()?D::Xbox:D::Keys;
        }
    };
    Key(EKeys::Escape,B::Menu);Key(EKeys::P,B::Menu);Key(EKeys::Gamepad_Special_Right,B::Menu);
    Key(EKeys::R,B::Back);Key(EKeys::BackSpace,B::Back);Key(EKeys::Gamepad_FaceButton_Right,B::Back);
    if(bInteractive)
    {
        B Go=bTitle?B::Resume:B::Confirm;
        Key(EKeys::Enter,Go);
        if(!Game.state().leaving())Key(EKeys::SpaceBar,Go);
        Key(EKeys::Gamepad_FaceButton_Bottom,Go);
        Key(EKeys::Up,B::Up);Key(EKeys::Down,B::Down);Key(EKeys::Left,B::Left);Key(EKeys::Right,B::Right);
        Key(EKeys::Gamepad_DPad_Up,B::Up);Key(EKeys::Gamepad_DPad_Down,B::Down);
        Key(EKeys::Gamepad_DPad_Left,B::Left);Key(EKeys::Gamepad_DPad_Right,B::Right);
        Key(EKeys::W,B::Up);Key(EKeys::S,B::Down);Key(EKeys::A,B::Left);Key(EKeys::D,B::Right);
        if(bTitle){Key(EKeys::N,B::Fresh);Key(EKeys::Gamepad_FaceButton_Left,B::Fresh);}
        float MX=0,MY=0;
        if(PC.WasInputKeyJustPressed(EKeys::LeftMouseButton)&&PC.GetMousePosition(MX,MY))
        {
            Out.device=D::Keys;
            bte::ui::Point Mouse{MX/Layout.units,MY/Layout.units};
            for(auto& Target:Layout.buttons)if(Target.box.inside(Mouse))
            {
                if(Target.choice>=0)Pad.menu.cursor=Target.choice;
                Out.press(Target.button);break;
            }
        }
    }
    else if(Game.state().intro()||Game.state().room()==bte::Room::Crossing||Game.state().resting())
    {
        Key(EKeys::Enter,B::Skip);Key(EKeys::Gamepad_FaceButton_Bottom,B::Skip);
        Key(EKeys::SpaceBar,B::Skip);
    }
    else
    {
        Key(EKeys::E,B::Interact);Key(EKeys::Gamepad_FaceButton_Top,B::Interact);
        Key(EKeys::Q,B::Loop);Key(EKeys::Gamepad_RightShoulder,B::Loop);
        Key(EKeys::SpaceBar,B::Jump);Key(EKeys::Gamepad_FaceButton_Bottom,B::Jump);
        Key(EKeys::RightMouseButton,B::Grip);Key(EKeys::Gamepad_LeftShoulder,B::Grip);
        Key(EKeys::LeftMouseButton,B::Pull);Key(EKeys::Gamepad_RightTrigger,B::Pull);
        Key(EKeys::F,B::Aim);Key(EKeys::Gamepad_LeftTrigger,B::Aim);
        Key(EKeys::C,B::Center);Key(EKeys::Gamepad_RightThumbstick,B::Center);
        Key(EKeys::U,B::Return);Key(EKeys::Gamepad_Special_Left,B::Return);
        Key(EKeys::Tab,Held(EKeys::LeftShift)?B::Prev:B::Next);
        Key(EKeys::Gamepad_DPad_Right,B::Next);Key(EKeys::Gamepad_DPad_Left,B::Prev);
        Key(EKeys::H,B::ToggleHint);Key(EKeys::Gamepad_DPad_Up,B::ToggleHint);
        float MX=0,MY=0;PC.GetInputMouseDelta(MX,MY);
        const double RX=Axis(EKeys::Gamepad_RightX),RY=Axis(EKeys::Gamepad_RightY);
        const double LX=Axis(EKeys::Gamepad_LeftX),LY=Axis(EKeys::Gamepad_LeftY);
        const double MoveX=double(Held(EKeys::W))-double(Held(EKeys::S));
        const double MoveY=double(Held(EKeys::D))-double(Held(EKeys::A));
        if(FMath::Abs(MX)+FMath::Abs(MY)>.01||MoveX||MoveY)Out.device=D::Keys;
        const bool RT=Axis(EKeys::Gamepad_RightTriggerAxis)>.23;
        const bool LT=Axis(EKeys::Gamepad_LeftTriggerAxis)>.23;
        if(FMath::Abs(RX)+FMath::Abs(RY)+FMath::Abs(LX)+FMath::Abs(LY)>.02||LT||RT)
            Out.device=D::Xbox;
        Out.hold(B::Pull,RT);Out.hold(B::Aim,LT);
        Out.yaw=double(MX)*.0034+RX*Dt*2.38;
        Out.pitch=double(MY)*.0034+RY*Dt*1.71;
        Out.zoom=double(PC.WasInputKeyJustPressed(EKeys::MouseScrollDown))*.49-
                 double(PC.WasInputKeyJustPressed(EKeys::MouseScrollUp))*.49;
        Out.move={LY+MoveX,LX+MoveY,0};
        Out.run=Held(EKeys::LeftShift)||Held(EKeys::RightShift)||Held(EKeys::Gamepad_LeftThumbstick);
    }
    Touch.chosen=-1;
    for(int32 I=0;I<10;++I)
    {
        float X=0,Y=0;bool Down=false;
        PC.GetInputTouchState(static_cast<ETouchIndex::Type>(I),X,Y,Down);
        if(Down)Out.device=D::Touch;
        Touch.feed(Layout,Out,I,Down,{X,Y},!bInteractive&&!Game.state().intro());
    }
    if(Touch.chosen>=0)Pad.menu.cursor=Touch.chosen;
    if(bWaitForRelease)
    {
        bWaitForRelease=Out.held!=0;Out.held=Out.pressed=0;Out.move={};
    }
    if(bTitle)
    {
        Out.pressed|=(Out.held&~TitleHeld);
        TitleHeld=Out.held;
    }
    return Out;
}
void FBTEFlow::Refresh(const FString& Caption)
{
    Label={};Label.title=bTitle;Label.total=Book.Profiles.Num();Label.cursor=Book.Cursor;
    Label.unreadable=Book.bUnusable;
    if(bTitle&&Book.Profiles.IsValidIndex(Book.Cursor))
    {
        const auto& Page=Book.Profiles[Book.Cursor];
        const auto R=Page.Safe.progress.room;
        Label.label=std::string(bte::names[bte::index(R)])+
            (Page.Safe.progress.home.rested?"   /   Home at last":"");
        FString Stamp=FString::Printf(TEXT("%d of %d    /    %s UTC"),
            Book.Cursor+1,Book.Profiles.Num(),*Page.Touched.ToString(TEXT("%Y-%m-%d  %H:%M")));
        Label.when=TCHAR_TO_UTF8(*Stamp);
    }
    else if(bTitle)Label.label="Start a new journey";
    Label.fatal=TCHAR_TO_UTF8(*Hold);
    if(Book.NoticeTime>0||Book.bError)Label.notice=TCHAR_TO_UTF8(*Book.Notice);
    Label.warning=Book.bError;
    Label.subtitle=TCHAR_TO_UTF8(*Caption);
    Layout.render(Game,Pad,Label);
    if(Pad.device==bte::Device::Touch&&!bTitle&&Game.state().active()&&
       Game.state().room()!=bte::Room::Crossing&&!Game.state().resting()&&Hold.IsEmpty())Layout.touch(Touch.stick);
}
