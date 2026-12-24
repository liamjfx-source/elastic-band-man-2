"""Offline replay. Only #35 actor labels, locations and the exported meshes are real.

The test room extents, ceiling, absent clutter and successful floor responses
are synthetic. They must never be consumed as a native survey or a map.
"""
from dataclasses import replace

from displays import footprint, pieces
from fit import Body, CUBE, along, turn
from high_street import NATIVE, TAG, COLLISION
from surfaces import SurfaceDB, Tri


def handover(stock):
    bodies = []
    for name, (label, floor, yaw, fixtures) in NATIVE.items():
        origin = fixtures[0][1]
        width, depth = (880, 780) if name == "Larch" else (900, 1100)
        centre = along(origin, yaw, 115 if name == "Larch" else 0, 206-depth*.5)
        a, b = footprint((width, depth), yaw)
        for top in (False, True):
            pt = (*centre[:2], centre[2]+(326 if top else -6))
            key = label+" ceiling" if top else floor
            bodies.append(Body(key, key, pt, (a*.5, b*.5, 6), mesh=CUBE))
        for layout, xyz in fixtures:
            for i, p in enumerate(pieces(layout)):
                asset = stock[p.asset]
                path = "/Game/Generated/AstraStorefrontsB/"+asset.family+"/"+p.asset+"."+p.asset
                key = f"{label} | Astra {layout} {i} {p.asset}"
                angle = turn(yaw+p.angle)
                a, b = footprint(asset.size, angle)
                ex = (a*.5, b*.5, asset.size[2]*.5)
                centre = along(xyz, yaw, p.right, p.back, p.up+ex[2])
                visual = Body(key, key, centre, ex, (TAG,), path, angle)
                bodies.append(visual)
                if not i:
                    bodies.append(replace(visual, key=key+" collision", label=key+" collision",
                                          mesh=CUBE, tags=(COLLISION,)))
    return bodies


def desk_triangles(actor, stock):
    """Use the exact Blender exports transformed to the recorded native basis."""
    item = stock[actor.mesh.split(".")[-1]]
    origin = (*actor.center[:2], actor.bottom)
    verts = [along(origin, actor.yaw, -x, y, z) for x, y, z in item.vertices]
    return [Tri.make(tuple(verts[i] for i in face)) for face in item.faces]


def rehearsal_surfaces(rooms, stock, check=lambda floor, area: True):
    return SurfaceDB(lambda actor: desk_triangles(actor, stock), [r.floor.key for r in rooms], check)
