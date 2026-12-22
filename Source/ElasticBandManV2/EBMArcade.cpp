#include "EBMArcade.h"
#include "EBMArcadeRules.h"
#include "EBMWorld.h"
#include "Components/CapsuleComponent.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMArcade {
using namespace EBMRivercrestArcade;
namespace {
const FName StationTag(TEXT("EBM_RIVERCREST_ARCADE"));
const FName CabinetTag(TEXT("EBM_RIV_ARCADE_CABINET"));
const TCHAR* Titles[]={TEXT("STOPLIGHT"),TEXT("SIGNAL SEQUENCE"),TEXT("BAND BLASTER")};
struct State
{
    TWeakObjectPtr<AEBMController> Owner;
    TWeakObjectPtr<AEBMCharacter> Hero;
    TWeakObjectPtr<AActor> Station;
    TMap<FName,int32> Best;
    Run Play;
    bool bOpen=false,bIgnoreMouse=false,bIgnoreTouch=false,bIgnorePad=false;
    int32 Plays=0;
};
TMap<TWeakObjectPtr<AEBMController>,State> Sessions;
TMap<TWeakObjectPtr<UWorld>,TArray<TWeakObjectPtr<AActor>>> Markers;
struct Box {float X,Y,W,H; bool Contains(float U,float V)const{return U>=X&&U<X+W&&V>=Y&&V<Y+H;} };
struct Layout {
    Box Frame,Buttons[4],Exit,Play;
};
Layout Screen(float W,float H)
{
    const float BW=FMath::Min(W-32.f,650.f),BH=FMath::Min(H-24.f,420.f),L=(W-BW)*.5f,T=(H-BH)*.5f;
    Layout Lyt{{L,T,BW,BH},{},{L+BW-102,T+14,86,32},{L+BW*.30f,T+BH-68,BW*.40f,46}};
    for(int I=0;I<4;++I)Lyt.Buttons[I]={L+12.f+I*((BW-24.f)*.25f),T+BH*.53f,(BW-24.f)*.25f-5.f,BH*.23f};
    return Lyt;
}
State* Get(const AEBMController& PC)
{
    return Sessions.Find(TWeakObjectPtr<AEBMController>(const_cast<AEBMController*>(&PC)));
}
bool Map(const UWorld* W)
{
    return W&&W->GetOutermost()->GetName().Contains(TEXT("RivercrestResortArcade"));
}
FName CabinetId(const AActor* A)
{
    if(A)for(const FName& Tag:A->Tags)if(Tag.ToString().StartsWith(TEXT("ArcadeId=")))return Tag;
    return NAME_None;
}
Game GameFor(const AActor& A)
{
    if(A.ActorHasTag(TEXT("ArcadeGame=Timing")))return Game::Timing;
    if(A.ActorHasTag(TEXT("ArcadeGame=Memory")))return Game::Memory;
    return Game::Targets;
}
void Finish(State& S)
{
    if(auto* A=S.Station.Get())
    {
        int32& Best=S.Best.FindOrAdd(CabinetId(A));
        Best=FMath::Max(Best,int32(S.Play.Score));
    }
}
void OpenRun(State& S)
{
    if(auto* A=S.Station.Get())
        S.Play.Start(GameFor(*A),A->GetWorld()->GetTimeSeconds(),GetTypeHash(CabinetId(A))^(++S.Plays*2654435761u));
}
void Close(State& S)
{
    if(S.Play.State==Phase::Result)Finish(S);
    S.bOpen=false;
    if(auto* PC=S.Owner.Get())
    {
        PC->WasSpace=PC->IsInputKeyDown(EKeys::SpaceBar)||PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom);
        PC->WasMouse=PC->IsInputKeyDown(EKeys::LeftMouseButton);
        PC->WasRight=PC->IsInputKeyDown(EKeys::RightMouseButton)||PC->IsInputKeyDown(EKeys::Gamepad_LeftShoulder);
    }
}
AActor* Locate(AEBMController& PC,AActor* Expected)
{
    auto* H=Cast<AEBMCharacter>(PC.GetPawn());
    UWorld* W=PC.GetWorld();
    if(!H||!Map(W)||PC.bMiniMapExpanded||PC.bKeyMarkerSettingsOpen||H->IsHidden()||H->bWaitingAfterWorldFall)
        return nullptr;
    if(Expected&&!Expected->ActorHasTag(StationTag)&&!Expected->ActorHasTag(CabinetTag))return nullptr;
    const FName Wanted=CabinetId(Expected);
    if(Expected&&Wanted.IsNone())return nullptr;
    TWeakObjectPtr<UWorld> Key(W);
    auto* List=Markers.Find(Key);
    if(!List)
    {
        for(auto It=Markers.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
        List=&Markers.FindOrAdd(Key);
        for(TActorIterator<ATargetPoint> It(W);It;++It)if(It->ActorHasTag(StationTag))List->Add(*It);
    }
    const FVector Foot=H->GetActorLocation()-FVector(0,0,H->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    double Range=FMath::Square(230.);
    AActor* Best=nullptr;
    for(const auto& Entry:*List)
    {
        AActor* S=Entry.Get();
        if(!S||(Expected&&CabinetId(S)!=Wanted))continue;
        const FVector Delta=Foot-S->GetActorLocation();
        const double R2=Delta.SizeSquared2D();
        if(FMath::Abs(Delta.Z)>80.||R2>=Range||FVector::DotProduct(Delta,S->GetActorForwardVector())< -46.)continue;
        Range=R2;Best=S;
    }
    return Best;
}
}
bool Active(const AEBMController& PC){const State* S=Get(PC);return S&&S->bOpen;}
AActor* Prompt(AEBMController& PC){return Active(PC)?nullptr:Locate(PC,nullptr);}
bool Use(AEBMController& PC,AActor* Hit)
{
    if(Active(PC))return true;
    auto* H=Cast<AEBMCharacter>(PC.GetPawn());
    auto* A=Locate(PC,Hit);
    if(!A||!H||!PC.IsLocalController()||!H->GetCharacterMovement()->IsMovingOnGround()||
       H->bGrappling||H->RoofPhase!=AEBMCharacter::ERoofPhase::None||PC.StretchFlightOwner.IsValid())return false;
    for(auto It=Sessions.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
    State& S=Sessions.FindOrAdd(TWeakObjectPtr<AEBMController>(&PC));
    S.Owner=&PC;S.Hero=H;S.Station=A;S.bOpen=true;
    S.bIgnoreMouse=true;S.bIgnoreTouch=true;S.bIgnorePad=true;
    PC.CancelMiniMapTravel();PC.StretchOwner.Reset();PC.bShowStretchMarker=false;
    H->Target=nullptr;H->bCharging=false;H->Charge=0.f;H->GetCharacterMovement()->StopMovementImmediately();
    H->ConsumeMovementInputVector();OpenRun(S);
    return true;
}
static void Smoke(AEBMController& PC)
{
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("EBMRivercrestArcadeSmoke"));
    if(!Enabled||!Map(PC.GetWorld()))return;
    static int Step=0;
    static float Next=1.6f;
    static TWeakObjectPtr<AActor> Target;
    const float Now=PC.GetWorld()->GetTimeSeconds();
    if(Step>=6||Now<Next)return;
    auto FinishSmoke=[&](const TCHAR* Fail){
        if(Fail){UE_LOG(LogTemp,Error,TEXT("RIVERCREST_ARCADE_SMOKE_FAIL phase=%d %s"),Step,Fail);}
        else {UE_LOG(LogTemp,Display,TEXT("RIVERCREST_ARCADE_SMOKE_PASS markers=25 types=3 routes=E,X,click score=checked replay=checked exit=checked"));}
        Step=6;FPlatformMisc::RequestExitWithStatus(false,Fail?24:0);
    };
    auto* Hero=Cast<AEBMCharacter>(PC.GetPawn());
    if(!Hero){if(Now>10.f)FinishSmoke(TEXT("no local hero"));return;}
    if((Step%2)==0)
    {
        int Count=0;
        bool Present[3]={};
        const int Type=Step/2;
        for(TActorIterator<ATargetPoint> It(PC.GetWorld());It;++It)
        {
            if(!It->ActorHasTag(StationTag))continue;
            ++Count;
            const int G=static_cast<int>(GameFor(**It));
            Present[G]=true;
            if(G==Type&&!Target.IsValid())Target=*It;
        }
        if(Count!=25||!Present[0]||!Present[1]||!Present[2]||!Target.IsValid())
        { FinishSmoke(TEXT("missing or duplicate cabinet station tags"));return; }
        FVector P=Target->GetActorLocation()+FVector(0.,0.,Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+10.);
        FCollisionQueryParams Q(SCENE_QUERY_STAT(ArcadeSmokeCapsule),false,Hero);
        const auto C=FCollisionShape::MakeCapsule(Hero->GetCapsuleComponent()->GetScaledCapsuleRadius(),Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        if(PC.GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,C,Q)||
           !Hero->SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics))
        {FinishSmoke(TEXT("native cabinet approach capsule blocked"));return;}
        Hero->GetCharacterMovement()->StopMovementImmediately();
        Hero->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
        PC.SetControlRotation(FRotator(-8.,Target->GetActorRotation().Yaw+180.,0.));
        ++Step;Next=Now+.45f;return;
    }
    const int Route=Step/2;
    if(!Hero->GetCharacterMovement()->IsMovingOnGround()||Prompt(PC)!=Target.Get())
    {FinishSmoke(TEXT("could not stand at cabinet prompt"));return;}
    if(Route==0)PC.BuildingInteractPressed();
    else if(Route==1){int32 W=0,H=0;PC.GetViewportSize(W,H);PC.GamepadInteract(*Hero,W*.5f,H*.5f);}
    else
    {
        for(TActorIterator<AActor> It(PC.GetWorld());It;++It)
        {
            if(It->ActorHasTag(CabinetTag)&&CabinetId(*It)==CabinetId(Target.Get()))
            {PC.TryClickWorldActor(*It);break;}
        }
    }
    State* S=Get(PC);
    if(!S||!S->bOpen||S->Station!=Target){FinishSmoke(TEXT("interaction route did not open selected cabinet"));return;}
    if(Route==0)
    {
        for(int I=0;I<5;++I)S->Play.Press(0,S->Play.Since+S->Play.TargetCentre()/(1.12+I*.27));
        if(S->Play.State!=Phase::Result||S->Play.Score!=750){FinishSmoke(TEXT("timing rules"));return;}
    }
    else if(Route==1)
    {
        const double Ready=S->Play.Since+2.6;
        for(int I=0;I<3;++I)S->Play.Press(S->Play.Pattern[I],Ready+I*.08);
        if(S->Play.Score!=170||S->Play.State!=Phase::Preview){FinishSmoke(TEXT("memory rules"));return;}
    }
    else
    {
        S->Play.Press(S->Play.Lit,S->Play.Since+.15);
        S->Play.Tick(S->Play.Deadline);
        if(S->Play.State!=Phase::Result||S->Play.Score!=50){FinishSmoke(TEXT("targets rules"));return;}
    }
    Finish(*S);
    if(S->Best.FindRef(CabinetId(Target.Get()))<=0){FinishSmoke(TEXT("high score"));return;}
    OpenRun(*S);
    if(S->Play.Score!=0||!S->bOpen){FinishSmoke(TEXT("replay"));return;}
    Close(*S);
    if(Active(PC)){FinishSmoke(TEXT("close"));return;}
    Target.Reset();++Step;Next=Now+.15f;
    if(Step>=6)FinishSmoke(nullptr);
}

bool Tick(AEBMController& PC)
{
    Smoke(PC);
    State* S=Get(PC);
    if(!S||!S->bOpen)return false;
    if(!S->Station.IsValid()||!S->Hero.IsValid()||S->Hero.Get()!=PC.GetPawn()||
       !Map(PC.GetWorld())||S->Hero->bWaitingAfterWorldFall||
       FVector::Dist2D(S->Hero->GetActorLocation(),S->Station->GetActorLocation())>360.)
    { Close(*S);return true; }
    const double Now=PC.GetWorld()->GetTimeSeconds();
    if(PC.WasInputKeyJustPressed(EKeys::Escape)||PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))
    { Close(*S);return true; }
    int32 W=0,H=0;PC.GetViewportSize(W,H);
    const Layout L=Screen(float(W),float(H));
    int Cell=-1;
    bool Replay=false;
    float PX=0,PY=0;bool Touch=false;
    PC.GetInputTouchState(ETouchIndex::Touch1,PX,PY,Touch);
    const bool Mouse=PC.IsInputKeyDown(EKeys::LeftMouseButton);
    const bool Pad=PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom)||PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
    const bool TouchEdge=Touch&&!S->bIgnoreTouch;
    const bool MouseEdge=Mouse&&!S->bIgnoreMouse&&PC.GetMousePosition(PX,PY);
    S->bIgnoreTouch=Touch;S->bIgnoreMouse=Mouse;
    if(TouchEdge||MouseEdge)
    {
        if(L.Exit.Contains(PX,PY)){Close(*S);return true;}
        Replay=L.Play.Contains(PX,PY);
        for(int I=0;I<4;++I)if(L.Buttons[I].Contains(PX,PY))Cell=I;
    }
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
    const FKey PadKeys[]={EKeys::Gamepad_DPad_Left,EKeys::Gamepad_DPad_Up,EKeys::Gamepad_DPad_Right,EKeys::Gamepad_DPad_Down};
    for(int I=0;I<4;++I)if(PC.WasInputKeyJustPressed(Keys[I])||PC.WasInputKeyJustPressed(PadKeys[I]))Cell=I;
    const bool Fire=PC.WasInputKeyJustPressed(EKeys::SpaceBar)||(Pad&&!S->bIgnorePad);
    S->bIgnorePad=Pad;
    if(S->Play.State==Phase::Result)
    {
        Finish(*S);
        if(Replay||Fire)OpenRun(*S);
    }
    else
    {
        if(S->Play.Mode==Game::Timing&&(Replay||Fire))Cell=0;
        if(Cell>=0)S->Play.Press(Cell,Now);
        else S->Play.Tick(Now);
        if(S->Play.State==Phase::Result)Finish(*S);
    }
    return true;
}
bool Draw(AEBMHUD& HUD,float W,float H,UFont* Font)
{
    auto* PC=Cast<AEBMController>(HUD.GetOwningPlayerController());
    const State* S=PC?Get(*PC):nullptr;
    if(!S||!S->bOpen||W<160.f||H<130.f||!HUD.GetWorld())return false;
    const Layout L=Screen(W,H);
    const float X=L.Frame.X,Y=L.Frame.Y,F=L.Frame.W,Height=L.Frame.H;
    const float Scale=FMath::Clamp(F/620.f,.51f,1.f);
    const auto Rect=[&](Box B,FLinearColor C){HUD.DrawRect(C,B.X,B.Y,B.W,B.H);};
    const auto Text=[&](const FString& V,float Px,float Py,float Z=1.f,FLinearColor C=FLinearColor::White)
        {HUD.DrawText(V,C,Px,Py,Font,Z*Scale);};
    const FLinearColor Ink(.018f,.026f,.047f,.98f),Neon(.23f,1.f,.84f),Gold(1.f,.79f,.36f),Faint(.14f,.28f,.39f);
    HUD.DrawRect(FLinearColor(0,0,0,.62f),0,0,W,H);Rect(L.Frame,Ink);
    HUD.DrawRect(Neon,X,Y,F,4);
    Text(TEXT("RIVERCREST  /  FREE PLAY"),X+14,Y+12,.94f,Neon);
    Text(Titles[static_cast<int>(S->Play.Mode)],X+14,Y+44,1.85f);
    Rect(L.Exit,Faint);Text(TEXT("EXIT"),L.Exit.X+15,L.Exit.Y+8,1.05f);
    const double Now=HUD.GetWorld()->GetTimeSeconds();
    Text(FString::Printf(TEXT("SCORE %d   |   BEST %d"),S->Play.Score,S->Best.FindRef(CabinetId(S->Station.Get()))),
         X+14,Y+Height*.25f,1.08f,Gold);
    Text(TEXT("Exit: Esc / B"),X+F*.69f,Y+Height*.25f,.91f);
    if(S->Play.State==Phase::Result)
    {
        Text(FString::Printf(TEXT("ROUND COMPLETE   |   %d hits   |   %d misses"),S->Play.Rounds,S->Play.Misses),
             X+14,Y+Height*.44f,1.27f);
        Rect(L.Play,Neon);Text(TEXT("REPLAY  [Space / A]"),L.Play.X+10,L.Play.Y+12,1.f,Ink);
    }
    else if(S->Play.Mode==Game::Timing)
    {
        Text(FString::Printf(TEXT("Stop the marker in the gold zone.  Round %d of 5"),S->Play.Rounds+1),X+14,Y+Height*.37f,1.05f);
        const float TX=X+F*.05f,TW=F*.90f,TY=Y+Height*.53f;
        HUD.DrawRect(Faint,TX,TY,TW,35);
        HUD.DrawRect(Gold,TX+TW*float(S->Play.TargetCentre()-S->Play.TargetWidth()),TY,2*TW*float(S->Play.TargetWidth()),35);
        HUD.DrawRect(FLinearColor::White,TX+TW*float(S->Play.Cursor(Now))-3,TY-5,6,45);
        Rect(L.Play,Neon);Text(TEXT("STOP  [Space / A]"),L.Play.X+10,L.Play.Y+12,1.f,Ink);
    }
    else
    {
        const int Hot=S->Play.Light(Now);
        const bool Memory=S->Play.Mode==Game::Memory;
        const FString Hint=Memory?
            (S->Play.State==Phase::Preview?TEXT("WATCH the numbered panels"):FString::Printf(TEXT("REPEAT  |  %d of %d   |   %.0fs"),
              S->Play.Index+1,S->Play.Length,FMath::Max(0.,S->Play.Deadline-Now))):
            FString::Printf(TEXT("Hit the bright target   |   %.0fs left"),FMath::Max(0.,S->Play.Deadline-Now));
        Text(Hint,X+14,Y+Height*.38f,1.12f);
        const TCHAR* Direction[]={TEXT("LEFT"),TEXT("UP"),TEXT("RIGHT"),TEXT("DOWN")};
        for(int I=0;I<4;++I)
        {
            const Box B=L.Buttons[I];Rect(B,Hot==I?Neon:Faint);
            Text(FString::Printf(TEXT("%d %s"),I+1,Direction[I]),B.X+8,B.Y+B.H*.28f,1.05f,Hot==I?Ink:FLinearColor::White);
            if(Hot==I)Text(TEXT("ACTIVE"),B.X+8,B.Y+B.H*.61f,.95f,Ink);
        }
        Text(TEXT("Use 1-4, D-pad directions, or click/tap a panel."),X+14,Y+Height*.84f,.94f);
    }
    return true;
}
}
