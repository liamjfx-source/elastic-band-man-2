// Only the standalone -EBMRailViews -EBMRailProfile mode enters this path.
// Frame intervals are sampled at one fixed game-thread boundary. PNG requests,
// file writes, camera cuts, streaming warmup and time jumps are outside them.
void AEBMGornergratRail::CheckProfile(float Seconds)
{
    auto& R=*Run;
    auto& P=R.Profile;
    auto& T=R.Train;
    R.QaTime+=Seconds;
    R.QaWait+=Seconds;
    const auto Fail=[&R](const TCHAR* Why)
    {
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL profile=%d reason=%s"),R.QaStep+1,Why);
        R.bQaFinished=true;
    };
    if (!R.bViews || R.Purse.bPlayerWallet || P.failed || R.QaTime>400. || R.QaWait>50. ||
        R.QaStep<0 || R.QaStep>=R48RunProfile::Count)
        return Fail(TEXT("timing state"));
    auto* Hero=UGameplayStatics::GetPlayerCharacter(this,0);
    auto* PC=Hero?Cast<APlayerController>(Hero->GetController()):nullptr;
    if (!PC) return;
    const auto& Item=R48RunProfile::Cases[R.QaStep];
    if (!R.bPrepared)
    {
        if (!R.QaStep)
        {
            if (R.Platform!=0) return;
            Command(ER48Command::Wait);
            Command(ER48Command::Use);
        }
        if (!HasRider() || R.Purse.TrialPounds!=10 || !P.prepare(T,R.QaStep))
            return Fail(TEXT("paid service preparation"));
        PlaceTrain();
        if (!R.bReady) return Fail(TEXT("stock placement"));
        MovePassenger();
        for (int32 I=0;I<FR48Runtime::Views && R.View!=Item.view;++I) Command(ER48Command::Camera);
        Command(ER48Command::CentreView);
        RiderInput(Item.yaw/.22,-Item.pitch/.22,0.,0.,0.,0.,1./60.);
        R.Optics.advance(2.);
        if (!R.bScenic) Command(ER48Command::Scenic);
        R.bPrepared=true;
        R.SettledFrames=0;
        R.QaWait=0.;
        return;
    }
    if (!HasRider() || R.Purse.TrialPounds!=10 || R.View!=Item.view ||
        !R.bScenic || R.Passenger.Get()!=Hero || !P.inSection(T))
        return Fail(TEXT("passenger during profile"));
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    if (!R.Seat.Active(R.Parts[0].Get())) return Fail(TEXT("lost seated player"));
#endif
    if (P.recording || ++R.SettledFrames<30 || R.QaWait<2.) return;
    FMinimalViewInfo Probe;
    CalcCamera(Seconds,Probe);
    if (PC->GetViewTarget()!=this || Probe.Location.ContainsNaN() || Probe.Rotation.ContainsNaN() ||
        FMath::Abs(static_cast<double>(Probe.FOV)-R.Optics.fov(Item.view))>.05)
        return Fail(TEXT("unavailable view"));
    if (!P.complete)
    {
        if (!P.start(R.FrameBoundary)) return Fail(TEXT("timing start"));
        return;
    }
    if (FScreenshotRequest::IsScreenshotRequested()) return;
    const FString Stem(UTF8_TO_TCHAR(Item.stem));
    if (R.PendingFrame.IsEmpty())
    {
        R.PendingFrame=FPaths::Combine(R.ViewFolder,Stem+TEXT(".png"));
        const FString Intervals=FPaths::Combine(R.ViewFolder,Stem+TEXT(".us"));
        if (IFileManager::Get().FileExists(*R.PendingFrame))
            return Fail(TEXT("existing profile capture"));
        TArray<FString> Raw;
        Raw.Reserve(static_cast<int32>(P.microseconds.size()));
        for (int Us:P.microseconds) Raw.Add(FString::FromInt(Us));
        if (!FFileHelper::SaveStringArrayToFile(Raw,*Intervals,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
            &IFileManager::Get(),FILEWRITE_NoReplaceExisting)) return Fail(TEXT("interval receipt"));
        FScreenshotRequest::RequestScreenshot(R.PendingFrame,false,false,false);
        return;
    }
    if (IFileManager::Get().FileSize(*R.PendingFrame)<=0) return;
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_SAMPLE id=%d stop=%d view=%d count=%d game=%.3f metres=%.3f at=%.2f file=%s.png"),
        R.QaStep+1,T.station(),R.View,static_cast<int32>(P.microseconds.size()),P.sampled,
        (T.distance()-P.startCm)*.01,T.distance()*.01,*Stem);
    R.PendingFrame.Reset();
    R.bPrepared=false;
    R.QaWait=0.;
    if (++R.QaStep<R48RunProfile::Count) return;
    if (!P.summit(T)) return Fail(TEXT("missing scheduled reversal"));
    PlaceTrain();
    if (!R.bReady) return Fail(TEXT("summit stock"));
    MovePassenger();
    Command(ER48Command::Use);
    if (HasRider() || R.Platform!=5 || PC->GetViewTarget()!=Hero || !Hero->GetActorEnableCollision() ||
        !Hero->IsActorTickEnabled() || R.Purse.TrialPounds!=10)
        return Fail(TEXT("summit restoration"));
    R.bQaFinished=true;
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_PROFILE_PASS windows=6 arrivals=5 paid=2 restored=1"));
}
