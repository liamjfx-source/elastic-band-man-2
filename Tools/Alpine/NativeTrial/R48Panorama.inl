// Optional isolated viewport check. The ordinary train clock is held in
// view modes. Use actual HUD hit areas and both passenger doorways.
void AEBMGornergratRail::CheckPanorama(float Seconds)
{
    namespace Peak=EBMRailVista;
    auto& R=*Run;
    auto& T=R.Train;
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* Hero=PC?Cast<ACharacter>(PC->GetPawn()):nullptr;
    const int32 Step=R.QaStep;
    R.QaTime+=Seconds;
    R.QaWait+=Seconds;
    const auto Fail=[&](const TCHAR* Why)
    {
        R.bQaFinished=true;
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL panorama_step=%d section=%d money=%d reason=%s"),
               Step,R.PeakIndex,R.Purse.TrialPounds,Why);
    };
    const auto Next=[&]()
    {
        R.QaWait=0.;
        R.SettledFrames=0;
        ++R.QaStep;
    };
    if(!R.bVistaReady || !R.bPanorama || !R.bViews || !R.Homeward.enabled || R.Purse.bPlayerWallet ||
       R.QaTime>180. || R.QaWait>40. || !PC || !Hero || !PC->IsLocalController() ||
       !Hero->GetCharacterMovement() || !Hero->GetCapsuleComponent())return Fail(TEXT("scene_or_timeout"));
    if(R.QaWait<.14)return;
    auto* Move=Hero->GetCharacterMovement();
    const bool Standing=!T.riding() && !HasRider() && PC->GetViewTarget()==Hero &&
        Hero->GetActorEnableCollision() && Hero->IsActorTickEnabled() && Move->IsMovingOnGround() &&
        Move->CurrentFloor.IsWalkableFloor() && Move->CurrentFloor.HitResult.GetActor()==this &&
        !Move->CurrentFloor.HitResult.bStartPenetrating;
    if(Step==0 || Step==8)
    {
        const int32 Stop=Step==0?0:5;
        if(!Standing)return;
        if(Step==8)
        {
            // Move the restored character along the summit platform. The
            // second half must be selected by actually boarding at door B.
            auto& Walk=R.Crossing;
            using Stage=R48Deck::Stage;
            const auto Pose=R.Track.station(5);
            const FRotator Facing(0.,Pose.yaw,0.);
            const auto Feet=Hero->GetActorLocation()-GetActorLocation()-EBMNativeR48::Point(Pose.point)-
                FVector(0.,0.,Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
            const FVector Local=Facing.UnrotateVector(Feet);
            const double Dz=Local.Z-58.-Local.X*std::tan(Pose.pitch/EBMAlpine::DegPerRad);
            const R48Deck::Observation At{{Local.X,Local.Y,Dz},Hero->GetVelocity().Size2D(),Standing,R.Platform};
            if(Walk.state==Stage::Start)
            {
                if(R.Platform!=5 || At.speed>8.)return;
                if(!Walk.begin(5,At))return Fail(TEXT("summit_door_A"));
            }
            const auto State=Walk.update(5,At,Seconds);
            if(State==Stage::Failed)return Fail(TEXT("summit_walk"));
            if(State==Stage::AtBoard)
            {
                if(!Walk.resume())return Fail(TEXT("summit_gap"));
                return;
            }
            if(State!=Stage::AtDoor)
            {
                const auto Push=Facing.RotateVector(EBMNativeR48::Point(Walk.input));
                if(!Push.IsNearlyZero())Hero->AddMovementInput(Push.GetSafeNormal(),static_cast<float>(Push.Size()));
                return;
            }
            UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_PAN_WALK stop=5 from=A via=gap to=B distance_cm=%.2f samples=%d"),
                   Walk.distance,Walk.steps);
        }
        if(R.Platform!=Stop || BoardingSide(Hero)!=(Stop==0?1:-1) || R.PeakIndex!=-1)
            return Fail(TEXT("wrong_coach"));
        Command(Stop==0?ER48Command::ToGornergrat:ER48Command::ToZermatt);
        Command(ER48Command::Wait);
        Command(ER48Command::Use);
        if(!HasRider() || T.target()!=5-Stop || !T.doorsOpen() || R.Car.second!=(Stop!=0) ||
           R.Purse.TrialPounds!=(Stop==0?10:8))return Fail(TEXT("purchase"));
        // Store a non-default passenger view for the return test.
        Command(ER48Command::Camera);
        if(R.View!=1 || R.bCab)return Fail(TEXT("previous_view"));
        Next();
        return;
    }
    if(Step==16)
    {
        if(!Standing || R.Platform!=0)return;
        if(T.arrivals()!=10 || R.PeakIndex!=-1 || R.Purse.TrialPounds!=8 || R.Inputs.Panel!=16 ||
           !R.PendingFrame.IsEmpty() || R.bScenic || R.bRoute || BoardingSide(Hero)!=-1 ||
           R.PeakAction().action!=Peak::Action::None)return Fail(TEXT("restoration"));
        UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_PAN_PASS frames=4 panel=16 drag=4 live=4 arrivals=10 paid=4 money=8 restored=1"));
        R.bQaFinished=true;
        return;
    }
    if(!HasRider() || PC->GetViewTarget()!=this || R.bCab || R.View!=1 || R.bRoute || T.requestedExit())
        return Fail(TEXT("rider"));
    const bool Down=Step>8;
    if(Step==7 || Step==15)
    {
        if(R.PeakIndex!=-1 || R.PeakAction().action!=Peak::Action::None)return Fail(TEXT("past_last_view"));
        Command(ER48Command::Skip);
        if(!T.requestedExit() || T.station()!=(Down?0:5))return Fail(TEXT("terminus"));
        Command(ER48Command::Use);
        if(HasRider() || T.riding())return Fail(TEXT("alight"));
        Next();
        return;
    }
    const int32 StageNumber=Step-(Down?9:1);
    if(StageNumber<0 || StageNumber>=6)return Fail(TEXT("unknown_step"));
    const int32 Shot=(Down?2:0)+StageNumber/3;
    const int32 Part=StageNumber%3;
    const int32 Index=Down?3-Shot:Shot;
    const auto& Span=Peak::Views[Index];
    const int32 Calls[]={2,3,6,7};
    const TCHAR* Files[]={TEXT("01-A-Lower.png"),TEXT("02-A-Upper.png"),
                          TEXT("03-B-Upper.png"),TEXT("04-B-Lower.png")};
    if(R.Car.second!=Down || T.way()!=(Down?-1:1) || T.target()!=(Down?0:5) ||
       T.boardedAt()!=(Down?5:0) || R.Purse.TrialPounds!=(Down?8:10))return Fail(TEXT("ticket"));

    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    const auto Tap=[&](Peak::Action Action,bool Drag=false)
    {
        TOptional<FVector2D> Button;
        for(const auto& Item:R.Buttons)
        {
            if(Item.Action!=ER48Command::Matterhorn)continue;
            if(Button.IsSet() || Item.Bounds.Min.X<0. || Item.Bounds.Min.Y<0. ||
               Item.Bounds.Max.X>W || Item.Bounds.Max.Y>H)return false;
            Button=Item.Bounds.GetCenter();
        }
        if(!Button.IsSet() || R.VisibleVista.action!=Action || R.VisibleVista.index!=Index ||
           !R.PeakAction().matches(R.VisibleVista))return false;
        const float X=static_cast<float>(Button->X),Y=static_cast<float>(Button->Y);
        PressPanel(X,Y);
        if(!R.Pressed.IsSet() || R.Pressed->action!=static_cast<unsigned>(ER48Command::Matterhorn))
            return false;
        ReleasePanel(Drag?0.f:X,Drag?0.f:Y);
        ++R.Inputs.Panel;
        return !R.Pressed.IsSet();
    };
    const auto Before=T.distance();
    if(Part==0)
    {
        if(R.PeakIndex!=-1 || !Tap(Peak::Action::Seek,true) || R.PeakIndex!=-1 || T.distance()!=Before ||
           !Tap(Peak::Action::Seek) || !R.bReady || R.PeakIndex!=Index ||
           (T.distance()-Before)*T.way()<=0.)return Fail(TEXT("advance"));
        Next();
        return;
    }
    if(T.arrivals()!=static_cast<unsigned>(Calls[Shot]) || T.phase()!=Peak::Phase::Moving ||
       T.velocity()*T.way()<=0. || T.door()!=0. ||
       FMath::Abs(T.distance()-Span.entry(T.way()))>.001)return Fail(TEXT("position"));
    if(Part==2)
    {
        // Re-enter without skipping, then drive out of range. The ordinary
        // Tick must remove the temporary camera before the next selection.
        if(R.PeakIndex>=0 || !Tap(Peak::Action::Watch) || R.PeakIndex!=Index || T.distance()!=Before)
            return Fail(TEXT("live_watch"));
        T.advance((Span.end-Span.begin)/FMath::Abs(T.velocity())+1.);
        PlaceTrain();
        if(!R.bReady || Span.contains(T.distance()))return Fail(TEXT("past_window"));
        MovePassenger();
        Next();
        return;
    }
    if(R.PeakIndex!=Index || !Peak::watching(T,Index) || R.bScenic || R.Buttons.IsEmpty())
        return Fail(TEXT("follow_lost"));
    if(++R.SettledFrames<28 || R.QaWait<2.2 || FScreenshotRequest::IsScreenshotRequested())return;
    // Compare actual player projection with the physical window eye and
    // require the surveyed summit above centre, inside the game viewport.
    const auto Aim=GetActorLocation()+EBMNativeR48::Point(Peak::Summit);
    const auto Eye=GetActorLocation()+EBMNativeR48::Point(
        Peak::eye(R.Track,T.distance(),R.Car,FR48Runtime::Views==5));
    FVector Camera;
    FRotator Sight;
    FVector2D Pixel;
    PC->GetPlayerViewPoint(Camera,Sight);
    if(W<640 || H<360 || !PC->ProjectWorldLocationToScreen(Aim,Pixel,false) ||
       !FMath::IsFinite(Pixel.X) || !FMath::IsFinite(Pixel.Y) ||
       FMath::Abs(Pixel.X-W*.5)>W*.02 || Pixel.Y<H*.13 || Pixel.Y>H*.47 ||
       FVector::Dist(Camera,Eye)>2. || FMath::Abs(Sight.Roll)>.1 ||
       FMath::Abs((Aim-Camera).Rotation().Pitch-Sight.Pitch-Peak::Dip)>.1)
        return Fail(TEXT("player_projection"));
    if(R.PendingFrame.IsEmpty())
    {
        R.PendingFrame=FPaths::Combine(R.ViewFolder,Files[Shot]);
        if(IFileManager::Get().FileExists(*R.PendingFrame))return Fail(TEXT("old_image"));
        FScreenshotRequest::RequestScreenshot(R.PendingFrame,false,false,false);
        return;
    }
    if(IFileManager::Get().FileSize(*R.PendingFrame)<=0)return;
    R.PendingFrame.Reset();
    if(!Tap(Peak::Action::Return) || R.PeakIndex!=-1 || Before!=T.distance() || R.View!=1)
        return Fail(TEXT("restore_view"));
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_PAN_SHOT id=%d x=%.4f y=%.4f eye_cm=%.3f cash=%d file=%s"),
           Shot+1,Pixel.X/W,Pixel.Y/H,FVector::Dist(Camera,Eye),R.Purse.TrialPounds,Files[Shot]);
    Next();
}
