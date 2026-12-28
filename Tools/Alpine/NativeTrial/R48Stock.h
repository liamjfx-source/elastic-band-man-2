#pragma once

#include "CoreMinimal.h"
#include "RailMotion.h"
#include "R48Lighting.h"

class AActor;
class USceneComponent;
class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class USpotLightComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

// The actor owns all registered components. Weak references let the rail
// service update only the pieces that move, without a second ticking actor.
struct FR48Stock
{
    bool Install(AActor& Rail, const EBMAlpine::Line& Line,
                 const TWeakObjectPtr<USceneComponent> (&Parents)[7],
                 UStaticMesh& Cube,UMaterialInterface& Basic);
    bool Place(const EBMAlpine::Line& Line,double Distance,double Opening,int Direction);
    bool HasSignals() const {return bSignals;}
    bool SignalsReady(int Direction) const;
    float CabCoverage(double Distance,int Direction) const;
    bool UsesGlass() const { return bGlass; }
private:
    EBMRailMotion::Guide Guide;
    EBMRailMotion::Rig Rig;
    TWeakObjectPtr<UProceduralMeshComponent> Pieces[EBMRailMotion::Parts];
    TWeakObjectPtr<UInstancedStaticMeshComponent> Rack;
    double LastRack=-1.e9;
    EBMRailLamps::Lighting Illumination;
    TWeakObjectPtr<USpotLightComponent> Aisle[EBMRailLamps::Count];
    float PreviousCandela[EBMRailLamps::Count]={};
    bool bOriginalLights=false;
    bool bGlass=false;
    bool bSignals=false;
    int32 PreviousDirection=0;
    TWeakObjectPtr<UMaterialInstanceDynamic> Front[2],Tail[2];
    TWeakObjectPtr<USpotLightComponent> Beams[2][2];
    float PreviousBeam[2]={-1.f,-1.f};
    bool UpdateSignals(double Distance,int Direction);
};
