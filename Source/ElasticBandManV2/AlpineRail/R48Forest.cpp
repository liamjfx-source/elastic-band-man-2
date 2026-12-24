#include "R48Forest.h"

#include "R48ForestFormat.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshAttributes.h"

namespace R48Forest
{
namespace
{
#include "../EBMZermattWalkRoutes.inl"
FVector3f Position(const R48Canopy::Point& P)
{
    return FVector3f(static_cast<float>(P.x),static_cast<float>(P.y),static_cast<float>(P.z));
}

UStaticMesh* MakeModel(AActor& Railway,UMaterialInterface* Surface,int32 Variant,bool Fine)
{
    R48Canopy::Shape Shape;
    Shape.create(Variant,Fine);
    auto* Model=NewObject<UStaticMesh>(&Railway,NAME_None,RF_Transient);
    FMeshDescription Mesh;
    FStaticMeshAttributes Attributes(Mesh);
    Attributes.Register();
    auto Positions=Attributes.GetVertexPositions();
    auto Normals=Attributes.GetVertexInstanceNormals();
    auto Tangents=Attributes.GetVertexInstanceTangents();
    auto Signs=Attributes.GetVertexInstanceBinormalSigns();
    auto UV=Attributes.GetVertexInstanceUVs();
    UV.SetNumChannels(1);
    auto SlotNames=Attributes.GetPolygonGroupMaterialSlotNames();
    TArray<FPolygonGroupID> Slots;
    for(int32 I=Fine?1:0;I<R48Canopy::Tones;++I)
    {
        const FName Name(*FString::Printf(TEXT("R48Wood%d"),I));
        const FPolygonGroupID Slot=Mesh.CreatePolygonGroup();
        Slots.Add(Slot);
        SlotNames[Slot]=Name;
        Model->GetStaticMaterials().Add(FStaticMaterial(Surface,Name));
    }
    TArray<FVertexInstanceID> Corners;
    Corners.Reserve(3);
    for(const auto& Face:Shape.faces)
    {
        const FVector3f A=Position(Face.a),B=Position(Face.b),C=Position(Face.c);
        const FVector3f N=FVector3f::CrossProduct(C-A,B-A).GetSafeNormal();
        const FVector3f T=(B-A).GetSafeNormal();
        Corners.Reset();
        for(const FVector3f& P:{A,B,C})
        {
            const FVertexID Vertex=Mesh.CreateVertex();
            Positions[Vertex]=P;
            const FVertexInstanceID Corner=Mesh.CreateVertexInstance(Vertex);
            Normals[Corner]=N;
            Tangents[Corner]=T;
            Signs[Corner]=1.f;
            UV.Set(Corner,0,FVector2f(P.X*.01f,P.Z*.001f));
            Corners.Add(Corner);
        }
        Mesh.CreateTriangle(Slots[Face.tone-(Fine?1:0)],Corners);
    }
    TArray<const FMeshDescription*> Source;
    Source.Add(&Mesh);
    UStaticMesh::FBuildMeshDescriptionsParams Settings;
    Settings.bBuildSimpleCollision=false;
    Settings.bFastBuild=true;
    Settings.bMarkPackageDirty=false;
    Settings.bCommitMeshDescription=false;
    if(!Model->BuildFromMeshDescriptions(Source,Settings))return nullptr;
    return Model;
}

// A single hidden collision shell uses low trunk prisms. The thousands of
// foliage instances never register individual bodies or triangle collision.
void AppendCollision(const Stem& StemData,TArray<FVector>& Points,TArray<int32>& Indices)
{
    constexpr int32 Sides=6;
    const int32 Base=Points.Num();
    const double Radius=StemData.radius*(StemData.variant>=4?.098:(StemData.variant>=2?.069:.082));
    for(int32 I=0;I<Sides;++I)
    {
        const double Theta=6.283185307179586*I/Sides;
        const double X=StemData.east+Radius*std::cos(Theta);
        const double Y=StemData.south+Radius*std::sin(Theta);
        Points.Emplace(X,Y,StemData.ground-65.);
        Points.Emplace(X,Y,StemData.ground+FMath::Min(450.,StemData.height*.65));
        const int32 A=Base+2*I,B=Base+2*((I+1)%Sides);
        Indices.Add(A);Indices.Add(B+1);Indices.Add(B);
        Indices.Add(A);Indices.Add(A+1);Indices.Add(B+1);
    }
}
}

bool Install(AActor& Railway,UMaterialInterface* Surface)
{
    const bool Integrated=FParse::Param(FCommandLine::Get(),TEXT("EBMZermattForestPreview"))&&Railway.GetWorld()&&Railway.GetWorld()->GetPackage()->GetName().Contains(TEXT("/WoodlandScenery/"));
    if(!Integrated&&!FParse::Param(FCommandLine::Get(),TEXT("EBMRailForest")))return true;
    const FString Path=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("RailTrial/R48Forest.r48f"));
    TArray<uint8> Raw;
    Stand Trees;
    if(!Surface || !FFileHelper::LoadFileToArray(Raw,*Path) ||
       !Trees.decode(Raw.GetData(),static_cast<std::size_t>(Raw.Num())))return false;
    TArray<FTransform> Rows[R48Canopy::Variants];
    TArray<FVector> Stems;TArray<FTransform> Trunks;int32 Rejected=0;
    TArray<int32> Sides;
    Stems.Reserve(static_cast<int32>(Stand::Count)*12);
    Sides.Reserve(static_cast<int32>(Stand::Count)*36);
    for(auto Item:Trees.rows)
    {
        if(Integrated)
        {
            auto& W=*Railway.GetWorld();const FVector World=Railway.GetActorTransform().TransformPosition(FVector(Item.east,Item.south,Item.ground));
            if(World.X>=-120000.&&World.X<=240000.&&World.Y>=-25800.&&World.Y<=126600.){++Rejected;continue;}
            const FVector2D P(World.X,World.Y); bool OnPath=false;
            const FVector2D* Routes[]={ZWalkRoute0,ZWalkRoute1};const int32 Counts[]={UE_ARRAY_COUNT(ZWalkRoute0),UE_ARRAY_COUNT(ZWalkRoute1)};
            for(int32 R=0;R<2&&!OnPath;++R)for(int32 I=0;I<Counts[R]-1;++I){const FVector2D A=Routes[R][I],D=Routes[R][I+1]-A;const double T=FMath::Clamp(FVector2D::DotProduct(P-A,D)/FMath::Max(1.,D.SizeSquared()),0.,1.);if((P-(A+D*T)).SizeSquared()<FMath::Square(330.)){OnPath=true;break;}}
            if(OnPath){++Rejected;continue;}
            FHitResult H;const FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMZermattTreeGround),true,&Railway);
            if(!W.LineTraceSingleByProfile(H,World+FVector(0,0,800.),World-FVector(0,0,800.),TEXT("Pawn"),Q)||!H.GetActor()||!H.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN"))||FMath::Abs(H.ImpactPoint.Z-World.Z)>250.){++Rejected;continue;}
            if(W.OverlapBlockingTestByProfile(H.ImpactPoint+FVector(0,0,110.),FQuat::Identity,TEXT("Pawn"),FCollisionShape::MakeCapsule(40.,90.),Q)){++Rejected;continue;}
            Item.ground=FMath::RoundToInt(Railway.GetActorTransform().InverseTransformPosition(H.ImpactPoint).Z);
            const double Radius=Item.radius*(Item.variant>=4?.098:(Item.variant>=2?.069:.082));const double Height=FMath::Min(450.,Item.height*.65)+65.;
            Trunks.Emplace(FRotator::ZeroRotator,FVector(Item.east,Item.south,Item.ground-65.+Height*.5),FVector(Radius*.02,Radius*.02,Height*.01));
        }
        Rows[Item.variant].Emplace(FRotator(0.,Item.yaw*.01,0.),
            FVector(Item.east,Item.south,Item.ground),
            FVector(Item.radius*.01,Item.radius*.01,Item.height*.001));
        if(!Integrated)AppendCollision(Item,Stems,Sides);
    }
    int32 Count=0;
    // Base silhouettes span the visible corridor. Individual twigs only
    // render near the camera and never add shadow maps or collision bodies.
    for(bool Fine:{false,true})
    for(int32 Variant=0;Variant<R48Canopy::Variants;++Variant)
    {
        auto* Model=MakeModel(Railway,Surface,Variant,Fine);
        if(!Model)return false;
        auto* Component=NewObject<UInstancedStaticMeshComponent>(&Railway,NAME_None,RF_Transient);
        Railway.AddInstanceComponent(Component);
        Component->SetupAttachment(Railway.GetRootComponent());
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetStaticMesh(Model);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetCanEverAffectNavigation(false);
        Component->SetGenerateOverlapEvents(false);
        Component->SetCullDistances(Fine?4800:25500,Fine?8200:33500);
        Component->SetCastShadow(!Fine);
        for(int32 I=Fine?1:0;I<R48Canopy::Tones;++I)
        {
            const uint32 RGB=R48Canopy::Palette[Variant][I];
            const FColor Colour(static_cast<uint8>(RGB>>16),static_cast<uint8>(RGB>>8),static_cast<uint8>(RGB));
            auto* Paint=UMaterialInstanceDynamic::Create(Surface,&Railway);
            if(!Paint)return false;
            Paint->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Colour));
            Component->SetMaterial(I-(Fine?1:0),Paint);
        }
        Component->AddInstances(Rows[Variant],false,false,false);
        Component->RegisterComponent();
        if(Component->GetInstanceCount()!=Rows[Variant].Num())return false;
        if(!Fine)Count+=Component->GetInstanceCount();
    }
    if(Integrated)
    {
        auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));if(!Cylinder||Trunks.Num()!=Count||Count==0)return false;
        auto* Proxy=NewObject<UInstancedStaticMeshComponent>(&Railway,NAME_None,RF_Transient);Railway.AddInstanceComponent(Proxy);Proxy->SetupAttachment(Railway.GetRootComponent());Proxy->SetMobility(EComponentMobility::Static);Proxy->SetStaticMesh(Cylinder);Proxy->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Proxy->SetCollisionResponseToAllChannels(ECR_Ignore);Proxy->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);Proxy->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);Proxy->SetHiddenInGame(true);Proxy->SetCastShadow(false);Proxy->AddInstances(Trunks,false,false,false);Proxy->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_FOREST instances=%d excluded=%d trunk_proxies=%d"),Count,Rejected,Proxy->GetInstanceCount());
        return Proxy->GetInstanceCount()==Count;
    }
    auto* Hulls=NewObject<UProceduralMeshComponent>(&Railway,NAME_None,RF_Transient);
    Railway.AddInstanceComponent(Hulls);
    Hulls->SetupAttachment(Railway.GetRootComponent());
    Hulls->SetMobility(EComponentMobility::Movable);
    Hulls->bUseAsyncCooking=false;
    Hulls->bUseComplexAsSimpleCollision=true;
    Hulls->SetCanEverAffectNavigation(false);
    Hulls->SetGenerateOverlapEvents(false);
    Hulls->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Hulls->SetCollisionResponseToAllChannels(ECR_Ignore);
    Hulls->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    Hulls->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
    Hulls->SetCastShadow(false);
    Hulls->CreateMeshSection_LinearColor(0,Stems,Sides,TArray<FVector>(),TArray<FVector2D>(),
        TArray<FLinearColor>(),TArray<FProcMeshTangent>(),true);
    Hulls->SetMeshSectionVisible(0,false);
    Hulls->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("EBM_R48_FOREST instances=%d variants=%d proxies=%d"),
        Count,R48Canopy::Variants,Sides.Num()/36);
    return true;
}
} // namespace R48Forest

