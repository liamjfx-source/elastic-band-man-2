"""Original ski hire furniture and displays, in building-local metres."""
import math

KIT = ("poppy", "cobalt", "aqua", "saffron", "shutters")


def shop_sign(p):
    # Short, unbranded, geometric lettering. Readable from the pavement.
    strokes = {
        "S": ["240402222000"],
        "K": ["0004", "0224", "0220"],
        "I": ["0020", "1014", "0424"],
        "H": ["0004", "0222", "2024"],
        "R": ["0004242202", "1220"],
        "E": ["20000424", "0222"],
    }
    word = "SKI HIRE"
    for index, letter in enumerate(word):
        x = (index-3.5)*.262-.056
        for stroke in strokes.get(letter, ()):
            pts = [(x+.061*int(i), -.025, -.119+.058*int(j))
                   for i, j in zip(stroke[::2], stroke[1::2])]
            for a, b in zip(pts, pts[1:]):
                p.bar("snow", a, b, .018)
    for sign in (-1, 1):
        for i, colour in enumerate(("cobalt", "saffron", "poppy")):
            x = sign*(1.19+.104*i)
            p.bar(colour, (x-.06, -.026, -.107), (x+.06, -.026, .107), .024)


def ski(p, shade, h):
    # Bend the shovel into the room. Edge stations give the ski its waist.
    rails = []
    for z, w, y in ((0, .054, 0), (.22, .059, .004), (.47, .046, .009),
                    (.77, .060, .003), (.89, .067, 0), (.963, .064, -.033),
                    (.99, .044, -.065), (1., .024, -.081)):
        rails.append([(-w, y-.01, z*h), (w, y-.01, z*h), (w, y+.01, z*h), (-w, y+.01, z*h)])
    for row, (a, b) in enumerate(zip(rails, rails[1:])):
        for k in range(4):
            paint = "iron" if k in (0, 2) else shade if row != 5 else "snow"
            p.face(paint, a[k-1], a[k], b[k], b[k-1])
    p.face("iron", *reversed(rails[0]))
    p.face(shade, *rails[-1])
    for z in (.353, .56):
        p.box("iron", -.045, -.071, h*z, .045, .004, h*z+.062)
        p.box("zinc", -.036, -.083, h*z+.013, .036, -.071, h*z+.044)
    p.bar("snow", (-.039, -.014, .71*h), (.039, -.014, .76*h), .012, 6)


def display(p, pairs, offset):
    length = .24 + .42*pairs
    p.box("walnut", 0, 0, 0, length, .43, .114)
    p.box("rubber", .035, .032, .114, length-.035, .397, .153)
    for x in (.054, length-.054):
        p.box("zinc", x-.019, .31, .114, x+.019, .356, 1.38)
    for z in (.198, 1.296):
        p.bar("zinc", (.051, .32, z), (length-.051, .32, z), .028)
    for i in range(pairs):
        x = .33+i*.42
        colour = KIT[(i+offset)%len(KIT)]
        h = (1.56, 1.68, 1.72, 1.45, 1.61)[(i*3+offset)%5]
        for side in (-1., 1.):
            ski(p.local((x+.08*side, .281, .153)), colour, h)
        p.bar("rubber", (x-.164, .198, 1.30), (x+.164, .198, 1.30), .019)
        for sign in (-1., 1.):
            p.bar("iron", (x+sign*.165, .20, 1.30), (x+sign*.165, .315, 1.30), .017)
    p.blocking("display", (0, 0, 0), (length, .43, 2.01))


def boot(p, colour):
    p.box("rubber", -.065, -.154, 0, .065, .151, .042)
    p.box(colour, -.062, -.143, .042, .062, .147, .119)
    p.box(colour, -.061, -.019, .119, .061, .144, .268)
    p.box("night", -.052, -.004, .268, .052, .131, .29)
    for z in (.145, .212):
        p.box("zinc", -.063, -.03, z, .063, -.019, z+.022)


def cubbies(p, bays, phase):
    width = bays*.466+.042
    for i in range(bays+1):
        x = i*.466
        p.box("cedar", x, 0, 0, x+.042, .438, 1.89)
    for i in range(bays):
        x = i*.466+.249
        for j in range(5):
            z = .066+j*.433
            p.box("larch", x-.212, .008, z, x+.212, .432, z+.042)
            if j == 4 or (i+2*j+phase)%8 == 0:
                continue
            for s in (-1, 1):
                boot(p.local((x+s*.091, .208, z+.042)), KIT[(phase+2*i+j)%5])
            p.box("bronze", x-.041, .003, z+.012, x+.041, .008, z+.031)
    p.blocking("boot_shelf", (0, 0, 0), (width, .44, 1.89))


def bench(p, shade, length):
    for x in (.19, length-.19):
        for y in (.065, .498):
            p.box("iron", x-.04, y-.035, .0, x+.04, y+.035, .35)
        p.box("iron", x-.028, .10, .12, x+.028, .463, .17)
    for y in (.103, .243, .383):
        p.box("ash", .086, y, .176, length-.086, y+.109, .202)
    p.box("walnut", .0, 0, .35, length, .563, .404)
    for i in range(4):
        p.box(shade, i*length/4+.01, .017, .404, (i+1)*length/4-.01, .546, .48)
    p.blocking("bench", (0, 0, 0), (length, .563, .48))


def counter(p):
    p.box("walnut", .054, .063, 0, 4.806, .84, .085)
    p.box("fir", .038, .033, .085, 4.822, .804, .957)
    for i in range(36):
        x = .07 + i*.132
        p.box(("larch", "cedar", "ash")[i%3], x, .003, .093, x+.104, .033, .953)
    p.box("bronze", .0, 0, .957, 4.86, .88, .979)
    p.box("ash", -.009, -.009, .979, 4.869, .889, 1.033)
    # A lower return and shelf give the attendant a packing surface.
    p.box("fir", 4.86, .11, 0, 6., .79, .703)
    p.box("ash", 4.86, .08, .703, 6.03, .82, .755)
    for x in (1.12, 3.86):
        p.box("iron", x-.154, .217, 1.033, x+.154, .411, 1.068)
        p.box("iron", x-.029, .293, 1.068, x+.029, .342, 1.209)
        p.box("rubber", x-.212, .302, 1.192, x+.212, .362, 1.465)
        p.box("night", x-.196, .362, 1.209, x+.196, .368, 1.449)
        p.box("iron", x-.076, .06, 1.033, x+.076, .189, 1.074)
        p.box("aqua", x-.058, .082, 1.074, x+.058, .169, 1.078)
    for z, colour in enumerate(("felt", "wool", "felt")):
        p.box(colour, 5.11, .184, .755+z*.074, 5.548, .703, .829+z*.074)
    p.blocking("counter", (0, -.01, 0), (4.869, .889, 1.035))
    p.blocking("return", (4.869, .08, 0), (6.03, .82, .755))


def furnish(scene, width, depth, door):
    # Keep the front-to-counter line free for the character and camera.
    skis = scene.part("Hire_Skis")
    display(skis.local((.631, 1.06, 0)), 4, 0)
    display(skis.local((6.91, 1.06, 0)), 4, 3)
    display(skis.local((width-1.05, 10.04, 0), -math.pi/2), 7, 1)
    # Poles have a separate standing rack clear of the fitting aisle.
    poles = scene.part("Hire_Poles").local((9.89, 1.07, 0))
    poles.box("fir", 0, 0, 0, 1.91, .41, .152)
    poles.blocking("pole_rack", (0, 0, 0), (1.91, .41, 1.52))
    for x in (.09, 1.82):
        poles.box("zinc", x-.023, .24, .152, x+.023, .32, 1.05)
    poles.bar("iron", (.079, .226, 1.032), (1.83, .226, 1.032), .029)
    for i in range(12):
        x = .193+.137*i
        h = 1.22+.05*(i%4)
        poles.bar(KIT[(i//2)%5], (x, .183, .152), (x, .183, h), .012)
        poles.bar("rubber", (x, .183, .242), (x, .183, .254), .042)
        poles.bar("rubber", (x, .183, h), (x, .183, h+.148), .024)
    shelves = scene.part("Hire_Boots")
    cubbies(shelves.local((.96, depth-.912, 0)), 6, 0)
    cubbies(shelves.local((4.62, depth-.912, 0)), 6, 2)
    cubbies(shelves.local((8.47, depth-.912, 0)), 7, 4)
    cubbies(shelves.local((1.038, 3.80, 0), math.pi/2), 6, 1)
    seats = scene.part("Hire_Fitting")
    bench(seats.local((2.98, 3.44, 0), math.pi/2), "wool", 3.34)
    bench(seats.local((7.19, 3.22, 0), math.pi/2), "felt", 3.34)
    bench(seats.local((9.12, 4.75, 0)), "wool", 1.96)
    for side in (-1., 1.):
        boot(seats.local((10.1+side*.092, 4.28, 0)), "saffron")
    counter(scene.part("Hire_Desk").local((2.80, 8.68, 0)))
    return {
        "threshold_m": [round(door, 5), 0., 0.],
        "inside_m": [round(door, 5), 2.29, 0.],
        "hire_m": [round(door, 5), 7.66, 0.],
        "fit_m": [5.74, 4.97, 0.],
        "return_m": [8.30, 7.66, 0.],
    }
