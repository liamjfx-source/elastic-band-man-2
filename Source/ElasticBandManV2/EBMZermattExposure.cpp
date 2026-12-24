#include "EBMZermattExposure.h"
#include "EBMZermattMapData.h"
#include "EBMWorld.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "EngineUtils.h"
namespace EBMZermattExposure {
namespace {
TWeakObjectPtr<UWorld> ActiveWorld;TWeakObjectPtr<UCameraComponent> SavedCamera;FPostProcessSettings SavedSettings;float SavedWeight=0.f,BaseSun=1.f;double Last=0.;bool Applied=false;
bool Enabled(UWorld* W){return EBMZermattMap::Active(W)&&FParse::Param(FCommandLine::Get(),TEXT("EBMZermattExposurePreview"));}
float Sun(UWorld* W){float Lux=0;for(TActorIterator<ADirectionalLight> It(W);It;++It)if(auto* L=It->FindComponentByClass<UDirectionalLightComponent>())Lux=FMath::Max(Lux,L->Intensity);return FMath::Max(Lux,.1f);}
float Bias(UWorld* W,bool Inside){return FMath::Clamp(-9.5f+FMath::Log2(BaseSun/Sun(W))+(Inside?2.2f:0.f),-11.f,-3.5f);}
void Modify(FPostProcessSettings& P,float B){P.bOverride_AutoExposureMethod=true;P.AutoExposureMethod=AEM_Manual;P.bOverride_AutoExposureApplyPhysicalCameraExposure=true;P.AutoExposureApplyPhysicalCameraExposure=false;P.bOverride_AutoExposureBias=true;P.AutoExposureBias=B;}
void Restore(){if(Applied&&SavedCamera.IsValid()){SavedCamera->PostProcessSettings=SavedSettings;SavedCamera->PostProcessBlendWeight=SavedWeight;}Applied=false;SavedCamera.Reset();}
}
void Tick(AEBMController& PC){
 auto* W=PC.GetWorld();if(!Enabled(W)){Restore();return;}if(ActiveWorld.Get()!=W){Restore();ActiveWorld=W;BaseSun=Sun(W);Last=0.;}
 auto* Hero=Cast<AEBMCharacter>(PC.GetPawn());if(!Hero||!Hero->Camera){Restore();return;}
 const FVector P=Hero->GetActorLocation();double Elev=0.;const bool Region=EBMZermattMap::Height(P.X,P.Y,Elev);if(!Region){Restore();return;}
 auto* CC=Hero->Camera.Get();if(SavedCamera.Get()!=CC){Restore();SavedCamera=CC;SavedSettings=CC->PostProcessSettings;SavedWeight=CC->PostProcessBlendWeight;}
 if(Applied&&W->GetTimeSeconds()-Last<.25)return;
 FHitResult H;const FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMZermattLocalExposure),false,Hero);const bool Inside=W->LineTraceSingleByProfile(H,P+FVector(0,0,80.),P+FVector(0,0,450.),TEXT("Pawn"),Q)&&H.GetActor()&&H.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_HIRE_ART"));
 Modify(CC->PostProcessSettings,Bias(W,Inside));CC->PostProcessBlendWeight=1.f;if(!Applied)UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_LOCAL_EXPOSURE sun=%.2f bias=%.2f"),BaseSun,Bias(W,Inside));Applied=true;Last=W->GetTimeSeconds();
}
void ApplyRail(UWorld* W,FMinimalViewInfo& View,bool Inside){if(!Enabled(W))return;Modify(View.PostProcessSettings,Bias(W,Inside));View.PostProcessBlendWeight=1.f;}
}