"""A reversible visibility treatment for the original opaque Old Terrace shop only."""
from dataclasses import dataclass

from fit import along, box, project, shop_tag
from geometry import require


@dataclass(frozen=True)
class Window:
    wall: str
    pane: str
    pieces: tuple


def measured(room, bodies, old_finish):
    """Return four reveal solids per opening. Keep both existing collision shapes.

    Accept only the tagged Woodland 013D cube assembly and its original
    finishes. If either bay has been reworked, preserve the whole facade.
    """
    if room.name != "OldTerrace":
        return []
    output = []
    for side in ("left", "right"):
        parts = []
        for prefix in ("front_", "pane_", "sill_", "mullion_"):
            group = [b for b in bodies if shop_tag(b, prefix+side)]
            if len(group) != 1 or not group[0].cube:
                return []
            parts.append(group[0])
        wall, pane, sill, jamb = parts
        if not old_finish(wall, pane):
            return []
        yaw = room.yaw
        width, depth = wall.size(yaw)
        w, d = pane.size(yaw)
        height, h = 2*wall.extent[2], 2*pane.extent[2]
        x, back = project(pane.center, wall.center, yaw)
        if (abs(depth-24) > .05 or abs(w-330) > .05 or abs(d-5) > .05 or
                abs(h-134) > .05 or abs(height-365) > .05 or abs(back+14.) > .05
                or abs(width-({"left": 547.5, "right": 807.5}[side])) > .05
                or abs(pane.bottom-room.floor.top-108) > .05
                or any(abs(v-m) > .05 for ob, dims in ((sill, (364., 30., 13., -18.)),
                                                       (jamb, (9., 5., 134., -19.)))
                       for v, m in zip((*ob.size(yaw), 2*ob.extent[2],
                                        project(ob.center, wall.center, yaw)[1]), dims))
                or abs(wall.bottom-room.floor.top-.5) > .05
                or abs(pane.bottom-sill.top-.5) > .05
                or abs(jamb.center[2]-pane.center[2]) > .05 or abs(x) > .05
                or any(abs(project(b.center, wall.center, yaw)[0]) > .05 for b in (sill, jamb))
                or abs(project(wall.center, room.entry.center, yaw)[1]) > .05):
            return []
        # The slab's original material remains on the reveals. A small return
        # overlaps the edge of the glass at all four sides to prevent light leaks.
        w, h = w-1., h-1.
        a, b = pane.center[2]-.5*h, pane.center[2]+.5*h
        base = (*wall.center[:2], 0.)
        cuts = [(-width/2, x-w/2, wall.bottom, wall.top),
                (x+w/2, width/2, wall.bottom, wall.top),
                (x-w/2, x+w/2, wall.bottom, a), (x-w/2, x+w/2, b, wall.top)]
        if any(min(end-start, top-bottom) < 10 for start, end, bottom, top in cuts):
            return []
        pieces = []
        for i, (start, end, bottom, top) in enumerate(cuts):
            pos = along(base, yaw, (start+end)/2, 0., (top+bottom)/2)
            pieces.append(box("Reveal_"+side+"_"+str(i), pos, yaw, end-start, depth, top-bottom))
        left = sum(8*p.extent[0]*p.extent[1]*p.extent[2] for p in pieces)
        require(abs(left+depth*w*h-width*depth*height) < .005, "Shopfront volume mismatch")
        output.append(Window(wall.key, pane.key, tuple(pieces)))
    return output


def make_glass(u, library):
    """Create a private material only for the two replacement window finishes."""
    folder = library.root+"/Finishes"
    name = "M_TerraceGlass"
    require(not library.assets.does_asset_exist(folder+"/"+name), "Glass already exists")
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    require(mat, "Cannot create glass")
    mat.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    graph = u.MaterialEditingLibrary
    for i, (attr, value) in enumerate((("MP_BASE_COLOR", (.19, .28, .31, 1.)),
                                       ("MP_OPACITY", .115), ("MP_ROUGHNESS", .12))):
        if isinstance(value, tuple):
            node = graph.create_material_expression(mat, u.MaterialExpressionConstant3Vector, -420, i*170)
            node.set_editor_property("constant", u.LinearColor(*value))
        else:
            node = graph.create_material_expression(mat, u.MaterialExpressionConstant, -420, i*170)
            node.set_editor_property("r", value)
        require(graph.connect_material_property(node, "", getattr(u.MaterialProperty, attr)),
                "Cannot connect "+attr)
    graph.recompile_material(mat)
    return library.save(mat)
