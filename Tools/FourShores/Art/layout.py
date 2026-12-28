"""FS01 • approved framing guide in plate pixels. Positive Y in plan runs south."""

from math import hypot

W, H = 1536, 1024
sx, sy = 2640 / W, 2080 / H


def ue(x, y, z=0):
    return [round((H / 2 - y) * sy * 100), round((x - W / 2) * sx * 100), round(z * 100)]


def length(pts):
    return sum(hypot((x - q) * sx, (y - r) * sy) for (x, y), (q, r) in zip(pts, pts[1:]))


def coords(s):
    return [tuple(map(float, i.split(","))) for i in s.split()]


coasts = {
    "West": coords(
        "0,0 907,0 893,14 850,25 823,41 827,56 847,69 826,83 784,90 765,106 781,122 807,130 805,147 783,167 789,181 802,193 797,209 815,225 833,231 836,245 817,263 794,279 791,300 800,323 828,343 837,356 818,369 784,376 744,382 684,391 658,400 636,413 625,427 634,441 651,450 636,463 611,471 627,492 659,504 669,525 702,540 709,550 696,558 659,565 645,580 659,596 705,594 743,610 773,631 784,650 781,670 769,690 736,707 694,724 676,751 646,766 599,775 564,787 539,799 524,817 529,836 550,854 565,885 576,909 555,922 517,927 505,937 539,951 572,961 582,978 561,989 498,996 459,1010 393,1006 322,1015 253,1002 183,1008 135,1017 95,1002 44,991 0,972 0,342 36,357 99,379 139,381 170,366 220,353 265,343 291,326 258,333 218,326 200,315 169,311 193,294 174,284 134,281 95,270 87,251 28,244 0,223"
    ),
    "East": coords(
        "924,0 1536,0 1536,134 1497,151 1508,173 1536,190 1536,250 1510,267 1508,289 1485,302 1448,300 1429,289 1427,265 1402,256 1360,260 1345,280 1359,315 1425,322 1412,337 1369,341 1335,322 1317,311 1291,316 1311,335 1361,358 1404,365 1436,355 1461,327 1511,310 1527,330 1512,356 1473,377 1434,387 1455,406 1429,424 1480,444 1515,466 1536,514 1536,741 1518,773 1486,812 1454,799 1432,786 1394,786 1343,790 1305,796 1253,797 1211,808 1166,821 1126,840 1099,863 1085,891 1136,922 1113,937 1079,943 1065,964 1019,962 994,943 945,949 925,928 876,916 856,902 814,900 828,878 800,852 788,815 736,783 746,750 772,731 813,714 842,690 885,683 893,661 856,650 824,638 831,617 852,604 919,583 939,548 959,536 1017,522 1076,490 1115,465 1094,451 1054,444 1018,428 1035,417 997,407 925,405 937,384 919,374 885,363 850,343 819,325 807,312 811,289 841,269 861,250 855,232 826,216 815,202 825,187 803,173 826,151 827,123 786,104 821,96 854,88 872,66 847,48 875,35 917,21"
    ),
    "Mill Island": coords(
        "677,489 693,471 701,457 733,451 756,435 792,430 815,418 854,425 898,431 934,445 964,467 969,486 952,495 915,504 884,510 856,514 830,523 819,540 774,560 753,559 760,545 742,529 717,515 695,505"
    ),
}
# Centre lines. Only the reserved strips below are represented. Local doors and trail spurs still need fitting.
routes = {}


def route(id, name, mode, width, pts, z=6):
    xy = coords(pts)
    zs = z if isinstance(z, list) else [z] * len(xy)
    if len(xy) != len(zs):
        raise ValueError(id)
    routes[id] = dict(id=id, title=name, mode=mode, width_m=width, xy=xy, zs=zs)


route(
    "R01",
    "West Hill Road",
    "road",
    15,
    "472,712 431,698 377,683 314,656 234,635 206,608 200,577 230,553 291,530 304,495 267,469 201,456 180,442 183,415 211,392 263,374 305,357 320,328 361,311 385,284 371,242 337,212 276,203 244,185",
)
route("R02", "King Street", "road", 14, "472,712 518,699 560,685 622,665 659,666 710,660 744,668 761,675")
route(
    "R03",
    "Esplanade",
    "road",
    15,
    "472,712 436,739 406,783 408,812 424,835 452,855 485,866 532,864 553,862",
)
route(
    "R04",
    "Crown Bridge",
    "road_bridge",
    20,
    "553,862 620,851 684,844 748,839 820,835 847,830",
    [6, 13, 16, 13, 8, 6],
)
route(
    "R05",
    "Park Drive",
    "road",
    14,
    "847,830 867,813 874,792 862,780 833,766 819,750 825,721 841,701 876,689 907,674 909,653 908,636 929,616 959,602 979,564 1017,540 1057,520 1102,500 1141,473 1130,448 1121,429 1147,394",
)
route(
    "R06",
    "Garden Loop",
    "road",
    15,
    "1147,394 1117,370 1063,346 1055,330 1072,306 1086,282 1080,249 1041,232 995,236 979,221 989,201 1033,189 1080,190 1111,210 1152,220 1226,215 1298,205 1356,216 1388,242 1433,249 1467,248 1492,225 1494,193 1478,175",
)
route("R07", "Airport Way", "road", 12, "485,866 485,890 464,907 431,917 384,914 349,915 322,921 304,916")
route(
    "R08",
    "Pier Road",
    "road",
    13,
    "847,830 875,857 913,862 936,857 958,832 987,816 1030,808 1089,795 1134,781 1174,773 1228,765 1283,752 1341,748 1405,747 1458,735 1480,713",
)
route(
    "R09",
    "Terrace Road",
    "road",
    11,
    "200,577 146,581 80,588 55,617 66,662 110,691 174,702 255,707 341,725 392,745 436,739",
)
route(
    "R10",
    "The Gables",
    "road",
    11,
    "485,890 447,887 414,909 337,914 260,915 209,906 167,889 106,869 68,830 63,787 85,746 110,691",
)
route(
    "R11",
    "Dock Road",
    "road",
    14,
    "320,328 295,289 236,271 151,248 113,219 110,188 138,163 205,162 244,185 321,168 369,156 432,150 481,142 549,144 588,161 605,193 621,236 598,276 546,292 491,300 421,304 361,311",
)
route(
    "R12",
    "Ridge Road",
    "road",
    11,
    "605,193 670,177 734,160 713,129 696,112 717,94 761,80 794,55 775,24 756,10",
)
route(
    "R13",
    "Harbour loop",
    "road",
    12,
    "1147,394 1212,402 1261,402 1324,388 1351,366 1333,347 1291,330 1258,303 1267,272 1303,250 1356,216",
)
route(
    "R14",
    "Lakeside Lane",
    "road",
    10,
    "304,495 362,497 423,513 468,539 534,542 591,528 616,506 611,482 583,456 555,421 548,400 573,383 635,375 707,368 762,354 778,336 762,310 733,300 690,303 644,294 598,276",
)
route("R15", "West Quays", "road", 11, "518,699 544,658 550,618 559,581 534,542")
route(
    "F01", "Waterwheel Walk", "foot", 5, "772,484 785,491 805,489 835,497 862,501 894,499 922,474 949,460"
)
route(
    "F02", "Mill Bridge", "foot_bridge", 6, "949,460 978,448 1000,439 1025,436 1047,432", [6, 8, 9, 8, 6]
)
route("F03", "Lakeside Fork", "foot", 6, "1047,432 1074,425 1096,418 1121,429")
route("F04", "Makers’ Bridge", "foot_bridge", 6, "761,675 786,680 812,685 841,701", [6, 11, 10, 6])
route("F05", "Tide Pier", "pier", 14, "1174,773 1202,790 1253,806 1304,828 1369,853 1407,872")
route("F06", "Market ferry", "boat", 0, "842,533 820,552 788,568 744,581 684,575 667,576", 0.8)
route("F07", "Welcome Walk", "foot", 6, "643,576 632,597 635,624 622,665 567,681 518,699")
route("F08", "Slipway", "foot", 5, "836,517 836,507 835,497", [6, 6, 6])
route(
    "F09",
    "Marina towpath",
    "foot",
    5,
    "761,675 735,694 696,707 652,733 637,747 574,767 541,774 495,798 464,828 452,855",
)
route(
    "T01",
    "North Viaduct",
    "passenger_rail",
    9,
    "263,374 344,373 406,355 456,335 516,316 578,296 631,291 684,289 732,285 776,277 818,269 867,258 905,249 942,236 947,217 929,200 889,186 857,178 853,161 870,144 910,138 968,133 1016,122",
    [7, 7, 8, 8, 9, 10, 10, 11, 14, 19, 22, 21, 16, 13, 12, 12, 12, 12, 11, 10, 10, 10, 10],
)
route(
    "T02",
    "Cloud Walk",
    "skywalk",
    12,
    "1080,249 1121,259 1162,264 1204,261 1234,254 1267,243 1286,229 1283,213 1261,200 1228,193 1197,192 1160,195 1131,205 1118,220 1139,233 1176,239 1222,236 1242,225 1231,216 1202,213 1183,216",
    [20, 22, 24, 28, 31, 35, 38, 41, 44, 48, 51, 55, 58, 62, 65, 68, 71, 74, 78, 81, 84],
)
route("A01", "Bellford runway", "runway", 30, "80,942 427,983", 6)
route(
    "A02",
    "Bellford taxiway",
    "taxiway",
    12,
    "89,943 113,929 150,930 189,936 230,941 271,948 370,958 403,960 414,945",
    6,
)
route(
    "A03",
    "Kite Harbour to Pearl Exchange",
    "air_taxi",
    0,
    "1396,315 1410,276 1415,227 1394,179 1363,151 1340,143 1326,160",
    [42, 92, 118, 134, 151, 153, 102],
)
route(
    "A04",
    "Pearl Exchange to Sun Deck",
    "air_taxi",
    0,
    "1326,160 1303,125 1274,94 1222,87 1158,91 1103,112 1087,150 1073,191 1080,249",
    [102, 158, 180, 191, 188, 172, 151, 130, 20],
)
# True ground control suggestions. The upper edges of the tall landmarks intentionally sit farther north in the art.
landmarks = {}


def site(id, region, name, x, y, h, role, art=None, base_m=6):
    art = art or (x, y)
    landmarks[id] = dict(
        id=id,
        region=region,
        name=name,
        art_xy=art,
        foot_xy=(x, y),
        height_guide_m=h,
        base_m=base_m,
        ue_xyz_cm=ue(x, y, base_m),
        role=role,
    )


def bell(*args):
    site(args[0], "Bellford", *args[1:])


def cald(*args):
    site(args[0], "Calderwick", *args[1:])


def mero(*args):
    site(args[0], "Meridian Spires", *args[1:])


def park(*args):
    site(args[0], "Rivercrest", *args[1:])


def mill(*args):
    site(args[0], "Mill Island", *args[1:])


mill("I01", "Woodland camp", 765, 484, 4, "Free start, gathering trail and tent.", (766, 476))
mill(
    "I02",
    "Waterwheel Mill",
    866,
    499,
    18,
    "Process a log into timber and take the first job.",
    (873, 480),
)
mill(
    "I03",
    "Mill landing",
    836,
    517,
    3,
    "Free skiff to Bellford. The bridge east stays open.",
    (840, 513),
    6,
)
mill("I04", "Mill Bridge", 1000, 439, 3, "Walk to the east fork above the narrow lake.", (1000, 439), 9)
bell(
    "B01",
    "Bellford Clock",
    311,
    625,
    96,
    "Market Square and the civic hall. A public roof terrace faces the camp.",
    (315, 534),
)
bell(
    "B02",
    "Crown Arcade",
    467,
    645,
    24,
    "Glazed shopping mall for caps, trainers, clothing and everyday goods.",
    (466, 616),
)
bell(
    "B03",
    "Quayside Exchange",
    585,
    738,
    42,
    "Waterfront mall beneath flats. Scooter demonstrations and craft workshops.",
    (581, 725),
)
bell(
    "B04",
    "Old Terrace",
    222,
    514,
    11,
    "Neighbourhood high street with a grocer, café, estate agent and homes.",
    (223, 486),
)
bell("B05", "Borough Ground", 102, 545, 25, "Football and a community club entrance.", (100, 533))
bell(
    "B06",
    "Bandstand Gardens",
    264,
    815,
    11,
    "Free play, skate paths, garden café and lakeside swings.",
    (266, 798),
)
bell(
    "B07",
    "F111 Hospital",
    493,
    530,
    31,
    "Reception, treatment rooms, wards and a lift. Keep ambulance access clear.",
    (495, 506),
)
bell(
    "B08",
    "Bellford Airport",
    274,
    930,
    14,
    "Small regional terminal with a viewing café and two future departure gates.",
    (269, 920),
)
bell("B09", "Control tower", 324, 933, 31, "Short tower on the apron side of the terminal.", (323, 902))
bell(
    "B10",
    "Regional stand",
    372,
    943,
    7,
    "One local aircraft stand. Leave the west approach open.",
    (371, 937),
)
bell(
    "B11",
    "Market landing",
    643,
    576,
    4,
    "Free island crossing and a level walk to the arcade.",
    (655, 570),
)
bell(
    "B12",
    "Crown Bridge",
    684,
    844,
    39,
    "Suspension bridge with left-hand traffic and separate pavements.",
    (680, 839),
    16,
)
bell(
    "B13",
    "Makers’ Bridge",
    812,
    685,
    2,
    "Short low crossing between the waterfront and the park.",
    (806, 684),
    10,
)
bell(
    "B14",
    "The Crescent",
    372,
    867,
    14,
    "Terraces, semis, show homes and a path to the terminal.",
    (374, 860),
)
bell("B15", "Royal Quay", 673, 685, 27, "Food hall, bicycle repair and a riverside walk.", (676, 682))
cald(
    "C01",
    "Ferry Gate Market",
    252,
    382,
    17,
    "Mags, the grocer, knows about Cold Stores and the Counting House.",
    (249, 368),
)
cald(
    "C02",
    "Brass Docks Customs",
    164,
    265,
    26,
    "Crane yard above the bonded stores and etching line.",
    (147, 247),
)
cald(
    "C03",
    "Chapel Cross Station",
    449,
    324,
    23,
    "Passenger platforms over the parcel tunnels and a sealed platform.",
    (443, 288),
)
cald(
    "C04",
    "Penny Public Baths",
    241,
    243,
    18,
    "A public threshold above filtration works and the overflow cistern.",
    (231, 226),
)
cald(
    "C05",
    "Crown Records Office",
    369,
    255,
    37,
    "Find a hidden lift to the evidence vaults and detention block.",
    (366, 228),
)
cald(
    "C06",
    "St Anne’s Infirmary",
    485,
    239,
    26,
    "An isolation suite and Theatre Nine occupy the lower floors.",
    (474, 219),
)
cald(
    "C07",
    "Thorn College",
    555,
    222,
    36,
    "Botanical labs, growth engine and the chemical basin beyond.",
    (552, 202),
)
cald(
    "C08",
    "Crown Fell Observatory",
    436,
    121,
    40,
    "Thermal station, core lab and optional encounter with the Kiln Heart.",
    (438, 98),
)
cald(
    "C09",
    "Crown Fell",
    383,
    58,
    192,
    "Volcanic skyline behind the white laboratory. Keep a safe rim trail.",
    (381, 19),
)
cald(
    "C10",
    "Directorate Towers",
    303,
    205,
    83,
    "Intercept the call between the two antennae. Hostile patrol route.",
    (305, 177),
)
cald(
    "C11",
    "Evening Press",
    336,
    360,
    47,
    "June collects the sixteen files and an intercepted call for the paper.",
    (337, 344),
)
cald(
    "C12",
    "Chemical settling pools",
    569,
    266,
    4,
    "Pairs of lime pools. Dry upper route and green return arrows below.",
    (567, 264),
)
cald("C13", "North Viaduct", 818, 269, 2, "Passenger train above the river valley.", (817, 267), 22)
mero(
    "M01",
    "Halo Line",
    1214,
    156,
    214,
    "Plant-lined ring around the tallest spires, with independent support columns.",
    (1220, 111),
)
mero(
    "M02",
    "Pearl Exchange",
    1326,
    160,
    96,
    "Sky-taxi terminal and an elevated market with glass lifts.",
    (1321, 169),
)
mero(
    "M03", "Cloud Walk", 1183, 216, 78, "Helical garden promenade around the central towers.", (1175, 211)
)
mero(
    "M04",
    "Kite Harbour",
    1396,
    315,
    36,
    "Marina, raised boarding deck and a public viewing rail.",
    (1394, 317),
)
mero(
    "M05",
    "Sun Deck",
    1080,
    249,
    14,
    "Low boarding platform. Lifts meet a ground-level pedestrian plaza.",
    (1072, 244),
)
mero(
    "M06",
    "Solar Observatory",
    1209,
    171,
    333,
    "Crystal tower above the main ring with a horizon lookout.",
    (1206, 45),
)
mero(
    "M07",
    "Canal Market",
    1165,
    345,
    63,
    "Bright street counters, pocket gardens and a clear ground route.",
    (1162, 312),
)
mero(
    "M08",
    "Garden Central",
    973,
    144,
    22,
    "Step-free passenger station and a local shuttle interchange.",
    (955, 127),
)
mero(
    "M09",
    "Moonbus Gardens",
    1266,
    284,
    38,
    "Covered waiting platform connected to a raised garden walk.",
    (1261, 258),
)
mero(
    "M10",
    "East Fork",
    1121,
    429,
    5,
    "Signs for the low city and the park. Open on foot around the clock.",
    (1126, 428),
)
park(
    "P01",
    "Rivercrest Grand Arcade",
    1127,
    757,
    27,
    "Seaside gate, games and the meeting point before the pier.",
    (1129, 726),
)
park(
    "P02",
    "Estuary Wheel",
    1056,
    642,
    118,
    "Gondolas face back towards the camp and all three cities.",
    (1059, 578),
)
park(
    "P03",
    "Red Summit",
    1264,
    491,
    96,
    "Grand coaster rising above the mountain and diving through rock arches.",
    (1268, 417),
)
park(
    "P04",
    "Cascade Bay",
    1324,
    615,
    52,
    "Flumes run down into sheltered pools with a dry path around them.",
    (1331, 584),
)
park(
    "P05", "Storybook Keep", 1199, 617, 66, "Courtyard, gentle rides and a rooftop lookout.", (1193, 581)
)
park("P06", "Copper Gull", 1381, 714, 36, "A galleon and treasure trail on the lagoon.", (1381, 683))
park(
    "P07",
    "Lantern Pier",
    1406,
    872,
    14,
    "Bandstand at the end of a long, free seafront walk.",
    (1404, 858),
)
park(
    "P08", "East Light", 1487, 735, 42, "Red-and-white striped lighthouse marking the beach.", (1489, 701)
)
park(
    "P09",
    "Carousel Green",
    980,
    685,
    19,
    "Quiet rides for first visits and a shaded rest area.",
    (977, 660),
)
park(
    "P10", "Saltwater Sands", 1154, 810, 2, "Seafront picnic space outside the ride queues.", (1151, 810)
)
# Approach lines and theatre sight lines are instructions for the concept modeller.
zones = [
    ("Bellford", "SW", [0, 512, 768, 1024], "#FFC555"),
    ("Calderwick", "NW", [0, 0, 768, 512], "#F86E4A"),
    ("Meridian Spires", "NE", [768, 0, 1536, 512], "#55DDE6"),
    ("Rivercrest", "SE", [768, 512, 1536, 1024], "#EC74AC"),
]
