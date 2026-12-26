"""Map-independent projection of the Q01 layout. Never a #215 plan or survey."""
from __future__ import annotations

from copy import deepcopy
import math

from basis import MIB, code, digest, require, verify_file
from author import arrival_envelope
from layout import prepare_group, selection_cost
from pb_contract import ROOT, expected, pilot


def project(batch, records):
    c = batch.original
    require(len(records) == 37, "Expected all 37 native windows")
    base = c.base
    budget, cfg = c.budget, deepcopy(base["policy"])
    cfg["detail_mib"] -= budget["forest_mib"]
    cfg.update(revision=c.rev, proxy_faces=budget["max_far_triangles"])
    cells, items = deepcopy(base["cells"]), pilot(c)
    extra, old = 0, base["stats"]["proxy_faces"]
    groups, assets = {}, {}
    all_keys = {w["key"] for w in batch.windows}
    for record, native in zip(records, batch.windows):
        key = native["key"]
        require(record["key"] == key and record["sha"] == c.req["tiles"][key] and
                record["region"] == "alpine" and record["medium"] is None and
                record["group"] == code(key)[:16] and len(record["actors"]) == 1 and
                record["actors"][0]["name"] == "" and
                record["actors"][0]["pose"] == [native["origin"], [0.,0.,0.], [1.,1.,1.]] and
                not record["actors"][0]["actor_collision"] and
                set(record["dependencies"]) & all_keys == {key}, "Unexpected Alpine measurement")
        far = record["far"]
        require(far["file"] == record["group"] + "_far.json.gz" and
                0 < far["faces"] <= 2*budget["far_mesh_goal"] and far["faces"] % 2 == 0,
                "Wrong two-sided proxy")
        verify_file(batch.out/"shapes"/far["file"], far["sha"])
        part = prepare_group(batch, record, None)
        require(part["high"] == {key} and len(part["layers"]) == 1 and
                part["triangles"] <= cfg["detail_faces"] and
                selection_cost([part]) <= cfg["cell_mib"]*MIB, "Oversized native asset")
        x, y, upper_x, upper_y = part["bounds"]
        groups[math.floor((x+upper_x)/24000.), math.floor((y+upper_y)/24000.), key] = part
        assets[key] = record["sha"]
        extra += part["far_faces"]
    require(extra <= budget["extra_far_triangles"] and old+extra <= cfg["proxy_faces"],
            "Combined proxies outside #215 ceiling")
    for number, slot in enumerate(sorted(groups)):
        part = groups[slot]
        row, = part["layers"]
        key = "Q01_V%04d" % number
        row.update(low=ROOT+"/Far/SM_"+key, lead=True)
        cells.append(dict(key=key, package=ROOT+"/Cells/"+key, items=[row["uid"]],
                          cost=selection_cost([part]), faces=part["triangles"], bounds=part["bounds"]))
        items.append(row)
    expected(cells)
    require(len(items) == len({r["uid"] for r in items}) == len({r["high"] for r in items}) == 584,
            "Shared detail or duplicate owners not permitted in Q01")
    size = 192*(old+extra) + 16384*len(cells) + 2048*len(items)
    removed = sorted({i["low"] for i in c.items.values()})
    delta = len(removed) - len(cells)
    require(delta >= budget["extra_static_floor"] and size <= cfg["proxy_mib"]*MIB,
            "Persistent geometry outside #215 allowance")
    arrival = arrival_envelope(cells, base["arrival"]["radius_cm"], cfg)
    stats = dict(by_region=dict(meridian=547, alpine=37), shared_near=0, old_far=old, added_far=extra,
                 total_far=old+extra, proxy_estimate=size, packed_meshes=len(cells),
                 expected_static_mesh_delta=delta, deferred_original_meshes=len(assets))
    return dict(cells=cells, items=items, arrival=arrival, policy=cfg, source_assets=assets,
                shared={}, removed=removed, stats=stats)


def schedule(batch, records):
    result = project(batch, records)
    batch.put("schedule", projection=result, measurements=code(records))
    print("PB_SCHEDULE", digest(batch.path("schedule")), result["stats"])


def approved(batch, token):
    verify_file(batch.path("schedule"), token)
    return batch.take("schedule")["projection"]
