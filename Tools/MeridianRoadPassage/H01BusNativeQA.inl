    if((QAnew||QAreload) && Phase==1 && FParse::Param(FCommandLine::Get(),TEXT("EBMH01BusNative")))
    {
        static int32 Test=0,InitialCash=0,Presses=0;
        static double Next=0.,Started=Real;
        static FVector InitialFoot;
        static const FName Stops[]={TEXT("works"),TEXT("market"),TEXT("clinic"),TEXT("exchange"),TEXT("harbour"),TEXT("crown")};
        auto* H=Hero.Get(); auto* W=GetWorld(); auto* PC=Local.Get();
        auto* Run=H?UEBMJourney::Find(*H):nullptr;
        auto Finish=[&](bool Good,const TCHAR* Why)
        {
            UE_LOG(LogTemp,Display,TEXT("H01 BUS NATIVE success=%d step=%d why=%s balance=%d presses=%d"),Good,Test,Why,H?H->Money:-1,Presses);
            Phase=Good?2:3;
            FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Good](float){FPlatformMisc::RequestExitWithStatus(false,Good?0:171);return false;}),1.6f);
        };
        if(!H||!W||!PC||!Run||!Run->Writable()||!Active.Readable()){Finish(false,TEXT("named adventure unavailable"));return true;}
        if(Real-Started>400.){Finish(false,TEXT("native witness timeout"));return true;}
        if(Real<When||Real<Next)return false;
        auto Key=[&](const FKey& K,bool Down){PC->InputKey(FInputKeyParams(K,Down?IE_Pressed:IE_Released,Down?1.:0.,false));};
        auto Beside=[&](int I,FTransform& Stand){FString Name;bool Close=false;return UEBMSkyTaxiService::Signal(*H,Stops[I],Stand,Name,Close)&&Close;};
        auto Setup=[&](int I)
        {
            FTransform Stand; FString Label;bool Close=false;
            if(!UEBMSkyTaxiService::Signal(*H,Stops[I],Stand,Label,Close))return false;
            auto* Move=H->GetCharacterMovement();auto* Cap=H->GetCapsuleComponent();
            FVector P=Stand.TransformPosition(FVector(0,383,-151));
            FCollisionQueryParams Q(SCENE_QUERY_STAT(H01PassengerNative),false,H);
            FHitResult Floor;
            if(!W->LineTraceSingleByChannel(Floor,P+FVector(0,0,150),P-FVector(0,0,150),ECC_Pawn,Q)||!Move->IsWalkable(Floor))return false;
            FVector Centre=Floor.ImpactPoint+FVector(0,0,Cap->GetScaledCapsuleHalfHeight()+3.);
            if(W->OverlapBlockingTestByChannel(Centre,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),Cap->GetScaledCapsuleHalfHeight()),Q))return false;
            H->SetActorLocation(Centre,false,nullptr,ETeleportType::TeleportPhysics);
            Move->StopMovementImmediately();Move->SetMovementMode(MOVE_Walking);
            PC->SetControlRotation(FRotator(-18.,(Stand.GetLocation()-Centre).Rotation().Yaw,0.));
            return true;
        };
        auto Restored=[&](int I,int Cash)
        {
            FTransform Stand;return Beside(I,Stand)&&H->Money==Cash&&PC->GetPawn()==H&&PC->GetViewTarget()==H&&
                !H->IsHidden()&&!H->GetAttachParentActor()&&H->GetActorEnableCollision()&&H->IsActorTickEnabled()&&
                !PC->IsMoveInputIgnored()&&!PC->IsLookInputIgnored();
        };
        auto Shot=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),Name),true,false);};
        if(!UEBMSkyTaxiService::Running(*PC))
        {
            if(Real-Started>15.){Finish(false,TEXT("H01 admission did not open"));return true;}
            return false;
        }

        if(QAreload)
        {
            FString Why; const bool Good=H->Money==16 && EBMProfiles::AtRest(*H,true,Why) && PC->GetPawn()==H && PC->GetViewTarget()==H && !H->IsHidden() && !H->GetAttachParentActor() && H->GetActorEnableCollision() && H->IsActorTickEnabled() && !PC->IsMoveInputIgnored() && !PC->IsLookInputIgnored();
            Finish(Good,TEXT("bus and air wallet cold reload"));return true;
        }
        static int32 Trip=0;
        static const int From[]={3,4,5,5},To[]={4,5,5,0},CashAfter[]={19,18,18,16};
        static FVector CabStart;
        if(Test==0)
        {
            EBMJourney::FChange Cash(*H); const int32 Need=20-H->Money;
            if((Need>0&&!Cash.Pay(Need))||(Need<0&&!Cash.Spend(-Need))||!Cash.Commit()||H->Money!=20||!Setup(3)){Finish(false,TEXT("QA setup"));return true;}
            Test=1;Next=Real+.7;return false;
        }
        if(Test==1){Key(EKeys::F,true);++Presses;Test=2;Next=Real+.2;return false;}
        if(Test==2){Key(EKeys::F,false);if(!UEBMSkyTaxiService::Busy(*PC)){Finish(false,TEXT("real F chooser"));return true;}Test=Trip==3?5:3;Next=Real+.6;return false;}
        if(Test==3){Key(EKeys::Tab,true);++Presses;Test=4;Next=Real+.2;return false;}
        if(Test==4){Key(EKeys::Tab,false);if(Trip==0)Shot(TEXT("H01MoonbusChooser.png"));Test=5;Next=Real+.7;return false;}
        if(Test==5){Key(EKeys::Enter,true);++Presses;Test=6;Next=Real+.25;return false;}
        if(Test==6){Key(EKeys::Enter,false);
            if(!H->GetAttachParentActor()||!H->IsHidden()||H->GetActorEnableCollision()||H->Money!=(Trip==0?20:CashAfter[Trip-1])){Finish(false,TEXT("boarding or early fare"));return true;}
            CabStart=H->GetActorLocation();Test=7;Next=Real+5.;return false;}
        if(Test==7)
        {
            if(!H->GetAttachParentActor()||(Trip==3?FVector::Dist(H->GetActorLocation(),CabStart):FVector::Dist2D(H->GetActorLocation(),CabStart))<20.){Finish(false,TEXT("no moving passenger"));return true;}
            if(Trip==0)Shot(TEXT("H01MoonbusDriving.png"));
            if(Trip==1){Key(EKeys::SpaceBar,true);++Presses;}
            if(Trip==2){Key(EKeys::BackSpace,true);++Presses;}
            Test=8;Next=Real+.2;return false;
        }
        if(Test==8){if(Trip==1)Key(EKeys::SpaceBar,false);if(Trip==2)Key(EKeys::BackSpace,false);Test=9;Next=Real+.6;return false;}
        if(Test==9)
        {
            if(UEBMSkyTaxiService::Busy(*PC)){Next=Real+.8;return false;}
            if(!Restored(To[Trip],CashAfter[Trip])){Finish(false,TEXT("wrong destination, ground or fare"));return true;}
            UE_LOG(LogTemp,Display,TEXT("H01 BUS NATIVE trip=%d from=%d to=%d balance=%d"),Trip,From[Trip],To[Trip],H->Money);
            if(Trip==0)Shot(TEXT("H01MoonbusArrival.png"));
            ++Trip;Test=Trip==4?10:1;Next=Real+.85;return false;
        }
        if(Test==10){Handle(EAction::Pause);FString Why;const bool Good=Page==EPage::Pause&&SaveActive(Why);UE_LOG(LogTemp,Display,TEXT("H01 BUS NATIVE save=%d %s"),Good,*Why);Finish(Good,TEXT("normal bus, skip, free return, air regression and save"));return true;}
        return false;
    }

