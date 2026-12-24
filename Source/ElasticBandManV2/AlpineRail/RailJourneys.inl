// Integrated checks for the isolated -EBMRailMatrix game only.
// Use the normal controls, collision queries and automatic disembark path.
// No user wallet, real save or game-owned map is opened.
void AEBMGornergratRail::CheckJourneys(float Seconds)
{
    using namespace EBMNativeR48;
    using namespace EBMRailJourneys;
    auto& R=*Run;
    auto& T=R.Train;
    R.QaTime+=Seconds;
    R.QaWait+=Seconds;
    const auto Fail=[&R](const TCHAR* Reason)
    {
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL matrix_step=%d reason=%s"),R.QaStep,Reason);
        R.bQaFinished=true;
    };
    if (R.QaTime>140.) {Fail(TEXT("journey timeout"));return;}
    if (R.Purse.bPlayerWallet || (T.door()>.0001 && FMath::Abs(T.velocity())>.001))
    {Fail(TEXT("matrix isolation or door interlock"));return;}
    auto* Hero=UGameplayStatics::GetPlayerCharacter(this,0);
    auto* PC=Hero?Cast<APlayerController>(Hero->GetController()):nullptr;
    if (!PC || R.QaWait<.22 || HasRider() || R.Platform<0) return;
    const auto Foot=[&](int32 Expected,int32 Balance)
    {
        return R.Platform==Expected && R.Purse.TrialPounds==Balance &&
            !T.riding() && !R.Passenger.IsValid() && PC->GetViewTarget()==Hero &&
            Hero->IsActorTickEnabled() && Hero->GetActorEnableCollision() &&
            Hero->GetCharacterMovement()->IsMovingOnGround();
    };
    const auto Select=[&](int32 Destination)
    {
        for (int32 J=0;J<NumStations && R.Selected!=Destination;++J) Command(ER48Command::Next);
        if (R.Selected!=Destination) return false;
        Command(ER48Command::Wait);
        return T.serves(R.Platform,Destination) && T.doorsOpen();
    };
    const auto Book=[&](int32 Destination)
    {
        if (!Select(Destination)) return false;
        const int32 Cash=R.Purse.TrialPounds;
        Command(ER48Command::Use);
        return HasRider() && T.target()==Destination &&
            R.Purse.TrialPounds==Cash-Service::Ticket && PC->GetViewTarget()==this &&
            !Hero->GetActorEnableCollision() && !Hero->IsActorTickEnabled();
    };
    const auto Next=[&R](){ R.QaWait=0.;++R.QaStep; };
    if (R.QaStep==0)
    {
        if (!Foot(0,Budget) || !Book(5)) {Fail(TEXT("cancel setup"));return;}
        Command(ER48Command::Use);
        if (T.riding() || R.Purse.TrialPounds!=Budget) {Fail(TEXT("missing cancellation refund"));return;}
        UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_REFUND balance=%d"),R.Purse.TrialPounds);
        Next();
        return;
    }
    const int32 I=R.QaStep-1;
    if (I<=TripCount)
    {
        if (!Foot(Tour[I],Budget-I*Service::Ticket)) {Fail(TEXT("wrong arrival or state"));return;}
        if (I>0)
        {
            UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_PAIR ordinal=%d from=%d to=%d balance=%d"),
                   I,Tour[I-1],Tour[I],R.Purse.TrialPounds);
        }
        if (I<TripCount)
        {
            const int32 Destination=Tour[I+1];
            if (!Book(Destination)) {Fail(TEXT("ordered pair boarding"));return;}
            Command(ER48Command::Skip);
            if (!T.requestedExit() || T.station()!=Destination || !HasRider())
            {Fail(TEXT("ticket lost at destination"));return;}
            if (I==0)
            {
                // Cover both exit rows, including all six candidate landings.
                // These two QA-only blockers are removed before gameplay resumes.
                UBoxComponent* Rows[2]={};
                for (int32 J=0;J<2;++J)
                {
                    auto* Block=NewObject<UBoxComponent>(this,NAME_None,RF_Transient);
                    AddInstanceComponent(Block);
                    Block->SetupAttachment(GetRootComponent());
                    Block->SetMobility(EComponentMobility::Movable);
                    Block->SetGenerateOverlapEvents(false);
                    Block->SetCanEverAffectNavigation(false);
                    Block->SetBoxExtent(FVector(110.,140.,106.));
                    Block->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                    Block->SetCollisionResponseToAllChannels(ECR_Ignore);
                    Block->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
                    Block->SetRelativeLocationAndRotation(
                        WalkOffset(R.Track,Destination,J?485.:-485.,360.)+FVector(0.,0.,110.),
                        FRotator(0.,R.Track.station(Destination).yaw,0.));
                    Block->RegisterComponent();
                    Rows[J]=Block;
                }
                FVector Check;
                const auto Arrival=T.arrivals();
                const bool bBlocked=!SafeExit(Destination,Check);
                Command(ER48Command::Use);
                T.advance(120.);
                const bool bStayed=HasRider() && T.held() && T.arrivals()==Arrival &&
                    T.station()==Destination && R.Purse.TrialPounds==Budget-Service::Ticket;
                for (auto* Block:Rows) Block->DestroyComponent();
                if (!bBlocked || !bStayed || !SafeExit(Destination,Check))
                {Fail(TEXT("obstructed landing or recovery"));return;}
                UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_HOLD stop=%d blocked=1 held=1 released=1"),Destination);
            }
            R.RetryTime=R.Now+.1;
            Next();
            return;
        }
        // Deliberately get off before the ticketed destination at the first
        // intermediate platform. The fare cannot be refunded once underway.
        if (!Book(5)) {Fail(TEXT("early exit setup"));return;}
        T.advance(T.secondsToNextOpen()+.01);
        PlaceTrain();
        MovePassenger();
        if (!T.doorsOpen() || T.station()!=1 || T.requestedExit() || T.target()!=5)
        {Fail(TEXT("early exit stop"));return;}
        Command(ER48Command::Use);
        if (T.riding() || R.Purse.TrialPounds!=Service::Ticket) {Fail(TEXT("early fare"));return;}
        UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_EARLY stop=1 ticket=5 balance=%d"),R.Purse.TrialPounds);
        Next();
        return;
    }
    if (I==TripCount+1)
    {
        if (!Foot(1,Service::Ticket) || !Book(0)) {Fail(TEXT("last ticket"));return;}
        Command(ER48Command::Skip);
        R.RetryTime=R.Now+.1;
        Next();
        return;
    }
    if (!Foot(0,0) || !Select(5)) {Fail(TEXT("empty wallet setup"));return;}
    Command(ER48Command::Use);
    if (!Foot(0,0)) {Fail(TEXT("empty wallet accepted"));return;}
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    // A disposable, on-foot approach test. Move the test capsule 50 m
    // down the line, then exercise the actual service and Home command.
    const double Start=T.distance();
    const auto PointOnTrack=R.Track.at(Start+5000.);
    auto* Capsule=Hero->GetCapsuleComponent();
    const float HalfHeight=Capsule->GetScaledCapsuleHalfHeight();
    const float Radius=Capsule->GetScaledCapsuleRadius();
    FVector Landing;
    if (!SafeExit(0,Landing) || !Hero->SetActorLocation(
        GetActorLocation()+Point(PointOnTrack)+FVector(0.,0.,HalfHeight+8.),false,nullptr,ETeleportType::TeleportPhysics))
    {Fail(TEXT("clearance test setup"));return;}
    R.Platform=-1;
    const auto Observer=[&]()
    {
        const auto Where=Hero->GetActorLocation()-GetActorLocation();
        return EBMRailProtection::Walker{{Where.X,Where.Y,Where.Z},Radius,HalfHeight};
    };
    const auto Person=Observer();
    R.Caution.reset();
    for (int32 Step=0;Step<800 && !R.Caution.stopped;++Step)
    {
        T.threshold(false);
        R.Caution.update(T,R.Track,Person,.1);
    }
    PlaceTrain();
    const double Stopped=T.distance();
    if (!R.Caution.stopped || Stopped<=Start+1000. || Stopped>=Start+3200. ||
        EBMRailProtection::conflict(R.Track,Stopped,Person) || T.door()>.0001)
    {Fail(TEXT("track approach"));return;}
    for (int32 Step=0;Step<10;++Step) R.Caution.update(T,R.Track,Person,1.);
    if (T.distance()!=Stopped) {Fail(TEXT("track hold"));return;}
    Command(ER48Command::ReturnToPlatform);
    if (FVector::Dist(Hero->GetActorLocation(),Landing)>2. || R.Purse.TrialPounds!=0 ||
        PC->GetViewTarget()!=Hero || !Hero->GetActorEnableCollision())
    {Fail(TEXT("manual platform recovery"));return;}
    for (int32 Step=0;Step<90;++Step) R.Caution.update(T,R.Track,Observer(),.1);
    PlaceTrain();
    if (!R.bReady || R.Caution.warning || T.distance()<Stopped+1500.)
    {Fail(TEXT("track restart"));return;}
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_PROTECTION brake=1 held=10 returned=1 restarted=1 balance=0"));
#endif
    R.bQaFinished=true;
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_MATRIX_PASS pairs=%d refund=1 blocked=1 early=1 denied=1 paid=%d balance=0 restored=1 seconds=%.2f"),
           TripCount,Budget,R.QaTime);
}
