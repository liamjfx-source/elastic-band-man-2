import pathlib,sys
p=pathlib.Path(sys.argv[1])
f=p/"EBMWorld.cpp"
s=f.read_text(encoding="utf-8-sig"); marker='#include "Camera/CameraComponent.h"'
assert s.count(marker)==1 and '#include "Camera/CameraActor.h"' not in s
s=s.replace(marker,marker+'\n#include "Camera/CameraActor.h"')
f.write_text(s,encoding="utf-8")
f=p/"EBMHeroPalette.inl";s=f.read_text(encoding="utf-8-sig")
a='  HeroSmokePhase=5;FPlatformMisc::RequestExitWithStatus(false,Passed?0:7);'
b='''  if(Passed&&FParse::Param(FCommandLine::Get(),TEXT("EBMSignSmoke"))){HeroSmokePhase=4;HeroSmokeElapsed=0.f;return;}
  HeroSmokePhase=5;FPlatformMisc::RequestExitWithStatus(false,Passed?0:7);
 }else if(HeroSmokePhase==4){
  static const TCHAR* Names[]={TEXT("old_terrace_shop"),TEXT("old_terrace_services"),TEXT("larch_bakery"),TEXT("riverside_coffee"),TEXT("north_ridge_outfitters"),TEXT("matterhorn_view_inn"),TEXT("high_ridge_ski_hire"),TEXT("high_ridge_ski_lodge"),TEXT("meadow_golf_clubhouse"),TEXT("rivercrest_arcade")};
  static const double Yaws[]={-90,180,0,90,180,0,-90,-90,-90,90};
  static int Step=0;
  static TWeakObjectPtr<ACameraActor> Camera;
  if(HeroSmokeElapsed<1.5f)return;
  HeroSmokeElapsed=0.f;
  if(Step>=20){UE_LOG(LogTemp,Display,TEXT("EBM_SIGN_NATIVE_CAMERA_PASS count=10"));HeroSmokePhase=5;FPlatformMisc::RequestExitWithStatus(false,0);return;}
  const int Id=Step/2;
  if(Step%2==0){
    AActor* Found=nullptr;
    const FName Tag(*FString::Printf(TEXT("EBM_SIGN_%s"),Names[Id]));
    for(TActorIterator<AActor> It(GetWorld());It;++It)if(It->ActorHasTag(Tag)){if(Found){FPlatformMisc::RequestExitWithStatus(false,41);return;}Found=*It;}
    if(!Found){UE_LOG(LogTemp,Error,TEXT("EBM_SIGN_NATIVE_CAMERA missing %s"),Names[Id]);FPlatformMisc::RequestExitWithStatus(false,42);return;}
    FVector Origin,Ext;Found->GetActorBounds(false,Origin,Ext);
    const FVector Out=FRotator(0,Yaws[Id],0).Vector();
    const FVector At=Origin+Out*(FMath::Max(Ext.X,Ext.Y)*2.7+100.)+FVector(0,0,20);
    if(!Camera.IsValid())Camera=GetWorld()->SpawnActor<ACameraActor>(At,(Origin-At).Rotation());
    if(!Camera.IsValid()){FPlatformMisc::RequestExitWithStatus(false,43);return;}
    Camera->SetActorLocationAndRotation(At,(Origin-At).Rotation());
    Camera->GetCameraComponent()->FieldOfView=65.f;
    Camera->GetCameraComponent()->PostProcessSettings.bOverride_AutoExposureBias=true;
    Camera->GetCameraComponent()->PostProcessSettings.AutoExposureBias=-9.f;
    Camera->GetCameraComponent()->PostProcessBlendWeight=1.f;
    SetViewTarget(Camera.Get());
    UE_LOG(LogTemp,Display,TEXT("EBM_SIGN_NATIVE_CAMERA sight %s centre=%s extent=%s"),Names[Id],*Origin.ToString(),*Ext.ToString());
  }else{
    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("SignQA_%s"),Names[Id]),false,true);
  }
  ++Step;'''
assert s.count(a)==1
s=s.replace(a,b)
f.write_text(s,encoding="utf-8")
print("Native sign screenshot smoke adapter staged")
