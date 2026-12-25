#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
namespace EBMZermattTrimMask {
static const FVector2D Retained[]={
    FVector2D(297468.324,33777.555),
    FVector2D(299555.197,28172.113),
    FVector2D(300488.563,22264.081),
    FVector2D(300231.320,16288.310),
    FVector2D(298793.695,10482.343),
    FVector2D(296232.835,5076.975),
    FVector2D(292650.536,287.074),
    FVector2D(288189.199,-3696.955),
    FVector2D(283026.167,-6716.743),
    FVector2D(277366.677,-8652.249),
    FVector2D(271435.699,-9426.536),
    FVector2D(265468.997,-9008.824),
    FVector2D(-215345.003,73401.176),
    FVector2D(-220426.149,74738.904),
    FVector2D(-225195.969,76942.623),
    FVector2D(-229508.149,79944.733),
    FVector2D(-481727.895,290603.549),
    FVector2D(-485764.378,294691.622),
    FVector2D(-488947.572,299474.176),
    FVector2D(-491160.739,304775.821),
    FVector2D(-492322.716,310402.130),
    FVector2D(-492390.891,316146.771),
    FVector2D(-491362.763,321799.071),
    FVector2D(-489276.036,327151.745),
    FVector2D(-486207.238,332008.494),
    FVector2D(-482268.908,336191.209),
    FVector2D(-93867.008,676560.473),
    FVector2D(-90287.520,679252.728),
    FVector2D(-89832.559,679544.438),
    FVector2D(-87963.978,680649.234),
    FVector2D(-72026.290,689309.998),
    FVector2D(-69446.369,690556.248),
    FVector2D(-68113.557,691123.261),
    FVector2D(-65528.249,692085.295),
    FVector2D(-64609.144,692379.962),
    FVector2D(-58799.572,693624.683),
    FVector2D(-52858.631,693700.078),
    FVector2D(-47019.342,692603.190),
    FVector2D(-41510.738,690377.042),
    FVector2D(-36548.880,687108.949),
    FVector2D(-32328.387,682927.096),
    FVector2D(-29014.798,677995.505),
    FVector2D(91661.242,453073.565),
    FVector2D(92157.084,452107.847)
};
inline bool Active(const UWorld* W){
 if(!W||!FParse::Param(FCommandLine::Get(),TEXT("EBMZermattTrimPreview")))return false;
 FString Name;if(!FParse::Value(FCommandLine::Get(),TEXT("EBMZermattTrimMap="),Name)||Name!=W->GetPackage()->GetName())return false;
 for(TActorIterator<AActor> I(W);I;++I)if(I->ActorHasTag(TEXT("EBM_ZERMATT_TRIM_TERRAIN")))return true;
 return false;
}
inline bool Contains(double X,double Y){
 bool Inside=false;
 for(int i=0,j=UE_ARRAY_COUNT(Retained)-1;i<UE_ARRAY_COUNT(Retained);j=i++){
  const FVector2D A=Retained[i],B=Retained[j];if((A.Y>Y)!=(B.Y>Y)&&X<(B.X-A.X)*(Y-A.Y)/(B.Y-A.Y)+A.X)Inside=!Inside;
 }
 return Inside;
}
inline FVector2D Lo(){return FVector2D(-492390.891,-9426.536);}
inline FVector2D Hi(){return FVector2D(300488.563,693700.078);}
}
