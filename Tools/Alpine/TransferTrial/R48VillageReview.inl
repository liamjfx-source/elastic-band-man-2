// Native in-process input. This file is present only in a verified
// connection built with --atlas. Never auto-run in an ordinary play session.
namespace R48VillageReview
{
enum class Status { Pending, Complete, Failed };

static bool request(FR48TransferRuntime& R)
{
    const auto* Cmd=FCommandLine::Get();
    if(!FParse::Param(Cmd,TEXT("EBMRailGateStudy")))return true;
    FString Code;
    FGuid Id;
    if(!R.bQA || !R.bDirect || R.bLoop || !FParse::Value(Cmd,TEXT("EBMRailProof="),Code) ||
       !FGuid::ParseExact(Code,EGuidFormats::Digits,Id) || !Id.IsValid())return false;
    R.Inspection.Directory=FPaths::ConvertRelativePathToFull(FPaths::Combine(
        FPaths::ProjectSavedDir(),TEXT("R48"),TEXT("Views"),Id.ToString(EGuidFormats::Digits)));
    return !IFileManager::Get().DirectoryExists(*R.Inspection.Directory) &&
        IFileManager::Get().MakeDirectory(*R.Inspection.Directory,true);
}

static Status tick(FR48TransferRuntime& R,AR48TransferController* PC,ACharacter& Hero,double Seconds)
{
    using namespace R48VillagePlot;
    auto& I=R.Inspection;
    const auto Fail=[&](const TCHAR* Why)
    {
        UE_LOG(LogR48Link,Error,TEXT("EBM_R48_FAIL atlas_step=%d reason=%s"),I.Step,Why);
        return Status::Failed;
    };
    const auto Next=[&]()
    {
        I.Time=0.;
        I.Painted=0;
        ++I.Step;
        return Status::Pending;
    };
    I.Time+=Seconds;
    if(!PC || PC->GetPawn()!=&Hero || PC->GetViewTarget()!=&Hero || !PC->IsLocalController() ||
       !R48Transfer::standing(&Hero) || R.Trip.Stage!=R48Transfer::Phase::Village ||
       R.Trip.Wallet!=12 || R.Trip.Returns!=0 || R.Trip.AwayTrain.ready() || I.Time>20.)
        return Fail(TEXT("atlas_landing_or_clock"));
    if(!I.Start.IsSet())I.Start=Hero.GetActorLocation();
    if(FVector::Dist(I.Start.GetValue(),Hero.GetActorLocation())>2.)return Fail(TEXT("atlas_movement"));
    auto* World=Hero.GetWorld();
    auto* Client=World->GetGameViewport();
    if(!Client || !Client->Viewport)return Fail(TEXT("atlas_viewport"));
    if(I.Time<.18)return Status::Pending;
    const auto Size=Client->Viewport->GetSizeXY();
    if(Size.X<640 || Size.Y<360)return Fail(TEXT("atlas_size"));
    const FEBMMiniMapOverview O(Size.X,Size.Y);
    const View Window(O,World,PC->AtlasCenter,PC->AtlasZoom);
    const auto Gates=pins(R.Walk,Window);
    if(I.Step==0 || I.Step==7 || I.Step==8)
    {
        const auto Send=[&](EInputEvent Edge)
        {
            const FInputKeyEventArgs Event(Client->Viewport,FInputDeviceId::CreateFromInternalId(0),
                I.Key,Edge,Edge==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64());
            PC->InputKey(Event);
        };
        if(!I.Edge)
        {
            I.Key=I.Step==0?EKeys::M:I.Step==7?EKeys::T:EKeys::Gamepad_FaceButton_Right;
            if(PC->IsInputKeyDown(I.Key) || PC->bMiniMapExpanded!=(I.Step!=0))
                return Fail(TEXT("atlas_input_start"));
            I.Pressed=I.Released=false;
            I.Edge=1;
            Send(IE_Pressed);
            return Status::Pending;
        }
        if(I.Edge==1)
        {
            if(!I.Pressed)return Status::Pending;
            I.Edge=2;
            Send(IE_Released);
            return Status::Pending;
        }
        if(!I.Released || PC->IsInputKeyDown(I.Key))return Status::Pending;
        if(PC->bMiniMapExpanded!=(I.Step!=8) || R.Trip.Stage!=R48Transfer::Phase::Village)
            return Fail(TEXT("atlas_input_result"));
        I.Edge=0;
        return Next();
    }
    if(I.Step==9)
    {
        if(PC->bMiniMapExpanded || !I.Image.IsEmpty() || !PC->AtlasPin.IsSet() || I.Shots!=3 ||
           !R.Stable(World))return Fail(TEXT("atlas_final"));
        UE_LOG(LogR48Link,Display,TEXT("EBM_R48_GATE_PASS frames=3 key=2 pad=1 bare=1 blocked=1 moved=0 money=12 closed=1"));
        return Status::Complete;
    }
    if(!PC->bMiniMapExpanded || EBMCityCartography::Get(World).IsEmpty())
        return Fail(TEXT("atlas_missing"));
    if(I.Step==1)
    {
        PC->ClickUnifiedAtlas(Window.Control(O,2),O);
        if(PC->AtlasZoom!=1. || PC->AtlasPin.IsSet())return Fail(TEXT("atlas_whole"));
        return Next();
    }
    if(I.Step==3)
    {
        bool Empty=false;
        for(double X=Window.TL.X+28.;X<Window.BR.X-28. && !Empty;X+=42.)
        for(double Y=Window.TL.Y+28.;Y<Window.BR.Y-28. && !Empty;Y+=42.)
        {
            const P At(X,Y);
            if(Gates.pick(pixel(At))!=Gate::Neither)continue;
            bool Landmark=false;
            for(const auto& F:EBMCityCartography::Get(World))
                if(F.Kind==Kind::Landmark && P::DistSquared(At,Window.Plot(XY(F.Center)))<400.)
                    {Landmark=true;break;}
            if(Landmark)continue;
            PC->ClickUnifiedAtlas(At,O);
            if(PC->AtlasPin.IsSet() || PC->AtlasZoom!=1.)return Fail(TEXT("atlas_empty_pin"));
            Empty=true;
        }
        if(!Empty)return Fail(TEXT("atlas_empty_target"));
        PC->ClickUnifiedAtlas(railButton(O),O);
        if(PC->AtlasZoom<=1. || PC->AtlasPin.IsSet())return Fail(TEXT("atlas_zoom"));
        return Next();
    }
    if(I.Step!=2 && (Gates.merged() || !Gates.visible(Gate::Hire) || !Gates.visible(Gate::Outside)))
        return Fail(TEXT("atlas_clipped_gates"));
    if(I.Step==5)
    {
        PC->ClickUnifiedAtlas(screen(Gates.outer),O);
        if(!PC->AtlasPin.IsSet() || P::DistSquared(PC->AtlasPin.GetValue(),xy(R.Walk.Path[R.Walk.Count-1]))>.001)
            return Fail(TEXT("atlas_wrong_pin"));
        return Next();
    }
    if(I.Step!=2 && I.Step!=4 && I.Step!=6)return Fail(TEXT("atlas_order"));
    if(I.Time<1.6 || I.Painted<28 || FScreenshotRequest::IsScreenshotRequested())return Status::Pending;
    const auto* Name=I.Step==2?TEXT("01-World.png"):I.Step==4?TEXT("02-Entrances.png"):TEXT("03-OuterPin.png");
    const auto* State=I.Step==2?TEXT("world"):I.Step==4?TEXT("gates"):TEXT("outer");
    if(I.Image.IsEmpty())
    {
        I.Image=FPaths::Combine(I.Directory,Name);
        if(IFileManager::Get().FileExists(*I.Image))return Fail(TEXT("atlas_existing_image"));
        FScreenshotRequest::RequestScreenshot(I.Image,false,false,false);
        return Status::Pending;
    }
    if(IFileManager::Get().FileSize(*I.Image)<=0)return Status::Pending;
    ++I.Shots;
    UE_LOG(LogR48Link,Display,TEXT("EBM_R48_GATE frame=%d view=%s points=%d zoom=%.4f pin=%d money=12 file=%s"),
           I.Shots,State,R.Walk.Count,PC->AtlasZoom,PC->AtlasPin.IsSet()?1:0,Name);
    I.Image.Reset();
    return Next();
}
}
