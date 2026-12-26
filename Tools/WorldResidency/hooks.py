"""One-site edits against the exact #213 fit. Refuse ambiguous native drift."""
from __future__ import annotations

import codecs
from pathlib import Path
from basis import HERE, POLICY, require

API = "DistrictStream/DistrictStreamAPI.h"
RUN = "DistrictStream/DistrictStreamSubsystem.cpp"
CAT = "DistrictStream/DistrictStreamCatalog.inl"


class Unit:
    def __init__(self, ctx, key):
        self.key = key
        self.raw = (ctx.module/key).read_bytes()
        self.bom = codecs.BOM_UTF8 if self.raw.startswith(codecs.BOM_UTF8) else b""
        self.nl = "\r\n" if b"\r\n" in self.raw else "\n"
        self.src = self.raw.decode("utf-8-sig").replace("\r\n","\n")
        self.dst = self.src
        self.summary = []

    def edit(self, token, result, purpose):
        require(self.dst.count(token)==1,"Review exact source anchor in "+self.key+" for "+purpose)
        self.dst = self.dst.replace(token,result)
        self.summary.append(purpose)

    def after(self, token, body, purpose):
        self.edit(token,token+body,purpose)

    def render(self):
        require(self.src!=self.dst and self.summary,"No changes in "+self.key)
        return self.bom+self.dst.replace("\n",self.nl).encode("utf-8")


def lookup(api,rt):
    api.after("class UWorld;", "\nclass AStaticMeshActor;","window handles")
    api.after("    bool Phone(const UWorld* W);", """
    bool ResolveTownVisuals(UWorld& World, bool WithTown, TMap<FString,AStaticMeshActor*>& Out);
    using FCanopyUpdate = TFunction<void(const FVector2D&,double,int32)>;
    bool RegisterCanopy(UWorld* World, FCanopyUpdate Callback);""","ephemeral window and canopy APIs")
    rt.edit('FParse::Param(FCommandLine::Get(), TEXT("EBMDynamicDayNight"));',
            '''FParse::Param(FCommandLine::Get(), TEXT("EBMDynamicDayNight")) &&
            FParse::Param(FCommandLine::Get(), TEXT("EBMWorldResidency")) &&
            FParse::Param(FCommandLine::Get(), TEXT("EBMZermattStaticRuntime")) &&
            FParse::Param(FCommandLine::Get(), TEXT("EBMZermattTownPreview"));''',
            "additional Q flags, exact package and ticket still required")
    rt.after('#include "Misc/CommandLine.h"', '\n#include "Misc/App.h"', "identify headless captures")
    rt.after("    Data->bValid = Data->Bind(InWorld);",'''
    {
#if PLATFORM_ANDROID
        const TCHAR* Device = TEXT("Android");
#elif PLATFORM_IOS
        const TCHAR* Device = TEXT("IOS");
#elif PLATFORM_WINDOWS
        const TCHAR* Device = TEXT("Windows");
#else
        const TCHAR* Device = TEXT("Other");
#endif
        const bool Headless = !FApp::CanEverRender() || FParse::Param(FCommandLine::Get(),TEXT("nullrhi"));
        UE_LOG(LogEBMDistrict,Display,TEXT("WR native platform=%s headless=%d cooked=%d"),
            Device,int32(Headless),int32(FPlatformProperties::RequiresCookedData()));
    }''',"prevent headless and emulated captures being treated as device results")
    marker = "// No world or UObject is strongly owned here."
    rt.edit(marker,'#include "WindowOwners.inl"\n\n'+marker,"read sealed transforms and verify Alpine transaction")
    rt.after("    bool bValid = false;", """
    bool bTownReady = false;
    bool bClockObserved = false;
    TArray<TArray<TWeakObjectPtr<UObject>>> SharedMeshes;
    EBMDS::FCanopyUpdate Canopy;
    #include "ResidencyWatch.inl"""","per-world readiness and weak visual callback")
    rt.after("        Proxies.SetNum(BatchCount);","\n        SharedMeshes.SetNum(Packed::SharedCount);\n        IndexExports();",
             "weak mesh ledger for shared visual groups")
    rt.edit("            Proxies[Slot] = Mesh;", """            if (!Packed::ShellOwner(**It,Slot)) return false;
            Proxies[Slot] = Mesh;""","match every packed proxy pose and owner")
    rt.edit("            if (auto* Mesh = Proxies[N].Get()) Mesh->SetVisibility(bShow);",
            """            if (auto* Mesh = Proxies[N].Get(); Mesh && EBMDS::Packed::Slots[N].Lead)
                Mesh->SetVisibility(bShow);""",
            "only one persistent draw per cell")
    rt.edit("!Art->ActorHasTag(FName(Catalog::PlanTag))",
            "!Art->ActorHasTag(FName(I<Packed::Inherited ? Packed::ParentTag : Catalog::PlanTag))",
            "accept only exact inherited or child plan per cell")
    rt.edit("""!Art->GetActorRotation().Equals(FRotator(0., -90., 0.), .01) ||
                !Art->GetActorScale3D().Equals(FVector::OneVector, .001)""",
            "!Packed::Pose(*Art,Owner)","validate surveyed rotation and scale")
    rt.edit("            S.Witnesses.Emplace(Mesh->GetStaticMesh());", """            const int32 Shared = Packed::Slots[Owner].Shared;
            if (Shared==INDEX_NONE) S.Witnesses.Emplace(Mesh->GetStaticMesh());
            else
            {
                auto& Refs=SharedMeshes[Shared];
                Refs.RemoveAll([](const auto& Weak){ return !Weak.IsValid(true,true); });
                Refs.AddUnique(TWeakObjectPtr<UObject>(Mesh->GetStaticMesh()));
            }""","observe each shared mesh generation without pinning the level")
    marker="            // ResolveObject never loads a package. Catch a mesh pinned outside"
    rt.edit(marker,"""            const auto& Slot=Packed::Slots[N];
            if (Slot.Shared!=INDEX_NONE)
            {
                if (OtherPayer(I,Slot.First,Slot.Users)) continue;
                for (const auto& Weak:SharedMeshes[Slot.Shared])
                    if (Weak.IsValid(true,true)) return false;
            }
"""+marker,"hold the last shared charge until GC and path resolution both clear")
    rt.after("        if (Ready.Num() != C.Count) return false;","\n        ObserveExports(I);",
             "capture weak object witnesses for cell-only native exports")
    rt.after("        if (S.Stream.IsValid(true, true) || S.Scene.IsValid(true, true)) return false;",
             "\n        if (!ExportsReleased(I)) return false;","retain the final material and texture charge")
    rt.after("                    S.bWarned = true;","\n                    ExplainHold(I);",
             "locate a pinned export by private ledger index")
    rt.edit("""        for (auto* Mesh : Ready)
        {""","""        for (auto* Mesh : Ready)
        {
            if (I >= Packed::Inherited) break;""","only Meridian participates in the Meridian material clock")
    rt.after("    if (!W || W->bIsTearingDown) return;", """
    if (!Data->bTownReady)
    {
        Data->bTownReady = EBMDS::Packed::Installed(*W) && Data->ColdAfterStart();
        if (!Data->bTownReady)
        {
            Data->bValid = false;
            UE_LOG(LogEBMDistrict, Error, TEXT("WR hold incomplete Alpine installation or late startup pin"));
            if (Data->AtlasAction) Data->AtlasAction(EBMDS::EAtlasState::Expired);
            Data->AtlasAction = nullptr;
            return;
        }
        UE_LOG(LogEBMDistrict, Display,
            TEXT("WR installed ground=55 solid=67 windows=37 seal=%s"), EBMDS::Catalog::Seal);
    }""","require complete ground and town transaction before movement pins or streaming")
    rt.edit("            Clock = EBMDS::FindClock(W);",'''            Clock = EBMDS::FindClock(W);
            if (bClockObserved != Clock.IsValid())
            {
                bClockObserved=Clock.IsValid();
                UE_LOG(LogEBMDistrict,Display,TEXT("WR clock single=%d"),int32(bClockObserved));
            }''',"report actual clock ownership transitions without creating a clock")
    rt.edit("        if (R->bPressure) return false;",
            "        if (!R->bTownReady || R->bPressure) return false;","hold travel until support installed")
    rt.edit("            if (FreeCommit <= L.CommitReserve + Pending) return false;",
            "            if (FreeCommit <= L.CommitReserve + Pending + Packed::CanopyReserve) return false;",
            "commit reserve for canopy and pending loads")
    rt.edit("return FreePhysical > L.PhysicalReserve + Pending;",
            "return FreePhysical > L.PhysicalReserve + Pending + Packed::CanopyReserve;",
            "physical reserve for canopy and pending loads")


def alpine(unit):
    require(all(s in unit.src for s in ("bool Town;bool Visual;","WithTown?159:55",
            "EBM_ZERMATT_STATIC_TERRAIN","EBM_ZERMATT_STATIC_TOWN","ESpawnActorCollisionHandlingMethod::AlwaysSpawn",
            "ECollisionEnabled::QueryAndPhysics","EBMZermattStaticTiles.inl","Meshes[I++]")),
            "Review original 159-entry installation and collision contract")
    unit.after('#include "EBMZermattStaticRuntime.h"','\n#include "'+API+'"',"existing district API")
    unit.edit("    TArray<UStaticMesh*> Meshes;", """    TMap<FString,AStaticMeshActor*> StreamedWindows;
    if(!EBMDS::ResolveTownVisuals(World,WithTown,StreamedWindows))return false;
    TSet<FString> MatchedWindows;
    TArray<UStaticMesh*> Meshes;""","all visual sockets required before loading a single solid")
    unit.edit("        UStaticMesh* M=LoadObject<UStaticMesh>(nullptr,T.Mesh);",
              """        UStaticMesh* M=nullptr;
        if(T.Town && T.Visual && !StreamedWindows.IsEmpty())
        {
            const FString Key(T.Mesh);
            auto* Socket=StreamedWindows.FindRef(Key);
            if(!IsValid(Socket)||MatchedWindows.Contains(Key)||
               !Socket->GetActorLocation().Equals(T.Origin,.1))return false;
            MatchedWindows.Add(Key);
            M=Socket->GetStaticMeshComponent()->GetStaticMesh();
        }
        else M=LoadObject<UStaticMesh>(nullptr,T.Mesh);""","replace only visual table loads in the approved copy")
    unit.edit("    TArray<AStaticMeshActor*> Placed;int32 I=0;", """    if(MatchedWindows.Num()!=StreamedWindows.Num())return false;
    TArray<AStaticMeshActor*> Placed;int32 I=0;""","reject mismatched private table")
    unit.edit("        const FTransform X(FRotator::ZeroRotator,T.Origin);",
              """        if(T.Town && T.Visual && !StreamedWindows.IsEmpty()){++I;continue;}
        const FTransform X(FRotator::ZeroRotator,T.Origin);""","preserve the original mesh index and solid placement")
    unit.edit('    UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_STATIC_RUNTIME_PLACED %d; no service enabled"),Placed.Num());',
              '''    if(!StreamedWindows.IsEmpty())
    {
        if(Placed.Num()!=122 || I!=159)
        {
            for(auto* Done:Placed)Done->Destroy();
            return false;
        }
        for(const auto& Entry:StreamedWindows)
            if(!IsValid(Entry.Value))
            {
                for(auto* Done:Placed)Done->Destroy();
                return false;
            }
        for(const auto& Entry:StreamedWindows)
        {
            Entry.Value->Tags.AddUnique(FName(TEXT("EBM_ZERMATT_STATIC_TOWN")));
            Entry.Value->SetActorHiddenInGame(false);
        }
        UE_LOG(LogTemp,Display,TEXT("WR alpine commit native=%d sockets=%d"),Placed.Num(),StreamedWindows.Num());
    }
    UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_STATIC_RUNTIME_PLACED %d; no service enabled"),Placed.Num()+StreamedWindows.Num());''',
              "only expose window actors after complete terrain and building placement")

def forest(rt,unit):
    require(all(key in unit.src for key in ("EBMZermattForestPreview","EBM_ZERMATT_STATIC_TERRAIN",
            "Trunks.Num()!=Count","Proxy->GetInstanceCount()==Count",
            "Proxy->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block)",
            "Proxy->SetCollisionResponseToChannel(ECC_Camera,ECR_Block)",
            "Component->AddInstances(Rows[Variant],false,false,false);")),
            "Review original tree filtering and trunk contract")
    unit.after('#include "R48Forest.h"','\n#include "../'+API+'"',"existing per-world observer")
    token = "bool Install(AActor& Railway,UMaterialInterface* Surface)"
    unit.edit(token,'#include "../DistrictStream/LocalCanopy.inl"\n\n'+token,
              "use existing variant palette and model builder")
    unit.edit("    int32 Count=0;",'''    const bool Local=Integrated && EBMDS::Pilot(Railway.GetWorld());
    TSharedPtr<FLocalCanopy> FineSet;
    if(Local && !EBMDS::Phone(Railway.GetWorld()) &&
        !FParse::Param(FCommandLine::Get(),TEXT("EBMStreamProxiesOnly")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("EBMCoarseTrees")))
    {
        FineSet=MakeShared<FLocalCanopy>();
        FineSet->Owner=&Railway;
        FineSet->Surface=Surface;
    }
    int32 Count=0;''',"only the active integrated desktop child can opt into near twigs")
    marker = "        auto* Model=MakeModel(Railway,Surface,Variant,Fine);"
    unit.edit(marker,"        if(Local && Fine)continue;\n"+marker,
              "remove the original world-sized second instance layer in Q")
    unit.edit("        Component->SetCastShadow(!Fine);",
              "        Component->SetCastShadow(!Fine && !(Local && EBMDS::Phone(Railway.GetWorld())));",
              "remove forest shadow passes on phone tier only")
    unit.after("        if(!Fine)Count+=Component->GetInstanceCount();",
               "\n        if(!Fine && FineSet)FineSet->Index(Variant,Component);",
               "index only filtered, already registered coarse transforms")
    unit.edit("        return Proxy->GetInstanceCount()==Count;",'''        if(Proxy->GetInstanceCount()!=Count)return false;
        if(Local)
        {
            const bool Attached=FineSet && FineSet->WithinIndexBudget() && FineSet->Indexed==Count &&
                EBMDS::RegisterCanopy(Railway.GetWorld(),
                    [FineSet](const FVector2D& Centre,double Time,int32 Limit)
                    { FineSet->Update(Centre,Time,Limit); });
            UE_LOG(LogTemp,Display,TEXT("WR forest coarse=%d trunks=%d local=%d"),Count,Proxy->GetInstanceCount(),int32(Attached));
        }
        return true;''',"enroll only after the full trunk witness, retaining the coarse fallback")
    rt.after("        const auto Eye = Observe(W, Now);",'''
        if (Canopy)
        {
            const bool bFine = Eye.bValid && !bProxyOnly && !bPressure && Clock.IsValid() &&
                Eye.Zoom < 24000. && !W.IsPaused();
            Canopy(Eye.Camera,Now,bFine ? Packed::FineLimit : 0);
        }''',"use existing view, pause, zoom and pressure policy")
    rt.edit("    Data.Reset();",'''    if (Data && Data->Canopy)
    {
        if (GetWorld() && !GetWorld()->bIsTearingDown)
            Data->Canopy(FVector2D::ZeroVector,FPlatformTime::Seconds(),0);
        Data->Canopy = nullptr;
    }
    Data.Reset();''',"release the optional callback before world destruction")
    token="    bool Service(const UWorld* W)"
    rt.edit(token,'''    bool RegisterCanopy(UWorld* W, FCanopyUpdate Callback)
    {
        auto* R=Current(W);
        if (!Pilot(W) || !R || !R->bValid || R->bProxyOnly || R->Canopy ||
            !Callback || Packed::FineLimit<=0 || Catalog::IsPhone) return false;
        R->Canopy=MoveTemp(Callback);
        return true;
    }

'''+token,"one registration on the existing per-world subsystem")


def edits(ctx):
    files = {key:Unit(ctx,key) for key in (RUN, API, POLICY["window_loader"], POLICY["tree_source"])}
    lookup(files[API],files[RUN])
    alpine(files[POLICY["window_loader"]])
    forest(files[RUN],files[POLICY["tree_source"]])
    return files
