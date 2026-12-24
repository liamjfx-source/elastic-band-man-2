"""Freestanding bay foundations for the high sills in Old Terrace Stores."""
import math

import kit as k


def plinth(w, d, colour, moulding, p):
    parts = []

    def box(name, pos, size, mat, bevel=.14, seg=1):
        ob = k.box(name, pos, size, mat, bevel, seg, profile=.5)
        parts.append(ob)
        return ob

    # The broad bearing planes are continuous under the whole counter.
    # The return on the interior side is dressed just as carefully as the front.
    box("Recessed kickboard", (0, 0, 2.5), (w-14, d-14, 5), p["dark"], .35, 2)
    box("Foot", (0, 0, 6.8), (w-3, d-3, 3.6), colour, .45, 2)
    box("Heel fillet", (0, 0, 8.95), (w-4, d-4, .7), p["brass"], .10)
    box("Riser body", (0, 0, 19.65), (w-8, d-8, 20.7), colour)
    box("Ovolo", (0, 0, 30.9), (w-3, d-3, 1.8), moulding, .49, 2)
    box("Beading", (0, 0, 32.1), (w-2.5, d-2.5, .6), p["brass"], .12)
    box("Oak slab", (0, 0, 34.2), (w, d, 3.6), p["oak"], .48, 3)

    # Pairs of slatted ventilation panels. A continuous four-sided plinth
    # keeps the corners clean and the dark backing gives the slats depth.
    for side in (-1, 1):
        y = side*(d/2-4)
        num = 3 if w > 150 else 2
        pitch = (w-16)/num
        for i in range(num):
            x = (i-(num-1)/2)*pitch
            width = pitch-6
            box("Recess", (x, y+side*.14, 19.65), (width, .28, 15.2), p["dark"], .06)
            for s in (-1, 1):
                box("Rail", (x, y+side*.9, 19.65+s*8.1),
                    (width+2, 1.8, 1.), moulding, .19, 2)
                box("End trim", (x+s*(width+1)/2, y+side*.9, 19.65),
                    (1., 1.8, 15.2), moulding, .15)
            for j in range(-2, 3):
                ob = box("Louvre", (x, y+side*1.08, 19.65+j*2.92),
                         (width, 1.6, 1.44), moulding if j else p["brass"], .26)
                # With a 12° slope the leading edge sheds dust towards the floor.
                ob.rotation_euler.x = -side*math.radians(12.)
                tilt = ob.rotation_euler.to_matrix()
                reach = max(abs((tilt @ v.co).y) for v in ob.data.vertices)
                ob.location.y = y+side*(.28+reach)
        for s in (-1, 1):
            x = s*(w/2-5.65)
            box("Corner stile", (x, y+side*.86, 19.65), (3.3, 1.72, 20.7), moulding, .24, 2)
            box("Gilt piping", (x, y+side*1.9, 19.65), (.74, .36, 17.), p["brass"], .1)
        # The side-return mouldings meet the paint, clear of the vent banks.
        for z in (12., 27.3):
            box("Gilt return", (side*(w/2-3.85), 0, z), (.3, d-12, .7), p["brass"], .08)
        box("Raised field", (side*(w/2-3.47), 0, 19.65),
            (1.06, d-18, 11.5), moulding, .39, 2)
    return parts


def build():
    finishes = {"dark": k.mat("BayVoid", "#1c201e", .72),
                "brass": k.mat("BayBronze", "#bf914f", .34, .72),
                "oak": k.mat("BayHoney", "#c2804a", .45, grain="wood")}
    return {
        "BreadPlinth": plinth(174, 88, k.mat("BayClaret", "#672e2a", .38),
                              k.mat("BayBerry", "#844038", .40), finishes),
        "HarvestPlinth": plinth(120, 84, k.mat("BaySpruce", "#164237", .39),
                                k.mat("BayMint", "#236055", .39), finishes),
    }
