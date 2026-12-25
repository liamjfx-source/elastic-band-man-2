
    if(QAnew && Phase==1 && FParse::Param(FCommandLine::Get(),TEXT("EBMTugNative")))
    {
        static int Step=0,Search=0;static double Next=0.,Deadline=0.;static bool Low=false,Reverse=false,Plain=false,Cancelled=false,Open=false,Ribbon=false;
        static float Half=0.f;static FTransform Basis;static FVector Start;static TWeakObjectPtr<AActor> Fixture;
        auto* H=Hero.Get();auto* W=GetWorld();auto* Run=H?UEBMJourney::Find(*H):nullptr;
        auto Key=[&](const FKey& K,bool Down){Local->InputKey(FInputKeyParams(K,Down?IE_Pressed:IE_Released,Down?1.:0.,false));};
        auto Done=[&](bool Good,const TCHAR* Why){Key(EKeys::W,false);Key(EKeys::S,false);Key(EKeys::LeftShift,false);if(Fixture.IsValid()&&Fixture->ActorHasTag(TEXT("EBM_QA_LINTEL")))Fixture->Destroy();
            UE_LOG(LogTemp,Display,TEXT("EBM_TUG_NATIVE pass=%d step=%d plain=%d reverse=%d interrupted=%d open=%d ribbon=%d why=%s"),Good,Step,Plain,Reverse,Cancelled,Open,Ribbon,Why);
            Phase=Good?2:3;FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Good](float){FPlatformMisc::RequestExitWithStatus(false,Good?0:149);return false;}),1.2f);};
        if(!H||!W||!Run||!Run->Writable()){Done(false,TEXT("named slot unavailable"));return true;}
        const double T=W->GetTimeSeconds();if(Real<When||T<Next)return false;
        auto* M=H->GetCharacterMovement();auto* C=H->GetCapsuleComponent();auto* Gate=UEBMTugGate::Find(*H);
        if(!Gate){Done(false,TEXT("camp gate subsystem unavailable"));return true;}
        auto Along=[&](){return Basis.InverseTransformPosition(H->GetActorLocation()).X;};
        auto Crouched=[&](){return H->CoilRoll.Busy()&&H->bIsCrouched&&C->GetScaledCapsuleHalfHeight()<=44.&&FMath::IsNearlyEqual(C->GetScaledCapsuleRadius(),38.f);};
        auto Standing=[&](){return !H->CoilRoll.Busy()&&!H->bIsCrouched&&FMath::IsNearlyEqual(C->GetScaledCapsuleHalfHeight(),Half);};
        auto Look=[&](){const double Yaw=Basis.Rotator().Yaw;Local->SetControlRotation(FRotator(-12.,Yaw,0));H->SetActorRotation(FRotator(0,Yaw,0));};
        auto Reset=[&](){H->Select(nullptr);H->CancelElasticPowers();H->SetActorLocation(Start,false,nullptr,ETeleportType::TeleportPhysics);M->StopMovementImmediately();M->SetMovementMode(MOVE_Walking);Look();};
        auto FindPatch=[&]()->bool{
            auto* Tent=EBMBook::Bound(*H,EBMBook::EStation::Tent);if(!Tent)return false;
            FCollisionQueryParams Q(SCENE_QUERY_STAT(NativeTugPatch),false,H);
            for(double R:{900.,1400.,1900.,2400.,3000.,3600.}) for(int I=0;I<24;++I){
                const double A=I*PI/12.;const FVector P=Tent->GetActorLocation()+FVector(R*FMath::Cos(A),R*FMath::Sin(A),0);
                FHitResult Floor;if(!W->LineTraceSingleByChannel(Floor,P+FVector(0,0,500),P-FVector(0,0,500),ECC_Pawn,Q)||!M->IsWalkable(Floor))continue;
                const FVector Pos=Floor.ImpactPoint+FVector(0,0,C->GetScaledCapsuleHalfHeight()+2.);
                if(W->OverlapBlockingTestByChannel(Pos,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(C->GetScaledCapsuleRadius(),C->GetScaledCapsuleHalfHeight()),Q))continue;
                H->SetActorLocation(Pos,false,nullptr,ETeleportType::TeleportPhysics);M->StopMovementImmediately();M->SetMovementMode(MOVE_Walking);
                for(int J=0;J<8;++J){const double Y=45.*J;H->SetActorRotation(FRotator(0,Y,0));EBMTug::FStand Probe;if(Probe.Corridor(*H,0.)){Basis=Probe.Basis;Start=Pos;Look();return true;}}
            }return false;
        };
        auto EnsureArch=[&](){for(TActorIterator<AActor> It(W);It;++It)if(It->ActorHasTag(TEXT("EBM_TUG_GATE"))){Fixture=*It;Basis=It->GetActorTransform();return true;}return false;};
        auto ClickRing=[&](){AActor* A=nullptr;FVector P;if(!Gate->Offer(*H,A,P))return false;FVector2D S;if(!Local->ProjectWorldLocationToScreen(P,S))return false;Local->ClickAt(S.X,S.Y);return H->ReachHand.Active();};
        if(Step==0){
            Half=C->GetScaledCapsuleHalfHeight();if(!FindPatch()){Done(false,TEXT("no safe flat real camp patch"));return true;}
            FActorSpawnParameters P;P.ObjectFlags|=RF_Transient;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            auto* A=W->SpawnActor<AActor>(Basis.GetLocation(),Basis.Rotator(),P);if(!A){Done(false,TEXT("plain lintel spawn"));return true;}
            A->Tags.Add(TEXT("EBM_QA_LINTEL"));auto* B=NewObject<UBoxComponent>(A,NAME_None,RF_Transient);
            B->SetMobility(EComponentMobility::Static);A->SetRootComponent(B);B->InitBoxExtent(FVector(90.,143.,57.));B->SetWorldLocationAndRotation(Basis.TransformPosition(FVector(0,0,167.)),Basis.Rotator());
            B->SetCollisionObjectType(ECC_WorldStatic);B->SetCollisionEnabled(ECollisionEnabled::QueryOnly);B->SetCollisionResponseToAllChannels(ECR_Ignore);B->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);B->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);B->CanCharacterStepUpOn=ECB_No;B->RegisterComponent();Fixture=A;Step=1;Next=T+.5;return false;
        }
        if(Step==1){Look();Key(EKeys::W,true);Deadline=T+5.;Step=2;return false;}
        if(Step==2){Low|=Crouched();if(Along()>-45.&&Along()<60.&&Crouched()){Key(EKeys::W,false);M->StopMovementImmediately();Step=3;Next=T+.35;return false;}if(T>Deadline){Done(false,TEXT("plain automatic roll did not enter lintel"));return true;}return false;}
        if(Step==3){if(!Low||!Crouched()){Done(false,TEXT("standing clearance failed underneath plain lintel"));return true;}Key(EKeys::S,true);Step=4;Deadline=T+5.;return false;}
        if(Step==4){if(Along()<-185.&&Standing()){Key(EKeys::S,false);M->StopMovementImmediately();Reverse=true;Step=5;Next=T+.3;return false;}if(T>Deadline){Done(false,TEXT("reverse trapped under plain lintel"));return true;}return false;}
        if(Step==5){Look();Key(EKeys::W,true);Step=6;Deadline=T+5.;return false;}
        if(Step==6){if(Along()>180.&&Standing()){Key(EKeys::W,false);M->StopMovementImmediately();Plain=true;UE_LOG(LogTemp,Display,TEXT("EBM_PLAIN_ROLL_NATIVE pass=1 reverse=1 stand=1"));Fixture->Destroy();Fixture.Reset();Reset();Step=7;Next=T+.5;return false;}if(T>Deadline){Done(false,TEXT("plain full crossing failed"));return true;}return false;}
        if(Step==7){
            EBMBook::FPanel P;if(!P.OpenSection(TEXT("tuggate"))){Done(false,TEXT("gate chapter not registered"));return true;}
            const auto& V=P.Display(*H,0);bool Pick=false;for(int I=0;I<V.Choices.Num();++I)if(V.Choices[I].Id==TEXT("place")){const FString R=P.Choose(*H,0,I);UE_LOG(LogTemp,Display,TEXT("EBM_TUG_PLACE %s"),*R);Pick=true;break;}
            if(!Pick||!Gate->Placed(*H)||!EnsureArch()){Done(false,TEXT("real chapter gate placement failed"));return true;}
            FCollisionQueryParams Q(SCENE_QUERY_STAT(TugClosedQA),false,H);
            if(!W->SweepTestByChannel(Basis.TransformPosition(FVector(-180,0,44)),Basis.TransformPosition(FVector(180,0,44)),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(38,42),Q)){Done(false,TEXT("closed shutter does not block folded capsule"));return true;}
            Local->SetControlRotation(FRotator(-14.,Basis.Rotator().Yaw+28.,0));Step=18;Next=T+.45;return false;
        }
        if(Step==18){FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("NativeTugGate.png")),true,false);Step=19;Next=T+.6;return false;}if(Step==19){Look();Step=8;Next=T+.35;return false;}if(Step==8){if(!ClickRing()){Done(false,TEXT("ring could not be clicked"));return true;}Step=9;Next=T+.16;return false;}
        if(Step==9){Key(EKeys::S,true);Step=10;Next=T+.35;return false;}
        if(Step==10){Key(EKeys::S,false);M->StopMovementImmediately();if(Gate->Raised(*H)||H->ReachHand.Active()){Done(false,TEXT("interrupted pull opened shutter or did not cancel"));return true;}Cancelled=true;Reset();Step=11;Next=T+.45;return false;}
        if(Step==11){if(!ClickRing()){Done(false,TEXT("second ring click refused"));return true;}Step=12;Deadline=T+2.5;Next=T+.25;return false;}
        if(Step==12){if(!Open&&H->ReachHand.Active()) {const double Arm=FMath::Max(FVector::Dist(H->GetMesh()->GetSocketLocation(TEXT("hand_l")),H->GetActorLocation()),FVector::Dist(H->GetMesh()->GetSocketLocation(TEXT("hand_r")),H->GetActorLocation()));UE_LOG(LogTemp,Display,TEXT("EBM_TUG_WRIST span=%.1f"),Arm);}
            if(Gate->Raised(*H)){Open=true;Step=13;Next=T+.65;return false;}if(T>Deadline){Done(false,TEXT("full actual pull failed"));return true;}Next=T+.06;return false;}
        if(Step==13){if(H->ReachHand.Active()){Next=T+.08;return false;}Look();Key(EKeys::W,true);Step=14;Deadline=T+6.;return false;}
        if(Step==14){
            if(Along()>-50.&&Along()<45.&&Crouched()){UE_LOG(LogTemp,Display,TEXT("EBM_TUG_FOLDED x=%.1f half=%.1f"),Along(),C->GetScaledCapsuleHalfHeight());Step=15;return false;}
            if(T>Deadline){Done(false,TEXT("no folded passage reached"));return true;}return false;
        }
        if(Step==15){if(Along()>180.&&Standing()){Key(EKeys::W,false);M->StopMovementImmediately();Ribbon=Run->Get(TEXT("tuggate"),TEXT("ribbon"))==1;UE_LOG(LogTemp,Display,TEXT("EBM_TUG_AWARD ribbon=%d x=%.1f"),Ribbon,Along());Step=16;Next=T+.55;return false;}if(T>Deadline+1.){Done(false,TEXT("gate crossing did not restore standing"));return true;}return false;}
        if(Step==16){Local->SetControlRotation(FRotator(-18.,Basis.Rotator().Yaw+100.,0));Step=17;Next=T+.45;return false;}if(Step==17){FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("NativeTugRibbon.png")),true,false);FString Why;Handle(EAction::Pause);const bool Saved=Page==EPage::Pause&&SaveActive(Why);UE_LOG(LogTemp,Display,TEXT("EBM_TUG_SAVED %d"),Saved);Done(Plain&&Reverse&&Cancelled&&Open&&Ribbon&&Saved,TEXT("plain collision, interrupted real pull, full gate crossing and saved ribbon"));return true;}
        return false;
    }
    if((QAnew||QAreload) && Phase==1 && FParse::Param(FCommandLine::Get(),TEXT("EBMBobbinNative")))
    {
        static int Step=0;static double Next=0.,Deadline=0.;static int OldHP=0;static FVector Origin;static TWeakObjectPtr<AEBMNode> Target;
        auto* H=Hero.Get();auto* W=GetWorld();auto* Run=H?UEBMJourney::Find(*H):nullptr;
        auto Done=[&](bool Good,const TCHAR* Why){if(H)H->Select(nullptr);UE_LOG(LogTemp,Display,TEXT("EBM_BOBBIN_NATIVE pass=%d step=%d why=%s"),Good,Step,Why);Phase=Good?2:3;FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Good](float){FPlatformMisc::RequestExitWithStatus(false,Good?0:149);return false;}),1.2f);};
        if(!H||!W||!Run||!Run->Writable()){Done(false,TEXT("named slot unavailable"));return true;}
        const double T=W->GetTimeSeconds();if(Real<When||T<Next)return false;
        if(Step==0){
            if(QAreload){const bool Saved=Run->Get(TEXT("tuggate"),TEXT("ribbon"))==1;UE_LOG(LogTemp,Display,TEXT("EBM_TUG_COLD_RELOAD ribbon=%d"),Saved);if(!Saved){Done(false,TEXT("ribbon failed cold reload"));return true;}}
            for(TActorIterator<AEBMNode> It(W);It;++It)if(It->ActorHasTag(TEXT("EBM_BOUND=encounter.spawn"))&&It->Kind==EEBMKind::Enemy){Target=*It;break;}
            if(!Target.IsValid()){Done(false,TEXT("no real bound encounter"));return true;}
            auto* N=Target.Get();auto* M=H->GetCharacterMovement();auto* C=H->GetCapsuleComponent();FCollisionQueryParams Q(SCENE_QUERY_STAT(BobbinSetup),false,H);Q.AddIgnoredActor(N);
            bool Found=false;for(int I=0;I<16;++I){const double A=I*PI/8.;const FVector P=N->GetActorLocation()+FVector(530.*FMath::Cos(A),530.*FMath::Sin(A),0);FHitResult Ground;
                if(!W->LineTraceSingleByChannel(Ground,P+FVector(0,0,350),P-FVector(0,0,450),ECC_Pawn,Q)||!M->IsWalkable(Ground))continue;
                const FVector At=Ground.ImpactPoint+FVector(0,0,C->GetScaledCapsuleHalfHeight()+3.);
                if(W->OverlapBlockingTestByChannel(At,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(C->GetScaledCapsuleRadius(),C->GetScaledCapsuleHalfHeight()),Q)||W->LineTraceTestByChannel(At,N->GetActorLocation(),ECC_Visibility,Q)||!N->WithinHome(At))continue;
                H->SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics);M->StopMovementImmediately();M->SetMovementMode(MOVE_Walking);const double Y=(N->GetActorLocation()-At).Rotation().Yaw;H->SetActorRotation(FRotator(0,Y,0));Local->SetControlRotation(FRotator(-12,Y+35.,0));Found=true;break;}
            if(!Found){Done(false,TEXT("no supported combat viewpoint"));return true;}
            Step=1;Next=T+1.;return false;
        }
        if(Step==1){
            auto* N=Target.Get();TArray<UStaticMeshComponent*> Parts;N->GetComponents<UStaticMeshComponent>(Parts);int Count=0;for(auto* P:Parts)if(P&&P->IsVisible()&&P->GetStaticMesh()&&P->GetStaticMesh()->GetPathName().Contains(TEXT("SpoolBuddy/B01")))++Count;
            UE_LOG(LogTemp,Display,TEXT("EBM_BOBBIN_PARTS count=%d hidden_cube=%d collision=%d"),Count,!N->Shape->IsVisible(),N->Shape->IsQueryCollisionEnabled());
            if(Count!=15||N->Shape->IsVisible()||!N->Shape->IsQueryCollisionEnabled()){Done(false,TEXT("old cube still visible or missing art"));return true;}
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("NativeBobbin.png")),true,false);OldHP=N->HP;Origin=N->GetActorLocation(); FCollisionQueryParams Q(SCENE_QUERY_STAT(BobbinSweepDiag),false,N);Q.AddIgnoredActor(H);FHitResult Floor,Block;const FVector Dir=(H->GetActorLocation()-Origin).GetSafeNormal2D();const bool Ground=W->LineTraceSingleByChannel(Floor,Origin+FVector(0,0,200),Origin-FVector(0,0,300),ECC_Pawn,Q);const bool Hit=W->SweepSingleByChannel(Block,Origin,Origin+Dir*60.,N->GetActorQuat(),ECC_WorldDynamic,FCollisionShape::MakeBox(N->Shape->Bounds.BoxExtent),Q);UE_LOG(LogTemp,Display,TEXT("EBM_BOBBIN_FLOOR ground=%d bottom=%.1f floor=%.1f hit=%d startpenetrating=%d hitactor=%s mobility=%d"),Ground,Origin.Z-N->Shape->Bounds.BoxExtent.Z,Floor.ImpactPoint.Z,Hit,Block.bStartPenetrating,*GetNameSafe(Block.GetActor()),int32(N->Shape->GetMobility()));Step=2;Next=T+.7;return false;
        }
        if(Step==2){FVector2D S;if(!Local->ProjectWorldLocationToScreen(Target->GetActorLocation(),S)){Done(false,TEXT("enemy projection failed"));return true;}Local->ClickAt(S.X,S.Y);if(H->Target.Get()!=Target.Get()){Done(false,TEXT("actual enemy click failed"));return true;}H->NextCombatAt=0.;H->Special=100.;H->Ping(true);UE_LOG(LogTemp,Display,TEXT("EBM_BOBBIN_FIRST target=%d hp=%d special=%.1f aggro=%d notice=%s"),H->Target.Get()==Target.Get(),Target->HP,H->Special,H->Aggro.Num(),*H->Notice);Deadline=T+8.;Step=3;Next=T+.25;return false;}
        if(Step==3){if(Target->HP<OldHP&&FVector::Dist2D(Target->GetActorLocation(),Origin)>30.){UE_LOG(LogTemp,Display,TEXT("EBM_BOBBIN_HIT old=%d new=%d chased=%.1f"),OldHP,Target->HP,FVector::Dist2D(Target->GetActorLocation(),Origin));H->Select(nullptr);FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("NativeBobbinCombat.png")),true,false);Done(true,TEXT("visible 15 parts, old hit volume, actual click and chasing enemy damaged"));return true;}if(T>Deadline){UE_LOG(LogTemp,Display,TEXT("EBM_BOBBIN_DIAG current=%d hp=%d prev=%d moved=%.1f target=%d aggro=%d notice=%s"),H->Bands,Target->HP,OldHP,FVector::Dist2D(Target->GetActorLocation(),Origin),H->Target.Get()==Target.Get(),H->Aggro.Num(),*H->Notice);Done(false,TEXT("actual enemy chase/hit not observed"));return true;}Next=T+.10;return false;}
        return false;
    }
