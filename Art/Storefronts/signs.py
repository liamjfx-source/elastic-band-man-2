"""Original illustrated chalkboard faces for the grocer and bakery."""
import math
import os
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont


def blackboard(market):
    rng = np.random.default_rng(802 + market)
    w, h = 800, 1200
    small = Image.fromarray(rng.integers(78, 172, size=(36, 24), dtype=np.uint8))
    dust = np.asarray(small.resize((w, h), Image.Resampling.BICUBIC), float)
    base = np.array([22, 55, 54] if market else [30, 43, 56])
    img = Image.fromarray((base + (dust - 120)[:, :, None] * .13).astype("uint8"))
    d = ImageDraw.Draw(img)
    cream, pale, gold = "#fff4d7", "#83d1b7", "#ffce72"
    red, pink, green = "#ed6249", "#ffb6a0", "#afcc72"
    root = Path(os.environ.get("EBM_FONTS", "/usr/share/fonts/truetype/dejavu"))

    def title(top, text, size, ink=cream, font="SansCondensed-Bold"):
        f = ImageFont.truetype(str(root / ("DejaVu" + font + ".ttf")), size)
        bounds = d.textbbox((400, top), text, font=f, anchor="mt")
        if bounds[0] < 39 or bounds[2] > 761:
            raise ValueError("Overflow " + text)
        d.text((400, top), text, fill=ink, font=f, anchor="mt")

    def hatch(pts, col, thick=5):
        d.line(pts, fill=col, width=thick, joint="curve")
        # Fainter broken dry-chalk edge.
        for i in range(len(pts)-1):
            x, y = pts[i]
            X, Y = pts[i+1]
            for t in np.linspace(0, 1, int(math.hypot(X-x, Y-y)*.65)):
                a = x+t*(X-x) + rng.normal(0, thick*.56)
                b = y+t*(Y-y) + rng.normal(0, thick*.56)
                d.point((a, b), col)

    def stalk(x, y, sign):
        for i in range(6):
            q = i*24
            p = x + sign*q
            r = y - int((q/25)**2)
            d.polygon(((p, r), (p+sign*12, r-29), (p+sign*25, r-35), (p+sign*17, r-9)), gold)
            d.polygon(((p, r), (p+sign*13, r+18), (p+sign*26, r+23), (p+sign*18, r+3)), gold)
        hatch([(x-sign*38, y), (x+sign*58, y-4), (x+sign*161, y-30)], cream, 4)

    for inset in (23, 32):
        d.rounded_rectangle((inset, inset, w-inset, h-inset), radius=30, outline=gold, width=3)
    title(80, "F R O M   T H E   F A R M" if market else "O U T   O F   T H E   O V E N", 33, gold)
    title(153, "Orchard" if market else "Freshly", 136, cream, "Serif-Bold")
    title(276, "picks" if market else "baked", 129, pale if market else pink, "Serif-Bold")
    for side in (-1, 1):
        stalk(400+side*136, 830, side)
        for i in range(3):
            hatch([(400+side*211, 555+i*69), (400+side*(264+14*(i % 2)), 523+i*99)], gold, 9)
    if market:
        for x, col, size in [(485, gold, 104), (315, red, 110)]:
            y = 644
            d.ellipse((x-size, y-size, x+size, y+size), fill=col, outline=cream, width=6)
            d.arc((x-size+23, y-size+23, x+size-23, y+size-23), 188, 260, fill=cream, width=9)
            hatch([(x, y-size+10), (x-12, y-size-38), (x-38, y-size-57)], cream, 9)
            d.polygon([(x-6, 519), (x+20, 471), (x+77, 466), (x+52, 511)], green)
            hatch([(x-3, 520), (x+60, 480)], cream, 3)
        title(802, "TODAY", 48)
        title(905, "Apples & pears", 71, gold, "Serif-Bold")
        title(1038, "Citrus  •  Roots  •  Herbs", 45)
    else:
        tray = [(219, 663), (253, 580), (306, 544), (374, 524), (478, 524),
                (552, 566), (589, 651), (589, 675), (561, 711), (261, 711)]
        d.polygon(tray, fill="#d89249")
        hatch(tray + tray[:1], cream, 7)
        hatch([(238, 668), (321, 681), (490, 680), (575, 661)], gold, 7)
        for x in (337, 417, 497):
            hatch([(x, 546), (x-24, 579), (x-42, 629)], cream, 15)
        for x in (316, 395, 475):
            hatch([(x, 503), (x+11, 477), (x, 445), (x+8, 422)], cream, 6)
        title(802, "DAILY", 48)
        title(905, "Sourdough", 87, gold, "Serif-Bold")
        title(1038, "Croissants  •  Bakewells", 45)
    hatch([(244, 1123), (401, 1117), (553, 1124)], pale, 4)
    pixels = np.asarray(img).astype(float)
    worn = rng.normal(0, 9, (h, w, 1))
    return Image.fromarray(np.clip(pixels + worn, 0, 255).astype(np.uint8))
