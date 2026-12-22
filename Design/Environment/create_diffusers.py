"""Execute in the UE 5.9 Editor on a private V2 copy. No level is edited."""
import hashlib
import json
import math
from pathlib import Path

PACKAGE = "/Game/Generated/EBMDayNight/R01"
MASTER = "M_EBM_Diffuser"
NIGHT = "EBM_Night"
OUTPUT = "EBM_Output"
TINT = "EBM_Tint"
# Provisional linear-light presets. Calibrate from the in-game camera.
PRESETS = {
    "MI_EBM_Terrace": (280.0, (1.00, 0.61, 0.32)),
    "MI_EBM_Street": (520.0, (1.00, 0.85, 0.64)),
    "MI_EBM_Freight": (170.0, (0.51, 0.74, 1.00)),
}
RECEIPT = "EBMDayNight/diffusers-v1.json"


def build_graph(ue, material):
    lib = ue.MaterialEditingLibrary

    def node(cls, x, y, **props):
        expr = lib.create_material_expression(material, cls, x, y)
        if expr is None:
            raise RuntimeError(f"Cannot create {cls}")
        for key, value in props.items():
            expr.set_editor_property(key, value)
        return expr

    def wire(source, dest, pin=""):
        if not lib.connect_material_expressions(source, "", dest, pin):
            raise RuntimeError(f"Cannot wire material input {pin}")

    def product(a, b, x, y):
        result = node(ue.MaterialExpressionMultiply, x, y)
        wire(a, result, "A")
        wire(b, result, "B")
        return result

    # At grazing angles the shade rim is dimmer. Keep the surface opaque and
    # lit so furniture remains visible through the separate glazed opening.
    albedo = node(ue.MaterialExpressionConstant3Vector, -400, -460,
                  constant=ue.LinearColor(0.68, 0.63, 0.54, 1.0))
    roughness = node(ue.MaterialExpressionConstant, -400, -220, r=0.56)
    night = node(ue.MaterialExpressionScalarParameter, -1450, 0,
                 parameter_name=ue.Name(NIGHT), default_value=0.0)
    power = node(ue.MaterialExpressionScalarParameter, -1450, 200,
                 parameter_name=ue.Name(OUTPUT), default_value=300.0)
    colour = node(ue.MaterialExpressionVectorParameter, -1160, 370,
                  parameter_name=ue.Name(TINT), default_value=ue.LinearColor(1, 1, 1, 1))
    edge = node(ue.MaterialExpressionFresnel, -1450, 720,
                exponent=2.4, base_reflect_fraction=0.0)
    edge_amount = node(ue.MaterialExpressionMultiply, -1140, 720, const_b=0.38)
    wire(edge, edge_amount, "A")
    shade = node(ue.MaterialExpressionOneMinus, -890, 720)
    wire(edge_amount, shade)
    level = product(night, power, -1140, 50)
    emission = product(product(level, colour, -850, 140), shade, -480, 260)
    prop = ue.MaterialProperty
    for source, channel in ((albedo, prop.MP_BASE_COLOR), (roughness, prop.MP_ROUGHNESS),
                            (emission, prop.MP_EMISSIVE_COLOR)):
        if not lib.connect_material_property(source, "", channel):
            raise RuntimeError(f"Cannot connect {channel}")
    lib.recompile_material(material)
    scalars = {str(name) for name in lib.get_scalar_parameter_names(material)}
    vectors = {str(name) for name in lib.get_vector_parameter_names(material)}
    if not {NIGHT, OUTPUT} <= scalars or TINT not in vectors:
        raise RuntimeError("Material parameter readback failed")


def create(ue):
    version = ue.SystemLibrary.get_engine_version().split("-")[0]
    if not version.startswith("5.9."):
        raise RuntimeError("Use Unreal Engine 5.9 for this generator")
    if not ue.load_class(None, "/Script/ElasticBandManV2.EBMDayNightCycle"):
        raise RuntimeError("Run in a V2 copy built with the lighting actor")
    assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    editor = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
    if not assets or not editor or editor.get_game_world():
        raise RuntimeError("Run in Editor outside Play mode")
    if ue.AssetRegistryHelpers.get_asset_registry().is_loading_assets():
        raise RuntimeError("Wait for the asset registry to finish scanning")
    loading = ue.EditorLoadingAndSavingUtils
    if loading.get_dirty_map_packages() or loading.get_dirty_content_packages():
        raise RuntimeError("Finish or save pending edits in the private copy first")

    content = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir()))
    package_dir = content / PACKAGE.removeprefix("/Game/")
    receipt = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / RECEIPT
    names = [MASTER, *PRESETS]
    for name in names:
        path = f"{PACKAGE}/{name}"
        if assets.does_asset_exist(path) or any(package_dir.glob(name + ".*")):
            raise RuntimeError(f"Existing asset, refusing to overwrite {path}")
    if receipt.exists():
        raise RuntimeError("Existing receipt, refusing to overwrite it")
    tools = ue.AssetToolsHelpers.get_asset_tools()
    lib = ue.MaterialEditingLibrary

    def new_asset(name, cls, factory):
        asset = tools.create_asset(name, PACKAGE, cls, factory, overwrite_existing=False)
        if not isinstance(asset, cls) or asset.get_path_name() != f"{PACKAGE}/{name}.{name}":
            raise RuntimeError(f"Could not create exact new package for {name}")
        return asset

    material = new_asset(MASTER, ue.Material, ue.MaterialFactoryNew())
    build_graph(ue, material)
    made = [material]
    for name, (brightness, rgb) in PRESETS.items():
        child = new_asset(name, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
        lib.set_material_instance_parent(child, material)
        if not lib.set_material_instance_scalar_parameter_value(child, ue.Name(OUTPUT), brightness):
            raise RuntimeError(f"Cannot set output on {name}")
        colour = ue.LinearColor(*rgb, 1.0)
        if not lib.set_material_instance_vector_parameter_value(child, ue.Name(TINT), colour):
            raise RuntimeError(f"Cannot set tint on {name}")
        lib.update_material_instance(child)
        result = lib.get_material_instance_vector_parameter_value(child, ue.Name(TINT))
        if (lib.get_material_instance_scalar_parameter_value(child, ue.Name(NIGHT)) != 0.0
                or lib.get_material_instance_scalar_parameter_value(child, ue.Name(OUTPUT)) != brightness
                or not all(math.isclose(a, b, abs_tol=1e-5)
                           for a, b in zip((result.r, result.g, result.b), rgb))):
            raise RuntimeError(f"Incorrect material parameter readback for {name}")
        made.append(child)

    files = []
    for name, asset in zip(names, made):
        if not assets.save_loaded_asset(asset, only_if_is_dirty=False):
            raise RuntimeError(f"Save failed for {name}. Retain the copy for inspection")
        for suffix in (".uasset", ".uexp", ".ubulk"):
            path = package_dir / (name + suffix)
            if suffix != ".uasset" and not path.exists():
                continue
            data = path.read_bytes()
            if not data:
                raise RuntimeError(f"Empty package file for {name}")
            files.append({"relative_path": path.relative_to(content).as_posix(),
                          "bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()})
    report = {"schema": 1, "engine": version, "source": "V2-026A",
              "generator_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
              "packages": [f"{PACKAGE}/{name}" for name in names], "content_files": files}
    receipt.parent.mkdir(parents=True, exist_ok=True)
    with receipt.open("x", encoding="utf-8") as stream:
        json.dump(report, stream, indent=2)
    if json.loads(receipt.read_text(encoding="utf-8")) != report:
        raise RuntimeError("Receipt readback mismatch")
    ue.log(f"Saved {len(made)} new diffuser materials. Private receipt in Saved/{RECEIPT}")
    return report


if __name__ == "__main__":
    import unreal
    create(unreal)
