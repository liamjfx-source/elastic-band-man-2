#pragma once
#include "CoreMinimal.h"
#include "../Stage/BTEMount.h"
#include "../Core/BTEDirector.h"
struct FBTEGlow
{
    bte::art::Light Lamp;
    double Merit;
};
struct FBTEScenery
{
    bte::art::Production Stage;
    bte::art::SetPieces Changes;
    std::vector<FBTEGlow> Candidates;
    int32 Quality=-1;
    int32 Mode=-1;
    bool bInMovie=false;
    double LastCapture=-100.;
    double LastSun=-4.;
    float LastHaze=-1.f;
    int32 LastRoom=-1;
};
