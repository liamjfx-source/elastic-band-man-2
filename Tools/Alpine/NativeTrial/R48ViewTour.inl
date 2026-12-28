// Included only in the isolated, opt-in trial. Screenshots are taken
// from the game viewport, never the Windows desktop or the level editor.
void AEBMGornergratRail::CheckViews(float Seconds)
{
    namespace Proof=EBMRailViews;
    auto& R=*Run;
    auto& T=R.Train;
    R.QaTime+=Seconds;
    R.QaWait+=Seconds;
    const auto Fail=[&R](const TCHAR* Why)
    {
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL view=%d reason=%s"),R.QaStep+1,Why);
        R.bQaFinished=true;
    };
    if (R.QaTime>240. || R.QaWait>30.) {Fail(TEXT("view timeout"));return;}
    if (R.Purse.bPlayerWallet || R.QaStep<0 || R.QaStep>=Proof::Count ||
        (T.door()>.0001 && FMath::Abs(T.velocity())>.001))
    {Fail(TEXT("invalid view state"));return;}
    auto* Hero=UGameplayStatics::GetPlayerCharacter(this,0);
    auto* PC=Hero?Cast<APlayerController>(Hero->GetController()):nullptr;
    if (!PC || (R.QaStep==0 && R.Platform!=0)) return;
    if (R.bCabStudy && (!R.bSignals || !R.Polaris))
    {Fail(TEXT("missing cab lighting"));return;}
    const auto& Item=R.bCabStudy ? Proof::Lamps[R.QaStep]:Proof::Sequence[R.QaStep];
    const int32 Requested=R.bCabStudy ? Item.view:Proof::camera(R.QaStep,FR48Runtime::Views==5);
    if (!R.bPrepared)
    {
        if (!R.QaStep) Command(ER48Command::Wait);
        if (R.QaStep==1) Command(ER48Command::Use);
        if (R.QaStep>0)
        {
            if (!HasRider() || R.Purse.TrialPounds!=10 ||
                !(R.bCabStudy?Proof::cabAdvance(T,R.QaStep):Proof::advance(T,R.QaStep)))
            {Fail(TEXT("failed view journey"));return;}
            PlaceTrain();
            if (!R.bReady) {Fail(TEXT("vehicle placement"));return;}
            MovePassenger();
            if (Requested<0)
            {
                if (!T.requestedExit()) {Fail(TEXT("summit not reached"));return;}
                Command(ER48Command::Use);
            }
            else
            {
                if (R.bCabStudy && R.bCab!=(Requested==Proof::Windscreen)) Command(ER48Command::Cab);
                const int32 Ordinary=R.bCabStudy?0:Requested;
                for (int32 I=0;I<FR48Runtime::Views && R.View!=Ordinary;++I)
                    Command(ER48Command::Camera);
                if (R.View!=Ordinary || R.bCab!=(Requested==Proof::Windscreen))
                {Fail(TEXT("view unavailable"));return;}
                Command(ER48Command::CentreView);
                RiderInput(Item.yaw/.22,-Item.pitch/.22,0.,0.,0.,0.,1./60.);
                R.Optics.advance(2.);
                if (!R.bScenic) Command(ER48Command::Scenic);
            }
        }
        R.bPrepared=true;
        R.SettledFrames=0;
        R.QaWait=0.;
        return;
    }

    // Allow several rendered frames for the player camera, temporal history,
    // new shadows and exposure to settle, including on slow QA machines.
    ++R.SettledFrames;
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    if (R.SettledFrames==10 && Requested>=0 && FParse::Param(FCommandLine::Get(),TEXT("EBMRailSeatScan")) &&
        !R.Seat.Measure(R.Parts[0].Get(),R.QaStep+1))
    {Fail(TEXT("unavailable seated skin measurement"));return;}
#endif
    if (R.SettledFrames<28 || R.QaWait<1.8) return;
    if (R.bSignals && (!R.Polaris || !R.Polaris->SignalsReady(T.way())))
    {Fail(TEXT("incorrect cab lamps"));return;}
    if (T.station()!=Item.station || HasRider()!=(Requested>=0))
    {Fail(TEXT("wrong view station"));return;}
    if (Requested<0)
    {
        if (R.Platform!=Item.station || PC->GetViewTarget()!=Hero || !Hero->GetActorEnableCollision() ||
            !Hero->IsActorTickEnabled() || !Hero->GetCharacterMovement()->IsMovingOnGround())
        {Fail(TEXT("platform control"));return;}
    }
    else
    {
        if (PC->GetViewTarget()!=this || R.View!=(R.bCabStudy?0:Requested) || !R.bScenic)
        {Fail(TEXT("passenger control"));return;}
        FMinimalViewInfo Sample;
        CalcCamera(Seconds,Sample);
        const double Fov=R.bCabStudy ? (R.bCab?R.Optics.fov(EBMRailCamera::Head::Aisle):56.):
            R.Optics.fov(Requested);
        if (Sample.Location.ContainsNaN() || Sample.Rotation.ContainsNaN() ||
            FMath::Abs(static_cast<double>(Sample.FOV)-Fov)>.05)
        {Fail(TEXT("view obstructed or invalid"));return;}
        if (R.bCabStudy && Requested==Proof::Windscreen)
        {
            const bool Covered=R.QaStep==4;
            const auto& Grade=Sample.PostProcessSettings;
            if (!FMath::IsNearlyEqual(Sample.PostProcessBlendWeight,Covered?1.f:0.f) ||
                (Covered && (!Grade.bOverride_AutoExposureBias || !Grade.bOverride_BloomIntensity ||
                 !Grade.bOverride_ColorContrast || !FMath::IsNearlyEqual(Grade.AutoExposureBias,R48Cab::CabEv) ||
                 !FMath::IsNearlyEqual(Grade.BloomIntensity,R48Cab::CabBloom) ||
                 FMath::Abs(static_cast<double>(Grade.ColorContrast.W)-R48Cab::CabContrast)>.0001)))
            {Fail(TEXT("incorrect cab contrast"));return;}
            if (R.PendingFrame.IsEmpty())
            {
                UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_OPTICS id=%d weight=%.3f ev=%.3f bloom=%.3f contrast=%.3f"),
                    R.QaStep+1,Sample.PostProcessBlendWeight,Grade.AutoExposureBias,
                    Grade.BloomIntensity,Grade.ColorContrast.W);
            }
        }
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
        if (!R.Seat.Active(R.Parts[0].Get())) {Fail(TEXT("seated mesh missing"));return;}
#endif
    }
    if (FScreenshotRequest::IsScreenshotRequested()) return;
    if (R.PendingFrame.IsEmpty())
    {
        const FString Stem(UTF8_TO_TCHAR(Item.name));
        R.PendingFrame=FPaths::Combine(R.ViewFolder,Stem+TEXT(".png"));
        if (IFileManager::Get().FileExists(*R.PendingFrame))
        {Fail(TEXT("existing view file"));return;}
        FScreenshotRequest::RequestScreenshot(R.PendingFrame,false,false,false);
        return;
    }
    if (IFileManager::Get().FileSize(*R.PendingFrame)<=0) return;
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_FRAME id=%d stop=%d view=%d moving=%d file=%s.png"),
           R.QaStep+1,T.station(),Requested,FMath::Abs(T.velocity())>1.?1:0,UTF8_TO_TCHAR(Item.name));
    R.PendingFrame.Reset();
    R.bPrepared=false;
    R.QaWait=0.;
    if (++R.QaStep<Proof::Count) return;
    if (T.arrivals()!=5 || T.way()!=-1 || HasRider() || R.Purse.TrialPounds!=10)
    {Fail(TEXT("summit state"));return;}
    R.bQaFinished=true;
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_VIEWS_PASS frames=10 arrivals=5 paid=2 restored=1 seconds=%.2f"),R.QaTime);
}
