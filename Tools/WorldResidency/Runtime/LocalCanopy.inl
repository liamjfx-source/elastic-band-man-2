// Included inside R48Forest in the isolated native fit. A weak index of the
// already accepted coarse instances replaces the permanent second forest.
// Neither terrain filtering, walk-route tests nor the trunk array use this.
namespace
{
struct FLocalCanopy
{
    static constexpr double Grid = 6400.;
    static constexpr double Radius = 10600.;
    static constexpr int32 Varieties = R48Canopy::Variants;
    struct FKey
    {
        int32 Kind;
        int32 Instance;
    };
    struct FNear
    {
        FKey Key;
        double Range;
    };
    struct FLayer
    {
        TWeakObjectPtr<UInstancedStaticMeshComponent> Coarse;
        TWeakObjectPtr<UInstancedStaticMeshComponent> Fine;
        TArray<TWeakObjectPtr<UObject>> Retiring;
        TArray<int32> Slots;
    };

    TWeakObjectPtr<AActor> Owner;
    TWeakObjectPtr<UMaterialInterface> Surface;
    FLayer Layers[Varieties];
    TMap<FIntPoint,TArray<FKey>> Cells;
    int32 Indexed = 0;
    int32 PreviousCount = 0;
    double Next = 0.;
    bool bBad = false;

    static FIntPoint Cell(const FVector2D& P)
    {
        return FIntPoint(FMath::FloorToInt(P.X/Grid),FMath::FloorToInt(P.Y/Grid));
    }

    void Index(int32 Kind, UInstancedStaticMeshComponent* C)
    {
        if (bBad || !IsValid(C) || !C->IsRegistered() ||
            C->GetInstanceCount()>160000-Indexed) { bBad=true; return; }
        Layers[Kind].Coarse=C;
        for (int32 I=0; I<C->GetInstanceCount(); ++I)
        {
            FTransform T;
            if (!C->GetInstanceTransform(I,T,true)) { bBad=true; return; }
            auto& Bucket = Cells.FindOrAdd(Cell(EBMDS::XY(T.GetLocation())));
            Bucket.Add(FKey{Kind,I});
            ++Indexed;
            if (Cells.Num()>10000) { bBad=true; return; }
        }
    }

    bool WithinIndexBudget() const
    {
        int64 Size = static_cast<int64>(Cells.GetAllocatedSize());
        for (const auto& It:Cells) Size += static_cast<int64>(It.Value.GetAllocatedSize());
        return !bBad && Indexed>0 && Size<=4LL*1024*1024;
    }

    void Drop(int32 Kind)
    {
        auto& Layer=Layers[Kind];
        if (auto* C=Layer.Fine.Get())
        {
            Layer.Retiring.Emplace(C);
            if (auto* M=C->GetStaticMesh()) Layer.Retiring.Emplace(M);
            for (int32 I=0; I<C->GetNumMaterials(); ++I)
                if (auto* Paint=Cast<UMaterialInstanceDynamic>(C->GetMaterial(I)))
                    Layer.Retiring.Emplace(Paint);
            C->ClearInstances();
            if (auto* Rail=Owner.Get()) Rail->RemoveInstanceComponent(C);
            C->DestroyComponent();
        }
        Layer.Fine.Reset();
        Layer.Slots.Reset();
    }

    UInstancedStaticMeshComponent* Create(int32 Kind)
    {
        FLayer& Layer=Layers[Kind];
        auto* Rail=Owner.Get();
        auto* Base=Surface.Get();
        if (!Rail || !Base || !Layer.Coarse.IsValid()) return nullptr;
        for (const auto& Pending:Layer.Retiring)
            if (Pending.IsValid(true,true)) return nullptr; // one generation per variant
        Layer.Retiring.Reset();
        auto* Model=MakeModel(*Rail,Base,Kind,true);
        if (!Model) { bBad=true; return nullptr; }
        auto* C=NewObject<UInstancedStaticMeshComponent>(Rail,NAME_None,RF_Transient);
        Rail->AddInstanceComponent(C);
        Layer.Fine=C;
        C->SetupAttachment(Rail->GetRootComponent());
        C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->SetGenerateOverlapEvents(false);
        C->SetCullDistances(4800,8200);
        C->SetCastShadow(false);
        C->SetStaticMesh(Model);
        if (C->GetStaticMesh()!=Model) { bBad=true; Drop(Kind); return nullptr; }
        for (int32 I=1; I<R48Canopy::Tones; ++I)
        {
            const uint32 RGB=R48Canopy::Palette[Kind][I];
            const FColor Colour(static_cast<uint8>(RGB>>16),static_cast<uint8>(RGB>>8),static_cast<uint8>(RGB));
            auto* Paint=UMaterialInstanceDynamic::Create(Base,Rail);
            if (!Paint) { bBad=true; Drop(Kind); return nullptr; }
            Paint->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Colour));
            C->SetMaterial(I-1,Paint);
        }
        C->RegisterComponent();
        if (!C->IsRegistered()) { bBad=true; Drop(Kind); return nullptr; }
        return C;
    }

    void Update(const FVector2D& Centre, double Time, int32 Limit)
    {
        if (Limit<=0 || bBad || !Owner.IsValid() || !Surface.IsValid() || Centre.ContainsNaN())
        {
            for (int32 V=0;V<Varieties;++V) Drop(V);
            if (PreviousCount) UE_LOG(LogTemp,Display,TEXT("WR canopy rows=0 dropped=1"));
            PreviousCount=0;
            Next=0.;
            return;
        }
        if (Time<Next) return;
        Next=Time+.35;
        TArray<FNear> Found;
        const FIntPoint Key=Cell(Centre);
        for (int32 I=-2; I<=2; ++I)
        for (int32 J=-2; J<=2; ++J)
        {
            auto* Pool=Cells.Find(Key+FIntPoint(I,J));
            if (!Pool) continue;
            for (const FKey& P:*Pool)
            {
                auto* Base=Layers[P.Kind].Coarse.Get();
                FTransform T;
                if (!Base || !Base->GetInstanceTransform(P.Instance,T,true)) continue;
                const double Range=(EBMDS::XY(T.GetLocation())-Centre).SizeSquared();
                if (Range<=Radius*Radius) Found.Add(FNear{P,Range});
            }
        }
        Found.Sort([](const FNear& A,const FNear& B)
        {
            if (A.Range!=B.Range) return A.Range<B.Range;
            return A.Key.Kind!=B.Key.Kind ? A.Key.Kind<B.Key.Kind : A.Key.Instance<B.Key.Instance;
        });
        TArray<int32> Selected[Varieties];
        const int32 Count=FMath::Min(Limit,Found.Num());
        for (int32 I=0; I<Count; ++I)
            Selected[Found[I].Key.Kind].Add(Found[I].Key.Instance);

        // Release outgoing slots before refilling. Reuse unchanged groups.
        for (int32 V=0; V<Varieties; ++V)
        {
            auto& Layer=Layers[V];
            Selected[V].Sort();
            if (Selected[V].IsEmpty()) { Drop(V); continue; }
            if (Layer.Slots!=Selected[V])
            {
                if (auto* C=Layer.Fine.Get()) C->ClearInstances();
                Layer.Slots.Reset();
            }
        }
        int32 Active=0;
        bool Built=false;
        for (int32 V=0; V<Varieties && !bBad; ++V)
        {
            FLayer& Layer=Layers[V];
            if (Selected[V].IsEmpty() || !Layer.Coarse.IsValid()) continue;
            auto* C=Layer.Fine.Get();
            // One small procedural variant at a time. No asset loads.
            if (!C && !Built) { C=Create(V); Built=(C!=nullptr); }
            if (!C) continue;
            if (Layer.Slots!=Selected[V])
            {
                TArray<FTransform> Instances;
                Instances.Reserve(Selected[V].Num());
                for (int32 Slot:Selected[V])
                {
                    FTransform T;
                    if (!Layer.Coarse->GetInstanceTransform(Slot,T,false)) { bBad=true; break; }
                    Instances.Add(T);
                }
                if (bBad) break;
                C->AddInstances(Instances,false,false,false);
                if (C->GetInstanceCount()!=Instances.Num()) { bBad=true; break; }
                Layer.Slots=MoveTemp(Selected[V]);
            }
            Active+=C->GetInstanceCount();
        }
        if (Active>Limit || bBad)
        {
            bBad=true;
            for (int32 V=0; V<Varieties; ++V) Drop(V);
            UE_LOG(LogTemp,Warning,TEXT("WR canopy fell back to coarse forest"));
            Active=0;
        }
        if ((Active==0)!=(PreviousCount==0) || (Active==Limit && PreviousCount!=Limit))
            UE_LOG(LogTemp,Display,TEXT("WR canopy rows=%d limit=%d indexed=%d"),Active,Limit,Indexed);
        PreviousCount=Active;
    }
};
}
