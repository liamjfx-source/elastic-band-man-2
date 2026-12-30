#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "BTEUnits.h"
#include "../Stage/BTEMount.h"
#include "../Stage/BTEContact.h"
#include "../Core/BTEDirector.h"
struct FBTEGlow
{
    bte::art::Light Lamp;
    double Merit;
};
struct FBTEVertexStream
{
    TArray<FVector> Positions,Normals;
    TArray<FVector2D> UV,Empty;
    TArray<FLinearColor> Colours;
    TArray<FProcMeshTangent> Tangents;
    void Send(UProceduralMeshComponent& Item,int32 Slot,const bte::art::Mesh& Mesh)
    {
        const int32 Count=int32(Mesh.vertices.size());
        Positions.Reset(Count);Normals.Reset(Count);UV.Reset(Count);
        Colours.Reset(Count);Tangents.Reset(Count);
        for(const auto& V:Mesh.vertices)
        {
            Positions.Add(BTEUnits::Point(V.p));Normals.Add(BTEUnits::Normal(V.n));
            UV.Emplace(V.u,V.v);Colours.Add(BTEUnits::Light(V.rgb));
            Tangents.Emplace(BTEUnits::Normal(V.t),true);
        }
        Item.UpdateMeshSection_LinearColor(Slot,Positions,Normals,UV,Empty,Empty,Empty,Colours,Tangents,false);
    }
};
struct FBTEScenery
{
    bte::art::Production Stage;
    bte::art::SetPieces Changes,Previous;
    FBTEVertexStream Uploads;
    std::vector<FBTEGlow> Candidates;
    int32 Quality=-1;
    int32 Mode=-1;
    bool bInMovie=false;
    double LastCapture=-100.;
    double LastSun=-4.;
    float LastHaze=-1.f;
    int32 LastRoom=-1;
};
