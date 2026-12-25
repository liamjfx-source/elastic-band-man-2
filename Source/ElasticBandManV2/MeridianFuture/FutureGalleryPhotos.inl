
// After the actual interior entry, capture city-wide and garden perspectives
// using the native loaded level. This is an opt-in test camera only.
static void MeridianFutureGalleryPhotos(UWorld& World,APlayerController* PC)
{
    if(!IsValid(PC))return;
    auto Point=[](double X,double Y,double Z){return FVector(135600.+Y*100.,-27800.-X*100.,Z*100.);};
    const FVector A=Point(1820.,-510.,285.),B=Point(1920.,150.,85.);
    auto* Cam=World.SpawnActor<ACameraActor>(A,(B-A).Rotation());
    if(!Cam){FPlatformMisc::RequestExitWithStatus(false,118);return;}
    auto* CC=Cam->GetCameraComponent();CC->SetFieldOfView(80.f);CC->PostProcessBlendWeight=1.f;
    auto& PP=CC->PostProcessSettings;PP.bOverride_AutoExposureMethod=true;PP.AutoExposureMethod=AEM_Manual;
    PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true;PP.AutoExposureApplyPhysicalCameraExposure=false;
    PP.bOverride_AutoExposureBias=true;PP.AutoExposureBias=-9.f;
    PC->SetViewTarget(Cam);if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
    FTimerHandle Sky;World.GetTimerManager().SetTimer(Sky,FTimerDelegate::CreateLambda([&World,PC,Cam,Point](){
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("MeridianDressedSkyline.png")),false,false);
        FTimerHandle High;World.GetTimerManager().SetTimer(High,FTimerDelegate::CreateLambda([&World,PC,Cam,Point](){
            const FVector A=Point(1970.2797,124.5864,368.2),B=Point(1943.,90.,402.);
            Cam->SetActorLocationAndRotation(A,(B-A).Rotation());PC->SetViewTarget(Cam);
            FTimerHandle Ring;World.GetTimerManager().SetTimer(Ring,FTimerDelegate::CreateLambda([&World,PC,Cam,Point](){
                FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("MeridianDressedHighWalk.png")),false,false);
                FTimerHandle Above;World.GetTimerManager().SetTimer(Above,FTimerDelegate::CreateLambda([&World,PC,Cam,Point](){
                    const FVector A=Point(2040.,28.,465.),B=Point(1943.,90.,360.);
                    Cam->SetActorLocationAndRotation(A,(B-A).Rotation());PC->SetViewTarget(Cam);
                    FTimerHandle Snap;World.GetTimerManager().SetTimer(Snap,FTimerDelegate::CreateLambda([&World](){
                        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("MeridianDressedGarden.png")),false,false);
                        FTimerHandle Exit;World.GetTimerManager().SetTimer(Exit,FTimerDelegate::CreateLambda([](){FPlatformMisc::RequestExitWithStatus(false,0);}),2.f,false);
                    }),3.f,false);
                }),2.f,false);
            }),3.f,false);
        }),2.f,false);
    }),5.f,false);
}
