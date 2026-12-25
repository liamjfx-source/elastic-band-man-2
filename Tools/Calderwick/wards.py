"""The city beyond the existing Hostile Boulevard. Local metres, UE axes.

Control points are street junctions, never world coordinates. The study tie
is an extension of #37's 4.25 m half-width carriageway after the scrap yard.
"""
from math import ceil, hypot

WIDTH, DEPTH = 2640, 2080
BUILDINGS = 1277  # Meridian 4eee09c: 1271 ordinary plots plus six destinations
# Keep the proposed footprint beyond the rectangular runtime #99 reserve
# reported by Dot in #104 and east of Meridian's outermost planning points.
# Local horizontal axes follow the same convention as the original boulevard.
ORIGIN = (2730, -1430)
STUDY = [(2017,195.1),(2069,195.1),(2132,191),(2202,177),(2276,145),(2345,103),
         (2390,52),(2435,-20),(2465,-111),(2476,-193),(2483,-315),(2492,-474),
         (2490,-642),(2502,-812),(2495,-986),(2492,-1152),(2516,-1285),
         (2564,-1374),(2623,-1417),(2672,-1430),(2701,-1430),ORIGIN]
APPROACH = [(round(x-ORIGIN[0],3),round(y-ORIGIN[1],3)) for x,y in STUDY]
EDGE = [(0,-66),(26,-188),(87,-368),(233,-661),(427,-833),(689,-967),(952,-1018),
        (1352,-1040),(1603,-1010),(1823,-991),(2120,-966),(2318,-872),
        (2470,-721),(2594,-484),(2640,-180),(2628,146),(2560,385),
        (2418,635),(2224,853),(1955,989),(1666,1034),(1338,1040),
        (1028,1010),(704,938),(492,850),(302,683),(155,474),(58,257),(0,66)]
# Radius of the outer eroded cone. The outer circuit is a complete escape road.
CONE = (2150,-160,397)
VIEWS = [
    ('gate','Ferry Gate',198,54,'Freight offices, brick railway arches and a night market'),
    ('brick','Penny Fold',402,-404,'Back lanes, chimney pots, copper-roofed baths and allotments'),
    ('cross','Chapel Cross',535,473,'Parade of shops, arcades and the old tram concourse'),
    ('infirmary','St Anne’s',875,-676,'Hospital terraces, glazed teaching rooms and an isolation wing'),
    ('glass','Looking Glass',854,-132,'Newspaper offices, switchboard vans and rooftop aerials'),
    ('crown','Queen’s Square',1144,145,'Stone steps, public clocks, the courts and a parade fountain'),
    ('station','Southbank',1139,719,'Waterside flats, pie stalls, red-brick pumping engines'),
    ('heath','Thorn College',1428,-711,'Lecture theatres, botany houses, fenced research plots'),
    ('ministry','The Directorate',1514,-178,'Paired black towers, overhead patrols and administrative halls'),
    ('canal','Brass Docks',1684,574,'Water basins, crane sheds, pipe bridges and dye works'),
    ('forge','Kiln End',2098,530,'Night shift foundries, steel halls and an abandoned works estate'),
    ('rim','Crown Fell',2161,-168,'Crater rim, ash switchbacks, lava gullies and a thermal observatory'),
]
# Individual knots are shared where roads meet. Curves are flattened once
# for asphalt, pavements, building setbacks, the atlas and level data.
STREETS = [
 ("Queen’s Approach",1,0,[(0,0),(126,0),(250,0),(367,8),(490,31),(674,38),(814,13),(961,10),
    (1106,20),(1246,21),(1406,4),(1556,-28),(1720,-89)]),
 ("Outer Freight Road",1,1,[(126,0),(154,-248),(313,-575),(523,-782),(820,-888),(1115,-953),
    (1420,-959),(1685,-926),(1994,-866),(2244,-798),(2423,-636),(2555,-392),
    (2586,-154),(2547,135),(2441,418),(2244,705),(1966,852),(1674,930),(1367,947),
    (1040,896),(786,820),(536,713),(348,551),(240,365),(153,176)]),
 ("Penny Road",0,1,[(250,0),(272,-200),(410,-365),(608,-420),(793,-332),
    (836,-156),(814,13),(746,158),(512,221),(327,153)]),
 ("Fallow Row",0,0,[(154,-248),(272,-200),(464,-161),(658,-155),(836,-156),(978,-205),(1156,-265)]),
 ("Alms Street",0,0,[(313,-575),(431,-574),(630,-606),(833,-581),(1008,-579),(1188,-605),(1365,-614),(1512,-652)]),
 ("Chimney Lane",0,0,[(367,8),(393,-147),(410,-365),(431,-574),(523,-782)]),
 ("West Infirmary",0,0,[(490,31),(505,-149),(530,-402),(630,-606),(705,-723),(820,-888)]),
 ("King’s Park",0,0,[(523,-782),(705,-723),(864,-780),(1046,-756),(1228,-782),(1420,-959)]),
 ("Red Press Road",0,0,[(674,38),(658,-155),(662,-411),(742,-535),(833,-581),(864,-780)]),
 ("North Tramway",1,0,[(1115,-953),(1046,-756),(1008,-579),(982,-391),(978,-205),(961,10),
    (954,205),(975,357),(982,576),(1040,896)]),
 ("Magistrates’ Circuit",1,1,[(814,13),(859,-235),(982,-391),(1180,-462),(1377,-424),
    (1531,-284),(1556,-28),(1515,150),(1375,303),(1166,374),(975,357),(842,226)]),
 ("Lang Ward",0,0,[(793,-332),(954,-295),(1156,-265),(1302,-233),(1531,-284),(1774,-446)]),
 ("Witness Street",0,0,[(1106,20),(1071,-114),(1156,-265),(1180,-462),(1188,-605),(1228,-782),(1255,-951)]),
 ("College Walk",0,0,[(1406,4),(1382,-186),(1377,-424),(1365,-614),(1426,-788),(1518,-953)]),
 ("Kiln Highway",1,0,[(1685,-926),(1641,-764),(1512,-652),(1470,-537),(1531,-284)]),
 ("Ash Circuit",1,1,[(1720,-89),(1736,-308),(1774,-446),(1907,-576),(2108,-641),(2293,-593),
    (2462,-436),(2586,-154),(2519,84),(2375,245),(2142,319),(1926,253),(1782,101)]),
 ("Surveyor Road",0,0,[(1512,-652),(1680,-613),(1907,-576),(1994,-866)]),
 ("Bell & Candle",0,0,[(1228,-782),(1426,-788),(1641,-764),(1809,-741),(1932,-724),
    (2145,-754),(2293,-593),(2423,-636)]),
 ("Chapel Row",0,0,[(240,365),(370,353),(535,391),(736,388),(975,357),(1086,238),(1106,20)]),
 ("Penfold Avenue",1,0,[(367,8),(327,153),(370,353),(425,453),(550,515),(733,564),
    (982,576),(1206,558),(1421,515),(1628,429),(1926,253)]),
 ("Stadium Street",0,0,[(490,31),(512,221),(535,391),(550,515),(536,713)]),
 ("Westgate",0,0,[(153,176),(327,153),(512,221),(746,158),(842,226),(954,205),
    (1086,238),(1222,205),(1362,156),(1515,150),(1782,101)]),
 ("Council Street",0,0,[(674,38),(746,158),(736,388),(733,564),(786,820)]),
 ("Water Lane",0,0,[(348,551),(550,515),(675,680),(861,720),(1032,730),(1218,744),(1397,733),
    (1615,731),(1789,744),(1966,852)]),
 ("Clockmaker’s Row",0,0,[(1246,21),(1222,205),(1166,374),(1206,558),(1218,744),(1367,947)]),
 ("Old Ropewalk",0,0,[(1406,4),(1362,156),(1375,303),(1421,515),(1397,733),(1488,878),(1674,930)]),
 ("Founders Way",1,0,[(1720,-89),(1628,148),(1628,429),(1615,731),(1674,930)]),
 ("Seafarer Road",0,0,[(1515,150),(1590,283),(1751,368),(1957,450),(2168,474),(2441,418)]),
 ("Roller Mill Road",0,0,[(1421,515),(1552,595),(1760,581),(1957,450),(1926,253)]),
 ("Watch House Lane",0,0,[(1552,595),(1615,731),(1837,639),(2012,650),(2244,705)]),
 ("Red Ferry",0,0,[(1674,930),(1789,744),(1837,639),(1957,450),(2142,319),(2168,474),(2244,705)]),
 ("Pit Head Row",0,0,[(1966,852),(2012,650),(2113,553),(2330,498),(2375,245),(2547,135)]),
 ("Telegraph Way",0,0,[(982,-391),(833,-581),(793,-332),(658,-155)]),
 ("Prospect Street",0,0,[(1470,-537),(1593,-444),(1736,-308),(1556,-28)]),
 ("North Wall",0,0,[(1809,-741),(1774,-446)]),
 ("Castle Parade",0,0,[(425,453),(512,221),(674,38)]),
 ("Bell Foundry Lane",0,0,[(786,820),(861,720),(736,388),(842,226)]),
 ("School Bank",0,0,[(1367,947),(1488,878),(1615,731),(1760,581),(1628,429),(1590,283)]),
]
# id, visible front, road, rough station fraction, signed bank, roof, activity
SITES = [
 ('market','Ferry Gate Market',0,.12,1,0,'stalls'),
 ('baths','Penny Public Baths',2,.202,-1,0,'pumps'),
 ('trams','Chapel Cross Station',19,.23,1,0,'station'),
 ('press','Evening Press',8,.31,-1,76,'broadcast'),
 ('ward','St Anne’s Infirmary',7,.375,1,0,'ward'),
 ('court','Crown Records Office',24,.126,1,0,'records'),
 ('clock','Municipal Clock',0,.66,1,118,'clock'),
 ('glass','Thorn College',13,.8,-1,0,'botany'),
 ('tower','Directorate Towers',10,.451,-1,264,'director'),
 ('water','Southbank Exchange',23,.54,1,152,'coil'),
 ('docks','Brass Docks Customs',29,.33,-1,0,'customs'),
 ('caldera','Crown Fell Observatory',15,.276,-1,185,'pyre'),
]
# Keep open spaces in the same register as building reservations.
PARKS = [
 ('Gasworks Green',325,-270,39,27),('The Allotments',578,-268,66,59),
 ('St Anne’s Gardens',926,-671,56,50),('Turner Park',428,275,45,41),
 ('St James Cemetery',1263,-520,55,38),('Procession Square',1175,124,32,44),
 ('College Green',1542,-817,55,37),('Memorial Park',916,470,42,67),
 ('Kiln Yard',2047,363,45,42),('Thorn Scrapyard',2100,760,60,43),
]
BASINS=[
 ('Ferry Reservoir',1128,817,62,37),('Dye Basin',1676,549,44,55),
 ('Waterhouse Cut',1871,530,41,44),('Cold Ash Wharf',2295,380,58,48),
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
