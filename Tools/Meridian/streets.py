"""Meridian, a south-going extension of the Meridian Road corridor.

Authoring coordinates in metres. X follows the journey, Y is driver's right.
Only the native survey establishes the transform and approach elevations.
"""
from math import ceil, hypot

WIDTH, DEPTH = 2640, 2080
# Name, road class, closed loop, survey control points. The loop controls
# double as traffic routes. Local connectors meet the through routes at grade.
ROADS = [
    ("Meridian Way", "avenue", False, [
        (0,0),(110,0),(215,0),(346,-2),(491,-35),(613,-74),(745,-85),
        (913,-60),(1040,13),(1170,45),(1364,34),(1540,0),(1680,-5),
        (1820,-52),(1968,-52),(2110,-15),(2280,32),(2415,95),(2470,170)]),
    ("Orchard Circuit", "street", True, [
        (101,0),(154,-179),(308,-311),(472,-340),(609,-260),
        (684,-108),(630,123),(483,286),(290,293),(142,167)]),
    ("Weavers Road", "street", False, [
        (155,-181),(324,-144),(445,-35),(489,99),(481,285),(494,474),(622,622)]),
    ("Hearth Street", "street", False, [
        (305,-312),(327,-490),(454,-663),(662,-777),(864,-794),(1040,-730)]),
    ("West Quays", "avenue", True, [
        (491,-35),(644,-236),(754,-480),(862,-640),(1040,-730),
        (1222,-698),(1378,-512),(1371,-254),(1265,-102),(1170,45),
        (966,226),(746,274),(630,123)]),
    ("Kiln Lane", "street", False, [
        (327,-490),(562,-493),(754,-480),(840,-457),(941,-404),(1082,-270),(1210,-197),(1372,-252)]),
    ("University Walk", "street", False, [
        (613,-74),(584,-308),(562,-493),(664,-775)]),
    ("Crown Street", "street", False, [
        (862,-640),(941,-404),(891,-201),(913,-60),(948,76),(966,226),
        (1039,439),(1093,710),(1180,846)]),
    ("South Bank", "avenue", False, [
        (291,294),(355,479),(530,687),(783,833),(980,876),(1180,846),
        (1387,680),(1491,415),(1400,238),(1170,45)]),
    ("Viaduct Street", "street", False, [
        (354,479),(494,474),(715,438),(861,410),(1039,439),(1309,496),
        (1491,415),(1648,367),(1814,417),(2038,471),(2236,424),(2410,309)]),
    ("Foundry Lane", "street", False, [
        (480,285),(564,368),(618,449),(760,619),(784,832)]),
    ("Windmill Road", "street", False, [
        (530,687),(760,619),(920,592),(1093,710),(1286,720),(1387,680)]),
    ("Exchange Ring", "avenue", True, [
        (1040,13),(1082,-270),(1279,-478),(1577,-524),(1828,-426),
        (2010,-213),(2028,128),(1814,417),(1491,415),(1250,319)]),
    ("Pearl Ring", "street", True, [
        (1279,43),(1371,-254),(1588,-309),(1790,-225),(1856,-8),(1810,107),
        (1727,195),(1504,215)]),
    ("Orion Rise", "street", False, [
        (1222,-698),(1419,-765),(1577,-524),(1588,-309),(1540,0),(1504,215),
        (1491,415),(1578,638),(1731,826)]),
    ("Summer Avenue", "avenue", False, [
        (1040,-730),(1276,-888),(1548,-927),(1865,-872),(2082,-741),(2250,-493),
        (2306,-216),(2280,32),(2236,424),(2097,728),(1913,847),(1731,826),
        (1541,809),(1387,680)]),
    ("Observatory Road", "street", False, [
        (1731,826),(1814,417),(1727,195),(1680,-5),(1790,-225),(1828,-426),
        (1800,-655),(1865,-872)]),
    ("Botanic Way", "street", False, [
        (1419,-765),(1632,-726),(1800,-655),(2004,-620),(2161,-618)]),
    ("Canopy Drive", "street", False, [
        (1276,-888),(1222,-698),(1279,-478),(1191,-370),(1082,-270)]),
    ("Far Harbour", "avenue", True, [
        (2010,-213),(2176,-422),(2313,-544),(2488,-443),(2548,-281),(2565,-115),
        (2470,170),(2388,388),(2212,610),(2097,728),(2038,471),(2028,128),(1968,-52)]),
    ("Solar Quay", "street", False, [
        (1865,-872),(1890,-748),(2004,-620),(2056,-474),(2010,-213),(2132,-157),
        (2306,-216),(2441,-160),(2565,-115)]),
    ("Breakwater", "street", False, [
        (2280,32),(2406,-171),(2488,-443)]),
    ("Light Rail Road", "street", False, [
        (1387,680),(1578,638),(1824,646),(2051,624),(2212,610)]),
    ("Lantern Parade", "street", False, [
        (1814,417),(1910,264),(2028,128),(2180,170),(2415,95)]),
    ("Wren Lane", "street", False, [
        (613,-74),(758,95),(948,76),(1170,45)]),
    ("Ember Close", "street", False, [
        (1040,-730),(1030,-560),(1082,-270),(949,-247),(791,-277),(644,-236)]),
]

# Distinct ferry and commuter levels. Towers yield to entire reserved corridors.
AIR = [
    ("Garden shuttle", 92, [(785,-123),(895,-439),(1219,-573),(1432,-343),(1460,18),
                              (1230,338),(926,350),(804,165)]),
    ("Medical express", 171, [(1011,235),(1436,-30),(1772,-346),(2115,-320),
                              (2270,-92),(2098,221),(1690,530),(1278,490)]),
    ("Crown orbital", 276, [(1321,-693),(1659,-811),(2078,-650),(2429,-317),
                              (2440,110),(2154,552),(1610,704),(1285,508),(1196,-20)]),
    ("Helios line", 352, [(1627,58),(1833,-253),(2177,-378),(2408,-140),
                           (2310,143),(2075,294),(1809,253)]),
]

# id, name, size-neutral label anchor, character of the local streets
QUARTERS = [
    ("mills","Old Mills",246,-30,"Brick workshops, sawtooth roofs, buses and repair bays"),
    ("weavers","Weavers Common",513,326,"Reused terraces, cycle stores and first solar canopies"),
    ("kilns","Glassworks",690,-495,"Ceramic kilns, glass halls and a walled orchard"),
    ("academy","Lumen Campus",945,-240,"Clinic, lecture courts and the low garden shuttle"),
    ("water","Rain Gardens",931,521,"Stepped apartments, blue gardens and market colonnades"),
    ("canopy","Canopy",1358,-693,"Hydroponic terraces and lightweight aerial trams"),
    ("pearl","Pearl Exchange",1499,64,"Civic halls, pearl fins and stacked streets"),
    ("port","Kite Harbour",1626,557,"Wind towers, charging courts and rooftop arrivals"),
    ("orbit","Orbital",1932,-463,"High-altitude logistics and long-span observation decks"),
    ("zenith","Zenith",2076,21,"Vertical neighbourhoods and the solar observatory"),
    ("bay","Daybreak Bay",2390,119,"Waterfront gardens and sunrise terraces"),
]

# Local tip of an existing road, outward in the -Y direction. Projection only.
# The first point is 5/7 of the way along the published 1284->1382 m segment.
# Use actual surface elevations at all cross-sections before building the link.
ACCESS = [(1354.0,202.0),(1357,181),(1357,143),(1350,103),(1340,66),
          (1330,21),(1323,-30),(1326,-83),(1340,-143),(1352,-194),
          (1356,-242),(1356,-278)]
JOIN = (1356,-278)
# Each interchange has a forecourt, a drive-through goal and an optional
# roof pad. The point lies on a named road. The inward axis is away from it.
HUBS = [
    ("works","Relay Works",0,2,-1,0),
    ("market","Rain Market",9,2,1,0),
    ("clinic","Lumen Clinic",5,3,1,54),
    ("exchange","Pearl Exchange",13,5,-1,104),
    ("harbour","Kite Harbour",22,2,1,154),
    ("crown","Helios Observatory",19,4,1,232),
]
# x, y, radii, title. A landscape reserve takes priority over housing.
PARKS = [
    (410,-175,55,86,"Allotments"),(611,535,84,55,"Fig Walk"),
    (1116,-555,58,77,"Archive Garden"),(1122,313,95,62,"Lily Court"),
    (1325,598,67,43,"Moon Pool"),(1609,-152,69,55,"Aurora Forum"),
    (1943,90,48,80,"Clock Garden"),(2201,-294,54,42,"Glass Forest"),
    (1992,775,50,41,"Kite Park"),
]

def curve(controls, closed=False, spacing=14):
    """Cubic Hermite spans pass through each designed junction and dock."""
    p=controls
    count=len(p)
    def tangent(i):
        if not closed and i==0:
            return tuple(b-a for a,b in zip(p[0],p[1]))
        if not closed and i==count-1:
            return tuple(b-a for a,b in zip(p[-2],p[-1]))
        a,b,c=p[(i-1)%count],p[i],p[(i+1)%count]
        l,r=hypot(b[0]-a[0],b[1]-a[1]),hypot(c[0]-b[0],c[1]-b[1])
        return tuple((w-u)*min(l,r)/(l+r) for u,w in zip(a,c))
    out=[]
    for i in range(count if closed else count-1):
        j=(i+1)%count
        a,b=p[i],p[j]
        m,n=tangent(i),tangent(j)
        steps=max(2,ceil(hypot(a[0]-b[0],a[1]-b[1])/spacing))
        for k in range(steps):
            t=k/steps
            out.append(tuple(round((2*t**3-3*t**2+1)*u+(t**3-2*t**2+t)*s+
                                   (-2*t**3+3*t**2)*v+(t**3-t**2)*w,3)
                             for u,v,s,w in zip(a,b,m,n)))
    out.append(p[0] if closed else p[-1])
    return out
