#include "EBMZermattValley.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
namespace EBMZermatt
{
namespace
{
struct FTile {const TCHAR* Mesh;FVector Origin;const TCHAR* Layer;};
const FTile Tiles[]={
#include "EBMZermattValleyTiles.inl"
};
}
bool InstallValleyVisuals(UWorld& World)
{
    if(World.GetNetMode()!=NM_Standalone||!World.GetPackage()->GetName().Contains(TEXT("/WoodlandScenery/")))return false;
    for(TActorIterator<AActor> It(&World);It;++It)if(It->ActorHasTag(TEXT("EBM_ZERMATT_VALLEY_VISUAL")))return false;
    TArray<UStaticMesh*> Meshes;
    for(const auto& T:Tiles){auto* M=LoadObject<UStaticMesh>(nullptr,T.Mesh);if(!M)return false;Meshes.Add(M);}
    TArray<AStaticMeshActor*> Placed;
    const auto Rollback=[&](){for(auto* A:Placed)if(IsValid(A))A->Destroy();return false;};
    int32 I=0;
    for(const auto& T:Tiles)
    {
        FTransform X(FRotator::ZeroRotator,T.Origin);
        auto* A=World.SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(),X,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(!A)return Rollback();Placed.Add(A);
        auto* C=A->GetStaticMeshComponent();C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Meshes[I++]);C->SetMobility(EComponentMobility::Static);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetGenerateOverlapEvents(false);C->SetCastShadow(false);
        A->Tags.Add(TEXT("EBM_ZERMATT_VALLEY_VISUAL"));A->Tags.Add(FName(T.Layer));
        UGameplayStatics::FinishSpawningActor(A,X);
        if(!A->GetActorLocation().Equals(T.Origin,.1)||C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return Rollback();
    }
    UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_VALLEY_VISUAL placed=%d visual-only, river carve and bridge collision pending"),Placed.Num());
    return true;
}
}
