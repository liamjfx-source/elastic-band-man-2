#include "EBMZermattCivil.h"
#include "AlpineRail/RailData.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace EBMZermatt
{
namespace
{
constexpr uint32 RailPaint[]={0x939d9e,0x685a4c,0x4c392e,0x645c55,0x424b4c,0x343d3e,0xa09b90,
    0x635f5b,0x173441,0x75442d,0x50707e,0xe9b332,0xf6fbff};
FVector WorldPoint(double X,double Y,double Z,bool Wide)
{
    if(!Wide)return FVector(X+13747.75,Y+428600.,Z+121144.66);
    const double C=FMath::Cos(FMath::DegreesToRadians(35.)),S=FMath::Sin(FMath::DegreesToRadians(35.));
    X-=31752.251453488374;Y+=302000.;
    return FVector(45500.+X*C-Y*S,126600.+X*S+Y*C,Z+121144.66);
}
bool Protected(const FVector& P)
{
    return P.X>=-120000.&&P.X<=240000.&&P.Y>=-25800.&&P.Y<=126600.;
}
}
bool InstallRailCivil(UWorld& World,bool Wide)
{
    // Existing, proven survey geometry. This is scenery only; no rider,
    // service, fare, pawn, airport-style gate or controller is created.
    const auto Civil=EBMRailData::buildStructures();
    auto Track=EBMRailData::makeLine();
    if(Civil.empty())return false;
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(!Cube||!Basic)return false;
    struct FBatch{int32 Material=0;bool Solid=false;TArray<FTransform> Rows;};
    TMap<int32,FBatch> Groups;
    int32 Walkable=0;
    for(const auto& Box:Civil)
    {
        const int32 M=static_cast<int32>(Box.finish);
        if(M<0||M>=UE_ARRAY_COUNT(RailPaint))return false;
        const bool Walk=EBMInfra::walkable(Box);
        if(Walk)++Walkable;
        const bool Solid=Walk||(Box.finish==EBMInfra::Finish::Timber&&Box.height>=40.)||
            (Box.finish==EBMInfra::Finish::Glass&&Box.height>60.)||
            (Box.finish==EBMInfra::Finish::Wall&&Box.height>25.)||
            (Box.finish==EBMInfra::Finish::Roof&&Box.width>50.);
        const FVector At=WorldPoint(Box.x,Box.y,Box.z,Wide);
        const FRotator Facing(Box.pitch,Box.yaw+(Wide?35.:0.),Box.roll);
        // Any actual structural footprint intersecting the protected main
        // rectangle rejects the whole installation, before spawning anything.
        const FBox Local(-FVector(Box.length,Box.width,Box.height)*.5,FVector(Box.length,Box.width,Box.height)*.5);
        const FBox Bounds=Local.TransformBy(FTransform(Facing,At));
        if(Bounds.Min.X<=240000.&&Bounds.Max.X>=-120000.&&Bounds.Min.Y<=126600.&&Bounds.Max.Y>=-25800.)return false;
        auto& G=Groups.FindOrAdd(M+(Solid?100:0));G.Material=M;G.Solid=Solid;
        G.Rows.Emplace(Facing,At,FVector(Box.length,Box.width,Box.height)*.01);
    }
    if(Walkable!=12)return false;
    AActor* Host=World.SpawnActor<AActor>();
    if(!Host)return false;
    Host->Tags.Add(TEXT("EBM_ZERMATT_RAIL_CIVIL_PREVIEW"));
    auto* Root=NewObject<USceneComponent>(Host,NAME_None,RF_Transient);
    Host->AddInstanceComponent(Root);Host->SetRootComponent(Root);Root->SetMobility(EComponentMobility::Static);Root->RegisterComponent();
    for(auto& Pair:Groups)
    {
        auto& G=Pair.Value;
        auto* Batch=NewObject<UInstancedStaticMeshComponent>(Host,NAME_None,RF_Transient);
        Host->AddInstanceComponent(Batch);Batch->SetupAttachment(Root);Batch->SetMobility(EComponentMobility::Static);
        Batch->SetStaticMesh(Cube);Batch->SetGenerateOverlapEvents(false);Batch->SetCanEverAffectNavigation(false);
        Batch->SetCollisionEnabled(G.Solid?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
        if(G.Solid)Batch->SetCollisionResponseToAllChannels(ECR_Block);
        auto* Mat=UMaterialInstanceDynamic::Create(Basic,Host);
        if(!Mat){Host->Destroy();return false;}
        const uint32 Swatch=RailPaint[G.Material];
        Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(FColor(static_cast<uint8>(Swatch>>16),
            static_cast<uint8>(Swatch>>8),static_cast<uint8>(Swatch),255)));
        Batch->SetMaterial(0,Mat);Batch->SetCastShadow(G.Solid);Batch->SetCullDistances(85000,125000);
        Batch->AddInstances(G.Rows,false,false,false);Batch->RegisterComponent();
    }
    for(int32 S=0;S<EBMAlpine::NumStations;++S)
    {
        const auto Pose=Track.station(S);
        for(double X:{-1690.,1690.})
        {
            const auto P=Pose.platform(X,600.,263.);
            auto* Sign=NewObject<UTextRenderComponent>(Host,NAME_None,RF_Transient);
            Host->AddInstanceComponent(Sign);Sign->SetupAttachment(Root);Sign->SetMobility(EComponentMobility::Static);
            Sign->SetRelativeLocationAndRotation(WorldPoint(P.x,P.y,P.z,Wide),FRotator(0.,Pose.yaw-90.+(Wide?35.:0.),-Pose.pitch));
            Sign->SetWorldSize(23.f);Sign->SetHorizontalAlignment(EHTA_Center);Sign->SetVerticalAlignment(EVRTA_TextCenter);
            Sign->SetTextRenderColor(FColor(246,247,234));Sign->SetText(FText::FromString(UTF8_TO_TCHAR(EBMAlpine::Names[S])));
            Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);Sign->RegisterComponent();
        }
    }
    UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_RAIL_CIVIL_PREVIEW boxes=%d collision_floors=%d stations=%d; scenery only"),
        static_cast<int32>(Civil.size()),Walkable,EBMAlpine::NumStations);
    return true;
}
}


