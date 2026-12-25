// Editor-development acceptance only. Called after the F2 door and walking QA.
// Uses the live world clock and the existing single beam owner, no new lights.
static void MeridianMarqueePhotos(UWorld& World,APlayerController* PC)
{
    if(!IsValid(PC)||!World.GetPackage()->GetName().EndsWith(TEXT("_P02_S1_E1"))){FPlatformMisc::RequestExitWithStatus(false,121);return;}
    int32 Signs=0,Noncolliding=0,Roads=0,Cycles=0;
    AEBMDayNightCycle* Clock=nullptr; AEBMMeridianLighting* Lighting=nullptr;
    for(TActorIterator<AActor> It(&World);It;++It)
    {
        auto* Actor=*It;
        if(Actor->ActorHasTag(TEXT("EBM_MARQUEE")))
        {
            ++Signs;auto* Part=Actor->FindComponentByClass<UStaticMeshComponent>();
            Noncolliding+=Part&&!Actor->GetActorEnableCollision()&&Part->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
        }
        if(auto* M=Actor->FindComponentByClass<UStaticMeshComponent>())
        {
            auto* Mat=M->GetMaterial(0);
            if(Mat&&Actor->ActorHasTag(TEXT("EBM_MERIDIAN_ROAD"))) Roads+=Mat->GetName()==TEXT("M_MeridianSmartAsphalt");
            if(Mat&&Actor->ActorHasTag(TEXT("EBM_MERIDIAN_CYCLE"))) Cycles+=Mat->GetName()==TEXT("M_MeridianCycleAsphalt");
        }
        if(auto* C=Cast<AEBMDayNightCycle>(Actor);C&&C->IsActorTickEnabled()) Clock=C;
        if(auto* L=Cast<AEBMMeridianLighting>(Actor)) Lighting=L;
    }
    UE_LOG(LogTemp,Display,TEXT("EBM_MARQUEE_GAME groups=%d noncolliding=%d roads=%d cycles=%d clock=%d lamps=%d"),
      Signs,Noncolliding,Roads,Cycles,Clock!=nullptr,Lighting?Lighting->MountsCm.Num():0);
    if(Signs!=23||Noncolliding!=23||Roads!=24||Cycles!=1||!Clock||!Lighting||Lighting->MountsCm.Num()!=8082)
    {FPlatformMisc::RequestExitWithStatus(false,122);return;}
    struct FShot{const TCHAR* Name;FVector Eye,Look;};
    auto Point=[](double X,double Y,double Z){return FVector(135600.+Y*100.,-27800.-X*100.,Z*100.);};
    auto Shots=MakeShared<TArray<FShot>>();
    const FShot Proposed[]={
      {TEXT("FoldAndFly"),Point(646.17,443.12,0),Point(671.57,459.61,3.4)},
      {TEXT("MeridianWay"),Point(11.91,7.2,0),Point(31.98,-14.34,3.4)},
      {TEXT("PearlRing"),Point(1860.17,19.14,0),Point(1838.38,24.58,3.4)}};
    FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMMarqueePhotos),true,PC->GetPawn());
    for(auto Row:Proposed)
    {
        FHitResult Ground;
        if(!World.LineTraceSingleByProfile(Ground,Row.Eye+FVector(0,0,550.),Row.Eye-FVector(0,0,400.),TEXT("Pawn"),Query)||Ground.bStartPenetrating||Ground.ImpactNormal.Z<.75)
        {UE_LOG(LogTemp,Error,TEXT("EBM_MARQUEE_VIEW_NO_GROUND %s"),Row.Name);continue;}
        Row.Eye.Z=Ground.ImpactPoint.Z+165.;
        Row.Look.Z+=Ground.ImpactPoint.Z;
        Shots->Add(Row);
        UE_LOG(LogTemp,Display,TEXT("EBM_MARQUEE_VIEW %s floor=%s eye=%s"),Row.Name,*GetNameSafe(Ground.GetActor()),*Row.Eye.ToString());
    }
    if(Shots->Num()!=UE_ARRAY_COUNT(Proposed)){FPlatformMisc::RequestExitWithStatus(false,123);return;}
    auto* Cam=World.SpawnActor<ACameraActor>((*Shots)[0].Eye,((*Shots)[0].Look-(*Shots)[0].Eye).Rotation());
    if(!Cam){FPlatformMisc::RequestExitWithStatus(false,124);return;}
    auto* CC=Cam->GetCameraComponent();CC->SetFieldOfView(76.f);
    // Preserve the normal player camera's post process and the global lighting.
    if(PC->PlayerCameraManager)
    {
        const auto POV=PC->PlayerCameraManager->GetCameraCacheView();
        CC->PostProcessSettings=POV.PostProcessSettings;
        CC->PostProcessBlendWeight=POV.PostProcessBlendWeight;
    }
    PC->SetViewTarget(Cam);PC->bShowMouseCursor=false;
    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
    Clock->FreezeClock(true);Clock->SetHour(12.);
    struct FPass{FTimerHandle Timer;int32 Phase=0;int32 NightStreet=0;double Start=0.;};
    auto State=MakeShared<FPass>();State->Start=World.GetTimeSeconds();
    // Six matching shots, same position and exposure, with the actual clock.
    World.GetTimerManager().SetTimer(State->Timer,FTimerDelegate::CreateLambda([&World,PC,Cam,Clock,Lighting,State,Shots]()
    {
        if(!IsValid(PC)||!IsValid(Cam)||!IsValid(Clock)||!IsValid(Lighting))
        {World.GetTimerManager().ClearTimer(State->Timer);FPlatformMisc::RequestExitWithStatus(false,125);return;}
        const int32 I=State->Phase/2;
        const bool Night=(State->Phase%2)==1;
        // Apply precisely the existing outdoor camera exposure used by the live world.
        FMinimalViewInfo Outdoor; EBMZermattExposure::ApplyMeridianOutdoor(&World,Outdoor);
        Cam->GetCameraComponent()->PostProcessSettings=Outdoor.PostProcessSettings;
        Cam->GetCameraComponent()->PostProcessBlendWeight=Outdoor.PostProcessBlendWeight;
        UE_LOG(LogTemp,Display,TEXT("EBM_MARQUEE_OUTDOOR_EXPOSURE %.2f weight=%.2f"),Outdoor.PostProcessSettings.AutoExposureBias,Outdoor.PostProcessBlendWeight);
        TArray<USpotLightComponent*> Beams;Lighting->GetComponents<USpotLightComponent>(Beams);
        int32 Live=0,Street=0;double Intensity=0.;
        for(auto* Beam:Beams)
        {
            if(!Beam||!Beam->IsVisible()||Beam->Intensity<=0.f)continue;
            ++Live;
            const FVector Mount=Beam->GetRelativeLocation();
            for(int32 M=0;M<Lighting->MountsCm.Num();++M)
                if(Lighting->MountsCm[M].Equals(Mount,.2)&&Lighting->Channels[M].A==0.f)
                {++Street;Intensity+=Beam->Intensity;break;}
        }
        if(Night)State->NightStreet+=Street;
        UE_LOG(LogTemp,Display,TEXT("EBM_MARQUEE_SHOT %s %s hour=%.2f beams=%d street=%d lumens=%.1f"),
               (*Shots)[I].Name,Night?TEXT("Night"):TEXT("Day"),Clock->GetHour(),Live,Street,Intensity);
        const FString Name=FString::Printf(TEXT("MeridianE1_%s_%s.png"),(*Shots)[I].Name,Night?TEXT("Night"):TEXT("Day"));
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),Name),false,false);
        ++State->Phase;
        if(State->Phase>=Shots->Num()*2)
        {
            World.GetTimerManager().ClearTimer(State->Timer);
            UE_LOG(LogTemp,Display,TEXT("EBM_MARQUEE_PHOTOS count=%d total_active_street_beams=%d"),State->Phase,State->NightStreet);
            FTimerHandle Exit;const int32 Status=State->NightStreet>0?0:126;
            World.GetTimerManager().SetTimer(Exit,FTimerDelegate::CreateLambda([Status](){FPlatformMisc::RequestExitWithStatus(false,Status);}),3.f,false);
            return;
        }
        // Delay camera/clock change so the current frame screenshot captures before transition.
        FTimerHandle Move;World.GetTimerManager().SetTimer(Move,FTimerDelegate::CreateLambda([PC,Cam,Clock,State,Shots]()
        {
            const auto& Next=(*Shots)[State->Phase/2];
            Cam->SetActorLocationAndRotation(Next.Eye,(Next.Look-Next.Eye).Rotation());
            PC->SetViewTarget(Cam);Clock->SetHour(State->Phase%2?22.:12.);
        }),1.5f,false);
    }),8.f,true);
}
