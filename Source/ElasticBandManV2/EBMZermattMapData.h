#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
namespace EBMZermattMap
{
#include "EBMZermattMapTerrain.inl"
inline bool Active(const UWorld* W){return W&&W->GetPackage()->GetName().Contains(TEXT("/WoodlandScenery/"))&&FParse::Param(FCommandLine::Get(),TEXT("EBMZermattStaticRuntime"))&&FParse::Param(FCommandLine::Get(),TEXT("EBMZermattRebuildCollision"));}
inline bool Height(double X,double Y,double& Z){
 if(X>=-120000.&&X<=240000.&&Y>=-25800.&&Y<=126600.)return false;
 const double FX=(X-ZGridX)/ZGridStep,FY=(Y-ZGridY)/ZGridStep;if(FX<0||FY<0||FX>=ZGridW-1||FY>=ZGridH-1)return false;
 const int32 I=FMath::FloorToInt(FX),J=FMath::FloorToInt(FY);const double U=FX-I,V=FY-J;
 const int16 Val[]={ZGridSamples[J*ZGridW+I],ZGridSamples[J*ZGridW+I+1],ZGridSamples[(J+1)*ZGridW+I],ZGridSamples[(J+1)*ZGridW+I+1]};
 const double Weights[]={(1.-U)*(1.-V),U*(1.-V),(1.-U)*V,U*V};double Sum=0.,Weight=0.;for(int K=0;K<4;++K)if(Val[K]!=-32768){Sum+=Weights[K]*Val[K];Weight+=Weights[K];}
 if(Weight<.58)return false;Z=10.*Sum/Weight;return true;
}
inline FLinearColor Shade(double H,double Grad=0.){const float Snow=FMath::Clamp(float((H-55000.)/65000.),0.f,1.f);auto C=FMath::Lerp(FLinearColor(.13,.23,.12),FLinearColor(.74,.82,.85),Snow);C*=FMath::Clamp(float(1.+Grad*.45),.65f,1.25f);C.A=1;return C;}
}
