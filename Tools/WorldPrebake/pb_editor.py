"""Content-only worker. No world opening API, donor module or host assignment."""
import os
from pathlib import Path
import sys
import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from pb_inputs import Batch
from basis import MIB, digest, require
from extract import sample
from pack import Geometry, frame, fresh, loaded, place, plain
from survey import A, L, W, current
from pb_contract import (LIMITS, expected, fingerprint, low_key, pending, pilot)
from pb_layout import approved
from pb_ue import (DEFAULTS, byte_count, check_mesh, detail, disk_class, engine, graph, hard_game,
                   input_closure, verify_edges, verify_source)


def physical_index(b, content):
    # These 122 are always physical. Registry lookup only, never load the
    # terrain, buildings, masks or volumes as part of a scenery job.
    reg = graph(content)
    solids = [t["mesh"] for t in b.req["table"] if not t["window"]]
    require(len(solids) == 122 and all(disk_class(reg, k) == "StaticMesh" for k in solids),
            "Unknown solid or terrain root")
    report = reg.report(solids)
    forbid = {w["key"] for w in b.windows} | {r[k] for r in b.items.values() for k in ("low","high")}
    require(not forbid.intersection(report), "Permanent dependencies already pin deferred art")
    game = {k:n for k,n in report.items() if k.startswith("/Game/")}
    require(all(game.values()), "Unknown physical package bytes")
    return game


def index(b):
    # No E.load_asset calls during indexing. The worker is a strict subset.
    content = b.index/"Content"
    reg = graph(content, True)
    roots = {w["key"] for w in b.windows} | {b.material}
    edges = {key: input_closure(reg, key, b.material, roots) for key in sorted(roots)}
    keys = {k for group in edges.values() for k in group}
    inputs = b.check_sources(content, keys)
    require(byte_count(inputs) <= LIMITS["all_inputs_mib"]*MIB, "Worker source set too large")
    for key in roots:
        group = set(edges[key] + edges[b.material])
        require(byte_count({k: inputs[k] for k in group}) <= LIMITS["game_hard_mib"]*MIB,
                "Window and Meridian material too large " + key)
    return dict(inputs=inputs, edges=edges, physical=physical_index(b, content))


def guard(b, key=None):
    idx = b.take("results/index")
    roots = [b.material] + ([key] if key else [])
    keys = verify_edges(graph(b.content, True), roots, set(idx["edges"]), idx["edges"], idx["inputs"])
    require(b.check_sources(b.content, keys) == {k: idx["inputs"][k] for k in keys},
            "Changed native dependencies")


def far(b, ix):
    keys = b.jobs[ix]
    guard(b)
    mat = loaded(b.material)
    rows = {r["uid"]:r for r in pilot(b)}
    output = {}
    for name in keys:
        cell = b.keys[name]
        group = [rows[uid] for uid in cell["items"]]
        base, mesh = frame(group[0]), Geometry()
        for row in group:
            mesh.add_pilot(b, row, base)
        faces = sum(b.items[uid]["proxy"]["faces"] for uid in cell["items"])
        key = low_key(cell)
        require(len(mesh.tris) == faces and faces <= LIMITS["max_far_faces"], "Lost sealed triangles")
        mesh.save(key, mat)
        check_mesh(key, b.material, faces)
        output[key] = fingerprint(b.content, key)
    return dict(keys=keys, outputs=output)


def measure(b, ix):
    window = b.windows[ix]
    key = window["key"]
    guard(b, key)
    mesh = loaded(key)
    require(isinstance(mesh, u.StaticMesh) and
            0 < int(mesh.get_num_triangles(0)) <= LIMITS["max_source_faces"], "Oversize source LOD")
    record = sample(b, window, graph(b.content))
    idx = b.take("results/index")
    require(record["sha"] == b.req["tiles"][key] and
            {p for p in record["dependencies"] if p.startswith("/Game/")} <= set(idx["edges"][key]),
            "Unindexed native window material or dependency")
    return dict(key=key, measurement=record)


def window(b, ix, token):
    schedule = approved(b, token)
    cell, row = schedule["cells"][161+ix], schedule["items"][547+ix]
    require(cell["items"] == [row["uid"]] and row["lead"] and row["low"] == low_key(cell) and
            row["region"] == "alpine" and row["source"] == row["high"] and
            row["source"] in {w["key"] for w in b.windows} and not row["near"] and
            not row["actor"] and not row["actor_collision"], "Unknown Alpine owner")
    guard(b, row["high"])
    fresh(cell["package"])
    require(L.new_level(cell["package"], is_partitioned_world=False) and current() == cell["package"],
            "Cannot author a separate unpartitioned cell")
    require(all(a.get_class().get_path_name() in DEFAULTS for a in A.get_all_level_actors()),
            "New world has unexpected defaults")
    mesh = Geometry()
    mesh.add_surveyed(b, row, frame(row))
    mesh.save(row["low"], loaded(b.material))
    check_mesh(row["low"], b.material, row["far"]["faces"])
    a = place(row)
    a.set_actor_label("World detail | " + row["uid"])
    tag = pending(token)
    a.set_editor_property("tags", [u.Name(tag)])
    c = plain(a)
    c.set_static_mesh(verify_source(row))
    c.set_editor_property("component_tags", [])
    c.set_visibility(False)
    detail(cell, row, [tag])
    require(L.save_current_level() and current() == cell["package"], "Failed to save pending map")
    return dict(key=cell["key"], schedule=token, outputs={
        row["low"]: fingerprint(b.content, row["low"]),
        cell["package"]: fingerprint(b.content, cell["package"], True)})


def cold(b, token):
    """Fresh metadata evidence only. No claim about the unmounted host."""
    schedule = approved(b, token)
    idx = b.take("results/index")
    reg = graph(b.content)
    edges = {}
    rows = {r["uid"]: r for r in schedule["items"]}
    for cell in schedule["cells"]:
        row = rows[cell["items"][0]]
        low = row["low"]
        reach = hard_game(reg, low)
        require(disk_class(reg, low) == "StaticMesh" and b.material in reach and
                reach-{low} <= set(idx["edges"][b.material]), "Unexpected proxy graph")
        edges[low] = sorted(reach)
        if row["region"] == "alpine":
            key = cell["package"]
            reach = hard_game(reg, key)
            require(disk_class(reg, key) == "World" and row["high"] in reach and
                    reach-{key} <= set(idx["edges"][row["high"]]), "Unexpected window graph")
            edges[key] = sorted(reach)
    require(set(edges) == set(expected(schedule["cells"])), "Missing output closure")
    return dict(schedule=token, hard_game=edges, scope="scratch-outputs-only")


def main():
    b = Batch(os.environ["PB_STAGE"])
    name, ix, schedule = os.environ["PB_JOB"], int(os.environ["PB_INDEX"]), os.environ["PB_SCHEDULE"]
    action = name.split("/")[0]
    tag = engine()
    require(os.environ["PB_TICKET"] == b.token and
            not W.get_game_world() and
            Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).resolve() ==
            b.project(action)/"Content" and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages() and
            (not W.get_editor_world() or not current().startswith("/Game/")), "Wrong project or world")
    b.validate_project(action)
    if action != "index":
        require(b.take("results/index")["engine"] == tag, "Different native engine")
    if action in ("index","cold"):
        require(name == action and ix == 0, "Unexpected single action")
        result = index(b) if action == "index" else cold(b, schedule)
    else:
        require(name == action+"/%04d" % ix and 0 <= ix < (len(b.jobs) if action == "far" else 37),
                "Job outside preparation")
        if action == "window":
            result = window(b, ix, schedule)
        else:
            result = {"far":far, "measure":measure}[action](b, ix)
    b.validate_project(action)
    b.put("results/"+name, job=name, engine=tag, **result)
    u.log("PB_COMPLETE " + b.token + " " + name + " " + digest(b.path("results/"+name)))


if __name__ == "__main__":
    main()
