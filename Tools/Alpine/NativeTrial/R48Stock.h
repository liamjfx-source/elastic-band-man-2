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

// The actor owns all registered components. Weak references let the rail
// service update only the pieces that move, without a second ticking actor.
struct FR48Stock
{
    bool Install(AActor& Rail, const EBMAlpine::Line& Line,
                 const TWeakObjectPtr<USceneComponent> (&Parents)[7],
                 UStaticMesh& Cube,UMaterialInterface& Basic);
    bool Place(const EBMAlpine::Line& Line,double Distance,double Opening);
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
};
