"""Generate an independent private copy of the pinned kit, before its own init.

Never amend an original stage's request, manifest, recipe, plan or receipts.
"""
from __future__ import annotations

import argparse
from pathlib import Path

from pb_inputs import BASE, HERE, sources
from basis import digest, private, read, require, write
from pb_contract import FORMAT, PARENT, independent, portable, separate, sha


def edit(text, old, new):
    require(text.count(old) == 1, "Stock #215 source anchor changed")
    return text.replace(old, new)


def adapt(name, text):
    if name == "editor.py":
        return edit(text, "            from pack import bake\n", "            from pb_admit import bake\n")
    if name != "stage.py":
        return text
    text = edit(text, '    if args.action=="survey":\n        invoke(ctx, args)\n',
        '    if args.action=="survey":\n'
        '        from pb_admit import before_survey\n'
        '        before_survey(ctx, args.editor.resolve())\n'
        '        invoke(ctx, args)\n')
    text = edit(text, 'policy.update(min_available_mib=8192,commit_headroom_mib=12288)',
                'policy.update(min_available_mib=16384,commit_headroom_mib=18432)')
    text = edit(text, "        room(policy)\n",
        "        policy.update(min_available_mib=max(4096,policy['min_available_mib']),\n"
        "                      commit_headroom_mib=max(6144,policy['commit_headroom_mib']))\n"
        "        room(policy)\n")
    text = edit(text, "def packed(ctx, plan):\n", "def packed(ctx, plan):\n"
        "    from pb_admit import confirmed\n"
        "    confirmed(ctx, plan, complete, PACK)\n")
    text = edit(text, '        if args.action=="pack":\n',
        '        if args.action=="pack":\n'
        '            from pb_admit import installed\n'
        '            installed(ctx)\n')
    return edit(text, '            packed(ctx,plan)\n        else:\n',
        '            for first in range(0,len(plan["cells"]),PACK):\n'
        '                invoke(ctx,args,"reopen/%05d" % first,first=first,count=PACK,plan=args.plan)\n'
        '            packed(ctx,plan)\n        else:\n')


def create(args):
    recipes = sources()
    new, bundle = private(args.destination), private(args.bundle)
    separate(new, bundle, BASE)
    require(not new.exists(), "Use a fresh recipient kit path outside the project")
    data = portable(bundle, sha(args.sha256), recipes)
    copied = {}
    changes = {}
    for folder in ("DistrictStream", "WorldResidency"):
        prefix = "Tools/"+folder+"/"
        path = "Design/"+folder+"/MANIFEST.json"
        # The pilot freeze verifies its own manifest. The Q manifest instead
        # describes the unchanged parent, archived under a distinct name.
        dest = path if folder == "DistrictStream" else "Parent-Q-manifest.json"
        independent(BASE/path, new/dest, recipes[folder])
        copied[dest] = recipes[folder]
        for item in read(BASE/path)["files"]:
            key = item["path"]
            if not key.startswith(prefix):
                continue
            target = new/key
            if folder == "WorldResidency" and target.name in ("editor.py","stage.py"):
                raw = (BASE/key).read_bytes().decode("utf-8")
                out = adapt(target.name, raw)
                target.parent.mkdir(parents=True, exist_ok=True)
                with target.open("xb") as f:
                    f.write(out.encode("utf-8"))
                changes[key] = dict(before=item["sha256"], after=digest(target))
            else:
                independent(BASE/key, target, item["sha256"])
            copied[key] = digest(target)
    require(len(changes) == 2, "Wrong recipient adapter")
    prefix = "Tools/WorldResidency/"
    for name in ("pb_contract.py", "pb_admit.py", "pb_ue.py"):
        independent(HERE/name, new/prefix/name, digest(HERE/name))
        copied[prefix+name] = digest(HERE/name)
    config = prefix+"pb_binding.json"
    write(new/config, dict(format=FORMAT, parent=PARENT, source=recipes, folder=bundle.as_posix(),
                           bundle=args.sha256, identity=data["identity"], intake=data["intake"]))
    copied[config] = digest(new/config)
    write(new/"private-kit.json", dict(format=FORMAT, parent=PARENT, original=recipes,
          changes=changes, files=copied, binding=args.sha256))
    print("PB_RECIPIENT_KIT", digest(new/"private-kit.json"), new/prefix)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("destination", type=Path)
    cli.add_argument("bundle", type=Path)
    cli.add_argument("--sha256", required=True, help="approved portable bundle.json digest")
    create(cli.parse_args())
