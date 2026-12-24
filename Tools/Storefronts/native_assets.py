"""Reuse #35 and #36 and add only the required meshes in an isolated project."""
import hashlib
import json
import math
from pathlib import Path
import struct

from geometry import READY, read_groups, require
from pack_native import pack

ORIGINAL = ("Fittings", "Service", "Stock")
FRESH = ("Interior", "Lamps", "Millwork", "Posters", "Neighbourhood", "Trim", "Chilled")
OLD_ROOTS = ("/Game/Generated/AstraStorefrontsB", "/Game/Generated/AstraStorefrontsShowroom")
USAGE = ("used_with_nanite", "used_with_instanced_static_meshes")


def xyz(v):
    return (float(v.x), float(v.y), float(v.z))


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def validate_glb(path, item):
    """Check exact engine-facing orientation, indices, UVs and embedded map bytes."""
    payload = path.read_bytes()
    magic, ver, size, length, chunk = struct.unpack_from("<4sIIII", payload)
    require((magic, ver, size, chunk) == (b"glTF", 2, len(payload), 0x4e4f534a)
            and length % 4 == 0 and length+28 < size, "Unexpected GLB header")
    doc = json.loads(payload[20:20+length])
    binary_size, kind = struct.unpack_from("<II", payload, 20+length)
    raw = memoryview(payload)[28+length:]
    require(binary_size == len(raw) and kind == 0x004e4942 and
            doc["buffers"] == [{"byteLength": len(raw)}], "Unexpected GLB buffer")
    require(len(doc["meshes"]) == 1 and doc["meshes"][0]["name"] == item.name and
            doc["nodes"] == [{"name": item.name, "mesh": 0}], "Uncentred or combined GLB")

    def view(i):
        v = doc["bufferViews"][i]
        offset, n = v.get("byteOffset", 0), v["byteLength"]
        require(v["buffer"] == 0 and 0 <= offset <= len(raw)-n and offset % 4 == 0,
                "Invalid GLB view")
        return raw[offset:offset+n]

    primitive = doc["meshes"][0]["primitives"][0]
    for key, expected, code in (("POSITION", item.vertices, "fff"), ("NORMAL", item.normals, "fff"),
                                ("TEXCOORD_0", item.uv, "ff"), ("indices", item.faces, "HHH")):
        i = primitive[key] if key == "indices" else primitive["attributes"][key]
        values = list(struct.iter_unpack("<"+code, view(doc["accessors"][i]["bufferView"])))
        # The Interchange orientation in #35 exchanges glTF Y and Z.
        if key in {"POSITION", "NORMAL"}:
            factor = 100. if key == "POSITION" else 1.
            values = [(factor*x, factor*z, factor*y) for x, y, z in values]
        require(values == expected, item.name+" has changed "+key)
    family = item.family
    original = json.loads((READY / (family+".gltf")).read_bytes())
    require(len(original["images"]) == len(doc["images"]) and doc["materials"] == original["materials"]
            and doc["textures"] == original["textures"], "Wrong embedded material")
    for im, old in zip(doc["images"], original["images"]):
        data = view(im["bufferView"])
        require("uri" not in im and data == (READY / old["uri"]).read_bytes(),
                "External or changed material map")
    return {"sha256": hashlib.sha256(payload).hexdigest(), "bytes": len(raw),
            "family": family, "triangles": len(item.faces)}


def prepare(folder, names, stock):
    """Build the temporary GLBs from the unmodified, native-tested #35 packer."""
    require(not folder.exists(), "Choose a new empty private shop run")
    folder.mkdir(parents=True)
    wanted = {name for name in names if stock[name].family in FRESH}
    result = {}
    for family in sorted({stock[n].family for n in wanted}):
        emitted = pack(family, folder)
        for name in sorted(wanted.intersection(emitted)):
            result[name] = validate_glb(folder/(name+".glb"), stock[name])
    require(set(result) == wanted, "Missing new shop meshes")
    return result


def material_flags(material):
    return all(material.get_editor_property(key) for key in USAGE)


class Library:
    """Never modify shared native mesh assets or material packages."""
    def __init__(self, u, root, local, stock, manifest):
        self.u, self.root, self.local = u, root, local
        self.stock, self.manifest = stock, manifest
        self.assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
        self.meshes, self.materials, self.created = {}, {}, {}
        require(not self.assets.does_directory_exist(root), "Refuse existing shop asset folder")

    def save(self, asset):
        require(asset.get_path_name().startswith(self.root+"/"), "Refuse shared package save")
        require(self.assets.save_loaded_asset(asset, False), "Cannot save private shop asset")
        self.created[asset.get_path_name()] = asset.get_class().get_name()
        return asset

    def copy_material(self, material, key, depth=0):
        u, assets = self.u, self.assets
        require(material and depth < 8, "Missing or circular store material")
        dest = self.root+"/Finishes/"+key
        require(not assets.does_asset_exist(dest), "Finish already exists")
        fresh = assets.duplicate_asset(material.get_path_name(), dest)
        require(fresh and fresh.get_path_name().startswith(self.root+"/"), "Cannot clone finish")
        if isinstance(fresh, u.MaterialInstanceConstant):
            parent = self.copy_material(material.get_editor_property("parent"), key+"_Base", depth+1)
            u.MaterialEditingLibrary.set_material_instance_parent(fresh, parent)
            require(fresh.get_editor_property("parent") == parent, "Unchanged material parent")
            u.MaterialEditingLibrary.update_material_instance(fresh)
        else:
            require(isinstance(fresh, u.Material), "Unexpected shop material type")
            for attr in USAGE:
                fresh.set_editor_property(attr, True)
            u.MaterialEditingLibrary.recompile_material(fresh)
            require(material_flags(fresh), "Material usage flags not retained")
        return self.save(fresh)

    def finish(self, family, original):
        if family not in self.materials:
            self.materials[family] = self.copy_material(original, "M_Shop_"+family)
        return self.materials[family]

    def apply_finish(self, component, name):
        material = self.finish(self.stock[name].family, component.get_material(0))
        component.set_material(0, material)
        require(component.get_material(0) == material, "Store finish rejected")

    def find(self, path):
        u, assets = self.u, self.assets
        found = []
        if assets.does_directory_exist(path):
            # Only search inside this one generated mesh folder. Never load a Fab catalogue.
            for key in assets.list_assets(path, recursive=True, include_folder=False):
                item = assets.load_asset(key)
                if isinstance(item, u.StaticMesh):
                    found.append(item)
        return found

    def mesh(self, name):
        if name in self.meshes:
            return self.meshes[name]
        item, u = self.stock[name], self.u
        leaf = "/"+item.family+"/"+name
        if item.family in ORIGINAL:
            matches = [mesh for root in OLD_ROOTS for mesh in self.find(root+leaf)]
        else:
            dest = self.root+leaf
            glb = self.local/(name+".glb")
            require(sha(glb) == self.manifest[name]["sha256"], "Changed local GLB "+name)
            require(not self.assets.does_directory_exist(dest), "Existing import directory")
            task = u.AssetImportTask()
            for k, v in dict(filename=str(glb), destination_path=dest,
                             automated=True, save=True, replace_existing=False).items():
                task.set_editor_property(k, v)
            u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            matches = self.find(dest)
        require(len(matches) == 1, "Expected one installed "+name)
        mesh = matches[0]
        require(mesh.get_name() == name and mesh.get_num_triangles(0) > 0 and
                mesh.get_num_sections(0) == 1, "Unexpected mesh or section count "+name)
        bounds = mesh.get_bounding_box()
        require(math.dist(xyz(bounds.max - bounds.min), item.size) < 1.2 and
                abs(bounds.min.z) < .35 and max(abs(a+b) for a, b in
                zip(xyz(bounds.min)[:2], xyz(bounds.max)[:2])) < .35, "Review pivot "+name)
        if item.family in FRESH:
            mat = self.finish(item.family, mesh.get_material(0))
            mesh.set_material(0, mat)
            self.save(mesh)
        self.meshes[name] = mesh
        return mesh


if __name__ == "__main__":
    from argparse import ArgumentParser
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("external_cache", type=Path, help="A new directory outside the public checkout")
    args = parser.parse_args()
    path = args.external_cache.resolve()
    require(not path.is_relative_to(READY.parents[2]), "Keep GLBs outside the checkout")
    stock, _ = read_groups(ORIGINAL+FRESH)
    report = prepare(path, stock, stock)
    (path / "pack.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(len(report), "new GLBs verified with the #35 packer")
