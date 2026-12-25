    if((QAnew||QAreload) && Phase==1 && FParse::Param(FCommandLine::Get(),TEXT("EBMDevWalletNative")))
    {
        static int32 Stage=0; static double Next=0.;
        auto* H=Hero.Get(); auto* PC=Local.Get();
        auto Finish=[&](bool Good,const TCHAR* Why){UE_LOG(LogTemp,Display,TEXT("H01 DEV WALLET success=%d stage=%d wallet=%d why=%s"),Good,Stage,H?H->Money:-1,Why);Phase=Good?2:3;FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Good](float){FPlatformMisc::RequestExitWithStatus(false,Good?0:176);return false;}),1.6f);};
        if(!H||!PC||!Active.Writable()){Finish(false,TEXT("named adventure missing"));return true;}
        if(Real<When||Real<Next)return false;
        if(QAreload){Finish(!EBMDevWalletEnabled()&&H->Money==9998,TEXT("cold reload without wallet switch, exact persisted balance"));return true;}
        if(Stage==0){if(!EBMDevWalletEnabled()||H->Money!=10000){Finish(false,TEXT("starter credit not granted"));return true;} EBMJourney::FChange Fare(*H);if(!Fare.Spend(2)||!Fare.Commit()||H->Money!=9998){Finish(false,TEXT("credit not spendable"));return true;} PC->InputKey(FInputKeyParams(EKeys::F12,IE_Pressed,1.,false));Stage=1;Next=Real+.3;return false;}
        if(Stage==1){PC->InputKey(FInputKeyParams(EKeys::F12,IE_Released,0.,false));if(H->Money!=10000){Finish(false,TEXT("F12 failed"));return true;} EBMJourney::FChange Fare(*H);if(!Fare.Spend(2)||!Fare.Commit()){Finish(false,TEXT("spending after refill"));return true;} Handle(EAction::Pause);FString Why;Finish(Page==EPage::Pause&&SaveActive(Why),TEXT("developer credit, explicit refill, spend and save"));return true;}
    }
