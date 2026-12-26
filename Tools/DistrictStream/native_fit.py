"""Generate a reviewable #208 private overlay, refusing ambiguous host anchors.

The default emits a private overlay. Only --apply fits the reviewed project.
No repo checkout or Unreal invocation.
"""
from __future__ import annotations

import argparse
import codecs
import difflib
from pathlib import Path
import re

from freeze import freeze
from streamkit import HERE, digest, private, read, require, write

MODULE = "Source/ElasticBandManV2/"
API = "DistrictStream/DistrictStreamAPI.h"


class Edit:
    def __init__(self, project, name):
        self.name = name
        self.path = project / MODULE / name
        raw = self.path.read_bytes()
        self.bom = raw.startswith(codecs.BOM_UTF8)
        self.nl = "\r\n" if b"\r\n" in raw else "\n"
        self.src = raw.decode("utf-8-sig").replace("\r\n", "\n")
        self.out = self.src
        self.notes = []
        require("EBMDS::" not in self.src and API not in self.src, "Already fitted " + name)

    def once(self, before, after, why):
        n = self.out.count(before)
        require(n == 1, "%s needs one anchor for %s, got %d" % (self.name, why, n))
        self.out = self.out.replace(before, after, 1)
        self.notes.append(why)

    def unique(self, expression, why):
        hits = list(re.finditer(expression, self.out, re.M))
        require(len(hits) == 1, "%s needs exactly one %s, got %d" % (self.name, why, len(hits)))
        return hits[0]

    def insert(self, expression, code, why, before=True):
        hit = self.unique(expression, why)
        at = hit.start() if before else hit.end()
        self.out = self.out[:at] + code + self.out[at:]
        self.notes.append(why)

    def include(self):
        # Keep the matching native header first. Never include inside an .inl namespace.
        match = re.search(r'^#include\s+["<][^>\n"]+[>"][^\n]*\n', self.out, re.M)
        require(match, "Missing include group " + self.name)
        # Optional native modules can wrap the whole file in __has_include.
        # All inserted calls remain inside the same guard.
        relative = "../" * (len(Path(self.name).parts)-1) + API
        self.out = self.out[:match.end()] + '#include "' + relative + '"\n' + self.out[match.end():]

    def bytes(self):
        return (codecs.BOM_UTF8 if self.bom else b"") + self.out.replace("\n", self.nl).encode("utf-8")


def identity(edit, project):
    h01 = read(HERE / "STAGE.json")["host"]
    lit = 'TEXT("' + h01 + '")'
    # Scope each presentation gate individually. No wholesale path rewrite.
    atlas = "EBMMeridianMapIndexOptimized.inl"
    owner = [p for p in (project / MODULE).rglob("*.cpp")
             if atlas in p.read_text(encoding="utf-8-sig", errors="replace")]
    require(len(owner) == 1, "Locate the one native atlas owner before fitting")
    edit(owner[0].relative_to(project / MODULE).as_posix()).notes.append("declare in outer atlas unit")
    table = edit(atlas, False)
    original = "Package==" + lit
    table.once(original, "(" + original + " || EBMDS::Pilot(&World))", "same static geographic index")
    require("HorizonChild" in table.out and "EBM_HORIZON_DawnLoom" in table.out, "Expected #201 atlas")

    light = edit("MeridianFuture/EBMMeridianLighting.cpp")
    light.once(original, "(" + original + " || EBMDS::Pilot(Owner.GetWorld()))", "approved child beams")
    light.insert(r'^[ \t]*const int32 Count=\s*\n(?=\s*MeridianOptics::Marquee)',
                 "        EBMDS::Phone(GetWorld()) ? 0 :\n", "phone emulation beam ceiling", False)
    require("EBMH01Night::Offer" in light.out and "PLATFORM_ANDROID" in light.out,
            "Expected #208 fitted lamp pool")

    night = edit("MeridianFuture/H01Night.h")
    night.insert(r'inline bool Enabled\(UWorld\* World\)\s*\{\n',
                 '        if (EBMDS::Pilot(World)) return !FParse::Param(FCommandLine::Get(), '
                 'TEXT("EBMH01LegacyNight"));\n', "keep native H01 check and add sealed child", False)
    exposure = edit("EBMZermattExposure.cpp")
    original = "W->GetPackage()->GetName()==" + lit
    exposure.once(original, "(" + original + " || EBMDS::Pilot(W))", "night bias ownership only")
    require("H01PlayerFill" in exposure.out, "Expected final #208 exterior fill")
    # Do not edit the day/night cycle, camera grade, fill intensity or #209 QA.

    air = edit("MeridianPassage/H01Passage.cpp")
    old = "!W.GetPackage()->GetName().Equals(H01Plan::Package,ESearchCase::CaseSensitive)"
    air.once(old, "(" + old + " && !EBMDS::Service(&W))", "D01/D02 opt-in in addition to original air ticket")
    gate = "IFileManager::Get().FileSize(*Map)!=H01Plan::MapBytes"
    air.once(gate, "!EBMDS::Service(&W) && " + gate, "child checks its own sealed length")
    require("Art.IsEmpty()" in air.out and "Structures==964" in air.out and
            "Cab->Corridor" in air.out and "EBMH01Air=" in air.out, "Missing service geometry checks")
    shop = edit("KitePost/EBMKitePost.cpp")
    old = "!World->GetPackage()->GetName().Equals(H01Makers::Package,ESearchCase::CaseSensitive)"
    shop.once(old, "(" + old + " && !EBMDS::Service(World))", "D01/D02 opt-in plus shop ticket")
    old = "return IFileManager::Get().FileSize(*File)==H01Makers::Bytes;"
    shop.once(old, "return EBMDS::Service(World) || IFileManager::Get().FileSize(*File)==H01Makers::Bytes;",
              "child verified independently after original shop ticket")
    require("FittedShop(" in shop.out and "EBMH01Shops=" in shop.out, "Missing counter protections")


def atlas_hooks(edit):
    ui = edit("EBMUnifiedAtlas.cpp")
    ui.insert(r'void AEBMController::ClickUnifiedAtlas\([^\n]*\)\s*\{\n',
              " EBMDS::Clear(GetWorld(),EBMDS::EIntent::Atlas);\n", "cancel previous confirmation", False)
    old = "if(FEBMDevAtlas::Enabled(GetWorld()))DevAtlasTarget=WorldAt;"
    ui.once(old, """if(FEBMDevAtlas::Enabled(GetWorld()))
 {
     DevAtlasTarget=WorldAt;
     EBMDS::Prime(GetWorld(),WorldAt,EBMDS::EIntent::Atlas);
 }""", "prime only a valid developer pin")
    dev = edit("EBMDevAtlas.cpp")
    require("FindTravelFloor(*Hero,Sheet,Requested,Landing)" in dev.src and
            "FEBMDevAtlas::MeridianGroundActor" in dev.src, "Need #208 real ground resolver")
    dev.insert(r'^[ \t]*Hero->CancelElasticPowers\(\);(?=\s*if\s*\(\s*!Hero->TeleportTo\(Landing)',
               r'''        // No authority, state change, cancellation or movement before readiness.
        const FVector2D StreamFoot=EBMDS::XY(Landing);
        if(!EBMDS::CanArrive(GetWorld(),StreamFoot,EBMDS::EIntent::Atlas))
        {
            DevAtlasNotice=TEXT("Preparing that street. Close the map to cancel.");
            const TWeakObjectPtr<AEBMController> StreamPC(this);
            const TWeakObjectPtr<AEBMCharacter> StreamHero(Hero);
            const FVector StreamOrigin=Hero->GetActorLocation();
            EBMDS::AwaitPin(GetWorld(),StreamFoot,
                [StreamPC,StreamHero,StreamOrigin,Requested](EBMDS::EAtlasState State)
                {
                    auto* Controller=StreamPC.Get();
                    auto* Character=StreamHero.Get();
                    if(!Controller || !Character || !Controller->IsLocalController() ||
                       Controller->GetPawn()!=Character || !Controller->bMiniMapExpanded ||
                       !FEBMDevAtlas::Enabled(Controller->GetWorld()) ||
                       !Controller->DevAtlasTarget.IsSet() ||
                       !Controller->DevAtlasTarget.GetValue().Equals(Requested,.1)) return false;
                    if(State==EBMDS::EAtlasState::Expired ||
                       !Character->GetActorLocation().Equals(StreamOrigin,50.))
                    {
                        Controller->DevAtlasNotice=TEXT("Trip cancelled. Choose a clear landing again.");
                        return false;
                    }
                    if(State==EBMDS::EAtlasState::Ready)
                    {
                        int32 SX=0,SY=0;
                        Controller->GetViewportSize(SX,SY);
                        if(SX<=0 || SY<=0) return false;
                        const FEBMMiniMapOverview SheetNow(SX,SY);
                        Controller->MiniMapRegionDetail=FEBMDevAtlas::Tab;
                        Controller->ClickDeveloperAtlas(FEBMDevAtlas::Button(SheetNow),SheetNow);
                        Controller->MiniMapRegionDetail=0;
                    }
                    return true;
                });
            return;
        }
''', "one-shot confirmed pin with weak owner and real floor revalidation")

def movement(edit, source, notes):
    ping = edit("StretchTargeting/EBMPingControls.cpp")
    ping.insert(r'^[ \t]*StretchChargeFraction\s*=\s*float\(PingDriver.Charge\(\)\);',
                r'''
            const auto& StreamAim=PingDriver.Preview();
            if(StreamAim.bHasSurface)
                EBMDS::Prime(GetWorld(),EBMDS::XY(StreamAim.LandingSurface),EBMDS::EIntent::Stretch);
            else EBMDS::Clear(GetWorld(),EBMDS::EIntent::Stretch);''', "preload cursor landing while charging", False)

    cab = edit("MeridianTaxi/SkyTaxiTrip.cpp")
    cab.insert(r'^[ \t]*End\s*=\s*Stops\[Goal\]\.Stand;',
               '\n    EBMDS::Prime(GetWorld(),EBMDS::XY(End.GetLocation()),EBMDS::EIntent::Stop);',
               "board actual service", False)
    cab.insert(r'^[ \t]*const FVector A=Start.GetLocation\(\),B=End.GetLocation\(\);',
               r'''
    if(Trip==ETrip::Cross && Duration>0.)
    {
        const double Ahead=SkyCabTrip::Ease(FMath::Clamp((Time+4.)/Duration,0.,1.));
        EBMDS::Prime(GetWorld(),EBMDS::XY(FMath::Lerp(A,B,Ahead)),EBMDS::EIntent::Route);
    }
    if(Trip==ETrip::Lower)
        EBMDS::Prime(GetWorld(),EBMDS::XY(B),EBMDS::EIntent::Stop);''', "actual flight segment", False)
    cab.insert(r'^[ \t]*if\(Trip==ETrip::Boarding\) return;(?=\s*if\(bBus\))',
               r'''
    if(!EBMDS::CanArrive(GetWorld(),EBMDS::XY(End.GetLocation()),EBMDS::EIntent::Stop))
    {
        Blocked(TEXT("Preparing the stop. Wait or return free."));
        return;
    }''', "skip holds the existing quote, hull, collision and seat", False)
    cab.insert(r'^[ \t]*bReturn=true;\s*(?=if\(bBus\))',
               r'''EBMDS::Prime(GetWorld(),EBMDS::XY(Start.GetLocation()),EBMDS::EIntent::Stop);
    ''', "never disable the collision-verified free escape", False)
    cab.insert(r'^[ \t]*const FTransform& Destination=Stops\[Port\]\.Stand;',
               r'''
    // A continuous journey can arrive between two pressure samples. Hold
    // the seat and existing quote through the last door frame as well.
    if(!bReturn && !EBMDS::CanArrive(GetWorld(),EBMDS::XY(Destination.GetLocation()),EBMDS::EIntent::Stop))
    {
        Blocked(TEXT("Preparing the stop. Wait or return free."));
        return;
    }''', "normal and express dismount before door, floor and payment checks", False)
    require("Receipt.Settle" in cab.src and "Quote.Current" in cab.src and
            "Bus->Drive" in cab.src and "TryAlight()" in cab.src, "Use the joined #204 host")

    bus = edit("CityBus/EBMBusCabin.cpp")
    bus.insert(r'^[ \t]*if\(!A\.Equals\(Root->GetComponentTransform\(\),\.05\)\) return EStep::Waiting;',
               r'''
    if(!Skip)
    {
        double StreamCap=0.;
        const double StreamArc=FMath::Min(End,Arc+FMath::Clamp(Speed*5.,2400.,32000.));
        const FVector StreamPoint=Route.At(StreamArc,StreamCap).GetLocation();
        EBMDS::Prime(Hero.GetWorld(),EBMDS::XY(StreamPoint),EBMDS::EIntent::Route);
    }''', "preload along the bus graph instead of a chord across a bend", False)
    bus.insert(r'^[ \t]*if\(!Dock\(Hero,Route\.Arrival\)\) return EStep::Waiting;',
               r'''        if(!EBMDS::CanArrive(Hero.GetWorld(),EBMDS::XY(Route.Arrival.GetLocation()),EBMDS::EIntent::Stop))
            return EStep::Waiting;
''', "recheck after the multi-frame bus skip sweep")

    # The terrain and every route are continuously resident in this pilot.
    # Optional older releases can lack a named Alpine module. Record this,
    # leaving actual seat/vehicle velocity prediction in force for them.
    def optional(name, anchor, code, description, tokens=()):
        path = source / name
        if path.is_file():
            content = path.read_text(encoding="utf-8-sig")
            if len(list(re.finditer(anchor, content, re.M))) == 1 and all(k in content for k in tokens):
                edit(name).insert(anchor, code, description, False)
                return
        notes.append(name + " uses measured seat motion only. Review before extracting collision here.")

    optional("EBMAlpineRidgeLift.cpp",
             r'^[ \t]*const FVector RidePosition=ChairOrigin\(\*S,T,S->Direction\);',
             r'''
    if(bRiding)
    {
        const double LeadT=FMath::Clamp(T+(S->Direction==1?.16:-.16),0.,1.);
        EBMDS::Prime(Hero.GetWorld(),EBMDS::XY(ChairOrigin(*S,LeadT,S->Direction)),EBMDS::EIntent::Route);
        EBMDS::Prime(Hero.GetWorld(),EBMDS::XY(S->Direction==1?S->UpperWalk:S->LowerWalk),EBMDS::EIntent::Stop);
    }''', "chair route and real dismount", ("bRiding", "S->UpperWalk"))
    optional("EBMZermattGondolas.cpp",
             r'^[ \t]*const double Phase=R.At==0\?U:1\.-U;R.Cabin->SetActorTransform\(Sample\(R,Phase\*R.Length\)\);',
             r'''
 if(auto* StreamRider=R.Hero.Get())
 {
     const double LeadT=FMath::Clamp(Phase+(R.At==0?.12:-.12),0.,1.);
     EBMDS::Prime(StreamRider->GetWorld(),EBMDS::XY(Sample(R,LeadT*R.Length).GetLocation()),EBMDS::EIntent::Route);
     EBMDS::Prime(StreamRider->GetWorld(),EBMDS::XY(R.Stops[R.Dest].Pad),EBMDS::EIntent::Stop);
 }''', "gondola cable and real exit", ("R.Stops[R.Dest].Pad",))
    optional("AlpineRail/EBMGornergratRail.cpp",
             r'^[ \t]*const auto Pose=R.Car.frame\(R.Track,R.Train.distance\(\)\);',
             r'''
    const double StreamAhead=R.Train.distance()+R.Train.way()*12000.;
    const FVector StreamRail=GetActorLocation()+EBMNativeR48::Point(R.Track.at(StreamAhead));
    EBMDS::Prime(GetWorld(),EBMDS::XY(StreamRail),EBMDS::EIntent::Route);''',
             "occupied train centreline in the current service direction",
             ("R.Train.way()", "EBMNativeR48::Point(", "R.Track.at("))

    home = source / "HomeRide/EBMReturnStop.cpp"
    if home.is_file():
        ride = edit("HomeRide/EBMReturnStop.cpp")
        ride.insert(r'^[ \t]*EBMJourney::FChange Trip\(H\);',
                    r'''    if(!EBMDS::CanArrive(H.GetWorld(),EBMDS::XY(Destination.Centre),EBMDS::EIntent::Stop))
        return TEXT("Preparing the road home. Try again shortly. No fare taken.");
''', "before private home trip debit")
    else:
        notes.append("No HomeRide module. No new fare or travel method enabled.")

def stage_overlay(stage, project):
    report = freeze(stage, project, True)
    source = project / MODULE
    require(source.is_dir() and not (source / "DistrictStream").exists(),
            "Use an unfitted copy of the native #208 source")
    edits, notes = {}, []

    def edit(name, include=True):
        if name not in edits:
            unit = Edit(project, name)
            if include:
                unit.include()
            edits[name] = unit
        return edits[name]

    identity(edit, project)
    atlas_hooks(edit)
    movement(edit, source, notes)
    # Report private drift instead of guessing how any additional package gate
    # is intended to work. Static labels, QA fixtures and generated tickets
    # can legitimately mention the original map.
    review, risks, reference = {}, {}, {}
    # The latest public native receipts precede the private #208 build.
    # Distinguish line endings from true drift. Never reset private improvements.
    for path, expected in read(HERE / "STAGE.json")["native_reference"].items():
        local = project / path
        actual = digest(local) if local.is_file() else None
        normalized = None
        if actual and actual != expected:
            import hashlib
            normalized = hashlib.sha256(local.read_bytes().replace(b"\r\n", b"\n")).hexdigest()
        if actual != expected:
            reference[path] = dict(expected=expected, actual=actual,
                                   status="line endings" if normalized == expected else "review native drift")
    # A line index for the incoming owner, never an automatic rewrite.
    # Include global scans that do not use a recognisable Meridian tag.
    kinds = {
        "world_search": r"TActorIterator\s*<|GetAllActors|GetAllComponents|\bGetActorOfClass|PersistentLevel->Actors",
        "loader_or_root": r"\b(?:LoadObject|StaticLoadObject|LoadSynchronous|TryLoad|RequestAsyncLoad|AddToRoot|FStreamableHandle|FObjectFinder|AddReferencedObjects)\b",
        "long_lived": r"(?:UPROPERTY|static\s+|TStrongObjectPtr|TObjectPtr|TSharedPtr|TArray<|TMap<).*(?:AActor|AStaticMeshActor|UStaticMesh|UObject|UPrimitiveComponent|UMaterial|ULevel)",
        "package_gate": r"GetMapName\(|GetCurrentLevelName\(|GetPackage\(\)->GetName\(|_P02_|EastReachesM02|H01(?:Plan|Makers|RoadPlan)::",
        "arrival": r"\bTeleportTo\(|\bOpenLevel\(|\bClientTravel\(|\bSetActorLocationAndRotation\(",
        "lifetime": r"LevelAddedToWorld|LevelRemovedFromWorld|OnLevelShown|OnLevelHidden|OnWorldCleanup|RefreshRooms\(",
    }
    searches = {k: re.compile(p) for k,p in kinds.items()}
    for file in sorted(source.rglob("*")):
        if file.suffix not in (".h", ".inl", ".cpp"):
            continue
        name = file.relative_to(source).as_posix()
        value = file.read_text(encoding="utf-8-sig", errors="replace")
        rows = value.splitlines()
        for group, rx in searches.items():
            hits = [i for i,line in enumerate(rows, 1) if rx.search(line)]
            if hits:
                risks.setdefault(group, {})[name] = hits
        lines = [n for n, line in enumerate(rows, 1)
                 if any(key in line for key in ("_P02_H01", "H01Plan::Package", "H01Makers::Package",
                                                "EBMH01Road=", "EBM_INTERIOR_STREET",
                                                "EBM_MERIDIAN_FUTURE", "EBM_MARQUEE_E1"))]
        if lines:
            review[name] = lines
    additions = {p.name: p for p in (HERE / "Runtime").iterdir() if p.suffix in (".cpp", ".h")}
    require(len(additions) == 4, "Unexpected source kit")
    additions["DistrictStreamCatalog.inl"] = stage / "DistrictStreamCatalog.inl"
    out = stage / "fit"
    out.mkdir(exist_ok=False)
    deltas, inventory = [], {}
    for name, unit in sorted(edits.items()):
        require(unit.src != unit.out and unit.notes, "Empty edit " + name)
        dst = out / MODULE / name
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(unit.bytes())
        deltas.extend(difflib.unified_diff(unit.src.splitlines(True), unit.out.splitlines(True),
                      "a/" + MODULE + name, "b/" + MODULE + name, n=3))
        inventory[MODULE + name] = dict(before=digest(unit.path), after=digest(dst), changes=unit.notes)
    for name, src in additions.items():
        dst = out / MODULE / "DistrictStream" / name
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(src.read_bytes())
        inventory[MODULE + "DistrictStream/" + name] = dict(before=None, after=digest(dst))
    (out / "delta.patch").write_bytes("".join(deltas).encode("utf-8"))
    write(out / "inventory.json", dict(seal=report["seal"], project=project.resolve().as_posix(),
          files=inventory, review=review, notes=notes, native_drift=reference,
          audit_lines=risks, patch=digest(out / "delta.patch")))
    print("EBM_DS_OVERLAY", digest(out / "inventory.json"), *notes, sep="\n")


def fit(stage, project, approved):
    # Deliberately separate from overlay generation. Only modify the reviewed
    # private candidate. A refused source fingerprint leaves every file intact.
    out = stage / "fit"
    require(approved == digest(out / "inventory.json"), "Review the private diff and inventory first")
    ledger = read(out / "inventory.json")
    require(ledger["project"] == project.resolve().as_posix() and
            ledger["seal"] == freeze(stage, project, True)["seal"] and
            ledger["patch"] == digest(out / "delta.patch"), "Different project or fit record")
    for name, row in ledger["files"].items():
        dst = (project / name).resolve()
        require(name.startswith(MODULE) and dst.is_relative_to((project / MODULE).resolve()),
                "Bad destination")
        require((digest(dst) if dst.is_file() else None) == row["before"] and
                digest(out / name) == row["after"], "Source drift " + name)
    backup = stage / "unfit"
    backup.mkdir(exist_ok=False)
    for name, row in ledger["files"].items():
        dst = project / name
        if row["before"]:
            original = backup / name
            original.parent.mkdir(parents=True, exist_ok=True)
            original.write_bytes(dst.read_bytes())
            require(digest(original) == row["before"], "Backup changed " + name)
    for name, row in ledger["files"].items():
        dst = project / name
        dst.parent.mkdir(parents=True, exist_ok=True)
        require((digest(dst) if dst.is_file() else None) == row["before"], "Concurrent source edit " + name)
        temp = dst.with_name(dst.name + ".ds_new")
        with temp.open("xb") as sink:
            sink.write((out / name).read_bytes())
        require(digest(temp) == row["after"], "Copy integrity " + name)
        temp.replace(dst)
    write(stage / "fitted.json", {"seal":ledger["seal"], "inventory":approved})
    print("EBM_DS_FITTED", approved)


if __name__ == "__main__":
    cli = argparse.ArgumentParser()
    cli.add_argument("stage", type=Path)
    cli.add_argument("project", type=Path)
    cli.add_argument("--apply", metavar="REVIEWED_OVERLAY_SHA256")
    args = cli.parse_args()
    stage = private(args.stage)
    if args.apply:
        fit(stage, args.project.resolve(), args.apply)
    else:
        stage_overlay(stage, args.project.resolve())
