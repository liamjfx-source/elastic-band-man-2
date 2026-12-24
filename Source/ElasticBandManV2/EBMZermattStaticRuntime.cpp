#include "EBMZermattStaticRuntime.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
namespace EBMZermatt
{
namespace
{
struct FTile {const TCHAR* Mesh;FVector Origin;bool Town;bool Visual;};
const FTile Tiles[]={
#include "EBMZermattStaticTiles.inl"
};
}
bool InstallStaticTiles(UWorld& World,bool WithTown)
{
    if(World.GetNetMode()!=NM_Standalone||!World.GetPackage()->GetName().Contains(TEXT("/WoodlandScenery/")))return false;
    for(TActorIterator<AActor> It(&World);It;++It)
        if(It->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN"))||It->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TOWN")))return false;
    TArray<UStaticMesh*> Meshes;
    for(const auto& T:Tiles)
    {
        if(T.Town&&!WithTown)continue;
        UStaticMesh* M=LoadObject<UStaticMesh>(nullptr,T.Mesh);
        if(!M)return false;
        if(!T.Visual&&FParse::Param(FCommandLine::Get(),TEXT("EBMZermattRebuildCollision")))
        {
            if(auto* BS=M->GetBodySetup())
            {
                BS->bNeverNeedsCookedCollisionData=false;
                BS->CollisionTraceFlag=CTF_UseComplexAsSimple;
                BS->InvalidatePhysicsData(); BS->CreatePhysicsMeshes();
                UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_STATIC_RECOOK %s created=%d failed=%d"),*M->GetName(),BS->bCreatedPhysicsMeshes?1:0,BS->bFailedToCreatePhysicsMeshes?1:0);
            }
        }
        Meshes.Add(M);
    }
    if(Meshes.Num()!=(WithTown?159:55))return false;
    TArray<AStaticMeshActor*> Placed;int32 I=0;
    for(const auto& T:Tiles)
    {
        if(T.Town&&!WithTown)continue;
        const FTransform X(FRotator::ZeroRotator,T.Origin);
        auto* A=World.SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(),X,nullptr,nullptr,
                                                          ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(!A){for(auto* Done:Placed)Done->Destroy();return false;}
        Placed.Add(A);
        auto* C=A->GetStaticMeshComponent();
        C->SetMobility(EComponentMobility::Movable); UStaticMesh* M=Meshes[I++]; C->SetStaticMesh(M); if(C->GetStaticMesh()!=M){for(auto* Done:Placed)Done->Destroy();return false;} C->SetMobility(EComponentMobility::Static);
        C->SetCollisionProfileName(TEXT("BlockAll"));
        C->SetCollisionEnabled(T.Visual?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryAndPhysics);
        A->Tags.Add(T.Town?TEXT("EBM_ZERMATT_STATIC_TOWN"):TEXT("EBM_ZERMATT_STATIC_TERRAIN"));
        UGameplayStatics::FinishSpawningActor(A,X);
        if(!A->GetActorLocation().Equals(T.Origin,.1)){for(auto* Done:Placed)Done->Destroy();return false;}
    }
    UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_STATIC_RUNTIME_PLACED %d; no service enabled"),Placed.Num());
    return true;
}
}


