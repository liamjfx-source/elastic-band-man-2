#include "BTEGame.h"
#include "BTEFlow.h"
#include "BTEStudio.h"
#include "BTECoil.h"
#include "BTESound.h"
#include "BTEUnits.h"
#include "../Core/BTEPerformance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraTypes.h"
#include "Engine/World.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

ABTEGameMode::ABTEGameMode()
{
    DefaultPawnClass=nullptr;
    PlayerControllerClass=ABTEPlayer::StaticClass();
    HUDClass=ABTEOverlay::StaticClass();
}
void ABTEGameMode::RestartPlayer(AController* NewPlayer)
{
    if(!NewPlayer||NewPlayer->GetPawn()||!Cast<ABTEPlayer>(NewPlayer))return;
    if(auto* Avatar=GetWorld()->SpawnActor<ABTECoil>())NewPlayer->Possess(Avatar);
}
ABTEPlayer::ABTEPlayer()
{
    bAutoManageActiveCameraTarget=false;
    bEnableTouchEvents=true;
    bEnableClickEvents=false;
    bShowMouseCursor=false;
}
void ABTEPlayer::BeginPlay()
{
    Super::BeginPlay();
    if(!IsLocalController())return;
    Session=MakeShared<FBTEFlow>();
    SleepNotice=FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this,&ABTEPlayer::LostFocus);
    DeactivateNotice=FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this,&ABTEPlayer::LostFocus);
    SetViewTarget(this);
    Prepare();
}
void ABTEPlayer::Hold(const FString& Problem)
{
    auto& S=*Session;
    S.Hold=Problem;S.bRunning=S.bTitle=false;
    if(Mixer)Mixer->Stop();
    if(Stage)Stage->StopFilm();
    UE_LOG(LogTemp,Error,TEXT("BTE HOLD %s"),*Problem);
    S.Refresh(FString());
}
void ABTEPlayer::Prepare()
{
    auto* ChapterWorld=GetWorld();
    const FString Package=ChapterWorld->GetPackage()->GetName();
    if(!FString(FApp::GetProjectName()).Equals(TEXT("BornToEscape"))||
       !Package.Equals(TEXT("/Game/BornToEscape/Maps/FollowTheLights"),ESearchCase::CaseSensitive)||
       ChapterWorld->GetNetMode()!=NM_Standalone)
    {
        Hold(TEXT("Open the independent FollowTheLights test map in standalone play."));return;
    }
    if(!GetPawn())
    {
        if(auto* GM=GetWorld()->GetAuthGameMode<ABTEGameMode>())GM->RestartPlayer(this);
    }
    Performer=Cast<ABTECoil>(GetPawn());
    if(!Performer){Hold(TEXT("The standalone Coil pawn was not created."));return;}
    FString Why;
    if(!Performer->BindApprovedRig(Why)){Hold(Why);return;}
    Performer->Coil->AddTickPrerequisiteActor(this);
    Stage=GetWorld()->SpawnActor<ABTEStudio>();
    if(!Stage||!Stage->Prepare(Why)){Hold(Why.IsEmpty()?TEXT("Missing chapter stage."):Why);return;}
    Mixer=NewObject<UBTESound>(this);
    if(!Mixer->Prime(Stage,Why)){Hold(Why);return;}
    auto& S=*Session;
    S.Game.options.simple=PLATFORM_IOS||PLATFORM_ANDROID;
    if(S.Game.options.simple)S.Pad.device=bte::Device::Touch;
    S.Book.Find();
    S.bTitle=!S.Book.Profiles.IsEmpty()||S.Book.bUnusable;
    if(S.bTitle)
    {
        Performer->SetActorHiddenInGame(true);
        S.Pad.reset(S.Game);
        S.Refresh(FString());CaptureMode();
    }
    else Start(false);
}
void ABTEPlayer::Start(bool bContinue)
{
    auto& S=*Session;
    if(bContinue)
    {
        if(!S.Book.Resume(S.Game)){S.Refresh(FString());return;}
    }
    else S.Book.New();
    S.bRunning=true;S.bTitle=false;S.bWaitForRelease=true;
    S.Pad.reset(S.Game);
    S.Touch.release();
    Performer->SetActorHiddenInGame(false);
#if !UE_BUILD_SHIPPING
    S.bObserve=FParse::Param(FCommandLine::Get(),TEXT("BTEObserve"));
    if(S.bObserve)
        UE_LOG(LogTemp,Display,TEXT("BTE OBS begin %d"),bContinue?1:0);
#endif
    SetViewTarget(this);
    Frame(0.f);
    if(!S.bRunning)return;
    // Warm the stage and the pose first. Begin audio and story time together
    // on the first live frame instead of racing the one-time mesh build.
    S.bInitialFrame=true;
    CaptureMode();
    UE_LOG(LogTemp,Display,TEXT("BTE START %s"),bContinue?TEXT("resume"):TEXT("new film"));
}
void ABTEPlayer::LostFocus()
{
    if(!Session||!Session->bRunning)return;
    auto& S=*Session;
    S.Touch.release();S.Pad.focusLost(S.Game);
    if(Mixer)Mixer->Update(S.Game,S.Pad,0.f);
    S.Book.Save(S.Game);S.Refresh(Mixer?Mixer->Caption(S.Game.state()):FString());
}
void ABTEPlayer::CaptureMode()
{
    auto& S=*Session;
    const bool Show=S.bTitle||S.Pad.menu.open||S.Game.state().leaving()||!S.Hold.IsEmpty();
    if(bShowMouseCursor==Show&&S.bShowCursor==Show&&S.bInitialFrame==false)return;
    S.bShowCursor=Show;bShowMouseCursor=Show;
    if(Show)
    {
        FInputModeGameAndUI Input;
        Input.SetHideCursorDuringCapture(false);Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        SetInputMode(Input);
    }
    else
    {
        FInputModeGameOnly Input;Input.SetConsumeCaptureMouseDown(false);SetInputMode(Input);
    }
}
void ABTEPlayer::Frame(float Delta)
{
    auto& S=*Session;
    FString Reason;
    if(!Stage->Present(S.Game,S.Pad,Mixer->Mouth(S.Game.state()),Delta,Reason)){Hold(Reason);return;}
    const auto& State=S.Game.state();
    Performer->Stage(bte::directCoil(S.Game,S.Pad),Stage->CameraPose.GetLocation(),Delta);
    Mixer->Update(S.Game,S.Pad,Delta);
    if(S.Room!=bte::index(State.room()))
    {
        S.Room=bte::index(State.room());S.Debounce=0.;
        UE_LOG(LogTemp,Display,TEXT("BTE ROOM %d loops %d balls %d"),S.Room,State.p.spare,State.p.ammo);
    }
#if !UE_BUILD_SHIPPING
    if(S.bObserve)
        S.Witness.observe(State,S.Pad.filmSkipped,[](const char* Tag,int Value){
            UE_LOG(LogTemp,Display,TEXT("BTE OBS %s %d"),UTF8_TO_TCHAR(Tag),Value);
        });
#endif
    S.Refresh(Mixer->Caption(State));
}
void ABTEPlayer::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if(!Session)return;
    auto& S=*Session;
    S.Book.Step(Dt);
    auto In=S.Poll(*this,Dt);
    using B=bte::Button;
    if(!S.Hold.IsEmpty())
    {
        if(In.hit(B::Menu)||In.hit(B::Back))UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        S.Refresh(FString());return;
    }
    if(S.bTitle)
    {
        S.Pad.device=In.device;
        int32 N=S.Book.Profiles.Num();
        if(N>0)
        {
            int32 Step=int32(In.hit(B::Right))-int32(In.hit(B::Left));
            S.Book.Cursor=(S.Book.Cursor+N+Step)%N;
        }
        if(In.hit(B::Fresh))Start(false);
        else if(N&&In.hit(B::Resume))Start(true);
        else S.Refresh(FString());
        return;
    }
    if(!S.bRunning)return;
    if(S.bInitialFrame)
    {
        if(!S.Game.state().paused)
        {
            Mixer->Begin(S.Game.state());S.bInitialFrame=false;
        }
        Dt=0.f;
    }
    const auto& State=S.Game.state();
    double GameDt=State.intro()?Mixer->FilmStep(State.movie,Dt):Dt;
    S.Pad.drive(S.Game,In,GameDt);
    auto& Menu=S.Pad.menu;
    S.Debounce-=Dt;
    const bool bCheckpoint=!State.intro()&&!S.Book.bError&&S.Game.revision()!=S.Book.Confirmed&&
        (S.Book.Active.Journal.slot<0||bte::archive::milestone(S.Book.Active.Safe.progress,State));
    if(Menu.requestSave||Menu.requestQuit||bCheckpoint||(!State.paused&&S.Debounce<=0.))
    {
        if(!State.intro())S.Book.Save(S.Game,Menu.requestSave);
        S.Debounce=.32;Menu.requestSave=false;
    }
    if(Menu.requestQuit)
    {
        bool bWritten=State.intro()||(!S.Book.bError&&S.Book.Confirmed==S.Game.revision());
        if(Menu.acceptExit(bWritten))
            UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
    }
    CaptureMode();
    if(S.Game.state().paused)
    {
        Mixer->Update(S.Game,S.Pad,Dt);
        S.Refresh(Mixer->Caption(State));return;
    }
    Frame(Dt);
}
void ABTEPlayer::CalcCamera(float Dt,FMinimalViewInfo& View)
{
    if(!Stage||!Session||!Session->bRunning){Super::CalcCamera(Dt,View);return;}
    View.Location=Stage->CameraPose.GetLocation();
    View.Rotation=Stage->CameraPose.Rotator();
    View.FOV=Stage->Angle;View.AspectRatio=16.f/9.f;View.bConstrainAspectRatio=false;
    View.PostProcessBlendWeight=1.f;
    auto& FX=View.PostProcessSettings;
    FX.bOverride_MotionBlurAmount=true;FX.MotionBlurAmount=0.f;
    FX.bOverride_AutoExposureBias=true;FX.AutoExposureBias=0.f;
    FX.bOverride_BloomIntensity=true;FX.BloomIntensity=Session->Game.options.simple?.125f:.31f;
    FX.bOverride_VignetteIntensity=true;FX.VignetteIntensity=Session->Game.state().intro()?.243f:.145f;
    const bool Leak=Session->Game.state().intro()&&bte::frame(Session->Game.state().movie).leak;
    FX.bOverride_ColorSaturation=true;
    FX.ColorSaturation=Leak?FVector4(.89,1.,.94,.87):FVector4(1.,1.,1.,1.01);
}
void ABTEPlayer::EndPlay(const EEndPlayReason::Type Why)
{
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.Remove(SleepNotice);
    FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(DeactivateNotice);
    if(Session&&Session->bRunning)Session->Book.Save(Session->Game);
    if(IsValid(Mixer))Mixer->Stop();
    if(IsValid(Stage))Stage->StopFilm();
    Session.Reset();Super::EndPlay(Why);
}
