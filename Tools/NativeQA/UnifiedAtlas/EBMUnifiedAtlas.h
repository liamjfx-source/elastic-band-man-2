#pragma once
#include "CoreMinimal.h"
#include "EBMMiniMapOverview.h"
#include "EBMDevAtlas.h"
namespace EBMAtlas
{
inline bool Legacy()
{
 return FParse::Param(FCommandLine::Get(),TEXT("EBMMiniMapSmoke"))||FParse::Param(FCommandLine::Get(),TEXT("EBMMiniMapOverviewSmoke"))||FParse::Param(FCommandLine::Get(),TEXT("EBMDevTravelSmoke"));
}
struct FView
{
 FVector2D TL,BR,Mid,WorldLo,WorldHi,Center;
 double Base,Scale,Zoom;
 FView(const FEBMMiniMapOverview& O,const UWorld* W,FVector2D At,double Z)
 {
   const FEBMDevAtlas D(O,W);
   WorldLo=D.Lo;WorldHi=D.Hi;Zoom=FMath::Clamp(Z,1.,45.);
   TL={O.Left+14.,O.Top+(O.Width<650.?99.:61.)};BR={O.Left+O.Width-14.,O.Top+O.Height-86.};
   Mid=(TL+BR)*.5;
   Base=FMath::Min((BR.X-TL.X)/(WorldHi.X-WorldLo.X),(BR.Y-TL.Y)/(WorldHi.Y-WorldLo.Y));
   Scale=FMath::Max(Base,.00001)*Zoom;
   const FVector2D Half=(BR-TL)*(.5/Scale);
   auto Axis=[](double A,double Lo,double Hi,double H){return Hi-Lo<=2.*H?(Lo+Hi)*.5:FMath::Clamp(A,Lo+H,Hi-H);};
   Center={Axis(At.X,WorldLo.X,WorldHi.X,Half.X),Axis(At.Y,WorldLo.Y,WorldHi.Y,Half.Y)};
 }
 FVector2D Plot(FVector2D P)const{return Mid+FVector2D(P.X-Center.X,Center.Y-P.Y)*Scale;}
 FVector2D Unplot(FVector2D P)const{return Center+FVector2D(P.X-Mid.X,Mid.Y-P.Y)/Scale;}
 bool OnMap(FVector2D P,double Margin=0.)const{return P.X>=TL.X+Margin&&P.X<=BR.X-Margin&&P.Y>=TL.Y+Margin&&P.Y<=BR.Y-Margin;}
 static FVector2D Control(const FEBMMiniMapOverview& O,int I){return {O.Left+O.Width-72.-I*43.,O.Top+(O.Width<650.?68.:28.)};}
 static bool OnControl(const FEBMMiniMapOverview& O,FVector2D P,int I){const FVector2D D=P-Control(O,I);return FMath::Abs(D.X)<=20.&&FMath::Abs(D.Y)<=17.;}
};
}
