"""Low, 28 mm deep fielded timber linings for solid indoor walls.

One 216 cm module has four 54 cm fields. The back is a single contact
plane. Brass and top rails run through to the next module, with no cap
over a glazing panel, door opening or existing wall artwork.
"""
import kit as k
from terrace import _panel


def lining(name, main, light, dark):
    p = {"green": k.mat(name+"Paint", main, .434, grain="wood"),
         "shade": k.mat(name+"Rebate", dark, .54),
         "light": k.mat(name+"Lip", light, .4),
         "brass": k.mat("LiningBrass", "#cb9850", .295, .74)}
    parts = [k.box("Mounting plane", (0., .95, 56.), (216., .90, 112.), p["green"])]
    for base, top, depth, material in (
            (0, 8.5, 1.5, "shade"), (8.5, 10., 1.75, "green"), (10., 10.6, 1.55, "light"),
            (100., 101., 1.18, "shade"), (101., 104., 1.38, "green"),
            (104., 105., 1.67, "brass"), (105., 110., 1.5, "green"),
            (110., 112., 1.9, "light")):
        parts.append(k.box("Continuous rail", (0, .5-.5*depth, (base+top)/2),
                           (216., depth, top-base), p[material], .14, 1, profile=.5))
    for i in range(4):
        x = 54*i-81
        parts.append(_panel("Fielded wainscot", x, .5, 55.25, 48., 84.,
                            p, depth=1.28, inset=3.3))
        parts.append(k.box("Timber field", (x, -.95, 55.25), (37.2, .34, 72.4),
                           p["green"], .16, 1, profile=.5))
        for s in (-1, 1):
            parts.append(k.box("Reeded line", (x+s*24.97, .09, 55.3), (.78, .82, 88.1),
                               p["light"], .22, 1, profile=.5))
    return parts


def build():
    return {
        "LarchLining": lining("LarchWall", "#712f2a", "#884039", "#4a1d19"),
        "RiverLining": lining("RiverWall", "#184747", "#22615c", "#102d2f"),
        "TerraceLining": lining("TerraceWall", "#154638", "#26614d", "#102923"),
    }
