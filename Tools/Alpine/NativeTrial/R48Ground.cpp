#include "R48Ground.h"

#include "R48SurfaceFormat.h"
#include "R48Chart.h"
#include "Engine/Texture2D.h"
#if defined(EBM_RAIL_FOREST) && EBM_RAIL_FOREST
#include "R48Forest.h"
#include "R48Scree.h"
#include "Components/SkyLightComponent.h"
#include "Engine/SkyLight.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#endif
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace R48Ground
{
namespace
{
struct Section
{
    TArray<FVector> Positions;
    TArray<FVector> Normals;
    TArray<int32> Indices;
    TMap<uint32,int32> Remap;

    void Add(const R48Surface::Data& Mesh,uint32 Key)
    {
        if (const int32* Existing=Remap.Find(Key))
        {
            Indices.Add(*Existing);
            return;
        }
        const auto& V=Mesh.vertices[Key];
        const int32 Index=Positions.Emplace(V.x,V.y,V.z);
        Normals.Add(FVector(V.nx,V.ny,V.nz).GetSafeNormal());
        Remap.Add(Key,Index);
        Indices.Add(Index);
    }
};
}

bool Install(AActor& Railway,UTexture2D*& Map)
{
    const FString File=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("RailTrial/R48Ground.r48"));
    TArray<uint8> Buffer;
    R48Surface::Data Terrain;
    if (!FFileHelper::LoadFileToArray(Buffer,*File) ||
        !Terrain.decode(Buffer.GetData(),static_cast<std::size_t>(Buffer.Num()))) return false;
    Buffer.Empty();
    // Build a non-persistent HUD texture while the verified terrain is in
    // memory. The service remains usable if there is no display resource.
    Map=nullptr;
    {
        R48Chart::Raster Raster;
        if(R48Chart::render(Terrain,EBMRailData::makeLine(),Raster))
        {
            const TConstArrayView64<uint8> Bytes(reinterpret_cast<const uint8*>(Raster.data()),
                static_cast<int64>(Raster.size()*sizeof(R48Chart::Pixel)));
            Map=UTexture2D::CreateTransient(R48Chart::Pixels,R48Chart::Pixels,PF_B8G8R8A8,NAME_None,Bytes);
            if(Map)
            {
                Map->SRGB=true;
                Map->UpdateResource();
                UE_LOG(LogTemp,Display,TEXT("EBM_R48_RELIEF pixels=%d metres=5500 stops=6"),R48Chart::Pixels);
            }
        }
        if(!Map)UE_LOG(LogTemp,Warning,TEXT("EBM_R48_NO_RELIEF continuing with ticket panel"));
    }
    static const FColor Paint[]={
        {81,78,80},{123,117,116},{117,130,96},{70,96,81},{115,134,114},
        {188,199,196},{188,197,209},{218,230,242},{228,235,241},{245,246,247}
    };
    static_assert(UE_ARRAY_COUNT(Paint)==R48Surface::Data::Bands);
    UMaterialInterface* Slope=nullptr;
#if defined(EBM_RAIL_FOREST) && EBM_RAIL_FOREST
    const bool bWoodland=FParse::Param(FCommandLine::Get(),TEXT("EBMRailForest"));
    const FString SlopePath=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("RailTrial/Finishes/M_R48_Slope.uasset"));
    if(bWoodland && FPaths::FileExists(SlopePath))
    {
        Slope=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/RailTrial/Finishes/M_R48_Slope.M_R48_Slope"));
        if(!Slope)return false;
    }
#endif
    Section Areas[R48Surface::Data::Bands];
    if(!Slope)
    {
        for (const auto& F:Terrain.faces)
        {
            auto& Area=Areas[F.band];
            Area.Add(Terrain,F.i);Area.Add(Terrain,F.j);Area.Add(Terrain,F.k);
        }
    }
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!Material) return false;
    auto* Ground=NewObject<UProceduralMeshComponent>(&Railway,NAME_None,RF_Transient);
    Railway.AddInstanceComponent(Ground);
    Ground->SetupAttachment(Railway.GetRootComponent());
    Ground->SetMobility(EComponentMobility::Movable);
    Ground->bUseAsyncCooking=false;
    Ground->bUseComplexAsSimpleCollision=true;
    Ground->SetGenerateOverlapEvents(false);
    Ground->SetCanEverAffectNavigation(false);
    Ground->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Ground->SetCollisionResponseToAllChannels(ECR_Block);
    Ground->SetCastShadow(true);
    const TArray<FVector2D> UVs;
    const TArray<FLinearColor> Colours;
    const TArray<FProcMeshTangent> Tangents;
    // Create all render sections before collision. Avoid cooking the same
    // mountain repeatedly while appending material slots.
    for (uint32 Band=0; Band<R48Surface::Data::Bands; ++Band)
    {
        const auto& Area=Areas[Band];
        if (Area.Indices.IsEmpty()) continue;
        Ground->CreateMeshSection_LinearColor(static_cast<int32>(Band),Area.Positions,Area.Indices,
            Area.Normals,UVs,Colours,Tangents,false);
        auto* PaintInstance=UMaterialInstanceDynamic::Create(Material,&Railway);
        if (!PaintInstance) return false;
        PaintInstance->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Paint[Band]));
        Ground->SetMaterial(static_cast<int32>(Band),PaintInstance);
    }
    // Reuse the exact same indexed triangles for blended paint and collision.
    // The ten-band comparison retains its separate, hidden collision section.
    TArray<FVector> Locations;
    TArray<int32> Triangles;
    Locations.Reserve(static_cast<int32>(Terrain.vertices.size()));
    Triangles.Reserve(static_cast<int32>(Terrain.faces.size()*3));
    for (const auto& V:Terrain.vertices) Locations.Emplace(V.x,V.y,V.z);
    for (const auto& Tri:Terrain.faces)
    {
        Triangles.Add(static_cast<int32>(Tri.i));
        Triangles.Add(static_cast<int32>(Tri.j));
        Triangles.Add(static_cast<int32>(Tri.k));
    }
#if defined(EBM_RAIL_FOREST) && EBM_RAIL_FOREST
    if(Slope)
    {
        TArray<FVector> Smooth;
        TArray<FLinearColor> Pigment;
        Smooth.Reserve(Locations.Num());
        Pigment.Reserve(Locations.Num());
        for(const auto& V:Terrain.vertices)
        {
            Smooth.Add(FVector(V.nx,V.ny,V.nz).GetSafeNormal());
            const auto C=R48Scree::evaluate(V);
            Pigment.Add(FLinearColor::FromSRGBColor(FColor(
                static_cast<uint8>(FMath::RoundToInt(C.red)),static_cast<uint8>(FMath::RoundToInt(C.green)),
                static_cast<uint8>(FMath::RoundToInt(C.blue)),255)));
        }
        Ground->CreateMeshSection_LinearColor(0,Locations,Triangles,Smooth,UVs,Pigment,Tangents,true);
        Ground->SetMaterial(0,Slope);
    }
    else
#endif
    {
        constexpr int32 CollisionSection=static_cast<int32>(R48Surface::Data::Bands);
        Ground->CreateMeshSection_LinearColor(CollisionSection,Locations,Triangles,TArray<FVector>(),
                                              UVs,Colours,Tangents,true);
        Ground->SetMeshSectionVisible(CollisionSection,false);
    }
    Ground->RegisterComponent();
    auto* Sky=NewObject<USkyAtmosphereComponent>(&Railway,NAME_None,RF_Transient);
    Railway.AddInstanceComponent(Sky);
    Sky->SetupAttachment(Railway.GetRootComponent());
    // Rail datum is 2800 m above sea level. Zermatt is below local Z=0.
    Sky->TransformMode=ESkyAtmosphereTransformMode::PlanetTopAtComponentTransform;
    Sky->SetRelativeLocation(FVector(0.,0.,-280000.));
    Sky->RegisterComponent();
    auto* Haze=NewObject<UExponentialHeightFogComponent>(&Railway,NAME_None,RF_Transient);
    Railway.AddInstanceComponent(Haze);
    Haze->SetupAttachment(Railway.GetRootComponent());
    Haze->SetRelativeLocation(FVector(0.,0.,-90000.));
    Haze->SetFogDensity(.0025f);
    Haze->SetFogHeightFalloff(.12f);
    Haze->SetStartDistance(4500.f);
    Haze->RegisterComponent();
    for (TActorIterator<ADirectionalLight> It(Railway.GetWorld());It;++It)
        if (auto* Sun=It->FindComponentByClass<UDirectionalLightComponent>()) Sun->SetAtmosphereSunLight(true);
#if defined(EBM_RAIL_FOREST) && EBM_RAIL_FOREST
    if(!R48Forest::Install(Railway,Material))return false;
    if(bWoodland)
    {
        // The empty Entry trial has one movable skylight. Lift its capture
        // above the highest summit, avoiding a dark valley probe. StartPlay
        // refreshes it after the atmosphere has registered. Leave cabin lamps
        // and the original route alone for the native A/B comparison.
        int32 Captures=0;
        const bool bSnow=FParse::Param(FCommandLine::Get(),TEXT("EBMRailSnowFill"));
        for(TActorIterator<ASkyLight> It(Railway.GetWorld());It;++It)
        {
            auto* SkyLight=It->GetLightComponent();
            if(!SkyLight)continue;
            It->SetActorLocation(Railway.GetActorLocation()+FVector(0.,0.,220000.));
            SkyLight->SetIntensity(1.42f);
            if(bSnow)SkyLight->SetLowerHemisphereColor(FLinearColor(.14f,.16f,.18f));
            ++Captures;
        }
        if(bSnow)
        {
            if(Captures!=1 || !Slope)return false;
            UE_LOG(LogTemp,Display,TEXT("EBM_R48_REFLECT lower=14,16,18 skylights=%d"),Captures);
        }
        UE_LOG(LogTemp,Display,TEXT("EBM_R48_SLOPE blend=%d vertices=%d skylights=%d gain=142"),
            Slope?1:0,Locations.Num(),Captures);
    }
#endif
    UE_LOG(LogTemp,Display,TEXT("EBM_R48_GROUND vertices=%d faces=%d"),
           Locations.Num(),Triangles.Num()/3);
    return true;
}
} // namespace R48Ground
