"""Local material overrides only. Keep the existing mesh UVs and assets untouched."""
from finishes import MAPS, PERIOD, validate
from geometry import require
from native_assets import USAGE, material_flags


def build_graph(u, mat, textures, pitch):
    """Project every flat cube face and reconstruct the scanned normal in world space.

    Interpolate the vertex normal so the pixel normal is never used to find
    its own coordinates. The texture reads use a single axis per face, with
    no three-way texture blend. Positions and periods are both centimetres.
    """
    g = u.MaterialEditingLibrary

    def node(kind, x, y, **kw):
        n = g.create_material_expression(mat, getattr(u, "MaterialExpression"+kind), x, y)
        require(n, "No expression "+kind)
        for k, v in kw.items():
            n.set_editor_property(k, v)
        return n

    def link(src, dest, pin="", output=""):
        require(g.connect_material_expressions(src, output, dest, pin),
                "Cannot connect "+str(output)+" to "+str(pin))
        return dest

    def connect(src, slot, output=""):
        require(g.connect_material_property(src, output, getattr(u.MaterialProperty, "MP_"+slot)),
                "Cannot bind "+slot)

    def vector(rgb, x, y):
        return node("Constant3Vector", x, y, constant=u.LinearColor(*rgb, 1.))

    def binary(kind, x, y, a, b):
        n = node(kind, x, y)
        link(a, n, "A")
        link(b, n, "B")
        return n

    def component(src, channel, x, y):
        return link(src, node("ComponentMask", x, y, r=channel == 0,
                              g=channel == 1, b=channel == 2, a=False))

    mat.set_editor_property("tangent_space_normal", False)
    for name in USAGE:
        mat.set_editor_property(name, True)
    p = node("WorldPosition", -2150, -530)
    vertex = node("VertexNormalWS", -2650, 55)
    face = link(vertex, node("VertexInterpolator", -2400, 55))
    mask = link(face, node("Abs", -2180, 55))
    x = component(mask, 0, -1980, 35)
    z = component(mask, 2, -1980, 315)
    right = vector((1., 0., 0.), -1980, -190)
    away = vector((0., 1., 0.), -1980, 160)
    down = vector((0., 0., -1.), -1980, 505)
    # U follows X, except on ±X faces where it follows Y. V runs down
    # vertical walls and along Y on horizontal returns and the floor.
    a = binary("LinearInterpolate", -1720, -125, right, away)
    link(x, a, "Alpha")
    b = binary("LinearInterpolate", -1720, 260, down, away)
    link(z, b, "Alpha")
    dot_u = binary("DotProduct", -1490, -360, p, a)
    dot_v = binary("DotProduct", -1490, -155, p, b)
    xy = binary("AppendVector", -1280, -260, dot_u, dot_v)
    scale = node("Constant", -1280, -80, r=1./pitch)
    uv = binary("Multiply", -1070, -245, xy, scale)

    def sample(key, mode, y):
        sampler = getattr(u.MaterialSamplerType, "SAMPLERTYPE_"+mode)
        value = node("TextureSample", -850, y, texture=textures[key], sampler_type=sampler)
        return link(uv, value)  # first material input is the UV pin

    albedo = sample("Diffuse", "COLOR", -690)
    arm = sample("arm", "MASKS", -320)
    normal = sample("nor_gl", "NORMAL", 45)
    connect(albedo, "BASE_COLOR")
    connect(arm, "AMBIENT_OCCLUSION", "R")
    connect(arm, "ROUGHNESS", "G")
    connect(arm, "METALLIC", "B")
    # A texture's green channel was flipped once on import to match V down.
    parts = [binary("Multiply", -365, 120+i*180, basis,
                    component(normal, i, -563, 117+i*180))
             for i, basis in enumerate((a, b, face))]
    tangent = binary("Add", -148, 188, parts[0], parts[1])
    world = binary("Add", 62, 284, tangent, parts[2])
    connect(link(world, node("Normalize", 261, 294)), "NORMAL")
    g.recompile_material(mat)
    require(material_flags(mat), "Incomplete shop surface usage flags")


def install(u, lib, names):
    """Import only the eligible CC0 families, once per staged copy."""
    if not names:
        return {}
    source = validate()
    root = lib.root+"/Surface"
    require(not lib.assets.does_directory_exist(root), "Existing shop surface folder")
    tools = u.AssetToolsHelpers.get_asset_tools()
    built = {}
    for name in sorted(set(names)):
        textures = {}
        for role in MAPS:
            path = source[name][role]
            task = u.AssetImportTask()
            folder = root+"/"+name
            for key, value in dict(filename=str(path), destination_path=folder, automated=True,
                                   save=False, replace_existing=False).items():
                task.set_editor_property(key, value)
            tools.import_asset_tasks([task])
            imported = list(task.get_editor_property("imported_object_paths"))
            require(len(imported) == 1 and imported[0].startswith(folder+"/"),
                    "Unexpected texture import "+str(path))
            texture = lib.assets.load_asset(imported[0])
            require(isinstance(texture, u.Texture2D), "Expected a shop texture "+role)
            mode = {"arm": "TC_MASKS", "Diffuse": "TC_DEFAULT", "nor_gl": "TC_NORMALMAP"}[role]
            texture.set_editor_property("virtual_texture_streaming", False)
            texture.set_editor_property("compression_settings", getattr(u.TextureCompressionSettings, mode))
            texture.set_editor_property("srgb", role == "Diffuse")
            if role == "nor_gl":
                texture.set_editor_property("flip_green_channel", True)
            textures[role] = lib.save(texture)
        mat = tools.create_asset("M_"+name, root, u.Material, u.MaterialFactoryNew())
        require(mat, "Failed to create "+name)
        build_graph(u, mat, textures, PERIOD[name])
        built[name] = lib.save(mat)
    return built
