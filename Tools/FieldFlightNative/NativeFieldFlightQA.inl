
    if(QAnew && Phase==1 && FParse::Param(FCommandLine::Get(),TEXT("EBMFieldFlightNative")))
    {
        static int Step=0,Index=0,OldCount=0,OldHP=0,Attempts=0,Hits=0,Misses=0,Specials=0;
        static int64 OldXP=0;static double Next=0., Deadline=0.;static float OldSpecial=0.f;
        static TWeakObjectPtr<AEBMNode> Node; static FVector At; static bool SawProp=false,SawLoop=false,ShotSpecial=false;
        auto* H=Hero.Get();auto* W=GetWorld();auto* Run=H?UEBMJourney::Find(*H):nullptr;
        auto Finish=[&](bool Good,const TCHAR* Why){if(H){H->Select(nullptr);H->CancelElasticPowers();}
            UE_LOG(LogTemp,Display,TEXT("EBM_FIELDFLIGHT_NATIVE pass=%d step=%d index=%d hits=%d misses=%d specials=%d prop=%d loop=%d why=%s"),Good,Step,Index,Hits,Misses,Specials,SawProp,SawLoop,Why);
            Phase=Good?2:3;FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Good](float){FPlatformMisc::RequestExitWithStatus(false,Good?0:149);return false;}),1.2f);};
        if(!H||!W||!Run||!Run->Writable()){Finish(false,TEXT("named run unavailable"));return true;}
        const double T=W->GetTimeSeconds();if(Real<When||T<Next)return false;
        auto* M=H->GetCharacterMovement();auto* Cap=H->GetCapsuleComponent();
        const EEBMKind Kinds[]={EEBMKind::Tree,EEBMKind::Rock,EEBMKind::Scrap};
        const TCHAR* Items[]={TEXT("Logs"),TEXT("Stone"),TEXT("Scrap metal")};
        const TCHAR* PropNames[]={TEXT("SM_WoodAxe"),TEXT("SM_RiverSieve"),TEXT("SM_LoopMagnet")};
        auto Place=[&](EEBMKind K,double Dist)->bool{
            TArray<AEBMNode*> List;
            for(TActorIterator<AEBMNode> It(W);It;++It)if(It->Kind==K&&!It->bDepleted&&It->HP>0)List.Add(*It);
            List.Sort([&](const AEBMNode& A,const AEBMNode& B){return FVector::DistSquared(A.GetActorLocation(),H->GetActorLocation())<FVector::DistSquared(B.GetActorLocation(),H->GetActorLocation());});
            FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMFieldFlightPlacement),false,H);
            for(auto* N:List){
                const FVector P=N->GetActorLocation();
                FCollisionQueryParams Ground=Q;Ground.AddIgnoredActor(N);for(double R: {Dist,Dist-25.,Dist-65.})for(int I=0;I<16;++I){const double A=I*PI/8.;const FVector Spot=P+FVector(R*FMath::Cos(A),R*FMath::Sin(A),0);
                    FHitResult Hit;if(!W->LineTraceSingleByChannel(Hit,Spot+FVector(0,0,350),Spot-FVector(0,0,450),ECC_Visibility,Ground)||!Hit.bBlockingHit||Hit.ImpactNormal.Z<.7)continue;
                    const FVector Pos=Hit.ImpactPoint+FVector(0,0,Cap->GetScaledCapsuleHalfHeight()+3.);
                    if(W->OverlapBlockingTestByChannel(Pos,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),Cap->GetScaledCapsuleHalfHeight()),Q))continue;
                    if(FMath::Abs(Pos.Z-P.Z)>160.)continue; FHitResult Sight;if(K==EEBMKind::Enemy ? (W->LineTraceSingleByChannel(Sight,Pos,P,ECC_Visibility,Q)&&Sight.GetActor()!=N) : W->LineTraceTestByChannel(Pos+FVector(0,0,42),P+FVector(0,0,64),ECC_Visibility,Ground))continue;
                    if(K==EEBMKind::Enemy&&!N->WithinHome(Pos))continue;
                    H->Select(nullptr);H->CancelElasticPowers();H->SetActorLocation(Pos,false,nullptr,ETeleportType::TeleportPhysics);M->StopMovementImmediately();M->SetMovementMode(MOVE_Walking);
                    const double Yaw=(P-Pos).GetSafeNormal2D().Rotation().Yaw;H->SetActorRotation(FRotator(0,Yaw,0));Local->SetControlRotation(FRotator(-12.,Yaw+35.,0));Node=N;At=P;UE_LOG(LogTemp,Display,TEXT("EBM_FIELDFLIGHT_SETUP node=%s hp=%d range=%.1f"),*N->Label,N->HP,FVector::Dist2D(Pos,P));return true;
                }
            }
            return false;
        };
        auto Skill=[&](){return Index==2?EEBMSkill::Salvaging:EEBMSkill::Gathering;};
        if(Step==0){
            if(Index>=3){Step=4;Next=T+.1;return false;}
            if(!Place(Kinds[Index],230.)){Finish(false,TEXT("no real working node with checked clearance"));return true;}
            // Disposable gear fixture; normal work transaction and scheduler are unchanged.
            H->bStarterAxe=true;
            if(!H->Inventory.Contains(TEXT("Basic axe")))H->AddItem(TEXT("Basic axe"),1);
            if(!H->Inventory.Contains(EBMWorkshop::Sieve))H->AddItem(EBMWorkshop::Sieve,1);
            if(!H->Inventory.Contains(EBMWorkshop::Magnet))H->AddItem(EBMWorkshop::Magnet,1);
            OldCount=H->Inventory.FindRef(Items[Index]);OldXP=H->XP[int32(Skill())];OldHP=Node->HP;SawProp=false;Step=1;Next=T+.3;return false;
        }
        if(Step==1){H->Select(Node.Get());Next=T+.18;Step=2;return false;}
        if(Step==2){
            TArray<UStaticMeshComponent*> Meshes;H->GetComponents<UStaticMeshComponent>(Meshes);
            for(auto* C:Meshes)if(C&&C->IsVisible()&&C->GetStaticMesh()&&C->GetStaticMesh()->GetPathName().Contains(PropNames[Index]))SawProp=true;
            auto* Work=H->FindComponentByClass<UEBMFieldHands>();
            UE_LOG(LogTemp,Display,TEXT("EBM_FIELD_NATIVE node=%s prop=%d ticking=%d item=%d xp=%lld hp=%d"),*Node->Label,SawProp,Work&&Work->IsComponentTickEnabled(),H->Inventory.FindRef(Items[Index])-OldCount,H->XP[int32(Skill())]-OldXP,Node->HP-OldHP);
            if(!Work||!Work->IsComponentTickEnabled()||H->Inventory.FindRef(Items[Index])<=OldCount||Node->HP!=OldHP-1||H->XP[int32(Skill())]<=OldXP){Finish(false,TEXT("work receipt not witnessed"));return true;}
            // Stop repeating work before any subsequent action, but keep the already-resolved gesture.
            H->Select(nullptr);
            Deadline=T+.50;Step=8;Next=T+.02;return false;
        }
        if(Step==8){
            TArray<UStaticMeshComponent*> Meshes;H->GetComponents<UStaticMeshComponent>(Meshes);
            for(auto* C:Meshes)if(C&&C->IsVisible()&&C->GetStaticMesh()&&C->GetStaticMesh()->GetPathName().Contains(PropNames[Index]))SawProp=true;
            if(SawProp||T>=Deadline){
                if(SawProp&&Index==0)FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("NativeFieldAxe.png")),true,false);
                Step=3;Next=T+1.05;
            }else Next=T+.02;
            return false;
        }
        if(Step==3){
            auto* Work=H->FindComponentByClass<UEBMFieldHands>();if(Work&&Work->IsComponentTickEnabled()){Finish(false,TEXT("work gesture did not end"));return true;}
            if(!SawProp){Finish(false,TEXT("prop pose not visible, requires native fitting"));return true;}
            ++Index;Step=0;Next=T+.15;return false;
        }
        if(Step==4){
            if(!Place(EEBMKind::Enemy,550.)){Finish(false,TEXT("no real enemy with clear sight"));return true;}
            Next=T+.5;Step=5;return false;
        }
        if(Step==5){
            if(!Node.IsValid()||Node->bDepleted||Node->HP<10){Step=4;Next=T+.15;return false;}
            H->NextCombatAt=0.;H->Special=100.;OldSpecial=H->Special;OldXP=H->XP[int32(EEBMSkill::Elasticity)];OldHP=Node->HP;
            ShotSpecial=(Attempts%2)==1;H->Select(Node.Get());H->Ping(ShotSpecial);H->Select(nullptr);
            SawLoop=false;++Attempts;Deadline=T+.50;Next=T+.045;Step=6;return false;
        }
        if(Step==6){
            TArray<USplineMeshComponent*> Meshes;H->GetComponents<USplineMeshComponent>(Meshes);int Visible=0;
            for(auto* C:Meshes)if(C&&C->IsVisible()&&C->GetStaticMesh()&&C->GetStaticMesh()->GetPathName().Contains(TEXT("LoopFlight/L01")))++Visible;
            SawLoop=SawLoop||Visible>=4;
            if(!SawLoop&&T<Deadline){Next=T+.025;return false;}
            const int Loss=OldHP-Node->HP;const int64 XPDelta=H->XP[int32(EEBMSkill::Elasticity)]-OldXP;
            if(Loss>0)++Hits;else ++Misses;if(ShotSpecial&&H->Special<OldSpecial-30.)++Specials;
            UE_LOG(LogTemp,Display,TEXT("EBM_LOOP_NATIVE special=%d loss=%d xp=%lld visible=%d energy=%.1f"),ShotSpecial,Loss,XPDelta,Visible,H->Special);
            if(!SawLoop||Loss<0||(Loss>0&&XPDelta<=0)||(Loss==0&&XPDelta!=0)|| (ShotSpecial&&H->Special>=OldSpecial-30.)){Finish(false,TEXT("actual accepted shot visual/transaction mismatch"));return true;}
            if(ShotSpecial&&Specials==1)FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("NativeLoopSpecial.png")),true,false);
            Next=T+.8;Step=7;return false;
        }
        if(Step==7){
            auto* F=H->FindComponentByClass<UEBMLoopFlight>();if(F&&F->IsComponentTickEnabled()){Finish(false,TEXT("loop did not clear"));return true;}
            if(Hits>0&&Misses>0&&Specials>0){Finish(true,TEXT("actual three tool poses, normal and special shot, hit and miss"));return true;}
            if(Attempts>=12){Finish(false,TEXT("not all combat outcomes sampled"));return true;}
            Step=4;Next=T+.1;return false;
        }
        return false;
    }
