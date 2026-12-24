// A real movement and boarding check. This runs only in the unattended
// viewport trial. Service time is held between the six paid journey skips.
void AEBMGornergratRail::CheckPlatforms(float Seconds)
{
    namespace Walk=R48Deck;
    using State=Walk::Stage;
    auto& R=*Run;
    auto& T=R.Train;
    auto& Trip=R.Crossing;
    const int32 S=R.QaStep;
    const int32 Phase=R.PlatformStep;
    auto* Hero=UGameplayStatics::GetPlayerCharacter(this,0);
    auto* PC=Hero?Cast<APlayerController>(Hero->GetController()):nullptr;
    const auto Fail=[&](const TCHAR* Why)
    {
        R.bQaFinished=true;
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL station=%d stage=%d samples=%d distance=%.2f reason=%s"),
               S,Phase,Trip.steps,Trip.distance,Why);
    };
    const auto Next=[&]()
    {
        R.QaWait=0.;
        ++R.PlatformStep;
        R.SettledFrames=0;
    };
    R.QaWait+=Seconds;
    R.QaTime+=Seconds;
    if(!R.bViews || !R.bPlatformStudy || R.Purse.bPlayerWallet || R.QaTime>(R.bRampStudy?630.:300.) ||
       R.QaWait>(R.bRampStudy && Phase==1 ? 90.:25.) || S<0 || S>Walk::NumStations || Phase<0 || Phase>8)
        return Fail(TEXT("platform_timeout"));
    if(!PC || !Hero->GetCharacterMovement() || !Hero->GetCapsuleComponent())return;
    auto* Move=Hero->GetCharacterMovement();
    const int32 Stop=S==Walk::NumStations ? 0:S;
    const int32 To=Walk::target(Stop);
    const auto Pose=R.Track.station(Stop);
    const FRotator Aligned(0.,Pose.yaw,0.);
    const auto Relative=Hero->GetActorLocation()-GetActorLocation()-EBMNativeR48::Point(Pose.point)-
        FVector(0.,0.,Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const FVector Local=Aligned.UnrotateVector(Relative);
    const double Height=Local.Z-58.-Local.X*std::tan(Pose.pitch/EBMAlpine::DegPerRad);
    const bool Standing=PC->GetPawn()==Hero && PC->GetViewTarget()==Hero &&
        Hero->GetActorEnableCollision() && Hero->IsActorTickEnabled() &&
        !Hero->GetAttachParentActor() && Move->IsMovingOnGround() &&
        Move->CurrentFloor.IsWalkableFloor() && !Move->CurrentFloor.HitResult.bStartPenetrating &&
        Move->CurrentFloor.HitResult.GetActor()==this;
    const Walk::Observation Seen{{Local.X,Local.Y,Height},Hero->GetVelocity().Size2D(),Standing,R.Platform};
    const auto Inspect=[&](bool Sign)
    {
        PC->SetControlRotation(FRotator(Sign?12.:-32.,Pose.yaw+(Sign?84.:180.),0.));
        if(auto* Arm=Hero->FindComponentByClass<USpringArmComponent>())
            Arm->TargetArmLength=Sign?130.f:430.f;
    };
    // Alighting at the same end that was used to board leaves the player
    // at B. Cross the actual platform before testing its A-side ramp.
    if(Phase==8)
    {
        if(T.riding() || HasRider() || !R.Car.second || !T.doorsOpen() || T.station()!=Stop ||
           T.arrivals()!=static_cast<unsigned>(Walk::calls(S)) || R.Purse.TrialPounds!=Walk::cash(S))
            return Fail(TEXT("coach_B_exit"));
        if(Trip.state==State::Start)
        {
            if(R.QaWait<.5 || !Standing || R.Platform!=Stop || Seen.speed>8.)return;
            if(!Trip.begin(Stop,Seen,true) || BoardingSide(Hero)!=-1)
                return Fail(TEXT("missed_B_exit"));
            PC->SetControlRotation(FRotator(-26.,Pose.yaw,0.));
            return;
        }
        const auto Leg=Trip.update(Stop,Seen,Seconds);
        if(Leg==State::Failed)return Fail(TEXT("cross_from_B"));
        if(Leg==State::AtBoard && !Trip.resume())return Fail(TEXT("missed_gap_from_B"));
        if(Leg==State::AtDoor)
        {
            if(BoardingSide(Hero)!=1 || !Trip.gap || !Trip.fromB)return Fail(TEXT("cross_to_A"));
            UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_BAY stop=%d car=B camera=1 exit=B via=gap to=A distance_cm=%.2f samples=%d"),
                   Stop,Trip.distance,Trip.steps);
            Trip=Walk::Crossing{};
            R.PlatformStep=0;
            R.QaWait=0.;
            return;
        }
        const auto Push=Aligned.RotateVector(EBMNativeR48::Point(Trip.input));
        if(!Push.IsNearlyZero())Hero->AddMovementInput(Push.GetSafeNormal(),static_cast<float>(Push.Size()));
        return;
    }
    if(Phase==0)
    {
        if(R.QaWait<.5 || !Standing || R.Platform!=Stop || Seen.speed>8.)return;
        if(T.riding() || HasRider() || T.station()!=Stop || !T.doorsOpen() ||
           T.arrivals()!=static_cast<unsigned>(Walk::calls(S)) || R.Purse.TrialPounds!=Walk::cash(S))
            return Fail(TEXT("wrong_origin"));
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
        if(!FR48CoilSeat::Ready(*Hero))return Fail(TEXT("standing_clip"));
#endif
        if(S==Walk::NumStations)
        {
            if(R.Homeward.pausedAt!=-1 || !R.PendingFrame.IsEmpty())return Fail(TEXT("leftover_credit"));
            if(R.bRampStudy)
            {
                if(R.WalkFrames!=(R.bWalkMap?Walk::NumStations:0))return Fail(TEXT("walk_frames"));
                UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_RAMPS_PASS stations=6 walks=12 frames=%d arrivals=10 paid=12 money=0 restored=1"),
                       18+R.WalkFrames);
            }
            else
            {
                UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_PLATFORMS_PASS stations=6 walks=6 frames=12 arrivals=10 paid=12 money=0 restored=1"));
            }
            R.bQaFinished=true;
            return;
        }
        if(!Trip.begin(S,Seen))return Fail(TEXT("missed_A"));
        Command(static_cast<ER48Command>(static_cast<int32>(ER48Command::ToZermatt)+To));
        Command(ER48Command::Wait);
        if(R.Selected!=To || !T.serves(S,To) || R.Purse.TrialPounds!=Walk::cash(S))
            return Fail(TEXT("platform_selection"));
        if(S==0)
        {
            if(R.bCompact)return Fail(TEXT("unexpected_small"));
            // Exercise the two directions without allowing the stale release
            // from the wide panel to operate a newly drawn ticket button.
            TOptional<FVector2D> Tap;
            for(const auto& Item:R.Buttons)
                if(Item.Action==ER48Command::TicketPanel)Tap=Item.Bounds.GetCenter();
            if(!Tap.IsSet())return Fail(TEXT("missing_small"));
            PressPanel(static_cast<float>(Tap->X),static_cast<float>(Tap->Y));
            if(!R.Pressed.IsSet())return Fail(TEXT("small_press"));
            Command(ER48Command::TicketPanel);
            if(!R.bCompact || R.Pressed.IsSet() || !R.Buttons.IsEmpty())return Fail(TEXT("small_press_left"));
            ReleasePanel(static_cast<float>(Tap->X),static_cast<float>(Tap->Y));
            Command(ER48Command::TicketPanel);
            if(R.bCompact)return Fail(TEXT("missing_full"));
            Command(ER48Command::TicketPanel);
        }
        if(!R.bCompact)return Fail(TEXT("small_lost"));
        Inspect(false);
        Next();
        return;
    }
    if(S==Walk::NumStations)return Fail(TEXT("extra_walk"));
    if(Phase<=5)
    {
        if(!Standing || HasRider() || T.riding() || !T.serves(S,To) || T.velocity()!=0. ||
           T.door()!=1. || R.Purse.TrialPounds!=Walk::cash(S) || R.Selected!=To ||
           !R.Destination[S].IsValid() || !R.Departure[S].IsValid() ||
           R.Notices[S].end!=(S==Walk::Last?0:Walk::Last) ||
           R.Notices[S].state!=EBMRailPlatforms::State::Boarding ||
           R.Notices[S].seconds!=(S==0 || S==Walk::Last ? 24:15))
            return Fail(TEXT("platform_contract"));
        if(Phase==1 && R.bRampStudy && R.AccessWalk.leg!=Walk::Leg::Complete)
        {
            auto& Trail=R.AccessWalk;
            using Leg=Walk::Leg;
            const auto Before=Trail.leg;
            const auto Segment=Trail.update(S,Seen,Seconds);
            if(Segment==Leg::Failed)
            {
                UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL ramp=%d section=%d feet=(%.2f,%.2f,%.2f) grounded=%d ramp_steps=%d"),
                    S,static_cast<int32>(Before),Local.X,Local.Y,Height,Standing?1:0,Trail.steps);
                return Fail(TEXT("ramp_walk"));
            }
            if(Segment!=Before || Trail.steps==1)
            {
                const double Turn=Segment==Leg::Out ? 0. : Segment==Leg::Descend ? 90. :
                    Segment==Leg::Back || Segment==Leg::Complete ? 180. : -90.;
                PC->SetControlRotation(FRotator(Segment==Leg::Outside?-13.:-25.,Pose.yaw+Turn,0.));
                if(auto* Arm=Hero->FindComponentByClass<USpringArmComponent>())
                    Arm->TargetArmLength=Segment==Leg::Outside?245.f:330.f;
                R.SettledFrames=0;
            }
            if(Segment==Leg::Outside)
            {
                if(!Cast<UProceduralMeshComponent>(Move->CurrentFloor.HitResult.GetComponent()) ||
                   R.Platform!=-1 || !R.bCompact || (R.bRoute && !R.bWalkMap) || !Trail.down ||
                   (R.bWalkMap && R.WalkFrames!=S))
                    return Fail(TEXT("ramp_terrain"));
                const auto Cue=Walk::guideToDoor(R.Track,Walk::Position{Relative.X,Relative.Y,Relative.Z}+Pose.point);
                if(Cue.station!=S || Cue.aim!=Walk::Aim::Platform || Cue.side!=1 ||
                   Cue.metres<16.8 || Cue.metres>17.2)return Fail(TEXT("ramp_guide"));
                if(++R.SettledFrames<28 || R.Now<R.MessageUntil || FScreenshotRequest::IsScreenshotRequested())return;
                // Use the visible compact Map button and the chart's Close
                // button. ReleasePanel can clear the array, so copy first.
                const auto Toggle=[&]()
                {
                    TOptional<FVector2D> PointOnPanel;
                    for(const auto& Button:R.Buttons)
                    {
                        if(Button.Action!=ER48Command::Route)continue;
                        if(PointOnPanel.IsSet())return false;
                        PointOnPanel=Button.Bounds.GetCenter();
                    }
                    if(!PointOnPanel.IsSet())return false;
                    const float X=static_cast<float>(PointOnPanel->X),Y=static_cast<float>(PointOnPanel->Y);
                    const bool WasOpen=R.bRoute;
                    PressPanel(X,Y);
                    if(!R.Pressed.IsSet())return false;
                    ReleasePanel(X,Y);
                    return R.bRoute!=WasOpen && !R.Pressed.IsSet() && R.Buttons.IsEmpty();
                };
                if(R.bRoute)
                {
                    int32 W=0,H=0;
                    PC->GetViewportSize(W,H);
                    const auto& Dots=R.PaintedWalk;
                    if(!RoutePaper || R.Buttons.Num()!=1 || R.Buttons[0].Action!=ER48Command::Route ||
                       Dots.station!=S || Dots.nearby.station!=S || Dots.nearby.aim!=Walk::Aim::Platform ||
                       Dots.nearby.side!=1 || Dots.margin || Dots.outside || W<=0 || H<=0 ||
                       std::abs(Dots.nearby.metres-Cue.metres)>.02)return Fail(TEXT("walk_chart"));
                    // Invert the last painted pin using the map scale. Compare
                    // with the live actor, not with a second call to locate().
                    const auto Area=R48RouteUI::Layout(W,H).map();
                    const auto Feet=Hero->GetActorLocation()-GetActorLocation();
                    const double DX=R48Chart::Left+(Dots.mark.x-Area.left)*R48Chart::Span/Area.width-Feet.X;
                    const double DY=R48Chart::Top+(Dots.mark.y-Area.top)*R48Chart::Span/Area.height-Feet.Y;
                    const double Error=std::hypot(DX,DY);
                    const double Heading=std::atan2(Dots.forward.y,Dots.forward.x)*EBMAlpine::DegPerRad;
                    const double TurnError=std::abs(std::remainder(Heading-(Pose.yaw-90.),360.));
                    if(!std::isfinite(Error) || Error>2. || !std::isfinite(TurnError) || TurnError>.5)
                        return Fail(TEXT("walk_arrow"));
                    const auto ImageName=FString::Printf(TEXT("%02d-Walk.png"),S+1);
                    if(R.PendingFrame.IsEmpty())
                    {
                        R.PendingFrame=FPaths::Combine(R.ViewFolder,ImageName);
                        if(IFileManager::Get().FileExists(*R.PendingFrame))return Fail(TEXT("old_walk"));
                        FScreenshotRequest::RequestScreenshot(R.PendingFrame,false,false,false);
                        return;
                    }
                    if(IFileManager::Get().FileSize(*R.PendingFrame)<=0)return;
                    R.PendingFrame.Reset();
                    Command(ER48Command::Use);
                    Command(ER48Command::Next);
                    if(HasRider() || T.riding() || R.Selected!=To || R.Purse.TrialPounds!=Walk::cash(S) ||
                       !R.bRoute || !Toggle() || !R.bCompact || !Trail.resume())
                        return Fail(TEXT("walk_close"));
                    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_ON_FOOT stop=%d nearest=%d guide_cm=%.2f pin_cm=%.3f turn_deg=%.3f buttons=1 cash=%d file=%s"),
                           S,Dots.station,Dots.nearby.metres*100.,Error,TurnError,R.Purse.TrialPounds,*ImageName);
                    ++R.WalkFrames;
                    return;
                }
                bool bHome=false;
                for(const auto& Item:R.Buttons)
                {
                    bHome|=Item.Action==ER48Command::ReturnToPlatform;
                    if(Item.Action==ER48Command::Use || Item.Action==ER48Command::Wait)
                        return Fail(TEXT("ramp_buy_button"));
                }
                if(!bHome || !R.EntranceTimes[S].IsValid())return Fail(TEXT("ramp_return_button"));
                const auto File=FString::Printf(TEXT("%02d-Landing.png"),S+1);
                if(R.PendingFrame.IsEmpty())
                {
                    R.PendingFrame=FPaths::Combine(R.ViewFolder,File);
                    if(IFileManager::Get().FileExists(*R.PendingFrame))return Fail(TEXT("old_landing"));
                    FScreenshotRequest::RequestScreenshot(R.PendingFrame,false,false,false);
                    return;
                }
                if(IFileManager::Get().FileSize(*R.PendingFrame)<=0)return;
                R.PendingFrame.Reset();
                Command(ER48Command::Use);
                if(HasRider() || T.riding() || R.Purse.TrialPounds!=Walk::cash(S))
                    return Fail(TEXT("boarding_from_snow"));
                UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_RAMP_LAND stop=%d terrain=1 board=0 money=%d guide_cm=%.2f distance_cm=%.2f file=%s"),
                       S,R.Purse.TrialPounds,Cue.metres*100.,Trail.distance,*File);
                if(R.bWalkMap)
                {
                    R.PaintedWalk={};
                    R.SettledFrames=0;
                    if(!Toggle())return Fail(TEXT("walk_open"));
                }
                else if(!Trail.resume())return Fail(TEXT("resume_from_snow"));
                return;
            }
            if(Segment==Leg::Complete)
            {
                Trip=Walk::Crossing{};
                if(!Trail.up || !Trip.begin(S,Seen) ||
                   !Cast<UInstancedStaticMeshComponent>(Move->CurrentFloor.HitResult.GetComponent()))
                    return Fail(TEXT("ramp_deck"));
                UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_RAMP_BACK stop=%d deck=1 from=A to=A money=%d distance_cm=%.2f samples=%d error_cm=%.2f"),
                       S,R.Purse.TrialPounds,Trail.distance,Trail.steps,Trail.peak);
                R.QaWait=0.;
                Inspect(false);
                return;
            }
            const auto Push=Aligned.RotateVector(EBMNativeR48::Point(Trail.input));
            if(!Push.IsNearlyZero())Hero->AddMovementInput(Push.GetSafeNormal(),static_cast<float>(Push.Size()));
            return;
        }
        if(Phase==1 || Phase==3)
        {
            const bool Sign=Phase==3;
            if(R.Platform!=(Sign?-1:S) || (Sign && !Trip.gap))return Fail(TEXT("camera_position"));
            if(++R.SettledFrames<28 || R.QaWait<1.5 || FScreenshotRequest::IsScreenshotRequested())return;
            int32 W=0,H=0;
            PC->GetViewportSize(W,H);
            bool Full=false,Use=false,Home=false,Map=false;
            if(W<=0 || H<=0 || !R.bCompact || R.bRoute)return Fail(TEXT("small_state"));
            for(const auto& Item:R.Buttons)
            {
                if(Item.Bounds.Min.X<0. || Item.Bounds.Max.X>W ||
                   Item.Bounds.Min.Y<0. || Item.Bounds.Max.Y>H*.5 || Item.Bounds.GetArea()<=0.)
                    return Fail(TEXT("small_bounds"));
                Full|=Item.Action==ER48Command::TicketPanel;
                Use|=Item.Action==ER48Command::Use;
                Home|=Item.Action==ER48Command::ReturnToPlatform;
                Map|=Item.Action==ER48Command::Route;
            }
            if(!Full || Use==Sign || Home!=Sign || Map!=(RoutePaper!=nullptr))
                return Fail(TEXT("small_actions"));
            const auto File=FString::Printf(TEXT("%02d-%s.png"),S+1,Sign?TEXT("Board"):TEXT("Door"));
            if(R.PendingFrame.IsEmpty())
            {
                R.PendingFrame=FPaths::Combine(R.ViewFolder,File);
                if(IFileManager::Get().FileExists(*R.PendingFrame))return Fail(TEXT("old_photo"));
                FScreenshotRequest::RequestScreenshot(R.PendingFrame,false,false,false);
                return;
            }
            if(IFileManager::Get().FileSize(*R.PendingFrame)<=0)return;
            R.PendingFrame.Reset();
            UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_PLATFORM stop=%d at=%s end=%d closes=%d money=%d small=1 file=%s"),
                S,Sign?TEXT("gap"):TEXT("A"),R.Notices[S].end,R.Notices[S].seconds,
                R.Purse.TrialPounds,*File);
            if(Sign)
            {
                // A real attempt outside the two purchase zones must fail.
                Command(ER48Command::Use);
                if(HasRider() || T.riding() || R.Purse.TrialPounds!=Walk::cash(S) || !Trip.resume())
                    return Fail(TEXT("boarding_from_gap"));
            }
            Inspect(false);
            Next();
            return;
        }
        if(Phase==2 || Phase==4)
        {
            const auto Motion=Trip.update(S,Seen,Seconds);
            if(Motion==State::Failed)return Fail(TEXT("walk"));
            if(Motion==State::AtBoard || Motion==State::AtDoor)
            {
                if((Motion==State::AtBoard)!=(Phase==2))return Fail(TEXT("invalid_walk_order"));
                if(Motion==State::AtBoard)Inspect(true);
                Next();
                return;
            }
            const auto Push=Aligned.RotateVector(EBMNativeR48::Point(Trip.input));
            if(!Push.IsNearlyZero())Hero->AddMovementInput(Push.GetSafeNormal(),static_cast<float>(Push.Size()));
            return;
        }
        if(R.Platform!=S || Local.X>=-400. || Trip.state!=State::AtDoor || !Trip.gap)
            return Fail(TEXT("missed_B"));
        UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_CROSS stop=%d from=A via=gap to=B accepted=0 distance_cm=%.2f samples=%d"),
               S,Trip.distance,Trip.steps);
        Command(ER48Command::Use);
        Next();
        return;
    }
    if(!HasRider() || R.Passenger.Get()!=Hero || PC->GetViewTarget()!=this ||
       T.target()!=To || T.boardedAt()!=S || R.Purse.TrialPounds!=Walk::cash(S+1))
        return Fail(TEXT("boarding_B"));
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    if(!R.Seat.Active(R.Parts[1].Get()))return Fail(TEXT("missing_rider"));
#endif
    if(R.bMeasureB && ++R.SettledFrames<10)return;
    if(R.QaWait<.25)return;
    if(!R.Car.second || R.View!=0 || R.bCab)return Fail(TEXT("wrong_car"));
    const auto Back=EBMRailMotion::Basis(R.Track.coach(T.distance(),false));
    const auto ToCar=[&](FVector At)
    {
        const auto V=At-GetActorLocation();
        return Back.local({V.X,V.Y,V.Z});
    };
    const auto Vest=ToCar(Hero->GetActorLocation()-
        FVector(0.,0.,Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
    FMinimalViewInfo Lens;
    CalcCamera(0.f,Lens);
    const auto Window=ToCar(Lens.Location);
    const double GlassY=FR48Runtime::Views==5?-92.:-57.;
    if((Vest-Walk::Position{-485.,-12.,58.}).length()>.2 ||
       (Window-Walk::Position{-805.,GlassY,202.}).length()>.2)return Fail(TEXT("coach_B_frame"));
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    if(R.bMeasureB && (!R.Seat.Fitted() || !R.Seat.Measure(R.Parts[1].Get(),2*S+Phase-5)))
        return Fail(TEXT("coach_B_scan"));
#endif
    if(Phase==6)
    {
        Command(ER48Command::Skip);
        Next();
        return;
    }
    if(!T.requestedExit() || T.station()!=To || T.arrivals()!=static_cast<unsigned>(Walk::calls(S+1)) ||
       R.Notices[To].state!=EBMRailPlatforms::State::Alighting)return Fail(TEXT("arrival"));
    Command(ER48Command::Use);
    if(HasRider() || T.riding() || R.Platform!=To || R.Purse.TrialPounds!=Walk::cash(S+1))
        return Fail(TEXT("exit"));
    Trip=Walk::Crossing{};
    R.AccessWalk=Walk::Excursion{};
    ++R.QaStep;
    R.PlatformStep=8;
    R.QaWait=0.;
}

#if defined(EBM_RAIL_TRANSFER) && EBM_RAIL_TRANSFER
// Last part of the connected smoke test. Do not hold the train, reposition
// the character, or reuse a platform ID to authorise the landing button.
void AEBMGornergratRail::CheckRampExit(float Seconds)
{
    auto& R=*Run;
    auto& Trail=R.AccessWalk;
    auto* Link=UR48TransferInstance::Active(GetWorld());
    auto* Hero=UGameplayStatics::GetPlayerCharacter(this,0);
    auto* PC=Hero?Cast<APlayerController>(Hero->GetController()):nullptr;
    const auto Fail=[&](const TCHAR* Why)
    {
        R.bQaFinished=true;
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL exit_walk leg=%d samples=%d distance=%.2f reason=%s"),
            static_cast<int32>(Trail.leg),Trail.steps,Trail.distance,Why);
    };
    if(!R.bExitWalk || !R.bQa || R.bRoute || R.bCompact || !PC || !Link || !Link->AtRail() ||
       R.ReturnStop!=0 || R.Purse.TrialPounds!=8 || R.Train.arrivals()!=10 ||
       R.Train.riding() || HasRider() || !UR48TransferInstance::ReadyToReturn(Hero))
        return Fail(TEXT("lost_return"));
    const auto Pose=R.Track.station(0);
    const FRotator LocalAxes(0.,Pose.yaw,0.);
    const FVector PositionInWorld=Hero->GetActorLocation()-GetActorLocation()-
        FVector(0.,0.,Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const auto Local=LocalAxes.UnrotateVector(PositionInWorld-EBMNativeR48::Point(Pose.point));
    const double Z=Local.Z-58.-Local.X*std::tan(Pose.pitch/EBMAlpine::DegPerRad);
    const auto& Contact=Hero->GetCharacterMovement()->CurrentFloor.HitResult;
    const R48Deck::Observation Feet{{Local.X,Local.Y,Z},Hero->GetVelocity().Size2D(),
                                      Contact.GetActor()==this,R.Platform};
    const auto Segment=Trail.update(0,Feet,Seconds);
    if(Segment==R48Deck::Leg::Failed)return Fail(TEXT("unsupported_ramp"));
    const bool CanReturn=AtReturnGate(Hero);
    if(Trail.steps==1 && (!CanReturn || R.Platform!=0))return Fail(TEXT("missing_door"));
    if(Segment!=R48Deck::Leg::Outside)
    {
        if(Segment==R48Deck::Leg::Descend && Local.Y>820. && Local.Y<1820.)
        {
            if(CanReturn || R.Platform!=-1)return Fail(TEXT("transfer_on_incline"));
            R.bRampBlocked=true;
        }
        const auto Push=LocalAxes.RotateVector(EBMNativeR48::Point(Trail.input));
        if(!Push.IsNearlyZero())
        {
            PC->SetControlRotation(FRotator(-19.,Push.Rotation().Yaw,0.));
            Hero->AddMovementInput(Push.GetSafeNormal(),static_cast<float>(Push.Size()));
        }
        return;
    }
    if(!CanReturn || R.Platform!=-1 || !Trail.down || !R.bRampBlocked ||
       !Cast<UProceduralMeshComponent>(Contact.GetComponent()))
        return Fail(TEXT("missing_terrain_gate"));
    if(++R.SettledFrames<5)return;
    TOptional<FVector2D> Target;
    for(const auto& Item:R.Buttons)
    {
        if(Item.Action==ER48Command::HighRidge)Target=Item.Bounds.GetCenter();
        if(Item.Action==ER48Command::Use || Item.Action==ER48Command::Wait)
            return Fail(TEXT("purchase_on_ground"));
    }
    if(!Target.IsSet())return Fail(TEXT("missing_transfer_button"));
    const float X=static_cast<float>(Target->X),Y=static_cast<float>(Target->Y);
    PressPanel(X,Y);
    if(!R.Pressed.IsSet())return Fail(TEXT("invalid_transfer_press"));
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_EXIT_LAND stop=0 terrain=1 blocked=1 board=0 money=8 distance_cm=%.2f samples=%d error_cm=%.2f"),
           Trail.distance,Trail.steps,Trail.peak);
    R.bExitQAInput=true;
    ReleasePanel(X,Y);
    R.bExitQAInput=false;
    if(!Link->InTransit())return Fail(TEXT("landing_release_refused"));
    R.bQaFinished=true;
}
#endif
