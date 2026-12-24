"""Apply a guarded store proposal to an isolated private UE 5.9 project copy."""
from dataclasses import asdict
import hashlib
import json
import math
import os
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from fit import CUBE, turn
from finishes import PINS, ORIGINAL as BASE_FINISH, validate as validate_finishes
from geometry import READY, read_groups, require
from high_street import NEW, TAG as TAG_OLD
from level_survey import Survey, transform
from native_assets import ORIGINAL, FRESH, Library, material_flags, prepare, sha
from scene_plan import collision_box, compile_scene, signature
from shopfront import make_glass
from ue_finishes import install

SOURCE = json.loads((HERE/"native_source.json").read_bytes())
ROOT = SOURCE["map"]
FIRST_COUNT = 9428
ACTIONS = {"survey", "build", "verify"}


def long_path(path):
    absolute = str(path.absolute())
    if os.name == "nt" and not absolute.startswith("\\\\?\\"):
        absolute = ("\\\\?\\UNC\\"+absolute[2:] if absolute.startswith("\\\\")
                    else "\\\\?\\"+absolute)
    return Path(absolute)


def map_hash(project, level):
    require(re.fullmatch(r"/Game/(?:[a-zA-Z0-9_]+/)*[a-zA-Z0-9_]+", level), "Invalid local level")
    file = project / "Content" / (level[6:]+".umap")
    require(not file.is_symlink(), "Expected private map bytes")
    return sha(long_path(file)).upper()


def inputs():
    """Reject a proposal made with different tools or mesh receipts."""
    files = [*HERE.glob("*.py"), HERE/"native_source.json", PINS, *READY.glob("*.json")]
    digest = hashlib.sha256()
    for file in sorted(files):
        digest.update(file.name.encode())
        digest.update(file.read_bytes().replace(b"\r\n", b"\n"))
    return digest.hexdigest()


def save_receipt(path, payload):
    # A partial file (e.g. a full disk) cannot masquerade as a verified pass.
    temp = path.with_suffix(".pending")
    require(not path.exists(), "Choose a new shop run, existing receipt preserved")
    with temp.open("x", encoding="utf-8") as handle:
        json.dump(payload, handle, indent=2, allow_nan=False)
    temp.rename(path)


def check_map(project):
    require(map_hash(project, ROOT) == SOURCE["map_sha256"], "Expected the reviewed FWaitingRoom map")


def check_paths(run, action, project, copy):
    require(action in ACTIONS, "Use survey, build or verify")
    require(re.fullmatch("[A-Za-z][A-Za-z0-9_]{0,21}", run), "Use a short alphanumeric run name")
    require(project == copy.resolve() and (project/"ElasticBandManV2.uproject").is_file(),
            "Choose the isolated ElasticBandManV2 project copy")
    require(project.name not in {"AssetShowroomCandidate-20261223", "DetailedHeroCandidate-20261223",
                                 "AstraStorefrontCandidate-20261222"}, "Preserve the tested project")
    root = "/Game/Generated/ShopArt_"+run
    # Retain the full map basename used by travel, the showroom and hostile-city adapters.
    target = "/Game/Maps/ShopArt_"+run+"/"+ROOT.split("/")[-1]
    receipts = project/"Saved"/"ShopArt"/run
    require(not receipts.is_symlink() and receipts.resolve().is_relative_to(project/"Saved"),
            "Invalid private output directory")
    return root, target, receipts


def properties(obj, **props):
    for key, value in props.items():
        obj.set_editor_property(key, value)


def map_state(actors):
    """Keep original actor identities, transforms and collision unchanged."""
    result = {}
    for actor in actors:
        key = actor.get_name()
        require(key not in result, "Ambiguous actor name "+key)
        result[key] = (actor.get_actor_label(), tuple(round(v, 3) for v in transform(actor)),
                       actor.get_actor_enable_collision(), tuple(str(t) for t in actor.get_editor_property("tags")))
    return result


def preserve(old, current):
    for key, state in old.items():
        require(key in current, "Lost original actor "+key)
        label, tx, collision, tags = current[key]
        require(label == state[0] and collision == state[2] and tags == state[3] and
                max(abs(a-b) for a, b in zip(tx, state[1])) <= .02,
                "Original transform, collision or identity changed "+key)


def simple_probe(survey, points):
    blocked = [p for p in points if not survey.clear(p)]
    require(not blocked, "Blocked standing capsule checks "+str(blocked))
    return len(points)


class Stage:
    def __init__(self, u, project, run, action, copy, lower, windows, finishes=False):
        self.u = u
        self.project, self.run, self.action = project, run, action
        self.lower, self.windows = lower, windows
        self.finishes = finishes
        if finishes:
            validate_finishes()
        self.root, self.target, self.folder = check_paths(run, action, project, copy)
        self.assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
        self.actors = u.get_editor_subsystem(u.EditorActorSubsystem)
        self.level = u.get_editor_subsystem(u.LevelEditorSubsystem)
        self.editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
        self.stock, _ = read_groups(ORIGINAL+FRESH)
        self.spec = dict(run=run, source=ROOT, source_sha256=SOURCE["map_sha256"],
                         destination=self.target, reduced=lower, windows=windows, finishes=finishes,
                         inputs=inputs())
        self.added = {}
        self.active = None
        self.boxes = []
        self.lamps = []
        self.reveals = []
        self.treatments = []
        self.seen_finishes = {}

    def load(self, path):
        require(not self.editor.get_game_world(), "Do not run this in Play")
        require(not self.u.EditorLoadingAndSavingUtils.get_dirty_map_packages(),
                "Refuse to replace an unsaved editor level")
        require(self.assets.does_asset_exist(path) and self.level.load_level(path), "Unloaded level "+path)
        world = self.editor.get_editor_world()
        require(world and world.get_path_name().split(".")[0] == path, "Incorrect level")
        self.active = path
        return Survey(self.u, world, self.actors.get_all_level_actors())

    def spawn(self, cls, pos, yaw, label, room, pitch=0.):
        u = self.u
        require(self.active == self.target and label not in self.added, "Wrong target or duplicate "+label)
        a = self.actors.spawn_actor_from_class(cls, u.Vector(*pos), u.Rotator(yaw=yaw, pitch=pitch))
        require(a, "Spawn failed "+label)
        a.set_actor_label(label)
        a.set_folder_path("Shop Art/"+room)
        properties(a, tags=[u.Name(NEW), u.Name(NEW+"_"+self.run)])
        self.added[label] = a
        return a

    def static(self, pos, yaw, label, room, mesh, size=None, blocking=False):
        u = self.u
        actor = self.spawn(u.StaticMeshActor, pos, yaw, label, room)
        comp = actor.get_component_by_class(u.StaticMeshComponent)
        comp.set_static_mesh(mesh)
        require(comp.get_editor_property("static_mesh") == mesh, "Cannot bind "+label)
        if size:
            actor.set_actor_scale3d(u.Vector(*(v/100. for v in size)))
        properties(comp, use_default_collision=False)
        comp.set_collision_profile_name(u.Name("BlockAll" if blocking else "NoCollision"))
        actor.set_actor_enable_collision(blocking)
        if blocking:
            comp.set_visibility(False)
            actor.set_actor_hidden_in_game(True)
            properties(comp, cast_shadow=False)
        return actor, comp

    def place(self, item):
        asset, pos, yaw = item["asset"], item["pos"], item["yaw"]
        mesh = self.lib.mesh(asset)
        actor, comp = self.static(pos, yaw, item["label"], item["room"], mesh)
        self.lib.apply_finish(comp, asset)
        if asset != "ShopPendant":
            # Per-component visibility limits affect only the new scenery.
            display_range = (1450 if self.lower else 2600) if not item["solid"] else (2200 if self.lower else 3600)
            properties(comp, ld_max_draw_distance=float(display_range))
        if item["solid"]:
            centre, size = collision_box(item, self.stock)
            key = item["label"]+"_Block"
            self.static(centre, yaw, key, item["room"], self.cube, size, True)
            self.boxes.append(dict(label=key, point=(*centre[:2], pos[2]+size[2]),
                                   centre=centre, size=size, yaw=yaw))

    def light(self, spec):
        u = self.u
        dx, dy, dz = (b-a for a, b in zip(spec.position, spec.target))
        pitch = math.degrees(math.atan2(dz, math.hypot(dx, dy)))
        yaw = math.degrees(math.atan2(dy, dx))
        label = "EBM_"+spec.key
        actor = self.spawn(u.SpotLight, spec.position, yaw, label, "Lighting", pitch)
        comp = actor.get_component_by_class(u.SpotLightComponent)
        properties(comp, mobility=u.ComponentMobility.MOVABLE, intensity_units=u.LightUnits.LUMENS,
                   use_temperature=True, temperature=float(spec.kelvin), intensity=float(spec.lumens),
                   inner_cone_angle=27., outer_cone_angle=54., attenuation_radius=370.,
                   source_radius=7., cast_shadows=spec.shadow, max_draw_distance=2200.,
                   max_distance_fade_range=350.)
        self.lamps.append(dict(label=label, settings=asdict(spec)))

    def glaze(self, source, windows):
        if not windows:
            return
        glass = make_glass(self.u, self.lib)
        for window in windows:
            require(source.window_eligible(source.by_id[window.wall], source.by_id[window.pane]),
                    "Unexpected front finish")
            wall = source.actors[window.wall].get_component_by_class(self.u.StaticMeshComponent)
            pane = source.actors[window.pane].get_component_by_class(self.u.StaticMeshComponent)
            old = wall.get_material(0)
            for piece in window.pieces:
                _, comp = self.static(piece.center, 0, "Shop_"+piece.key, "OldTerrace",
                                      self.cube, tuple(2*v for v in piece.extent))
                comp.set_material(0, old)
            # Only the visuals change. Even invisible original wall collision must stay intact.
            wall.set_visibility(False)
            wall.set_hidden_in_game(True)
            properties(wall, cast_shadow=False)
            pane.set_material(0, glass)
            properties(pane, cast_shadow=False)
            self.reveals.append(dict(wall=window.wall, pane=window.pane, glass=glass.get_path_name(),
                                     old_collision=str(wall.get_collision_profile_name())))

    def surface_work(self, source, proposal):
        """Change only verified cube material slots on the duplicated map."""
        require(self.active == self.target, "Refuse surface overrides on the original")
        finishes = install(self.u, self.lib, proposal.finishes.values())
        revealed = {w.wall: w for w in proposal.panes}
        for key, family in sorted(proposal.finishes.items()):
            if key in revealed:
                # The old slab stays intact and hidden. Match each new return.
                actors = [self.added["Shop_"+p.key] for p in revealed[key].pieces]
            else:
                require(source.original_finish(source.by_id[key], BASE_FINISH[family]),
                        "Existing surface changed "+key)
                actors = [source.actors[key]]
            for actor in actors:
                comp = actor.get_component_by_class(self.u.StaticMeshComponent)
                old = comp.get_material(0)
                require(old and old.get_name() == BASE_FINISH[family], "Unexpected source finish")
                material = finishes[family]
                row = dict(actor=actor.get_name(), original=old.get_path_name(),
                           applied=material.get_path_name(), collision=str(comp.get_collision_profile_name()))
                comp.set_material(0, material)
                self.treatments.append(row)

    def check(self, survey, receipt):
        u = self.u
        by_label = {b.label: b for b in survey.bodies if NEW in b.tags}
        require(len(by_label) == len(receipt["added"]) and
                len(survey.bodies) == FIRST_COUNT+len(receipt["added"]), "Changed actor count")
        for label, key in receipt["added"].items():
            require(label in by_label and by_label[label].key == key, "Missing added piece "+label)
        for item in receipt["items"]:
            b = by_label[item["label"]]
            require(b.mesh == receipt["meshes"][item["asset"]] and
                    math.dist((*b.center[:2], b.bottom), item["pos"]) < .6 and
                    abs(turn(b.yaw-item["yaw"])) < .03, "Review transform "+b.label)
            comp = survey.actors[b.key].get_component_by_class(u.StaticMeshComponent)
            require(str(comp.get_collision_profile_name()) == "NoCollision", "Visual acquired collision")
        for key, asset in receipt["original"].items():
            require(key in survey.actors and TAG_OLD in survey.by_id[key].tags, "Original display lost")
        for key, asset in list(receipt["original"].items())+[
                (by_label[it["label"]].key, it["asset"]) for it in receipt["items"]]:
            comp = survey.actors[key].get_component_by_class(u.StaticMeshComponent)
            mat = comp.get_material(0)
            require(mat.get_path_name() == receipt["finishes"][self.stock[asset].family] and
                    material_flags(mat.get_base_material()), "Material usage missing for "+asset)
        for entry in receipt["blocks"]:
            body = by_label[entry["label"]]
            comp = survey.actors[body.key].get_component_by_class(u.StaticMeshComponent)
            require(body.cube and math.dist(body.center, entry["centre"]) < .5 and
                    math.dist((*body.size(entry["yaw"]), 2*body.extent[2]), entry["size"]) < .5
                    and str(comp.get_collision_profile_name()) == "BlockAll" and
                    not comp.get_editor_property("visible"), "Simple collision changed "+body.key)
            hit = survey.trace(*entry["point"])
            require(hit and hit[1] == by_label[entry["label"]].key and
                    abs(hit[0]-entry["point"][2]) < 1., "Simple collider failed "+entry["label"])
        for w in receipt["windows"]:
            wall = survey.actors[w["wall"]].get_component_by_class(u.StaticMeshComponent)
            pane = survey.actors[w["pane"]].get_component_by_class(u.StaticMeshComponent)
            require(not wall.get_editor_property("visible") and
                    str(wall.get_collision_profile_name()) == w["old_collision"] and
                    pane.get_material(0).get_path_name() == w["glass"], "Changed window or collision")
        for light in receipt["lights"]:
            comp = survey.actors[by_label[light["label"]].key].get_component_by_class(u.SpotLightComponent)
            settings = light["settings"]
            require(comp and abs(comp.get_editor_property("intensity")-settings["lumens"]) < 1
                    and abs(comp.get_editor_property("temperature")-settings["kelvin"]) < 1,
                    "Missing light settings")
        for treatment in receipt["treatments"]:
            comp = survey.actors[treatment["actor"]].get_component_by_class(u.StaticMeshComponent)
            material = comp.get_material(0)
            require(material and material.get_path_name() == treatment["applied"]
                    and material.get_path_name().startswith(self.root+"/Surface/")
                    and str(comp.get_collision_profile_name()) == treatment["collision"]
                    and not material.get_editor_property("tangent_space_normal")
                    and material_flags(material), "Changed wall/floor finish or collision")
        check_map(self.project)
        return simple_probe(survey, receipt["probes"])

    def execute(self):
        check_map(self.project)
        self.folder.mkdir(parents=True, exist_ok=True)
        receipt_file = self.folder / (self.action+".json")
        require(not receipt_file.exists(), "Receipt exists. Choose a new run name")
        survey_file, build_file = self.folder/"survey.json", self.folder/"build.json"
        base = self.load(ROOT)
        require(len(base.bodies) == FIRST_COUNT, "Unexpected FWaitingRoom actor count")
        original = map_state(base.actors.values())
        state_hash = signature(original)
        if self.action == "verify":
            existing = json.loads(build_file.read_bytes())
            require(existing["spec"] == self.spec and existing["before"] == state_hash
                    and existing["map_sha256"] == map_hash(self.project, self.target),
                    "Changed map, source or invocation")
            checked = self.load(self.target)
            preserve(original, map_state(checked.actors.values()))
            count = self.check(checked, existing)
            save_receipt(receipt_file, dict(spec=self.spec, readback=True, checks=count,
                         map_sha256=existing["map_sha256"], pieces=len(existing["items"]),
                         original_actor_count=FIRST_COUNT, build_sha256=sha(build_file)))
            self.u.log("EBM_SHOPS_VERIFIED "+str(count)+" clear probes, independent level reload")
            return

        require(not self.assets.does_asset_exist(self.target)
                and not self.assets.does_directory_exist(self.root), "Use a fresh version name")
        proposal = compile_scene(base, self.stock, self.lower, self.windows, self.finishes)
        pre = simple_probe(base, proposal.probes)
        items = list(proposal.additions())
        if self.action == "survey":
            save_receipt(receipt_file, dict(spec=self.spec, proposal=proposal.payload(), before=state_hash,
                          items=items, pre=pre, existing=len(proposal.original)))
            self.u.log("EBM_SHOPS_SURVEY "+str(len(items))+" proposed meshes, "+str(pre)+" clear probes")
            return

        survey = json.loads(survey_file.read_bytes())
        require(survey["spec"] == self.spec and survey["before"] == state_hash and
                survey["proposal"] == proposal.payload(), "Survey no longer matches, review a new run")
        require(items and any(item["asset"] != "ShopPendant" for item in items),
                "No supported stock additions, keep the previous map")
        local = self.folder/"GLB"
        manifest = prepare(local, [item["asset"] for item in items], self.stock)
        duplicate = self.assets.duplicate_asset(ROOT, self.target)
        require(duplicate and self.assets.save_loaded_asset(duplicate, False), "Could not duplicate map")
        source = self.load(self.target)
        preserve(original, map_state(source.actors.values()))
        second = compile_scene(source, self.stock, self.lower, self.windows, self.finishes)
        require(second.payload() == proposal.payload(), "Duplicated level changed measured fit")
        require(simple_probe(source, proposal.probes) == pre, "Clearance changed on duplication")
        self.lib = Library(self.u, self.root, local, self.stock, manifest)
        self.cube = self.assets.load_asset(CUBE+".Cube")
        require(self.cube, "No engine collision primitive")
        for key, name in sorted(proposal.original.items()):
            comp = source.actors[key].get_component_by_class(self.u.StaticMeshComponent)
            self.lib.apply_finish(comp, name)
        self.glaze(source, proposal.panes)
        if self.finishes:
            self.surface_work(source, proposal)
        for item in items:
            self.place(item)
        for spec in proposal.lights:
            self.light(spec)
        receipt = dict(spec=self.spec, added={k: a.get_name() for k, a in self.added.items()},
                       original=proposal.original, items=items, blocks=self.boxes, before=state_hash,
                       windows=self.reveals, lights=self.lamps, issues=proposal.issues,
                       treatments=self.treatments,
                       probes=proposal.probes, pre=pre, import_files=manifest, packages=self.lib.created,
                       meshes={k: v.get_path_name() for k, v in self.lib.meshes.items()},
                       finishes={k: v.get_path_name() for k, v in self.lib.materials.items()})
        after = Survey(self.u, source.world, self.actors.get_all_level_actors())
        preserve(original, map_state(after.actors.values()))
        receipt["post"] = self.check(after, receipt)
        require(self.level.save_current_level(), "Successor save failed")
        check_map(self.project)
        receipt["map_sha256"] = map_hash(self.project, self.target)
        save_receipt(receipt_file, receipt)
        self.u.log("EBM_SHOPS_STAGED "+str(len(items))+" pieces, "+str(receipt["post"])+" clear probes")


def run():
    import unreal as u
    project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    stage = Stage(u, project, os.environ["EBM_SHOP_RUN"], os.environ.get("EBM_SHOP_ACTION", "survey"),
                  Path(os.environ["EBM_SHOP_COPY"]), os.environ.get("EBM_SHOP_REDUCED") == "1",
                  os.environ.get("EBM_SHOP_WINDOWS") == "1",
                  os.environ.get("EBM_SHOP_FINISHES") == "1")
    stage.execute()


if __name__ == "__main__":
    run()
