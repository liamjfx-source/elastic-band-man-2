    if((QAnew||QAreload) && Phase==1 && FParse::Param(FCommandLine::Get(),TEXT("EBMH01ShopNative")))
    {
        static int Test=0,At=0,Initial=0,Price=0,OriginalQty=0; static double Next=0.,Started=Real;
        static FString Product;
        static const FName Stops[]={TEXT("works"),TEXT("market"),TEXT("clinic"),TEXT("exchange"),TEXT("harbour"),TEXT("crown")};
        auto* H=Hero.Get(); auto* W=GetWorld(); auto* PC=Local.Get();
        auto* Run=H?UEBMJourney::Find(*H):nullptr;
        auto* Post=H?H->FindComponentByClass<UEBMKitePost>():nullptr;
        auto Finish=[&](bool Good,const TCHAR* Why)
        {
            UE_LOG(LogTemp,Display,TEXT("H01 SHOP NATIVE success=%d test=%d shop=%d reason=%s wallet=%d parcel=%lld stamps=%lld"),Good,Test,At,Why,H?H->Money:-1,Run?Run->Get(TEXT("kitepost"),TEXT("parcel")):-1LL,Run?Run->Get(TEXT("kitepost"),TEXT("stamps")):-1LL);
            Phase=Good?2:3;
            FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Good](float){FPlatformMisc::RequestExitWithStatus(false,Good?0:174);return false;}),1.6f);
        };
        if(!H||!W||!PC||!Run||!Run->Writable()||!Active.Readable()||!Post){Finish(false,TEXT("shop adoption or named adventure unavailable"));return true;}
        if(Real-Started>180.){Finish(false,TEXT("native shop acceptance timeout"));return true;}
        if(Real<When||Real<Next)return false;
        auto Key=[&](const FKey& K,bool Down,bool Pad=false){PC->InputKey(FInputKeyParams(K,Down?IE_Pressed:IE_Released,Down?1.:0.,Pad));};
        auto Shot=[&](const TCHAR* N){FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),N),true,false);};
        auto Ground=[&](FVector P,FVector Target)
        {
            auto* Move=H->GetCharacterMovement();auto* Cap=H->GetCapsuleComponent();
            FCollisionQueryParams Q(SCENE_QUERY_STAT(H01ShopNative),false,H); FHitResult Floor;
            if(!W->LineTraceSingleByChannel(Floor,P+FVector(0,0,150),P-FVector(0,0,150),ECC_Pawn,Q)||!Move->IsWalkable(Floor))return false;
            FVector Centre=Floor.ImpactPoint+FVector(0,0,Cap->GetScaledCapsuleHalfHeight()+3.);
            if(W->OverlapBlockingTestByChannel(Centre,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),Cap->GetScaledCapsuleHalfHeight()),Q))return false;
            H->SetActorLocation(Centre,false,nullptr,ETeleportType::TeleportPhysics);Move->StopMovementImmediately();Move->SetMovementMode(MOVE_Walking);
            PC->SetControlRotation(FRotator(-8.,(Target-Centre).Rotation().Yaw,0.));return true;
        };
        auto Desk=[&](int I)
        {
            FTransform Door,DeskFrame;if(!Post->Address(I,Door,DeskFrame))return false;
            return Ground(DeskFrame.TransformPosition(FVector(-144.,0.,-103.55)),DeskFrame.GetLocation());
        };
        auto Stand=[&](int I)
        {
            FTransform S;FString N;bool Close=false;if(!UEBMSkyTaxiService::Signal(*H,Stops[I],S,N,Close))return false;
            return Ground(S.TransformPosition(FVector(0,383,-151)),S.GetLocation());
        };
        auto Pick=[&](const TCHAR* Id)
        {
            if(Page!=EPage::Stories)return false;
            const uint32 Lessons=Guide?Guide->View.Book.Earned:Settings.TutorialMilestones;
            const auto& View=Story.Display(*H,Lessons);
            for(int I=0;I<View.Choices.Num();++I)
                if(View.Choices[I].Id==Id){Handle(EAction::StoryPick,I);return true;}
            return false;
        };
        auto ViewCorrect=[&](int I)
        {
            if(Page!=EPage::Stories)return false;
            const uint32 Lessons=Guide?Guide->View.Book.Earned:Settings.TutorialMilestones;
            return Story.Display(*H,Lessons).Heading.StartsWith(EBMPost::Sites[I].Name);
        };
        static const auto Parcel=TEXT("parcel"),Stamps=TEXT("stamps"),Domain=TEXT("kitepost");
        if(QAreload)
        {
            FString Why;
            const auto* Stock=EBMWorkshop::Product(TEXT("fabric"));
            // QA starts at �20, one fabric purchase, �2 air and �7 reward.
            const bool Good=Stock&&H->Money==25-Stock->Buy&&H->Inventory.FindRef(Stock->Name)>=1&&Run->Get(Domain,Parcel)==0&&Run->Get(Domain,Stamps)==2&&EBMProfiles::AtRest(*H,true,Why);
            Finish(Good,TEXT("combined parcel, inventory, wallet and stamp cold reload"));return true;
        }
        if(Test==0)
        {
            FTransform D,S;if(!Post->Address(0,D,S)){Next=Real+.3;return false;}
            int ClockCount=0;for(TActorIterator<AEBMDayNightCycle> I(W);I;++I){I->SetHour(15.);I->FreezeClock(true);++ClockCount;}
            if(ClockCount!=1){Finish(false,TEXT("real game clock unavailable"));return true;}
            EBMJourney::FChange Change(*H);const int32 Need=20-H->Money;
            if((Need>0&&!Change.Pay(Need))||(Need<0&&!Change.Spend(-Need))||!Change.Commit()){Finish(false,TEXT("QA wallet setup"));return true;}
            Initial=H->Money;Test=1;
            FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak=TWeakObjectPtr<UEBMStartMenu>(this)](float){if(auto* M=Weak.Get()){if(M->Page!=EPage::Playing)M->Step();return true;}return false;}),.1f);
        }
        if(Test==1){if(!Desk(At)){Finish(false,TEXT("counter floor invalid"));return true;}Test=2;Next=Real+1.1;return false;}
        if(Test==2)
        {
            if(!Post->AtDesk(At)){Finish(false,TEXT("desk admission or visibility blocked"));return true;}
            const bool Pad=At%2!=0;Key(Pad?EKeys::Gamepad_FaceButton_Top:EKeys::F,true,Pad);Test=3;Next=Real+.3;return false;
        }
        if(Test==3)
        {
            const bool Pad=At%2!=0;Key(Pad?EKeys::Gamepad_FaceButton_Top:EKeys::F,false,Pad);
            if(!ViewCorrect(At)){const uint32 L=Guide?Guide->View.Book.Earned:Settings.TutorialMilestones;UE_LOG(LogTemp,Error,TEXT("H01 SHOP INPUT page=%d focus=%d paused=%d desk=%d moveIgnored=%d lookIgnored=%d heading=%s"),int32(Page),W->GetGameViewport()&&W->GetGameViewport()->Viewport&&W->GetGameViewport()->Viewport->HasFocus(),W->IsPaused(),Post->AtDesk(At),PC->IsMoveInputIgnored(),PC->IsLookInputIgnored(),*Story.Display(*H,L).Heading);Finish(false,TEXT("real F/Y failed to open correct counter"));return true;}
            UE_LOG(LogTemp,Display,TEXT("H01 SHOP NATIVE counter=%s F_or_Y=%d"),EBMPost::Sites[At].Number,Pad);
            if(At==1)Shot(TEXT("H01FoldAndFlyCounter.png"));
            Handle(EAction::Resume);++At;Test=At<6?1:4;Next=Real+.6;return false;
        }
        if(Test==4){At=1;if(!Desk(At)){Finish(false,TEXT("Fold and Fly floor"));return true;}Test=5;Next=Real+1.3;return false;}
        if(Test==5){if(!Post->AtDesk(1)){Finish(false,TEXT("Fold and Fly desk"));return true;}Shot(TEXT("H01FoldAndFlyInterior.png"));Key(EKeys::F,true);Test=6;Next=Real+.25;return false;}
        if(Test==6)
        {
            Key(EKeys::F,false);const auto* Item=EBMWorkshop::Product(TEXT("fabric"));
            if(!ViewCorrect(1)||!Item||Item->Buy<=0){Finish(false,TEXT("open maker stock"));return true;}
            Price=Item->Buy;Product=Item->Name;OriginalQty=H->Inventory.FindRef(Product);
            if(!Pick(TEXT("buy"))||H->Money!=Initial||!Pick(TEXT("@yes"))||H->Money!=Initial-Price||H->Inventory.FindRef(Product)!=OriginalQty+1){Finish(false,TEXT("single confirmed purchase"));return true;}
            if(!Pick(TEXT("take"))||Run->Get(Domain,Parcel)!=2||Run->Get(Domain,Stamps)!=0){Finish(false,TEXT("Paper Wings parcel acquisition"));return true;}
            Shot(TEXT("H01PaperWingsJob.png"));Handle(EAction::Resume);Test=7;Next=Real+.8;return false;
        }
        if(Test==7){if(!Stand(1)){Finish(false,TEXT("Rain Market stand"));return true;}Test=8;Next=Real+.8;return false;}
        if(Test==8){Key(EKeys::F,true);Test=9;Next=Real+.2;return false;}
        if(Test==9){Key(EKeys::F,false);if(!UEBMSkyTaxiService::Busy(*PC)){Finish(false,TEXT("actual taxi chooser"));return true;}Test=10;Next=Real+.7;return false;}
        if(Test==10){Key(EKeys::Enter,true);Test=11;Next=Real+.25;return false;}
        if(Test==11){Key(EKeys::Enter,false);if(!H->GetAttachParentActor()||Run->Get(Domain,Parcel)!=2){Finish(false,TEXT("parcel aboard taxi"));return true;}Test=12;Next=Real+5.;return false;}
        if(Test==12)
        {
            if(UEBMSkyTaxiService::Busy(*PC)){Next=Real+.6;return false;}
            FTransform S;FString N;bool Close=false;
            if(!UEBMSkyTaxiService::Signal(*H,Stops[2],S,N,Close)||!Close||Run->Get(Domain,Parcel)!=2||H->Money!=Initial-Price-2||PC->GetPawn()!=H||H->IsHidden()||H->GetAttachParentActor()){Finish(false,TEXT("arrival with same parcel and �2 fare"));return true;}
            Shot(TEXT("H01PaperWingsTaxiArrival.png"));Test=13;Next=Real+.4;return false;
        }
        if(Test==13){At=2;if(!Desk(At)){Finish(false,TEXT("Small Print grounded desk"));return true;}Test=14;Next=Real+1.1;return false;}
        if(Test==14){if(!Post->AtDesk(At)){Finish(false,TEXT("Small Print desk"));return true;}Key(EKeys::F,true);Test=15;Next=Real+.3;return false;}
        if(Test==15)
        {
            Key(EKeys::F,false);
            if(!ViewCorrect(2)||!Pick(TEXT("drop"))||Run->Get(Domain,Parcel)!=0||Run->Get(Domain,Stamps)!=2||H->Money!=Initial-Price+5||H->Inventory.FindRef(Product)!=OriginalQty+1){Finish(false,TEXT("after-hours postal slot, single �7 credit or stamp"));return true;}
            Shot(TEXT("H01PaperWingsDelivered.png"));Test=16;Next=Real+.9;return false;
        }
        if(Test==16){Handle(EAction::Resume);Test=17;Next=Real+.6;return false;}
        if(Test==17){Handle(EAction::Pause);FString Why;Finish(Page==EPage::Pause&&SaveActive(Why),TEXT("six real counters, retail purchase, normal Skylark delivery and save"));return true;}
        return false;
    }


