#include "EBMZermattRegion.h"
#include "AlpineRail/R48SurfaceFormat.h"
#include "AlpineRail/R48Scree.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "EngineUtils.h"

namespace EBMZermatt
{
namespace
{
    // Proposed phase-one seam: exact plan derived from the main river edge
    // and the ODbL mapped R48 river. Vertical datum is provisional.
    constexpr double MinX=-351955., MaxX=407156., MinY=-302000., MaxY=766004.;
    const FVector Offset(13747.75,428600.,121144.66);
    struct FVertex { FVector P,N; FLinearColor C; };
    struct FMesh
    {
        TArray<FVector> P,N;
        TArray<FLinearColor> C;
        TArray<int32> Indices;
        TMap<FIntVector,int32> ByCm;
        int32 Add(const FVertex& V)
        {
            // Deterministic shared edge key: same intersection on adjacent triangles.
            const FIntVector Key(FMath::RoundToInt(V.P.X),FMath::RoundToInt(V.P.Y),FMath::RoundToInt(V.P.Z));
            if (const int32* Existing=ByCm.Find(Key)) return *Existing;
            const int32 I=P.Add(FVector(Key.X,Key.Y,Key.Z));
            N.Add(V.N.GetSafeNormal()); C.Add(V.C); ByCm.Add(Key,I); return I;
        }
    };
    FVertex Convert(const R48Surface::Vertex& V)
    {
        const auto Colour=R48Scree::evaluate(V);
        return {FVector(V.x,V.y,V.z),FVector(V.nx,V.ny,V.nz).GetSafeNormal(),
            FLinearColor::FromSRGBColor(FColor(
                static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Colour.red),0,255)),
                static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Colour.green),0,255)),
                static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Colour.blue),0,255))))};
    }
    FVertex Lerp(const FVertex& A,const FVertex& B,double T)
    {
        return {FMath::Lerp(A.P,B.P,T),FMath::Lerp(A.N,B.N,T),FMath::Lerp(A.C,B.C,static_cast<float>(T))};
    }
    // Polygon clipping retains real slope elevations on the boundary. Never
    // stretch the R48 triangles to fit the current world.
    void Clip(TArray<FVertex,TInlineAllocator<8>>& Poly,int Axis,double Edge,bool KeepGreater)
    {
        if(Poly.IsEmpty())return;
        TArray<FVertex,TInlineAllocator<8>> Out;
        auto Inside=[&](const FVertex& V){return KeepGreater?V.P[Axis]>=Edge:V.P[Axis]<=Edge;};
        for(int32 I=0;I<Poly.Num();++I)
        {
            const FVertex& A=Poly[I];
            const FVertex& B=Poly[(I+1)%Poly.Num()];
            const bool IA=Inside(A), IB=Inside(B);
            if(IA!=IB)
            {
                const double T=(Edge-A.P[Axis])/(B.P[Axis]-A.P[Axis]);
                FVertex V=Lerp(A,B,T);V.P[Axis]=Edge;Out.Add(V);
            }
            if(IB)Out.Add(B);
        }
        Poly=MoveTemp(Out);
    }

    bool Build(FMesh& Out,const R48Surface::Data& Ground)
    {
        Out.P.Reserve(static_cast<int32>(Ground.vertices.size()));
        Out.N.Reserve(Out.P.Max());Out.C.Reserve(Out.P.Max());
        Out.Indices.Reserve(static_cast<int32>(Ground.faces.size()*3));
        for(const auto& F:Ground.faces)
        {
            const auto& A=Ground.vertices[F.i]; const auto& B=Ground.vertices[F.j]; const auto& C=Ground.vertices[F.k];
            if(std::max({A.x,B.x,C.x})<MinX||std::min({A.x,B.x,C.x})>MaxX||
               std::max({A.y,B.y,C.y})<MinY||std::min({A.y,B.y,C.y})>MaxY)continue;
            TArray<FVertex,TInlineAllocator<8>> Poly={Convert(A),Convert(B),Convert(C)};
            Clip(Poly,0,MinX,true);Clip(Poly,0,MaxX,false);Clip(Poly,1,MinY,true);Clip(Poly,1,MaxY,false);
            if(Poly.Num()<3)continue;
            const int32 Root=Out.Add(Poly[0]);
            for(int32 I=1;I+1<Poly.Num();++I)
            {
                const int32 BIdx=Out.Add(Poly[I]),CIdx=Out.Add(Poly[I+1]);
                if(Root==BIdx||BIdx==CIdx||Root==CIdx)continue;
                if(FVector::CrossProduct(Out.P[BIdx]-Out.P[Root],Out.P[CIdx]-Out.P[Root]).SizeSquared()<1.e-6)continue;
                Out.Indices.Add(Root);Out.Indices.Add(BIdx);Out.Indices.Add(CIdx);
            }
        }
        return Out.P.Num()>10000&&Out.P.Num()<300000&&Out.Indices.Num()>30000&&Out.Indices.Num()%3==0;
    }
}

bool InstallRegionPreview(UWorld& World)
{
    if(World.GetNetMode()!=NM_Standalone||!World.GetPackage()->GetName().Contains(TEXT("/WoodlandScenery/")))return false;
    for(TActorIterator<AActor> It(&World);It;++It)
        if(It->ActorHasTag(TEXT("EBM_ZERMATT_PREVIEW")))return false;
    const FString File=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("RailTrial/R48Ground.r48"));
    TArray<uint8> Raw; R48Surface::Data Data;
    if(!FFileHelper::LoadFileToArray(Raw,*File)||Raw.Num()!=12982088||
       !Data.decode(Raw.GetData(),static_cast<std::size_t>(Raw.Num()))||
       Data.vertices.size()!=249966||Data.faces.size()!=498922)return false;
    FMesh Mesh;
    if(!Build(Mesh,Data))return false;
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/RailTrial/Finishes/M_R48_Slope.M_R48_Slope"));
    if(!Material)return false;
    auto* Host=World.SpawnActor<AActor>();
    if(!Host)return false;
    auto* Root=NewObject<USceneComponent>(Host,NAME_None,RF_Transient);
    Host->AddInstanceComponent(Root); Host->SetRootComponent(Root); Root->RegisterComponent();
    Host->SetActorLocation(Offset);
    Host->Tags.Add(TEXT("EBM_ZERMATT_PREVIEW"));
    auto* Ground=NewObject<UProceduralMeshComponent>(Host,NAME_None,RF_Transient);
    Host->AddInstanceComponent(Ground);Ground->SetupAttachment(Root);
    Ground->SetMobility(EComponentMobility::Static);
    Ground->bUseAsyncCooking=false;Ground->bUseComplexAsSimpleCollision=true;
    Ground->SetGenerateOverlapEvents(false);Ground->SetCanEverAffectNavigation(false);
    Ground->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Ground->SetCollisionResponseToAllChannels(ECR_Block);Ground->SetCastShadow(true);
    Ground->CreateMeshSection_LinearColor(0,Mesh.P,Mesh.Indices,Mesh.N,TArray<FVector2D>(),
        Mesh.C,TArray<FProcMeshTangent>(),true);
    Ground->SetMaterial(0,Material);Ground->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_TERRAIN_PREVIEW vertices=%d triangles=%d ground_offset=%s"),Mesh.P.Num(),Mesh.Indices.Num()/3,*Offset.ToString());
    // No atmosphere, fog, sky capture or changes to the existing town.
    // Do not set EBM_TERRAIN_TILE or activate developer teleport before surveyed seam.
    return true;
}
}


