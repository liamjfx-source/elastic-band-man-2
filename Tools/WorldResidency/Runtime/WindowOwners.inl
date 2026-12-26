// Included in DistrictStreamSubsystem.cpp after EBMDS::Candidate/Pilot.
// All lookups are graph-free. Only the preplaced far mesh may be used here.
namespace EBMDS::Packed
{
    static bool Pose(const AActor& Actor, int32 N)
    {
        const FSlot& S = Slots[N];
        const FBatch& B = Catalog::Items[N];
        return Actor.GetActorLocation().Equals(FVector(B.X,B.Y,B.Z),.6) &&
               Actor.GetActorQuat().Equals(FRotator(S.Pitch,S.Yaw,S.Roll).Quaternion(),.0001) &&
               Actor.GetActorScale3D().Equals(FVector(S.X,S.Y,S.Z),.0003);
    }

    static bool ShellOwner(AStaticMeshActor& A, int32 N)
    {
        const FSlot& S = Slots[N];
        UStaticMeshComponent* C = A.GetStaticMeshComponent();
        if (!C || !Pose(A,N) || A.ActorHasTag(TEXT("EBM_WR_MEMBER")) == S.Lead ||
            A.ActorHasTag(TEXT("EBM_WR_WINDOW")) != S.Window ||
            !C->GetStaticMesh() || C->GetCollisionEnabled() != ECollisionEnabled::NoCollision ||
            C->GetGenerateOverlapEvents() || A.GetActorEnableCollision() ||
            !C->GetStaticMesh()->GetPathName().Equals(Catalog::Items[N].Low,ESearchCase::CaseSensitive))
            return false;
        if (S.Window)
            return S.Lead && A.IsHidden() != A.ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TOWN"));
        return !A.IsHidden();
    }

    static bool Installed(UWorld& World)
    {
        // StartPlay normally performs installation after OnWorldBeginPlay.
        // Observe the completed native transaction once, outside Bind().
        int32 Ground = 0, Town = 0, Windows = 0;
        for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
        {
            const bool bTerrain = It->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN"));
            const bool bTown = It->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TOWN"));
            const bool bSocket = It->ActorHasTag(TEXT("EBM_WR_WINDOW"));
            if (!bTerrain && !bTown && !bSocket) continue;
            auto* C = It->GetStaticMeshComponent();
            if (bTerrain == bTown || !C || !C->IsRegistered() || !C->GetStaticMesh()) return false;
            if (bSocket)
            {
                if (!bTown || It->IsHidden() || It->GetActorEnableCollision() ||
                    C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision) return false;
                ++Windows;
            }
            else if (!It->GetActorEnableCollision() ||
                     C->GetCollisionEnabled()!=ECollisionEnabled::QueryAndPhysics) return false;
            Ground += int32(bTerrain);
            Town += int32(bTown);
        }
        return Ground==55 && Town==104 && Windows==37;
    }
}

namespace EBMDS
{
    bool ResolveTownVisuals(UWorld& World, bool WithTown, TMap<FString,AStaticMeshActor*>& Out)
    {
        if (!Candidate(&World)) return true; // Original H01 installer.
        if (!WithTown || !Pilot(&World) || !Out.IsEmpty()) return false;
        TMap<FName,int32> ByTag;
        for (int32 I=0; I<BatchCount; ++I)
            if (Packed::Slots[I].Window) ByTag.Add(FName(Catalog::Items[I].Tag),I);
        if (ByTag.Num()!=37) return false;
        for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
        {
            if (!It->ActorHasTag(TEXT("EBM_WR_WINDOW"))) continue;
            int32 Id = INDEX_NONE;
            for (const FName Name : It->Tags)
                if (const int32* N = ByTag.Find(Name))
                {
                    if (Id!=INDEX_NONE) return false;
                    Id = *N;
                }
            if (Id==INDEX_NONE || !It->ActorHasTag(FName(Catalog::PlanTag)) ||
                !It->ActorHasTag(TEXT("EBM_DS_PROXY")) || It->GetLevel()!=World.PersistentLevel ||
                !It->IsHidden() || !Packed::ShellOwner(**It,Id)) return false;
            const FString Key(Packed::Slots[Id].Source);
            if (Key.IsEmpty() || Out.Contains(Key)) return false;
            Out.Add(Key,*It);
        }
        return Out.Num()==37;
    }
}
