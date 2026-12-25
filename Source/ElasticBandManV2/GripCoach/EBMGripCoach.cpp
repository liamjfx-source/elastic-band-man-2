#include "EBMGripCoach.h"
#include "../EBMWorld.h"
#include "Engine/Font.h"
#include "GameFramework/HUD.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMGripCoach
{
namespace Art
{
static constexpr float RailWidth=179.f;
static const FLinearColor Ink(.009f,.019f,.049f,.95f);
static const FLinearColor Empty(.087f,.146f,.212f,1.f);
static const FLinearColor Type(.91f,.96f,1.f,1.f);
static const FLinearColor Aqua(.06f,.73f,.95f,1.f);
static const FLinearColor Honey(1.f,.583f,.055f,1.f);
static const FLinearColor Mint(.24f,1.f,.60f,1.f);

static float Fill(const FReading& State,int32 Hand)
{
    // Normalise to a 40% extension, close to the natural starting stretch
    // of an ordinary single grip. The last segment never implies a safe path.
    const double Unit=State.Pull[Hand]/FMath::Max(1.,State.Natural[Hand]*.40);
    return Unit>0.?float(FMath::Clamp(Unit,.035,1.)):0.f;
}
static FString Caption(const FReading& State)
{
    if(State.Hands==1)
    {
        if(!State.bDrawn)return TEXT("Loose   /   Move away");
        if(State.Impulse[0]<33.)return TEXT("A little stretch");
        return TEXT("Stretched   /   Let go");
    }
    if(State.Draw<1.)return TEXT("Two hands   /   Keep holding");
    if(State.Pull[0]<=0. || State.Pull[1]<=0. || !State.bDrawn)return TEXT("Step back to stretch both");
    return TEXT("Both stretched   /   Let go");
}
}

void Draw(AHUD& Hud,AEBMCharacter& H,UFont* Font,float W,float Height)
{
    static const bool Coach=FParse::Param(FCommandLine::Get(),TEXT("EBMGripCoach"));
    if(!Coach || !H.Swing.Active() || !IsValid(Font) || W<240.f || Height<240.f ||
       Hud.GetOwningPawn()!=&H || !AEBMController::CanFreeSwing(H))return;
    FReading Values;
    if(!H.Swing.ReadGrip(H,Values))return;
    const bool Two=Values.Hands==2;
    const float S=FMath::Clamp(FMath::Min(W/520.f,Height/480.f),.78f,2.4f);
    const float X=FMath::RoundToFloat(.5f*W);
    const float Y=FMath::RoundToFloat(Height*.247f);
    const float Width=FMath::Min((W-26.f)/S,Art::RailWidth);
    const auto Box=[&](float L,float T,float A,float B,const FLinearColor& Shade)
    {
        if(A>0.f && B>0.f)Hud.DrawRect(Shade,X+L*S,Y+T*S,A*S,B*S);
    };
    const FString Label=Art::Caption(Values);
    float TW=0.f,TH=0.f;
    Hud.GetTextSize(Label,TW,TH,Font,1.f);
    if(TW<=0.f || TH<=0.f)return;
    const float Size=FMath::Min(1.18f,FMath::Min((Width-11.f)/TW,16.f/TH));
    const float High=Two?46.f:37.f;
    Box(-Width*.5f-7.f,1.f,Width+14.f,High,Art::Ink);
    Box(-Width*.5f-10.f,4.f,3.f,High-6.f,Art::Ink);
    Box(Width*.5f+7.f,4.f,3.f,High-6.f,Art::Ink);
    const bool Full=Values.bDrawn && (!Two || (Values.Draw>=1. && Values.Pull[1]>0. && Values.Pull[0]>0.));
    Hud.DrawText(Label,Full?Art::Mint:Art::Type,X-TW*Size*S*.5f,Y+(12.f-TH*Size*.5f)*S,Font,Size*S,false);

    const auto Rail=[&](float Start,float End,int32 I,float D,const FLinearColor& Light)
    {
        // Empty outlines stay visible even with no stored extension.
        const float A=FMath::Min(Start,End);
        const float Length=FMath::Abs(Start-End);
        Box(A,24.f,Length,6.f,Art::Empty);
        Box(End>=Start?A:A+Length*(1.f-D),24.f,Length*D,6.f,Light);
        for(int32 J=1;J<I;++J)Box(A+Length*J/I-.55f,24.f,1.1f,6.f,Art::Ink);
    };
    if(!Two)Rail(-Width*.5f,Width*.5f,12,Art::Fill(Values,0),Art::Honey);
    else
    {
        // The left grip is Pin[1], and the first, authoritative contact is right.
        Rail(-3.f,-Width*.5f,6,Art::Fill(Values,1),Art::Aqua);
        Rail(3.f,Width*.5f,6,Art::Fill(Values,0),Art::Honey);
        Box(-Width*.5f,35.f,Width,2.f,Art::Empty);
        const float Drawn=Width*float(Values.Draw);
        Box(-Drawn*.5f,35.f,Drawn,2.f,Full?Art::Mint:Art::Type);
    }
}
}
