#include "R48Ground.h"

#include "R48SurfaceFormat.h"
#if defined(EBM_RAIL_FOREST) && EBM_RAIL_FOREST
#include "R48Forest.h"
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

bool Install(AActor& Railway)
{
    const FString File=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("RailTrial/R48Ground.r48"));
    TArray<uint8> Buffer;
    R48Surface::Data Terrain;
    if (!FFileHelper::LoadFileToArray(Buffer,*File) ||
        !Terrain.decode(Buffer.GetData(),static_cast<std::size_t>(Buffer.Num()))) return false;
    Buffer.Empty();
    static const FColor Paint[]={
        {81,78,80},{123,117,116},{117,130,96},{70,96,81},{115,134,114},
        {188,199,196},{188,197,209},{218,230,242},{228,235,241},{245,246,247}
    };
    static_assert(UE_ARRAY_COUNT(Paint)==R48Surface::Data::Bands);
    Section Areas[R48Surface::Data::Bands];
    for (const auto& F:Terrain.faces)
    {
        auto& Area=Areas[F.band];
        Area.Add(Terrain,F.i);Area.Add(Terrain,F.j);Area.Add(Terrain,F.k);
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
    // One hidden, queryable mesh matches the visible triangles precisely.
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
    constexpr int32 CollisionSection=static_cast<int32>(R48Surface::Data::Bands);
    Ground->CreateMeshSection_LinearColor(CollisionSection,Locations,Triangles,TArray<FVector>(),
                                          UVs,Colours,Tangents,true);
    Ground->SetMeshSectionVisible(CollisionSection,false);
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
#endif
    UE_LOG(LogTemp,Display,TEXT("EBM_R48_GROUND vertices=%d faces=%d"),
           Locations.Num(),Triangles.Num()/3);
    return true;
}
} // namespace R48Ground
