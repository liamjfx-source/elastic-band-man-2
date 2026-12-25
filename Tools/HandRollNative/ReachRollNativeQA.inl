
    if (QAnew && Phase==1 && FParse::Param(FCommandLine::Get(),TEXT("EBMReachRollNative")))
    {
        static int Test=0, Before=0; static double Next=0.; static FVector At, Start; static TWeakObjectPtr<AEBMLooseBand> Band;
        static float Half=0.f, Radius=0.f; static bool Reached=false, Rolled=false; static double Longest=0.;
        auto* H=Hero.Get(); auto* W=GetWorld(); auto* Run=H?UEBMJourney::Find(*H):nullptr;
        auto Finish=[&](bool Good,const TCHAR* Why){
            Local->InputKey(FInputKeyParams(EKeys::W,IE_Released,0.,false));
            Local->InputKey(FInputKeyParams(EKeys::LeftShift,IE_Released,0.,false));
            UE_LOG(LogTemp,Display,TEXT("EBM_REACHROLL_NATIVE pass=%d step=%d why=%s reach=%d wrist=%.1f roll=%d health=%d"),Good?1:0,Test,Why,Reached,Longest,Rolled,H?H->Bands:-1);
            Phase=Good?2:3;FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Good](float){FPlatformMisc::RequestExitWithStatus(false,Good?0:149);return false;}),1.2f);
        };
        if(!H||!Run||!Run->Writable()||!W){Finish(false,TEXT("named run unavailable"));return true;}
        const double Clock=W->GetTimeSeconds(); if(Real<When||Clock<Next)return false;
        auto* M=H->GetCharacterMovement();auto* Cap=H->GetCapsuleComponent();
        auto Key=[&](const FKey& K,bool Down){Local->InputKey(FInputKeyParams(K,Down?IE_Pressed:IE_Released,Down?1.:0.,false));};
        auto GroundSetup=[&](const FVector& P,const FVector& Face)->bool{
            FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMReachNative),false,H);
            FHitResult Hit;
            if(!W->LineTraceSingleByChannel(Hit,P+FVector(0,0,330),P-FVector(0,0,330),ECC_Visibility,Q)||!M->IsWalkable(Hit))return false;
            const FVector Pos=Hit.ImpactPoint+FVector(0,0,Cap->GetScaledCapsuleHalfHeight()+4.);
            if(W->OverlapBlockingTestByChannel(Pos,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),Cap->GetScaledCapsuleHalfHeight()),Q))return false;
            const FVector Eye=Pos+FVector(0,0,34);
            if(W->SweepTestByChannel(Eye,Face,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(22.f),Q))return false;
            H->SetActorLocation(Pos,false,nullptr,ETeleportType::TeleportPhysics);M->StopMovementImmediately();M->SetMovementMode(MOVE_Walking);
            H->SetActorRotation((Face-Pos).GetSafeNormal2D().Rotation());Local->SetControlRotation(FRotator(-20.,(Face-Pos).Rotation().Yaw,0));
            return true;
        };
        if(Test==0){
            H->Select(nullptr);H->Bands=H->MaxBands()-20;Before=H->Bands;
            TArray<AEBMNode*> Nodes;
            for(TActorIterator<AEBMNode> It(W);It;++It)if(!It->bDepleted&&FVector::Dist2D(It->GetActorLocation(),H->GetActorLocation())<12000.)Nodes.Add(*It);
            Nodes.Sort([&](const AEBMNode& A,const AEBMNode& B){return FVector::DistSquared(A.GetActorLocation(),H->GetActorLocation())<FVector::DistSquared(B.GetActorLocation(),H->GetActorLocation());});
            for(auto* N:Nodes){
                AEBMLooseBand::Drop(*H,*N,Run->Ticket().Session);
                for(TActorIterator<AEBMLooseBand> It(W);It;++It){
                    FVector Rest;if(!It->CanPull(*H,Run->Ticket().Session,Rest))continue;
                    for(int I=0;I<16;++I){const double A=I*PI/8.;if(GroundSetup(Rest+FVector(360.*FMath::Cos(A),360.*FMath::Sin(A),0),Rest)){Band=*It;At=Rest;break;}}
                    if(Band.IsValid())break;
                }
                if(Band.IsValid())break;
            }
            if(!Band.IsValid()){
                // Disposable collision-free defeat-location fixture on actual walkable ground.
                // The existing pickup class, Drop, click, animation and transaction are unchanged.
                const FVector Original=H->GetActorLocation(); FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMReachFixture),false,H);
                for(int I=0;I<16&&!Band.IsValid();++I){
                    const double A=I*PI/8.; const FVector P=Original+FVector(360.*FMath::Cos(A),360.*FMath::Sin(A),0);
                    FHitResult Floor;
                    if(!W->LineTraceSingleByChannel(Floor,P+FVector(0,0,240),P-FVector(0,0,350),ECC_WorldStatic,Q)||!M->IsWalkable(Floor))continue;
                    const FVector Rest=Floor.ImpactPoint+FVector(0,0,57);
                    if(!GroundSetup(Original,Rest))continue;
                    FActorSpawnParameters Params;Params.ObjectFlags|=RF_Transient;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                    auto* Fixture=W->SpawnActor<AEBMNode>(Floor.ImpactPoint+FVector(0,0,15),FRotator::ZeroRotator,Params);
                    if(!Fixture)continue;Fixture->SetActorEnableCollision(false);Fixture->SetActorHiddenInGame(true);
                    AEBMLooseBand::Drop(*H,*Fixture,Run->Ticket().Session);Fixture->Destroy();
                    for(TActorIterator<AEBMLooseBand> It(W);It;++It){FVector Point;if(It->CanPull(*H,Run->Ticket().Session,Point)&&Point.Equals(Rest,5.)){Band=*It;At=Point;break;}}
                    if(Band.IsValid())UE_LOG(LogTemp,Display,TEXT("EBM_REACHROLL_FIXTURE real floor and original Drop, synthetic defeat location"));
                }
            }
            if(!Band.IsValid()){Finish(false,TEXT("no clear pickup fixture on actual ground"));return true;}
            Test=1;Next=Clock+.65;return false;
        }
        if(Test==1){
            FVector2D Screen;const bool P=Local->ProjectWorldLocationToScreen(At,Screen);
            UE_LOG(LogTemp,Display,TEXT("EBM_REACHROLL_SETUP distance=%.1f projected=%d can=%d screen=%s"),FVector::Dist(H->GetActorLocation(),At),P,AEBMController::CanReach(*H),*Screen.ToString());
            if(!P){Finish(false,TEXT("band projection failed"));return true;}
            Local->ClickAt(Screen.X,Screen.Y);
            if(!H->ReachHand.Active()){Finish(false,TEXT("actual click did not reach band"));return true;}
            Test=2;Next=Clock+.24;return false;
        }
        if(Test==2){
            const FVector A=H->GetMesh()->GetSocketLocation(TEXT("hand_l")),B=H->GetMesh()->GetSocketLocation(TEXT("hand_r"));
            Longest=FMath::Max(FVector::Dist(A,H->GetActorLocation()),FVector::Dist(B,H->GetActorLocation()));
            Reached=H->ReachHand.Active()&&Longest>180.;
            // No screenshot during the short reach; the first capture caused a 0.88 s renderer stall.
            UE_LOG(LogTemp,Display,TEXT("EBM_REACHROLL_REACH active=%d span=%.1f"),H->ReachHand.Active(),Longest);
            Test=3;Next=Clock+.85;return false;
        }
        if(Test==3){
            UE_LOG(LogTemp,Display,TEXT("EBM_REACHROLL_RETURN active=%d band=%d health=%d old=%d at=%s"),H->ReachHand.Active(),Band.IsValid(),H->Bands,Before,Band.IsValid()?*Band->GetActorLocation().ToString():TEXT("absorbed")); if(!Reached||H->Bands!=Before+8||H->ReachHand.Active()||Band.IsValid()){Finish(false,TEXT("reach return/absorption failed"));return true;}
            H->Select(nullptr); Half=Cap->GetScaledCapsuleHalfHeight();Radius=Cap->GetScaledCapsuleRadius();
            Start=H->GetActorLocation();
            // Choose an unobstructed direction for actual keyboard input.
            FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMRollNative),false,H);bool Clear=false;
            for(int I=0;I<16;++I){const FRotator D(0,I*22.5,0);if(!W->SweepTestByChannel(Start,Start+D.Vector()*450.,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Radius,Half),Q)){Local->SetControlRotation(FRotator(-15.,D.Yaw,0));Clear=true;break;}}
            if(!Clear){Finish(false,TEXT("no clear roll test direction"));return true;}
            Key(EKeys::W,true);Key(EKeys::LeftShift,true);Test=4;Next=Clock+.09;return false;
        }
        if(Test==4){Key(EKeys::LeftShift,false);Test=5;Next=Clock+.07;return false;}
        if(Test==5){Key(EKeys::LeftShift,true);Test=6;Next=Clock+.11;return false;}
        if(Test==6){
            Rolled=H->CoilRoll.Busy()&&H->bIsCrouched&&Cap->GetScaledCapsuleHalfHeight()<Half-10.&&FMath::IsNearlyEqual(Cap->GetScaledCapsuleRadius(),Radius);
            UE_LOG(LogTemp,Display,TEXT("EBM_REACHROLL_ROLL busy=%d crouched=%d half=%.1f radius=%.1f moved=%.1f"),H->CoilRoll.Busy(),H->bIsCrouched,Cap->GetScaledCapsuleHalfHeight(),Cap->GetScaledCapsuleRadius(),FVector::Dist2D(Start,H->GetActorLocation()));
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("NativeCoilRoll.png")),true,false);Test=7;Next=Clock+.28;return false;
        }
        if(Test==7){Key(EKeys::W,false);Key(EKeys::LeftShift,false);Test=8;Next=Clock+.7;return false;}
        if(Test==8){
            if(!Rolled||H->CoilRoll.Busy()||H->bIsCrouched||!FMath::IsNearlyEqual(Cap->GetScaledCapsuleHalfHeight(),Half)){Finish(false,TEXT("standing collision not restored"));return true;}
            OpenBackpack(int32(EBMBackpack::ETab::Skills));
            if(Page!=EPage::Backpack){Finish(false,TEXT("skills backpack unavailable"));return true;}
            PackAction(EAction::PackSkill,int32(EEBMSkill::Gathering));
            const auto Skill=EBMSkillTrail::Study(*H,int32(EEBMSkill::Gathering),H->bStarterAxe);
            UE_LOG(LogTemp,Display,TEXT("EBM_SKILL_NATIVE total=%s lesson=%s next=%s selection=%d"),*EBMSkillTrail::Total(*H),*Skill.Lesson,*Skill.Next,Pack.Skill);
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("NativeSkillTrail.png")),true,false);
            Finish(Pack.Skill==int32(EEBMSkill::Gathering)&&!Skill.Lesson.IsEmpty()&&!Skill.Next.IsEmpty(),TEXT("reach, roll, standing collision and real skill page"));return true;
        }
        return false;
    }
