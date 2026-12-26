// Watch the actual deferred /Game material, texture and other export names
// from the cold graph. Strings and weak handles never load or root an asset.
// Included inside FEBMDistrictRun.
struct FWatchedExport
{
    FSoftObjectPath Object;
    TWeakObjectPtr<UObject> Witness;
};
TArray<FWatchedExport> Exports;
TArray<TArray<int32>> PerCell;

void IndexExports()
{
    using namespace EBMDS;
    PerCell.SetNum(Count);
    for (int32 Index=0; Index<Packed::WatchCount; ++Index)
    {
        const auto& Row=Packed::Watch[Index];
        FWatchedExport& Handle=Exports.AddDefaulted_GetRef();
        Handle.Object=FSoftObjectPath(FString(Row.Path));
        for (int32 K=Row.First; K<Row.First+Row.Users; ++K)
            PerCell[Packed::Owners[K]].Add(Index);
    }
}

bool ColdAfterStart()
{
    using namespace EBMDS;
    int32 Extra=0;
    for (const auto& Batch:Catalog::Items)
        if (FSoftObjectPath(FString(Batch.High)).ResolveObject())
        {
            if (++Extra<=6)
                UE_LOG(LogEBMDistrict,Error,TEXT("WR startup mesh tag=%s"),Batch.Tag);
        }
    for (int32 N=0; N<Exports.Num(); ++N)
        if (Exports[N].Object.ResolveObject())
        {
            if (++Extra<=6)
                UE_LOG(LogEBMDistrict,Error,TEXT("WR startup export index=%d"),N);
        }
    UE_LOG(LogEBMDistrict,Display,TEXT("WR startup watched=%d pins=%d"),Exports.Num(),Extra);
    return Extra==0;
}

bool OtherPayer(int32 I,int32 First,int32 Users) const
{
    // An active peer reserves the full asset. If all users are draining,
    // keep the highest-index reservation until every witness is reclaimed.
    using namespace EBMDS;
    for (int32 K=First; K<First+Users; ++K)
    {
        const int32 J=Packed::Owners[K];
        if (J!=I && Active[J].Charged() &&
            (Active[J].Phase!=EPhase::Draining || J>I)) return true;
    }
    return false;
}

void ObserveExports(int32 I)
{
    for (const int32 Index:PerCell[I])
    {
        FWatchedExport& Item=Exports[Index];
        if (auto* Obj=Item.Object.ResolveObject()) Item.Witness=Obj;
    }
}

bool ExportsReleased(int32 I) const
{
    using namespace EBMDS;
    for (const int32 Index:PerCell[I])
    {
        const auto& Row=Packed::Watch[Index];
        if (OtherPayer(I,Row.First,Row.Users)) continue;
        const FWatchedExport& Item=Exports[Index];
        if (Item.Witness.IsValid(true,true) || Item.Object.ResolveObject()) return false;
    }
    return true;
}

void ExplainHold(int32 I) const
{
    using namespace EBMDS;
    for (const int32 Index:PerCell[I])
    {
        const auto& Row=Packed::Watch[Index];
        if (OtherPayer(I,Row.First,Row.Users)) continue;
        const FWatchedExport& Item=Exports[Index];
        if (!Item.Witness.IsValid(true,true) && !Item.Object.ResolveObject()) continue;
        UE_LOG(LogEBMDistrict,Warning,TEXT("WR retained key=%s export=%d"),Catalog::Cells[I].Key,Index);
        break;
    }
}
