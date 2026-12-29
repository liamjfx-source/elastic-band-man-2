#include "EBMSkyTaxi.h"
#include "../EBMWorld.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"

namespace SkyCabPanel
{
    struct FBox
    {
        float X,Y,W,H;
        bool Inside(float PX,float PY) const {return PX>=X && PX<X+W && PY>=Y && PY<Y+H;}
    };

    struct FLayout
    {
        float L=0,T=0,S=0;
        explicit FLayout(APlayerController& PC)
        {
            int32 W=0,H=0;
            PC.GetViewportSize(W,H);
            if(W<100 || H<140) return;
            S=FMath::Min(1.5f,FMath::Min((W-16.f)/396.f,(H-20.f)/201.f));
            L=(W-396.f*S)*.5f;
            T=FMath::Max(8.f,H-217.f*S);
        }
        FBox Box(float X,float Y,float W,float H) const {return {L+X*S,T+Y*S,W*S,H*S};}
        FBox Call() const {return Box(46,125,304,57);}
        FBox Previous() const {return Box(13,39,51,53);}
        FBox Next() const {return Box(332,39,51,53);}
        FBox Confirm() const {return Box(13,132,124,54);}
        FBox Skip() const {return Box(144,132,111,54);}
        FBox Cancel() const {return Box(262,132,121,54);}
    };

    static bool Press(APlayerController& PC,float& X,float& Y)
    {
        bool Down=false;
        if(PC.WasInputKeyJustPressed(EKeys::Touch1))
        {
            PC.GetInputTouchState(ETouchIndex::Touch1,X,Y,Down);
            return Down;
        }
        return PC.WasInputKeyJustPressed(EKeys::LeftMouseButton) && PC.GetMousePosition(X,Y);
    }

    static bool Released(APlayerController& PC)
    {
        for(const FKey& K:{EKeys::T,EKeys::Enter,EKeys::BackSpace,EKeys::SpaceBar,
                           EKeys::LeftMouseButton,EKeys::Touch1,EKeys::Gamepad_FaceButton_Bottom,
                           EKeys::Gamepad_FaceButton_Right,EKeys::Gamepad_FaceButton_Left,
                           EKeys::Gamepad_DPad_Up})
            if(PC.IsInputKeyDown(K)) return false;
        return true;
    }
}

void AEBMSkyTaxi::Choose(int32 Step)
{
    do {Goal=(Goal+Step+Stops.Num())%Stops.Num();} while(Goal==At);
    ReasonText.Reset();
}

bool AEBMSkyTaxi::Input(APlayerController& PC,ESkyCabAction Action,bool bAllow)
{
    auto* Hero=Cast<AEBMCharacter>(PC.GetPawn());
    if(!Hero || !IsActorTickEnabled() || GetWorld()->IsPaused()) return false;
    if(Trip==ETrip::Street)
    {
        if(Action!=ESkyCabAction::Call || !bAllow || bReleaseGuard || !Free(PC,*Hero)) return false;
        At=Near(*Hero);
        if(!Stops.IsValidIndex(At)) return false;
        Customer=&PC; Rider=Hero;
        Goal=At;
        Choose(1);
        bNeutral=false;
        SetStage(ETrip::Choose);
        return true;
    }
    if(Customer.Get()!=&PC || Hero!=Rider.Get()) return false;
    if(Action==ESkyCabAction::Cancel)
    {
        if(Trip==ETrip::Choose) RestoreRider(false);
        else if(!bReturn && Trip!=ETrip::Alight) Abort();
        return true;
    }
    if(Trip==ETrip::Choose)
    {
        if(!bAllow){RestoreRider(false);return true;}
        if(Action==ESkyCabAction::Next) Choose(1);
        if(Action==ESkyCabAction::Previous) Choose(-1);
        if(Action==ESkyCabAction::Fly || Action==ESkyCabAction::Skip)
        {
            bFast=Action==ESkyCabAction::Skip;
            Board(PC,*Hero);
        }
    }
    else if(Action==ESkyCabAction::Skip && !bReturn) Express();
    return true;
}

bool AEBMSkyTaxi::Poll(APlayerController& PC,bool bAllow,float Dt)
{
    using namespace SkyCabPanel;
    bOffer=bAllow && !bReleaseGuard;
    if(GetWorld()->IsPaused()) return false;
    if(bReleaseGuard)
    {
        bReleaseGuard=!Released(PC);
        return true;
    }
    auto* Hero=Cast<AEBMCharacter>(PC.GetPawn());
    if(!Hero) return false;
    const FLayout View(PC);
    const auto Pressed=[&](const FKey& K){return PC.WasInputKeyJustPressed(K);};
    float X=0,Y=0;
    const bool Pointer=Press(PC,X,Y) && View.S>0;
    if(Trip==ETrip::Street)
    {
        if(!bAllow || Near(*Hero)==INDEX_NONE || !Free(PC,*Hero)) return false;
        if(Pressed(EKeys::T) || Pressed(EKeys::Gamepad_DPad_Up) || (Pointer && View.Call().Inside(X,Y)))
            return Input(PC,ESkyCabAction::Call,true);
        return false;
    }
    if(Customer.Get()!=&PC) return false;
    if(Trip==ETrip::Choose && !bAllow){RestoreRider(false);return true;}
    if(!bNeutral)
    {
        bNeutral=Released(PC);
        return true;
    }
    auto Fire=[&](ESkyCabAction Act){return Input(PC,Act,bAllow);};
    if(Pressed(EKeys::BackSpace) || Pressed(EKeys::Gamepad_FaceButton_Right) ||
       (Pointer && View.Cancel().Inside(X,Y))) return Fire(ESkyCabAction::Cancel);
    if(Pressed(EKeys::SpaceBar) || Pressed(EKeys::Gamepad_FaceButton_Left) ||
       (Pointer && View.Skip().Inside(X,Y))) return Fire(ESkyCabAction::Skip);
    if(Trip==ETrip::Choose)
    {
        if(Pressed(EKeys::Left) || Pressed(EKeys::Gamepad_DPad_Left) ||
           (Pointer && View.Previous().Inside(X,Y))) return Fire(ESkyCabAction::Previous);
        if(Pressed(EKeys::Right) || Pressed(EKeys::Gamepad_DPad_Right) ||
           (Pointer && View.Next().Inside(X,Y))) return Fire(ESkyCabAction::Next);
        if(Pressed(EKeys::Enter) || Pressed(EKeys::Gamepad_FaceButton_Bottom) ||
           (Pointer && View.Confirm().Inside(X,Y))) return Fire(ESkyCabAction::Fly);
    }
    else
    {
        float MX=0,MY=0;
        if(PC.IsInputKeyDown(EKeys::RightMouseButton)) PC.GetInputMouseDelta(MX,MY);
        const double Rate=FMath::Min(Dt,.09f)*102.;
        auto R= Boom->GetRelativeRotation();
        R.Yaw=FMath::UnwindDegrees(R.Yaw+MX*.23+Rate*PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX));
        R.Pitch=FMath::Clamp(R.Pitch-MY*.2+Rate*PC.GetInputAnalogKeyState(EKeys::Gamepad_RightY),-72.,29.);
        Boom->SetRelativeRotation(R);
    }
    return true;
}

void AEBMSkyTaxi::Display(AHUD& HUD,APlayerController& PC) const
{
    const auto* Hero=Cast<AEBMCharacter>(PC.GetPawn());
    if(!Hero || !GEngine || !IsActorTickEnabled() || GetWorld()->IsPaused()) return;
    const SkyCabPanel::FLayout View(PC);
    if(View.S<=0.f) return;
    auto* Font=GEngine->GetSmallFont();
    if(!Font) return;
    const FLinearColor Ink(.011,.024,.057,.98),Paper(.91,.97,1.),Blue(.061,.137,.234),
                       Accent(.27,1.,.87),Gold(1.,.74,.25),Mist(.56,.75,.91);
    auto Rect=[&](SkyCabPanel::FBox Box,FLinearColor Colour)
    {
        HUD.DrawRect(Colour,Box.X,Box.Y,Box.W,Box.H);
    };
    auto Label=[&](SkyCabPanel::FBox Box,const FString& Text,float Size,FLinearColor Colour)
    {
        float W=0,H=0;
        HUD.GetTextSize(Text,W,H,Font,1.f);
        const float K=FMath::Min((Box.W-9.f*View.S)/FMath::Max(1.f,W),
                                 View.S*Size/FMath::Max(1.f,H));
        HUD.DrawText(Text,Colour,Box.X+(Box.W-W*K)*.5f,Box.Y+(Box.H-H*K)*.5f,Font,K);
    };
    auto Button=[&](SkyCabPanel::FBox Box,const FString& Text,bool bPrimary=false)
    {
        Rect(Box,bPrimary?Accent:Blue);
        Label(Box,Text,19.f,bPrimary?Ink:Paper);
    };
    if(Trip==ETrip::Street)
    {
        if(bOffer && Near(*Hero)!=INDEX_NONE && Free(PC,*Hero))
            Button(View.Call(),TEXT("T   /   Call an air taxi     \u00a32"),true);
        return;
    }
    if(Customer.Get()!=&PC || !Stops.IsValidIndex(Goal)) return;
    Rect(View.Box(0,0,396,198),Ink);
    Rect(View.Box(0,0,396,3),Accent);
    const bool bMenu=Trip==ETrip::Choose;
    const bool bExit=Trip==ETrip::Alight || bReturn;
    const double Now=GetWorld()->GetTimeSeconds();
    const bool bHint=!ReasonText.IsEmpty() && (Now<HintUntil || Trip==ETrip::Hold);
    const FString Heading=bMenu
        ? FString::Printf(TEXT("AIR TAXI    /    \u00a3%d on arrival    /    You have \u00a3%d"),Price(),Hero->Money)
        : FString::Printf(TEXT("AIR TAXI    /    %s    /    %.0f m"),bReturn?TEXT("Free return"):TEXT("Flight"),
                         (Hull->GetComponentLocation().Z-GetActorLocation().Z-151.)*.01);
    Label(View.Box(8,6,380,29),Heading,16.f,Mist);
    Label(View.Box(67,36,262,57),Stops[bReturn?At:Goal].Name,25.f,Paper);
    if(bMenu)
    {
        Button(View.Previous(),TEXT("<"));
        Button(View.Next(),TEXT(">"));
        Button(View.Confirm(),TEXT("Enter   Fly"),true);
    }
    else
    {
        Label(View.Confirm(),Trip==ETrip::Hold ? TEXT("Waiting") :
              (bExit?TEXT("Arriving"):TEXT("Look around")),17.f,Mist);
    }
    const FString Line=bHint?ReasonText:(bMenu?TEXT("Choose a stop. Fly or skip for the same fare.") :
        (bExit?TEXT("Wait for the door."):TEXT("Drag with the right button or use the right stick.")));
    Label(View.Box(8,95,380,32),Line,17.f,bHint?Gold:Mist);
    if(!bExit)
    {
        Button(View.Skip(),TEXT("Space  Skip"));
        Button(View.Cancel(),bMenu?TEXT("Back"):TEXT("Return"));
    }
}

