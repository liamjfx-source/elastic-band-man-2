"""Editor entry point. Native owner only, in a private disposable copy."""
import os
from pathlib import Path
import sys
import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import Context, digest, require
from survey import W, survey


def main():
    ctx = Context(os.environ["WR_FOLDER"])
    content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).resolve()
    require(content == ctx.content and not W.get_game_world() and
            not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(), "Wrong or dirty project")
    action = os.environ["WR_STEP"]
    ctx.donor()
    if action=="survey":
        survey(ctx)
    elif action=="measure":
        from selection import request
        from extract import measure
        measure(ctx,request(ctx,os.environ["WR_APPROVE"]),int(os.environ["WR_FIRST"]),int(os.environ["WR_COUNT"]))
    else:
        require(digest(ctx.path("plan"))==os.environ["WR_PLAN"], "Wrong reviewed plan")
        if action=="pack":
            from pack import bake
            bake(ctx,int(os.environ["WR_FIRST"]),int(os.environ["WR_COUNT"]))
        elif action=="labels":
            from pack import cook_label
            cook_label(ctx,int(os.environ["WR_FIRST"]),int(os.environ["WR_COUNT"]))
        elif action in {"clone","assemble","audit"}:
            from assembly import clone, assemble, audit
            {"clone":clone,"assemble":assemble,"audit":audit}[action](ctx)
        else:
            raise RuntimeError("Unknown authoring step")
    ctx.donor()
    u.log("WR_COMPLETE " + action + " " + ctx.token + " " + os.environ["WR_RECORD"])


if __name__ == "__main__":
    main()
