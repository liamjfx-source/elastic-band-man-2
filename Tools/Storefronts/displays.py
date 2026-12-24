"""Shop shelf presets shared by the Blender proof and the level dressing pass.

Right is customer's right, back points away from customer. All distances are
centimetres and angles are anti-clockwise as seen from above the display.
"""
from dataclasses import dataclass, replace
import math


@dataclass(frozen=True)
class Piece:
    asset: str
    right: float = 0.
    back: float = 0.
    up: float = 0.
    angle: float = 0.


# Top faces measured from the rebased fitted meshes, never from drawer bottoms.
PINE = (41.34502, 78.97052, 116.46394, 154.19714)
RACK = (13.39606, 63.96775, 114.60330, 165.22469)
ORDER = {
    "ColdDrinks": (
        Piece("ColdCabinet"),
        Piece("MineralWater", -37, -8, 35), Piece("DairyDrinks", 37, -8, 35),
        Piece("DairyDrinks", -37, -8, 77), Piece("OrchardJuices", 37, -8, 77),
        Piece("OrchardJuices", -37, -8, 119), Piece("MineralWater", 37, -8, 119),
        Piece("MineralWater", -37, -8, 161), Piece("DairyDrinks", 37, -8, 161),
    ),
    "LarchBack": (
        Piece("LarchDresser"),
        Piece("LarchMenu", 0, 15.5, 150),
        Piece("ButterCroissants", -48, -2, 108),
        Piece("TeaCaddies", -5, -3, 108),
        Piece("Preserves", 31, -3, 108),
        Piece("TablePosy", 59, -3, 108),
    ),
    "RiverBack": (
        Piece("RiverDresser"),
        Piece("RiversideMenu", 0, 15.5, 150),
        Piece("CoffeeBags", -52, -2, 108),
        Piece("TeaCaddies", -17, -2, 108),
        Piece("OrchardHerbs", 21, -2, 108),
        Piece("Preserves", 55, -3, 108),
    ),
    "FreshFlowers": (
        Piece("FloristBench"),
        Piece("TulipBucket", -24, 0, 54, -4),
        Piece("DaffodilBucket", 24, 0, 54, 5),
    ),
    "TeaForTwo": (
        Piece("BistroTable"),
        Piece("TablePosy", 0, 0, 75),
        Piece("FlatWhites", 0, -17, 75, -4),
    ),
    "Harvest": (
        Piece("OrchardStep"),
        Piece("OrchardApples", -25, -19, 88),
        Piece("OrchardPears", 25, -19, 88),
        Piece("OrchardOranges", -25, 19, 106),
        Piece("OrchardCarrots", 25, 19, 106),
    ),
    "BreadWindow": (
        Piece("BakeCounter"),
        Piece("SourdoughBoard", -53, -19, 96, -3),
        Piece("ButterCroissants", -2, -19, 96, 3),
        Piece("CarrotCake", 36, -20, 96),
        Piece("BaguetteBasket", -54, 19, 96),
        Piece("CherryBakewells", -10, 19, 96),
        Piece("Preserves", 32, 19, 96),
        Piece("OrchardHerbs", 64, 19, 96),
    ),
    "CoffeeBar": (
        Piece("CafeCounter"),
        Piece("EspressoMachine", -21, 11, 94),
        Piece("CoffeeGrinder", -62, 13, 94),
        Piece("CoffeeBags", 29, 17, 94),
        Piece("FlatWhites", -21, -23, 94, -7),
        Piece("CoffeeCaddy", 52, -17, 94, 4),
    ),
    "PayDesk": (
        Piece("Checkout"),
        Piece("CounterTill", -5, 8, 91),
        Piece("CardReader", 19, -19, 91, -11),
        Piece("MarketScale", -49, -1, 91),
        Piece("BasketStack", 47, 9, 91),
    ),
    "Pantry": (
        Piece("PineCubby"),
        Piece("JuiceCartons", -35.1, 0, PINE[0]),
        Piece("Preserves", 0, -3, PINE[0]),
        Piece("CoffeeBags", 35.1, -3, PINE[0]),
        Piece("TeaCaddies", -35.1, 0, PINE[1]),
        Piece("CoffeeBags", 0, -3, PINE[1]),
        Piece("TeaCaddies", 35.1, 0, PINE[1]),
        Piece("Preserves", -35.1, -3, PINE[2]),
        Piece("JuiceCartons", 0, -3, PINE[2]),
        Piece("OrchardHerbs", 35.1, -1, PINE[2]),
    ),
    "CoffeeShelf": (
        Piece("PineCubby"),
        Piece("Preserves", -35.1, -3, PINE[0]),
        Piece("JuiceCartons", 0, 0, PINE[0]),
        Piece("Preserves", 35.1, -3, PINE[0]),
        Piece("TeaCaddies", -35.1, 0, PINE[1]),
        Piece("OrchardHerbs", 0, -2, PINE[1]),
        Piece("TeaCaddies", 35.1, 0, PINE[1]),
        Piece("CoffeeBags", -35.1, -3, PINE[2]),
        Piece("CoffeeBags", 0, -3, PINE[2]),
        Piece("CoffeeBags", 35.1, -3, PINE[2]),
        Piece("TablePosy", -38, 0, PINE[3]),
        Piece("CarrotCake", 0, -1, PINE[3]),
        Piece("OrchardHerbs", 34, 0, PINE[3]),
    ),
    "Grocer": (
        Piece("MarketRack"),
        Piece("OrchardCarrots", -25, -6, RACK[0]),
        Piece("OrchardPears", 25, -6, RACK[0]),
        Piece("OrchardApples", -25, -6, RACK[1]),
        Piece("OrchardOranges", 25, -6, RACK[1]),
        Piece("OatBoxes", -25, -10, RACK[2]),
        Piece("JuiceCartons", 21, -9, RACK[2]),
        Piece("CoffeeBags", -32, -9, RACK[3]),
        Piece("TeaCaddies", 1, -7, RACK[3]),
        Piece("Preserves", 34, -10, RACK[3]),
    ),
    "Bakery": (
        Piece("MarketRack"),
        Piece("OatBoxes", -25, -9, RACK[0]),
        Piece("OatBoxes", 25, -10, RACK[0]),
        Piece("SourdoughBoard", -25, -6, RACK[1]),
        Piece("BaguetteBasket", 21, -8, RACK[1]),
        Piece("CherryBakewells", -28, -6, RACK[2]),
        Piece("ButterCroissants", 17, -7, RACK[2]),
        Piece("TeaCaddies", -33, -7, RACK[3]),
        Piece("CoffeeBags", 0, -9, RACK[3]),
        Piece("TeaCaddies", 33, -7, RACK[3]),
    ),
}

# Keep the six-piece native CoffeeBar layout stable for the #35 receipt.
ORDER["Takeaway"] = ORDER["CoffeeBar"] + (Piece("CafeTent", 16, -26, 94, -6),)

# Old Terrace's opaque sill reaches 107.5 cm above the floor. Keep the
# existing floor counters intact and lift the stock only in a verified bay.
BAY_PRESETS = {"BreadWindow": "RaisedBread", "Harvest": "RaisedHarvest"}
BAY_BASES = {"BreadPlinth": "BakeCounter", "HarvestPlinth": "OrchardStep"}
for _layout, _preset in BAY_PRESETS.items():
    _base = next(n for n, top in BAY_BASES.items() if top == ORDER[_layout][0].asset)
    ORDER[_preset] = (Piece(_base),) + tuple(replace(item, up=item.up+36.)
                                           for item in ORDER[_layout])

# Matching bentwood seats are floor objects, separately checked for clearance.
SEATS = (Piece("BistroChair", -60, 0, 0, 90), Piece("BistroChair", 60, 0, 0, -90))


def pieces(name):
    return ORDER[name] if name in ORDER else (Piece(name),)


def footprint(size, degrees):
    t = math.radians(degrees)
    c, s = abs(math.cos(t)), abs(math.sin(t))
    return c*size[0] + s*size[1], s*size[0] + c*size[1]


def dimensions(name, stock):
    w, d, h = 0., 0., 0.
    for item in pieces(name):
        size = stock[item.asset].size
        wi, di = footprint(size, item.angle)
        w = max(w, 2*abs(item.right) + wi)
        d = max(d, 2*abs(item.back) + di)
        h = max(h, item.up + size[2])
    return w, d, h
