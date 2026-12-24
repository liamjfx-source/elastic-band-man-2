// Standalone game viewport only. One simulation step per requested image.
// No window API, editor camera, player save, microphone or streamed output.
void AEBMGornergratRail::CheckFilm(float Seconds)
{
    namespace Movie=R48Film;
    auto& R=*Run;
    auto& T=R.Train;
    auto& Film=R.Film;
    R.QaTime+=Seconds;
    R.QaWait+=Seconds;
    const auto Fail=[&](const TCHAR* Reason)
    {
        R.bQaFinished=true;
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL movie=%d frame=%d reason=%s"),
               R.QaStep+1,Film.number(),Reason);
    };
    if(!R.bViews || R.bCabStudy || R.Purse.bPlayerWallet || !R.Polaris ||
       R.QaStep<0 || R.QaStep>=Movie::Count || R.QaTime>190. || R.QaWait>25.)
        return Fail(TEXT("invalid_capture"));
    auto* Hero=UGameplayStatics::GetPlayerCharacter(this,0);
    auto* PC=Hero?Cast<APlayerController>(Hero->GetController()):nullptr;
    if(!PC)return;
    const auto& Item=Movie::Plan[R.QaStep];
    const int32 CameraNo=Movie::view(R.QaStep,FR48Runtime::Views==5,R.bSignals);
    const bool WantCab=CameraNo==EBMRailViews::Windscreen;
    const int32 Pane=WantCab?0:CameraNo;
    if(!R.bPrepared)
    {
        if(R.QaStep==0)
        {
            if(R.Platform!=0 || R.QaWait<.75)return;
            Command(ER48Command::Wait);
            Command(ER48Command::Use);
        }
        if(!HasRider() || R.Purse.TrialPounds!=10 || !Film.cut(T,R.QaStep))
            return Fail(TEXT("paid_journey"));
        PlaceTrain();
        if(!R.bReady)return Fail(TEXT("placement"));
        MovePassenger();
        if(R.bCab)Command(ER48Command::Cab);
        for(int32 K=0;K<FR48Runtime::Views && R.View!=Pane;++K)Command(ER48Command::Camera);
        if(WantCab)Command(ER48Command::Cab);
        Command(ER48Command::CentreView);
        RiderInput(Item.Yaw/.22,-Item.Pitch/.22,0.,0.,0.,0.,1./60.);
        R.Optics.advance(2.);
        if(!R.bScenic)Command(ER48Command::Scenic);
        R.SettledFrames=0;
        R.bPrepared=true;
        R.QaWait=0.;
        return;
    }
    if(!HasRider() || R.Passenger.Get()!=Hero || !R.bScenic || !Film.valid(T) ||
       PC->GetViewTarget()!=this || R.Purse.TrialPounds!=10 || R.View!=Pane || R.bCab!=WantCab ||
       (R.bSignals && !R.Polaris->SignalsReady(T.way())))
        return Fail(TEXT("passenger_state"));
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    if(!R.Seat.Active(R.Parts[0].Get()))return Fail(TEXT("missing_passenger"));
#endif
    // Complete a camera cut before asking for the first frame of each shot.
    if(++R.SettledFrames<42 || R.QaWait<1.75)return;
    if(FMath::Abs(static_cast<double>(Seconds)-Movie::Step)>.0001)
        return Fail(TEXT("non_fixed_step"));
    if(FScreenshotRequest::IsScreenshotRequested())return Fail(TEXT("viewport_stall"));
    if(!R.PendingFrame.IsEmpty())
    {
        if(IFileManager::Get().FileSize(*R.PendingFrame)<=0)return Fail(TEXT("missing_frame"));
        R.PendingFrame.Reset();
        if(Film.Index==Movie::PerShot-1)
        {
            UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_REEL shot=%d scene=%s camera=%d count=%d start_cm=%.2f end_cm=%.2f station=%d"),
                   R.QaStep+1,UTF8_TO_TCHAR(Item.Name),CameraNo,Movie::PerShot,Film.Origin,T.distance(),T.station());
            R.bPrepared=false;
            R.QaWait=0.;
            if(++R.QaStep<Movie::Count)return;
            if(R.FilmLog.Num()!=Movie::Total || !T.requestedExit() || T.station()!=5 ||
               T.arrivals()!=5 || !T.doorsOpen() || T.way()!=-1)return Fail(TEXT("summit"));
            Command(ER48Command::Use);
            if(HasRider() || R.Platform!=5 || PC->GetViewTarget()!=Hero || !Hero->GetActorEnableCollision() ||
               !Hero->IsActorTickEnabled() || R.Purse.TrialPounds!=10)return Fail(TEXT("restore"));
            const FString Receipt=FPaths::Combine(R.ViewFolder,TEXT("Journey.csv"));
            if(!FFileHelper::SaveStringArrayToFile(R.FilmLog,*Receipt,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
                &IFileManager::Get(),FILEWRITE_NoReplaceExisting))return Fail(TEXT("receipt"));
            UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_FILM_PASS shots=6 frames=576 fps=24 calls=5 paid=2 restored=1"));
            R.bQaFinished=true;
            return;
        }
        if(!Film.next(T))return Fail(TEXT("train_step"));
        PlaceTrain();
        if(!R.bReady)return Fail(TEXT("vehicle_step"));
        MovePassenger();
    }
    FMinimalViewInfo Probe;
    CalcCamera(Seconds,Probe);
    if(Probe.Location.ContainsNaN() || Probe.Rotation.ContainsNaN() ||
       FMath::Abs(static_cast<double>(Probe.FOV)-R.Optics.fov(WantCab?3:Pane))>.05)
        return Fail(TEXT("view_obstructed"));
    const int32 Number=Film.number();
    if(Number!=R.FilmLog.Num()+1)return Fail(TEXT("frame_order"));
    const FString File=FString::Printf(TEXT("Ride-%04d.png"),Number);
    R.PendingFrame=FPaths::Combine(R.ViewFolder,File);
    if(IFileManager::Get().FileExists(*R.PendingFrame))return Fail(TEXT("existing_frame"));
    R.FilmLog.Add(FString::Printf(TEXT("%d,%d,%d,%.6f,%.3f,%.4f,%.6f,%d"),
        Number,R.QaStep+1,T.station(),Film.Time,T.distance(),T.velocity(),T.door(),T.way()));
    FScreenshotRequest::RequestScreenshot(R.PendingFrame,false,false,false);
}
