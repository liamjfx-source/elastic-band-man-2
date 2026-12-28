// Included only by the standalone Win64 test project. A key is delivered
// to its own local PlayerController. No window, desktop or device input.
namespace R48Controls
{
inline FKey keyFor(Action Op)
{
    switch(Op)
    {
        case Action::KeyRight:return EKeys::Right;
        case Action::PadLeft:return EKeys::Gamepad_DPad_Left;
        case Action::KeyWait:return EKeys::Q;
        case Action::KeyBoard:case Action::KeyUse:return EKeys::E;
        case Action::PadUse:return EKeys::Gamepad_FaceButton_Left;
        case Action::PadWait:return EKeys::Gamepad_DPad_Up;
        case Action::KeyView:return EKeys::C;
        case Action::PadView:return EKeys::Gamepad_RightShoulder;
        case Action::KeyHide:return EKeys::H;
        case Action::PadShow:return EKeys::Gamepad_LeftShoulder;
        case Action::KeyCall:return EKeys::N;
        case Action::PadCall:return EKeys::Gamepad_DPad_Up;
        case Action::KeySkip:return EKeys::K;
        case Action::PadSkip:return EKeys::Gamepad_FaceButton_Top;
        case Action::KeyHome:return EKeys::Home;
        default:return EKeys::Invalid;
    }
}

inline void send(APlayerController& PC,FViewport* Viewport,const FKey& Key,EInputEvent Edge)
{
    const FInputKeyEventArgs Event(Viewport,FInputDeviceId::CreateFromInternalId(0),Key,Edge,
                                   Edge==IE_Pressed ? 1.f:0.f,false,FPlatformTime::Cycles64());
    PC.InputKey(Event);
}
}

void AEBMGornergratRail::CheckControls(float Seconds)
{
    namespace InputRun=R48Controls;
    using Op=InputRun::Action;
    auto& R=*Run;
    auto& T=R.Train;
    auto& Check=R.Inputs;
    R.QaTime+=Seconds;
    Check.Time+=Seconds;
    const auto Fail=[&](const TCHAR* Reason)
    {
        R.bQaFinished=true;
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL input=%d stage=%d reason=%s platform=%d selected=%d money=%d calls=%llu credit=%d view=%d"),
               R.QaStep+1,Check.Stage,Reason,R.Platform,R.Selected,R.Purse.TrialPounds,
               static_cast<unsigned long long>(T.arrivals()),R.Homeward.pausedAt,R.View);
    };
    auto* PC=Cast<AEBMGornergratController>(GetWorld()->GetFirstPlayerController());
    auto* Hero=PC?Cast<ACharacter>(PC->GetPawn()):nullptr;
    auto* Client=GetWorld()->GetGameViewport();
    if(!PC || !Hero || !Client || !Client->Viewport || !PC->IsLocalController() ||
       !R.Homeward.enabled || R.Purse.bPlayerWallet || !Hero->GetCharacterMovement())
        return Fail(TEXT("missing_local_trial"));
    if(Check.Time>5. || R.QaTime>65. || R.QaStep>=InputRun::Count ||
       (T.door()>.0001 && FMath::Abs(T.velocity())>.001))
        return Fail(TEXT("timeout_or_door"));
    const auto& Want=InputRun::Steps[R.QaStep];
    const Op What=Want.Input;
    if(Check.Stage==0)
    {
        // Wait for one complete HUD render following each change of state.
        if(Check.Time<.22 || (!R.QaStep && (R.Platform!=0 || Check.Time<.75)))return;
        Check.Key=InputRun::keyFor(What);
        if(Check.Key.IsValid())
        {
            if(PC->IsInputKeyDown(Check.Key))return Fail(TEXT("key_already_held"));
            Check.Stage=1;
            InputRun::send(*PC,Client->Viewport,Check.Key,IE_Pressed);
            return;
        }
        if(What==Op::Depart)
        {
            if(!InputRun::clockStep(T,What))return Fail(TEXT("clock_step"));
            PlaceTrain();
            MovePassenger();
            if(!R.bReady)return Fail(TEXT("train_placement"));
        }
        else
        {
            // Use the hit rectangles produced by DrawPanel. Releasing
            // over a different tile must drop the original transaction.
            const auto Centre=[&](ER48Command Type,FVector2D& XY)
            {
                int32 Found=0;
                for(const auto& B:R.Buttons)
                {
                    if(B.Action!=Type)continue;
                    XY=B.Bounds.GetCenter();
                    ++Found;
                }
                const auto Size=Client->Viewport->GetSizeXY();
                return Found==1 && XY.X>0. && XY.X<Size.X && XY.Y>0. && XY.Y<Size.Y;
            };
            const auto Type=What==Op::TileOne || What==Op::DragOff ? ER48Command::ToFindelbach :
                What==Op::TilePeak ? ER48Command::ToGornergrat :
                What==Op::PanelCall ? ER48Command::NextCall : ER48Command::Use;
            FVector2D From,To;
            if(!Centre(Type,From) || !Centre(What==Op::DragOff ? ER48Command::ToRiffelberg:Type,To))
                return Fail(TEXT("hud_target"));
            PressPanel(static_cast<float>(From.X),static_cast<float>(From.Y));
            if(!R.Pressed.IsSet() || R.Pressed->action!=static_cast<unsigned>(Type))
                return Fail(TEXT("hud_press"));
            ReleasePanel(static_cast<float>(To.X),static_cast<float>(To.Y));
            if(R.Pressed.IsSet())return Fail(TEXT("hud_release"));
            ++Check.Panel;
        }
        Check.Stage=3;
        return;
    }
    if(Check.Stage==1)
    {
        if(!Check.bDown)return;
        Check.Stage=2;
        InputRun::send(*PC,Client->Viewport,Check.Key,IE_Released);
        return;
    }
    if(Check.Stage==2)
    {
        if(!Check.bUp || PC->IsInputKeyDown(Check.Key))return;
        if(Check.Key.IsGamepadKey())++Check.Gamepad;
        else ++Check.Keyboard;
        Check.Stage=3;
        return;
    }
    const bool Seated=Want.Platform<0;
    if(!InputRun::matches(Want,T,R.Platform,R.Selected,R.Purse.TrialPounds,R.Homeward.pausedAt,
                          R.View,R.bScenic) || Seated!=HasRider() || R.bScenic!=R.Buttons.IsEmpty())
    {
        Check.Stable=0.;
        return;
    }
    const bool Occupied=PC->GetViewTarget()==this && R.Passenger.Get()==Hero &&
        !Hero->GetActorEnableCollision() && !Hero->IsActorTickEnabled();
    const bool Foot=PC->GetViewTarget()==Hero && !R.Passenger.IsValid() &&
        Hero->GetActorEnableCollision() && Hero->IsActorTickEnabled() &&
        Hero->GetCharacterMovement()->IsMovingOnGround() &&
        Hero->GetCharacterMovement()->CurrentFloor.IsWalkableFloor();
    if(Seated ? !Occupied:!Foot){Check.Stable=0.;return;}
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    if(Seated ? !R.Seat.Active(R.Parts[0].Get()) : !FR48CoilSeat::Ready(*Hero))
        return Fail(TEXT("animation"));
#endif
    Check.Stable+=Seconds;
    if(Check.Stable<.055)return;
    const TCHAR* Source=Check.Key.IsValid() ? (Check.Key.IsGamepadKey()?TEXT("pad"):TEXT("key")) :
        (What==Op::Depart ? TEXT("clock"):TEXT("panel"));
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_INPUT step=%d via=%s platform=%d selected=%d cash=%d calls=%llu credit=%d view=%d hidden=%d"),
           R.QaStep+1,Source,R.Platform,R.Selected,R.Purse.TrialPounds,
           static_cast<unsigned long long>(T.arrivals()),R.Homeward.pausedAt,R.View,R.bScenic?1:0);
    Check.Time=Check.Stable=0.;
    Check.bDown=Check.bUp=false;
    Check.Stage=0;
    ++R.QaStep;
    if(R.QaStep<InputRun::Count)return;
    if(Check.Keyboard!=17 || Check.Gamepad!=10 || Check.Panel!=7 ||
       !Foot || T.riding() || R.Platform!=0 || T.arrivals()!=10 ||
       R.Homeward.pausedAt!=-1 || R.Purse.TrialPounds!=0)
        return Fail(TEXT("final_state"));
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_INPUT_PASS keys=%d pad=%d panel=%d clock=1 calls=10 paid=4 money=0 restored=1 seconds=%.2f"),
           Check.Keyboard,Check.Gamepad,Check.Panel,R.QaTime);
    R.bQaFinished=true;
}
