"""No guesses from coordinates, folders or filenames. Resolve reviewed scene IDs."""
from __future__ import annotations

from collections import Counter
from pathlib import Path
import re

from basis import HERE, MODULE, POLICY, code, digest, object_path, read, require, source


def region_for(tags):
    group = set(tags)
    if group in ({"EBM_VALLEYPARK"}, {"EBM_RIVERCREST_ARCADE_GEOMETRY", "EBM_VALLEYPARK"}):
        return "park"
    if {"EBM_VALLEYPARK","EBM_RIVERCREST_DRY_RIDE_ART"} <= group and len(group)==3 and any(
            re.fullmatch(r"RideId=[\w-]+", k) for k in group):
        return "park"
    if any(t.startswith(("EBM_ART=", "EBM_ART_PROP=", "EBM_ART_TRIM=")) for t in tags) and all(
            t.startswith(("EBM_ART=", "EBM_ART_PROP=", "EBM_ART_TRIM=", "EBM_ART_VERSION=")) for t in tags):
        return "woodland"
    if any(t.startswith("EBM_VISUAL=hospital.") for t in tags) and all(
            t.startswith(("EBM_VISUAL=hospital.", "EBM_VISUAL_VERSION=")) for t in tags):
        return "hospital"
    return "unassigned"


def blocked(tags):
    if not tags:
        return "no authored identity"
    for tag in tags:
        if tag in {"RideId=GhostStation", "RideId=AlpineExpress", "RideId=SpiralHelterSkelter"}:
            return "fixed ride path, rails or slide"
        if tag=="EBM_RIVERCREST_DRY_RIDE_ART" or tag.startswith("RideId="):
            continue
        # No site can move these via a supplementary nomination.
        if tag.startswith(("EBM_DS_", "EBM_WR_", "EBM_MERIDIAN", "EBM_HORIZON", "EBM_ZERMATT",
                           "EBM_INTERIOR", "EBM_MAKER", "EBM_FUTURE", "EBM_MARQUEE",
                           "EBM_F111_", "EBM_ART_LIGHT", "EBM_ROLE", "EBM_BOUND", "EBM_NIGHT")):
            return "protected program owner"
        if re.search(r"(?i)(?:^|[._=/ -])(anchor|audio|bound|building|bridge|boxtrigger|camera|"
                     r"chest|climb|clock|coach|coaster|collect\w*|collision|counter|crossing|cycle|"
                     r"datum|door\w*|entrance|exit|fare|fixture|floor\w*|fuel|gameplay|gate|glass|"
                     r"gondola|ground|guard|hazard|helix|hire|hitbox|interactive|interact|item|"
                     r"landable|landmark|landscape|lane|lift|light\w*|map|marker|mission|motion|moving|"
                     r"music|node|npc|owner|pain|passenger|path|pawn|pickup|piste|platform|portal|"
                     r"quest|rail\w*|recovery|resource|ride|river|road|roof|route|save|screen|seat\w*|"
                     r"service|shop|ski\w*|slide|snow|spawn|spline|stair\w*|station|stop|structure|"
                     r"switch|taxi|terminal|terrain|track|train|transfer|trigger|vehicle|vend\w*|"
                     r"wall|water\w*|waypoint|widget|window\w*|zone)(?:[._=/ 0-9-]|$)", tag):
            return "interaction/route/support tag"
    if any(t.startswith("RideId=") for t in tags) and region_for(tags)!="park":
        return "unrecognised ride owner"
    return ""


def literal_audit(ctx, meshes):
    """Supplement registry evidence with actual module paths and whole-world scans."""
    direct, review = {}, {}
    gate = re.compile(r"TActorIterator<|GetAllActors|LoadObject<|RequestAsyncLoad|LoadSynchronous|"
                      r"FObjectFinder|TStrongObjectPtr|EBM_VALLEYPARK|EBM_RIVERCREST|EBM_ART=|"
                      r"EBM_VISUAL=|EBM_ZERMATT|_P02_D0|LevelAddedToWorld|RefreshRooms\(")
    for file in sorted(ctx.module.rglob("*")):
        if file.suffix not in (".cpp",".h",".inl"):
            continue
        name = file.relative_to(ctx.module).as_posix()
        if name in ("DistrictStream/DistrictStreamCatalog.inl", POLICY["alpine_table"]):
            continue
        lines = []
        for number,line in enumerate(file.read_text(encoding="utf-8-sig", errors="replace").splitlines(), 1):
            for image in set(re.findall(r"/Game/[A-Za-z0-9_/]+", line)) & meshes:
                direct.setdefault(image, []).append([name,number])
            if gate.search(line):
                lines.append(number)
        if lines:
            review[name] = lines
    return direct, review


def scope(ctx, survey, nominations=None):
    # Optional extensions are specific audited scene rows plus exact tag sets.
    # No wildcards, bounding boxes, generated paths, actors with gameplay or
    # collision semantics, or project-wide mobility rewrites.
    extras, excluded = {}, set()
    if nominations:
        doc = read(nominations)
        require(doc["survey"] == digest(ctx.path("survey")), "Review file belongs to a different survey")
        excluded = set(doc.get("exclude", []))
        require(excluded <= survey["candidates"].keys(), "Unknown exclusion")
        for item in doc.get("additional", []):
            name = item["actor"]
            row = survey["candidates"][name]
            require(row["region"]=="unassigned" and row["fingerprint"]==item["fingerprint"] and
                    row["tags"]==item["tags"] and row["selector"]==item["selector"] and
                    (not row["tags"] or not blocked(row["tags"])) and item["reason"].strip() and
                    item.get("reviewed_no_gameplay_or_loader") is True and
                    name not in extras and name not in excluded and
                    re.fullmatch(r"[a-z][a-z0-9_]{1,25}", item["region"]) and
                    item["region"] not in ("alpine","meridian","unassigned","park") and
                    ctx.req["phase"]=="regions","Bad private nomination " + name)
            extras[name] = item["region"]
    windows = [t for t in ctx.req["table"] if t["window"]]
    literals, review = literal_audit(ctx, set(survey["groups"]) | {t["mesh"] for t in windows})
    require(not any(t["mesh"] in literals for t in windows), "Additional static path to a window tile")
    approved = []
    reasons = Counter()
    for mesh,names in sorted(survey["groups"].items()):
        rows = [survey["candidates"][name] for name in names]
        ledger = survey["assets"][mesh]
        groups = {extras.get(r["name"], r["region"]) for r in rows}
        if len(groups)!=1 or "unassigned" in groups or excluded.intersection(names):
            reasons["unassigned, mixed or excluded"]+=1
            continue
        region = next(iter(groups))
        if ctx.req["phase"]=="alpine" or (ctx.req["phase"]=="park" and region!="park"):
            reasons["later stage"]+=1
            continue
        if (ledger["fixed_users"] or ledger["runtime_root"] or ledger["other_referencers"] or ledger["users"]!=sorted(names)
                or mesh in literals or not ledger["bytes"] or not ledger["triangles"]):
            reasons["shared, protected or loaded from code"]+=1
            continue
        if len(names)>2048 or not re.fullmatch(r"/Game/[A-Za-z0-9_/]+",mesh):
            reasons["high fanout or unsupported path"]+=1
            continue
        if any(2*max(r["extent"][:2]) > ctx.budget["slot_range_cm"] for r in rows):
            reasons["single piece too broad"]+=1
            continue
        approved.append(dict(key=mesh, region=region, actors=rows))
    # All masks and volumes stay in the persistent map. Only the exact visual
    # entries from the native table can be considered without a serialized actor.
    selected = [dict(key=t["mesh"], region="alpine", origin=t["at"], actors=[]) for t in windows]
    selected.extend(approved)
    return dict(selected=selected, rejected=reasons, review=review, literal_pins=literals,
                nominated=extras, excluded=sorted(excluded))


def propose(ctx, nominate):
    survey = ctx.take("survey")
    ctx.put("proposed", survey=digest(ctx.path("survey")), **scope(ctx, survey, nominate),
            nomination=digest(nominate) if nominate else None)
    print("WR_PROPOSAL", digest(ctx.path("proposed")), len(ctx.take("proposed")["selected"]))


def request(ctx, approved):
    obj = ctx.take("proposed")
    require(obj["survey"] == digest(ctx.path("survey")) and approved == digest(ctx.path("proposed")),
            "Use the exact reviewed proposal")
    return obj
