
        const bool ReserveQA=FParse::Param(FCommandLine::Get(),TEXT("EBMNativeBackupReserve"));
        const bool CopyQA=FParse::Param(FCommandLine::Get(),TEXT("EBMNativeBackupCopy"));
        const bool ReloadQA=FParse::Param(FCommandLine::Get(),TEXT("EBMNativeBackupReload"));
        const bool OccupiedQA=FParse::Param(FCommandLine::Get(),TEXT("EBMNativeBackupOccupied"));
        if ((ReserveQA||CopyQA||ReloadQA||OccupiedQA)&&Page==EPage::Title)
        {
            auto Finish=[this](bool Ok,const TCHAR* Stage)
            {
                UE_LOG(LogTemp,Display,TEXT("EBM_BACKUP_NATIVE pass=%d stage=%s page=%d"),Ok?1:0,Stage,int32(Page));
                FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Ok](float){FPlatformMisc::RequestExitWithStatus(false,Ok?0:151);return false;}),1.25f);
            };
            Handle(EAction::Slots);
            if(ReserveQA){
                const auto C=Cards[0];
                Handle(EAction::Slot,0);
                const bool Ok=C.bNeedsBook&&!C.Empty()&&!C.Readable()&&!C.Writable()&&Page==EPage::Slots&&FirstFree()==1;
                UE_LOG(LogTemp,Display,TEXT("EBM_BACKUP_RESERVED needs_book=%d empty=%d writable=%d next=%d message=%s"),C.bNeedsBook,C.Empty(),C.Writable(),FirstFree(),*Message);
                FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("NativeBackupReserved.png")),true,false);
                Finish(Ok,TEXT("reserve existing Adventure Book without journey flag"));return true;
            }
            if(OccupiedQA){
                const auto Original=Cards[0];const auto Occupied=Cards[1];
                if(!EBMProfiles::CanKeepBackup(Original)||!Occupied.Readable()||!Cards[2].Empty()){Finish(false,TEXT("occupied fixture not ready"));return true;}
                Handle(EAction::ReviewBackup,0);if(Page!=EPage::KeepCopy){Finish(false,TEXT("review missing"));return true;}
                TWeakObjectPtr<UEBMStartMenu> Self(this);
                FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self,Original,Occupied](float){
                    auto* M=Self.Get();if(!M)return false;if(FPlatformTime::Seconds()<M->BackupReadyAt+.08)return true;
                    M->Handle(EAction::CopyBackup,1);const bool Refused=M->Page==EPage::KeepCopy&&EBMProfiles::Inspect(1).SameRevision(Occupied)&&EBMProfiles::Inspect(0).SameRevision(Original)&&EBMProfiles::Inspect(2).Empty();
                    M->Handle(EAction::Back);FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("NativeBackupListFixed.png")),true,false);
                    UE_LOG(LogTemp,Display,TEXT("EBM_BACKUP_NATIVE pass=%d stage=occupied_destination_refused"),Refused?1:0);
                    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Refused](float){FPlatformMisc::RequestExitWithStatus(false,Refused?0:154);return false;}),1.25f);return false;
                }),.1f);return true;
            }
            if(CopyQA){
                const auto Original=Cards[0]; const bool Ready=EBMProfiles::CanKeepBackup(Original)&&Cards[1].Empty()&&Cards[1].Writable();
                if(!Ready){Finish(false,TEXT("fixture not a recoverable pair"));return true;}
                Handle(EAction::ReviewBackup,0);
                const bool Review=Page==EPage::KeepCopy;
                Handle(EAction::CopyBackup,1);
                const bool Early=Page==EPage::KeepCopy&&EBMProfiles::Inspect(1).Empty();
                Handle(EAction::Back);const bool Cancel=Page==EPage::Slots&&EBMProfiles::Inspect(1).Empty();
                Handle(EAction::ReviewBackup,0);
                if(!Review||!Early||!Cancel||Page!=EPage::KeepCopy){Finish(false,TEXT("cancel or debounce"));return true;}
                TWeakObjectPtr<UEBMStartMenu> Self(this);
                FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self,Original](float){
                    auto* M=Self.Get();if(!M)return false;
                    if(FPlatformTime::Seconds()<M->BackupReadyAt+.08)return true;
                    M->Handle(EAction::CopyBackup,1);
                    const auto& New=M->Cards[1];const auto& Source=M->Cards[0];
                    const bool Ok=M->Page==EPage::Slots&&New.Writable()&&New.Readable()&&New.Sequence==1&&
                        New.AdventureId!=Original.AdventureId&&New.Pounds==Original.Pounds&&New.Colour==Original.Colour&&
                        New.DisplayName==Original.DisplayName&&Source.SameRevision(Original)&&EBMProfiles::CanKeepBackup(Source);
                    UE_LOG(LogTemp,Display,TEXT("EBM_BACKUP_NATIVE pass=%d stage=copy sequence=%lld money=%d colour=%d original=%d msg=%s"),Ok?1:0,New.Sequence,New.Pounds,New.Colour,Source.SameRevision(Original),*M->Message);
                    FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("NativeBackupCopied.png")),true,false);
                    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Ok](float){FPlatformMisc::RequestExitWithStatus(false,Ok?0:152);return false;}),1.25f);
                    return false;
                }),.1f);return true;
            }
            if(ReloadQA){
                Handle(EAction::Slot,1);
                if(Page!=EPage::Playing){Finish(false,TEXT("open copied slot"));return true;}
                TWeakObjectPtr<UEBMStartMenu> Self(this);
                FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self](float){
                    auto* M=Self.Get();if(!M)return false;
                    auto* H=M->Hero.Get();auto* Run=H?UEBMJourney::Find(*H):nullptr;
                    bool Ok=H&&Run&&Run->Writable()&&M->Active.Number==1&&M->Active.Sequence==1&&H->Money==10&&
                        Run->Get(TEXT("festival"),TEXT("won"))==4&&Run->Get(TEXT("festival"),TEXT("show"))==3&&Run->Get(TEXT("festival"),TEXT("fir"))==7;
                    FString Why;if(Ok){M->Handle(EAction::Pause);Ok=M->Page==EPage::Pause&&M->SaveActive(Why)&&M->Active.Sequence==2&&H->Money==10;}
                    UE_LOG(LogTemp,Display,TEXT("EBM_BACKUP_NATIVE pass=%d stage=cold_copy money=%d seq=%lld reward=%lld msg=%s"),Ok?1:0,H?H->Money:-1,M->Active.Sequence,Run?Run->Get(TEXT("festival"),TEXT("won")):-1,*Why);
                    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Ok](float){FPlatformMisc::RequestExitWithStatus(false,Ok?0:153);return false;}),1.f);
                    return false;
                }),1.5f);return true;
            }
        }
