// Local input, game-rendered buttons, a real purchase and a paid return.
// Time is advanced between the four fixed camera observations in this mode.
void AEBMGornergratRail::CheckRoute(float Seconds)
{
    auto& R=*Run;
    auto& T=R.Train;
    auto& Keys=R.Inputs;
    const int32 Step=R.QaStep;
    R.QaTime+=Seconds;
    R.QaWait+=Seconds;
    const auto Fail=[&](const TCHAR* Why)
    {
        R.bQaFinished=true;
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL route_step=%d screen=%d origin=%d money=%d reason=%s"),
               Step,R.bRoute?1:0,R.Platform,R.Purse.TrialPounds,Why);
    };
    const auto Next=[&]()
    {
        R.QaWait=0.;
        R.SettledFrames=0;
        ++R.QaStep;
    };
    auto* PC=Cast<AEBMGornergratController>(GetWorld()->GetFirstPlayerController());
    auto* Hero=PC?Cast<ACharacter>(PC->GetPawn()):nullptr;
    auto* Client=GetWorld()->GetGameViewport();
    if(!R.bRouteStudy || !R.bViews || R.Purse.bPlayerWallet || !R.Homeward.enabled ||
       R.QaTime>180. || R.QaWait>20. || !RoutePaper || !PC || !Hero || !Client || !Client->Viewport ||
       !Hero->GetCharacterMovement() || !PC->IsLocalController())
        return Fail(TEXT("screen_or_timeout"));
    if(R.QaWait<.12 || (!Step && (R.Platform!=0 || R.QaWait<.8)))return;

    // Each pair uses this PlayerController's actual input dispatch, with a
    // complete frame between edges. No events reach the operating system.
    if(Step==0 || Step==7 || Step==9 || Step==16)
    {
        const bool Pad=Step==7 || Step==9;
        const bool Opening=Step!=9;
        if(!Keys.Stage)
        {
            Keys.Key=Step==9?EKeys::Gamepad_FaceButton_Right:Pad?EKeys::Gamepad_Special_Left:EKeys::M;
            if(PC->IsInputKeyDown(Keys.Key) || R.bRoute==Opening)return Fail(TEXT("input_start"));
            Keys.bUp=Keys.bDown=false;
            Keys.Stage=1;
            R48Controls::send(*PC,Client->Viewport,Keys.Key,IE_Pressed);
            return;
        }
        if(Keys.Stage==1)
        {
            if(!Keys.bDown)return;
            Keys.Stage=2;
            R48Controls::send(*PC,Client->Viewport,Keys.Key,IE_Released);
            return;
        }
        if(!Keys.bUp || PC->IsInputKeyDown(Keys.Key))return;
        if(R.bRoute!=Opening)return Fail(TEXT("input_result"));
        if(Pad)++Keys.Gamepad;else ++Keys.Keyboard;
        Keys.Stage=0;
        Next();
        return;
    }
    const auto Tap=[&](ER48Command Type,int32 Slot,bool Drag=false)
    {
        int32 Count=0;
        FVector2D At=FVector2D::ZeroVector;
        for(const auto& B:R.Buttons)
            if(B.Action==Type && Count++==Slot)At=B.Bounds.GetCenter();
        const auto Size=Client->Viewport->GetSizeXY();
        if(Slot>=Count || At.X<=0. || At.X>=Size.X || At.Y<=0. || At.Y>=Size.Y)return false;
        PressPanel(static_cast<float>(At.X),static_cast<float>(At.Y));
        if(!R.Pressed.IsSet() || R.Pressed->action!=static_cast<unsigned>(Type))return false;
        ReleasePanel(Drag?0.f:static_cast<float>(At.X),Drag?0.f:static_cast<float>(At.Y));
        ++Keys.Panel;
        return !R.Pressed.IsSet();
    };

    if(Step==4 || Step==8 || Step==13 || Step==17)
    {
        const int32 Shot=Step==4?0:Step==8?1:Step==13?2:3;
        const int32 Stations[]={0,2,5,2};
        const int32 Calls[]={0,2,5,8};
        const int32 Prices[]={12,10,10,8};
        const TCHAR* Files[]={TEXT("01-Select.png"),TEXT("02-Climb.png"),
                              TEXT("03-Return.png"),TEXT("04-Descent.png")};
        const bool Riding=Shot%2!=0;
        const int32 Wanted=Shot<2?5:0;
        if(!R.bRoute || HasRider()!=Riding || T.riding()!=Riding || R.Purse.TrialPounds!=Prices[Shot] ||
           T.arrivals()!=static_cast<unsigned>(Calls[Shot]) || T.station()!=Stations[Shot] ||
           R.Platform!=(Riding?-1:Stations[Shot]) || R.Buttons.Num()!=(Riding?1:16) ||
           PC->GetViewTarget()!=(Riding?static_cast<AActor*>(this):static_cast<AActor*>(Hero)) ||
           (Riding?T.target():R.Selected)!=Wanted || (Riding?(T.door()!=0. || T.velocity()*T.way()<=0.):!T.doorsOpen()))
            return Fail(TEXT("route_state"));
        if(++R.SettledFrames<28 || R.QaWait<1.7 || FScreenshotRequest::IsScreenshotRequested())return;
        if(R.PendingFrame.IsEmpty())
        {
            R.PendingFrame=FPaths::Combine(R.ViewFolder,Files[Shot]);
            if(IFileManager::Get().FileExists(*R.PendingFrame))return Fail(TEXT("old_image"));
            FScreenshotRequest::RequestScreenshot(R.PendingFrame,false,false,false);
            return;
        }
        if(IFileManager::Get().FileSize(*R.PendingFrame)<=0)return;
        UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_CHART id=%d stop=%d chosen=%d buttons=%d cash=%d calls=%d at_cm=%.2f file=%s"),
               Shot+1,T.station(),Wanted,R.Buttons.Num(),R.Purse.TrialPounds,Calls[Shot],
               T.distance()-R.Track.stop.front(),Files[Shot]);
        R.PendingFrame.Reset();
        Next();
        return;
    }
    switch(Step)
    {
        case 1:
            if(!R.bRoute || !Tap(ER48Command::ToFindelbach,0) || R.Selected!=1)
                return Fail(TEXT("station_pin"));
            break;
        case 2:
            if(!Tap(ER48Command::ToRotenboden,0,true) || R.Selected!=1 ||
               !Tap(ER48Command::ToRiffelalp,1) || R.Selected!=2)
                return Fail(TEXT("drag_or_name"));
            break;
        case 3:
            if(!Tap(ER48Command::ToGornergrat,2) || R.Selected!=5)return Fail(TEXT("list"));
            Command(ER48Command::Use);
            if(HasRider() || R.Purse.TrialPounds!=12)return Fail(TEXT("hidden_purchase"));
            break;
        case 5:case 14:
            if(!Tap(ER48Command::Route,0) || R.bRoute)return Fail(TEXT("close"));
            break;
        case 6:case 15:
            Command(ER48Command::Wait);
            Command(ER48Command::Use);
            if(!HasRider() || !T.doorsOpen() || T.target()!=(Step==6?5:0))
                return Fail(TEXT("fare"));
            T.advance(Step==6?1150.:1200.);
            PlaceTrain();
            if(!R.bReady)return Fail(TEXT("vehicle"));
            MovePassenger();
            break;
        case 10:
            Command(ER48Command::Skip);
            if(!T.requestedExit() || T.station()!=5)return Fail(TEXT("summit"));
            Command(ER48Command::Use);
            break;
        case 11:
            if(!Hero->GetCharacterMovement()->IsMovingOnGround() || R.Platform!=5)return;
            if(!Tap(ER48Command::Route,0) || !R.bRoute)return Fail(TEXT("panel_open"));
            break;
        case 12:
            if(!Tap(ER48Command::ToFindelbach,1) || R.Selected!=1 ||
               !Tap(ER48Command::ToZermatt,0) || R.Selected!=0)return Fail(TEXT("return_pin"));
            break;
        case 18:
            Command(ER48Command::Skip);
            if(!R.bRoute || T.station()!=2 || T.requestedExit())return Fail(TEXT("hidden_skip"));
            // Arrive with the map still open. The normal tick must return
            // the main HUD before requesting a safe platform landing.
            T.advance(2000.);
            if(!T.requestedExit() || T.station()!=0)return Fail(TEXT("downhill"));
            PlaceTrain();
            if(!R.bReady)return Fail(TEXT("placement"));
            MovePassenger();
            break;
        case 19:
            if(R.bRoute || !T.requestedExit() || R.Buttons.Num()<2)return Fail(TEXT("map_held"));
            Command(ER48Command::Route);
            if(R.bRoute)return Fail(TEXT("missed_exit_for_map"));
            Command(ER48Command::Use);
            break;
        case 20:
            if(R.Platform!=0 || !Hero->GetCharacterMovement()->IsMovingOnGround())return;
            if(T.riding() || HasRider() || R.bRoute || T.arrivals()!=10 || R.Purse.TrialPounds!=8 ||
               Keys.Keyboard!=2 || Keys.Gamepad!=2 || Keys.Panel!=9 || !Hero->IsActorTickEnabled() ||
               !Hero->GetActorEnableCollision() || PC->GetViewTarget()!=Hero)
                return Fail(TEXT("walking"));
            UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_CHART_PASS frames=4 key=2 pad=2 panel=9 drag=1 blocked=2 arrivals=10 paid=4 money=8 restored=1"));
            R.bQaFinished=true;
            return;
        default:return Fail(TEXT("unknown_step"));
    }
    Next();
}
