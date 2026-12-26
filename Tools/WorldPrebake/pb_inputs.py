"""Original intake is read only. Both new projects are content-only, outside Git."""
from __future__ import annotations

from pathlib import Path
import shutil
import sys

HERE = Path(__file__).resolve().parent
BASE = HERE.parents[1]
Q = HERE.parent / "WorldResidency"
sys.path.insert(0, str(Q))
from basis import Context, MIB, POLICY, digest, private, read, require, verify_file, write
from selection import literal_audit
from pb_contract import (FIRST_INTAKE, FORMAT, LIMITS, LOCAL, PARENT, PARENT_MANIFEST,
                         SIDECARS, copy_files, extended, far_jobs, fingerprint, identity, independent,
                         only_files, regular, relative_files, separate, sha, walk, windows)

PROJECT = "EBMPrebake.uproject"
DESCRIPTOR = {
    "FileVersion": 3,
    "DisableEnginePluginsByDefault": True,
    "Plugins": [{"Name": name, "Enabled": True} for name in
                ("PythonScriptPlugin", "EditorScriptingUtilities", "GeometryScripting")]
}


def sources():
    # Validate the actual bytes, including the stock Python recipe. A private
    # patched helper is a different input even if its directory has the same name.
    recipes = {}
    for folder, value, count in (("DistrictStream", POLICY["upstream"]["manifest_sha256"], 16),
                                 ("WorldResidency", PARENT_MANIFEST, 22),
                                 ("WorldPrebake", None, None)):
        path = BASE/"Design"/folder/"MANIFEST.json"
        if value:
            verify_file(path, value)
        rows = read(path)["files"]
        require(not count or len(rows) == count, "Wrong manifest " + folder)
        paths = {r["path"] for r in rows}
        require(len(paths) == len(rows) and all(
                p.startswith(("Design/"+folder+"/", "Tools/"+folder+"/")) and ".." not in p
                for p in paths), "Unexpected manifest path")
        for entry in rows:
            verify_file(BASE/entry["path"], entry["sha256"])
        actual = {p.relative_to(BASE).as_posix() for p in (BASE/"Tools"/folder).rglob("*")
                  if p.is_file() and p.suffix.lower() in (".py", ".json", ".inl", ".h", ".cpp")}
        require(actual <= paths, "Unmanifested source in " + folder)
        recipes[folder] = digest(path)
    return recipes


def clean_project(project):
    require(not project.exists(), "Use a fresh project root")
    (project/"Content").mkdir(parents=True)
    write(project/PROJECT, DESCRIPTOR)


def index_copy(project, origin):
    """No project code, redirecting configs, plugin mounts, startup Python or maps.
    This local copy trades disk for a cold registry index. Never redistribute it.
    """
    origin = extended(origin)
    inputs, size, mains = [], 0, set()
    for path in walk(origin):
        relative = path.relative_to(origin)
        if any(s.lower() in ("__externalactors__", "__externalobjects__") for s in relative.parts):
            continue
        if path.suffix.lower() != ".uasset":
            continue
        require(path.suffix == ".uasset" and not path.with_suffix(".umap").exists() and
                not relative.as_posix().casefold().startswith(LOCAL.casefold() + "/"),
                "Unexpected project export")
        require(relative.as_posix().casefold() not in mains, "Ambiguous source package")
        mains.add(relative.as_posix().casefold())
        for part in [path] + [path.with_suffix(ext) for ext in SIDECARS]:
            if part.is_file():
                inputs.append(part)
                size += part.stat().st_size
        require(len(mains) <= LIMITS["index_assets"] and size <= LIMITS["index_disk_mib"]*MIB,
                "Index copy outside approved size")
    require(inputs and shutil.disk_usage(project.parent).free > size + 4096*MIB,
            "Insufficient room for private index and worker")
    clean_project(project)
    receipts = {}
    for path in sorted(inputs):
        name = path.relative_to(origin).as_posix()
        expected = digest(path)
        independent(path, project/"Content"/name, expected)
        receipts[name] = expected
    return receipts


def fresh_intake(folder, expected, full):
    verify_file(folder/"request.json", expected)
    require(not any((folder/name).exists() for name in
                    ("survey.json", "proposed.json", "plan.json", "sealed.json", "fit")),
            "Use an untouched stock Q01 intake. Never recycle another stage.")
    c = Context(folder, full=full)
    require(c.token == expected and not (c.content/LOCAL).exists(), "Wrong or modified intake")
    return c


def init(output, intake, reviewed=FIRST_INTAKE):
    source = sources()
    output, intake = private(output), private(intake)
    require(not output.exists(), "Fresh private root required")
    ctx = fresh_intake(intake, sha(reviewed), True)
    separate(output, intake, ctx.parent, ctx.project, BASE)
    token = identity(ctx, True)
    jobs = far_jobs(ctx)
    nominated = windows(ctx)
    literals, review = literal_audit(ctx, {r["key"] for r in nominated})
    require(not literals, "Review additional C++ roots to a window")
    output.mkdir(parents=True)
    names = index_copy(output/"Index", ctx.content)
    write(output/"index_files.json", names)
    write(output/"intake.json", dict(format=FORMAT, source=source, parent=PARENT, limits=LIMITS,
          intake=intake.as_posix(), reviewed=reviewed, identity=token, jobs=jobs,
          windows=nominated, index=digest(output/"index_files.json"), review=review))
    print("PB_INTAKE", digest(output/"intake.json"), "Meridian batches", len(jobs),
          "window sources", len(nominated), "local index assets", len(names))


class Batch:
    def __init__(self, folder, full=False):
        self.out = private(folder)
        self.ticket = read(self.out/"intake.json")
        self.token = digest(self.out/"intake.json")
        t = self.ticket
        require(t["format"] == FORMAT and t["source"] == sources() and t["parent"] == PARENT and
                t["limits"] == LIMITS, "Wrong source recipe")
        self.original = c = fresh_intake(private(t["intake"]), sha(t["reviewed"]), full)
        separate(self.out, c.out, c.project, c.parent, BASE)
        require(identity(c, full) == t["identity"] and t["windows"] == windows(c),
                "Donor source or table changed")
        if full:
            require(t["jobs"] == far_jobs(c), "Meridian source groups changed")
        self.index, self.work = self.out/"Index", self.out/"Worker"
        self.content = self.work/"Content"
        self.req, self.items, self.base = c.req, c.items, c.base
        self.material, self.root, self.parent = c.material, c.root, c.parent
        self.tier, self.budget = c.tier, c.budget
        self.jobs, self.windows = t["jobs"], t["windows"]
        self.keys = {c["key"]: c for c in self.base["cells"]}

    def path(self, key):
        return self.out/(key+".json")

    def put(self, key, **values):
        write(self.path(key), dict(preparation=self.token, **values))

    def take(self, key):
        r = read(self.path(key))
        require(r["preparation"] == self.token, "Wrong preparation ticket " + key)
        return r

    def project(self, action):
        return self.index if action == "index" else self.work

    def validate_project(self, action, deep=False):
        folder = self.project(action)
        regular(folder, True)
        require(read(folder/PROJECT) == DESCRIPTOR and
                {p.name for p in folder.glob("*.uproject")} == {PROJECT} and
                not any(any(walk(folder/name)) for name in ("Config", "Source", "Binaries", "Plugins")
                        if (folder/name).exists()),
                "Scratch is no longer a plain content-only project")
        content = folder/"Content"
        if action == "index":
            verify_file(self.path("index_files"), self.ticket["index"])
            names = read(self.path("index_files"))
            require({p.relative_to(content).as_posix() for p in walk(content)} == set(names),
                    "Unexpected index package")
            if deep:
                for key, value in names.items():
                    verify_file(extended(content/key), value)
            return
        snapshot = self.take("worker")
        require(snapshot["index"] == digest(self.path("results/index")) and
                snapshot["inputs"] == self.take("results/index")["inputs"], "Wrong project snapshot")
        allow = {name for name, _, _ in relative_files(snapshot["inputs"])}
        for c in self.base["cells"]:
            allow.update(LOCAL + "/Far/SM_" + c["key"] + s for s in (".uasset", *SIDECARS))
        for ix in range(37):
            for prefix, ext in (("/Far/SM_", ".uasset"), ("/Cells/", ".umap")):
                allow.update(LOCAL + prefix + ("Q01_V%04d" % ix) + s for s in (ext, *SIDECARS))
        require(all(p.relative_to(content).as_posix() in allow for p in walk(content)),
                "Unexpected asset, script, map or external actor in worker")
        if deep:
            for k, stamp in snapshot["inputs"].items():
                require(fingerprint(content, k) == stamp, "Changed worker dependency")

    def check_sources(self, content, keys):
        material = self.material
        protected = {t["mesh"] for t in self.req["table"] if not t["window"]}
        allowed = {r["key"] for r in self.windows} | {material}
        stamps = {}
        meridian = {r["high"] for r in self.items.values()} | {r["low"] for r in self.items.values()}
        require(not (protected | meridian).intersection(keys),
                "Unexpected detail or permanent mesh dependency")
        for key in sorted(keys):
            record = fingerprint(content, key)
            require(record == fingerprint(self.original.content, key), "Private dependency drift " + key)
            if key in allowed:
                target = self.original.audit["assets"][key] if key == material else self.req["tiles"][key]
                require(record[".uasset"][1] == target, "Drift from sealed input " + key)
            stamps[key] = record
        return stamps

    def create_worker(self, receipt):
        require(not self.work.exists() and receipt == self.take("results/index"), "Worker exists or stale")
        names = receipt["inputs"]
        require(names == self.check_sources(self.index/"Content", names), "Wrong input closure")
        clean_project(self.work)
        copy_files(self.index/"Content", self.content, names)
        only_files(self.content, names)
        self.put("worker", index=digest(self.path("results/index")), inputs=names)
        self.validate_project("far", deep=True)
