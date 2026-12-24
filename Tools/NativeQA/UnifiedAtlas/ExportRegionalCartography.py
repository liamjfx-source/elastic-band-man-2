"""Emit XY-only deterministic overlays from the authored native route controls."""
import sys
from pathlib import Path
import high_ridge_routes as ridge

def emit():
    s=['// Actual native routes, centimetres. See ExportRegionalCartography.py.',
       'struct FRegionalRoute {const TCHAR* Key;const TCHAR* Caption;const TCHAR* Category;const FVector* Points;int32 Count;double Half;};']
    defs=[]
    def make(code,name,kind,half,pts):
        ar='Map'+code
        coords=','.join('{%.1f,%.1f,0.}'%(p[0],p[1]) for p in pts)
        s.append('const FVector '+ar+'[]={'+coords+'};')
        defs.append((code,name,kind,ar,half))
    for code,name,grade,half,controls in ridge.RUNS:
        # Match existing Hermite headings. 6 m between vertex samples keeps
        # original bends visible at nearby map zoom without drawing every snow row.
        p=ridge.frames(controls,600.)
        make(code,name,'Piste'+grade.title(),half,[(x,y) for x,y,*_ in p])
    make('R3','High Ridge Long Piste','PisteRed',365,[(x,y) for x,y,*_ in ridge.frames(ridge.MAIN,700.)])
    for code,name,half,controls in ridge.LINKS:
        make(code,name,'SkiLink',half,[(x,y) for x,y,*_ in ridge.frames(controls,650.)])
    walks=[
      ('VP0','Old Midway arrival',215,[(5650,60850),(6920,60490),(7700,60150),(8650,60080)]),
      ('VP1','Rivercross Footbridge',255,[(8650,60080),(15700,60080)]),
      ('VP2','Riverside Park Approach',255,[(15700,60080),(17500,59100),(19590,58600)]),
      ('VP3','Summit Wheel Walk',310,[(22900,60300),(22800,62800),(23300,63440)]),
      ('VP4','Cloud Carousel Path',300,[(26150,59050),(27350,59250),(28100,60500)]),
      ('VP5','Granite Lightning Approach',325,[(24600,55900),(26250,54000),(28115,53350)]),
      ('VP6','Upper Landmark Walk',205,[(24700,64300),(26400,65500),(28000,62400)]),
      ('VP7','Coaster East Shared Footpath',315,[(28090,53350),(29050,53870),(30800,54150),(32500,54345),(34350,54200),(35800,53500),(36630,53020)]),
      ('VE0','East Park South Promenade',365,[(36600,53000),(37700,53000),(38900,52600),(40000,52600),(47200,52600),(54350,52600),(62250,52600)]),
      ('VE1','East Park North Promenade',365,[(38500,57900),(39400,60300),(40000,60300),(47200,60300),(54350,60300),(62250,60300)]),
      ('VE2','East Park West Connector',310,[(37700,53000),(37950,55200),(38150,56800),(38500,57900)]),
      ('VE3','East Park Ridge Connector',310,[(62250,52600),(63300,54500),(64380,56000),(63300,58700),(62250,60300)]),
      ('WP0','Splashworks Entrance Walk',280,[(23300,66520),(25150,67930),(27500,69170),(29500,69830),(30400,70000),(31800,70000)]),
      ('WP1','Poolside Promenade',285,[(31800,70000),(32100,71750),(32100,80750),(32200,91000)]),
      ('WP2','Splashworks Central Promenade',265,[(31800,70000),(39000,70000),(39200,71800),(39200,83340),(39200,91000)]),
      ('WP3','Splashworks Upper Crosswalk',245,[(32200,91200),(37450,91200),(39200,91200),(46500,89700)]),
      ('WP4','Splashworks Hillside Walk',230,[(39200,70100),(46620,70200),(46620,81400),(46500,89700)]),
      ('CA0','Rivercrest Arcade Entrance',260,[(22500,52475),(22500,52955),(22345,53750),(22620,54805),(23000,55800)]),
    ]
    for code,name,half,xy in walks:
        assert min((int(p[0]) for p in xy))>4000
        make(code,name,'ParkPath',half,xy)
    s.append('const FRegionalRoute RegionalRoutes[]={')
    s.extend(f'    {{TEXT("{c}"),TEXT("{n}"),TEXT("{k}"),{ar},UE_ARRAY_COUNT({ar}),{half}.}},'
             for c,n,k,ar,half in defs)
    s.append('};')
    return '\n'.join(s)
if __name__=='__main__':Path(sys.argv[1]).write_text(emit(),encoding='utf-8')
