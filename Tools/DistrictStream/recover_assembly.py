"""Cold-process recovery of an explicitly reviewed pristine duplicated host.
Never relax any ownership invariant, never run on an assembled map.
"""
from pathlib import Path
import os
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
import district_editor as d

def main():
    d.require(Path(os.environ["EBM_DS_PROJECT"]).resolve() == d.CONTENT.parent and
              (d.CONTENT.parent / "ElasticBandManV2.uproject").is_file() and
              not d.W.get_game_world() and not d.u.EditorLoadingAndSavingUtils.get_dirty_map_packages(),
              "Open isolated candidate with no dirty maps or play session")
    d.require(d.DEST != d.BASE and d.DEST.endswith("_P02_" + d.PLAN["policy"]["revision"]),
              "Child identity")
    d.require(not (d.STAGE / "assembled.json").exists(), "Already assembled")
    info=d.verify_record(d.STAGE, d.PLAN, "survey")
    d.require(Path(info["project"]).resolve() == d.CONTENT.parent and
              os.environ["EBM_DS_APPROVE"] == d.digest(d.STAGE / "survey.json"), "Review survey stamp")
    d.verify_parent()
    child=d.package_path(d.CONTENT, d.DEST)
    sha=os.environ["EBM_DS_RESUME_COPY_SHA"]
    d.verify_file(child, sha)
    d.verify_file(d.STAGE / "unassembled_child_backup.umap", sha)
    for cell in d.PLAN["cells"]:
        d.check_cell(cell)
    d.require(d.L.load_level(d.DEST) and d.current() == d.DEST, "Cold-load the reviewed child")
    expected=info["protected"]
    proof,pairs,old=d.inventory()
    d.require(proof == expected, "Cold duplicated host does not match protected survey")
    for uid,(actor,part) in pairs.items():
        d.require(d.current() == d.DEST, "Lost child")
        row=d.ROWS[uid]
        proxy=d.E.load_asset(row["low"])
        d.require(proxy and proxy.get_path_name() == d.object_path(row["low"]), "Missing proxy " + uid)
        part.set_editor_property("override_materials", [])
        part.set_static_mesh(proxy)
        d.no_collision(actor,part)
        actor.set_editor_property("tags",list(actor.get_editor_property("tags")) +
                                 [d.u.Name("EBM_DS_PROXY"),d.u.Name(d.item_tag(uid)),d.u.Name(d.PLAN_TAG)])
    for actor in old.values():
        d.require(d.current() == d.DEST and d.A.destroy_actor(actor), "Cannot detach dormant preview")
    d.require(d.inventory(True)[0] == expected, "Protected layout changed")
    d.require(d.current() == d.DEST and d.L.save_current_level(), "Child save")
    d.verify_parent()
    d.stamp("assembled", protected=expected, sha256=d.digest(child))
    d.u.log("EBM_DS_COMPLETE assemble " + d.DEST)

if __name__ == "__main__":
    main()
