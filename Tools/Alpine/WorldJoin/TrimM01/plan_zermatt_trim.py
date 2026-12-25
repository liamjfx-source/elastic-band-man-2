"""Propose a terrain-only retained alpine envelope, preserving exact active content.
No deletion or mesh writes. Private route source is never copied to public GitHub.
"""
import argparse,hashlib,json,math,re
from pathlib import Path
import numpy as np
from shapely import Polygon,Point,LineString,MultiPoint,polygons,area,intersection
from shapely.ops import unary_union
from build_zermatt_edge_witness import load_tiles
C,S=math.cos(math.radians(35)),math.sin(math.radians(35))
SOURCE_SHA='39803b0fc9f484cd4c60fa7e54ab001e3e8198d40cd9c3d651b79dc914a64137'
REFS={'25','35','36','37','38','39','40','41','42','62'}
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def project(pt):
 x,y=pt[:2];x-=31752.251453488374;y+=302000.
 return [45500+x*C-y*S,126600+x*S+y*C]
def pairs(p):
 return [[float(x),float(y)] for x,y in re.findall(r'\{(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?)\}',p.read_text())]
def build(tiles,source,rail,guide,future=False,buffer_cm=30000):
 # Consumed files are exact pinned #99 source and PRIVATE guide/rail data.
 assert sha(guide)==SOURCE_SHA
 gt=json.loads(guide.read_text()); gs=json.loads((source/'GondolaNativeProfiles.json').read_text())
 building=pairs(source/'EBMZermattMapBuildings.inl');valley=pairs(source/'EBMZermattValleyMapLines.inl')
 walk=pairs(source/'EBMZermattWalkRoutes.inl')
 assert len(building)==5132 and len(valley)==5596 and len(walk)==132
 rr=json.loads(rail.read_text()); rp=[project(x) for x in rr['points_cm']]; assert len(rr['stops'])==6
 stops=[rp[x['index']] for x in rr['stops']]
 active=[f for f in gt['features'] if f['kind']=='downhill' and f['ref'] in REFS]
 assert {f['ref'] for f in active}==REFS and len(active)==20
 cable=[r for r in gs['routes'] if future or r['key'] in {'ME1','Q'}]
 if not future:assert {r['key'] for r in cable}=={'ME1','Q'}
 cablepts=[[p['x_cm'],p['y_cm']] for r in cable for p in r['samples']]
 pistepts=[project(p) for f in active for p in f['xy_cm']]
 groups={'town_corners':building,'valley_lines':valley,'pedestrian_routes':walk,
         'six_station_points':stops,'rail_alignment':rp,'piste_routes':pistepts,
         'cable_alignment':cablepts,'seam_and_existing_ramp':[[42204.84,126600],[45500,126600],[46552.26,126600],[47750,126600],[48157.92,126600],[48550,126600],[48157.92,124600],[48157.92,128600]]}
 if future:
  groups['future_guide_points']=[project(p) for f in gt['features'] if f['kind']!='valley' for p in f['xy_cm']]
 points=[p for g in groups.values() for p in g]
 # Convex hull keeps connections and scenic space with no inaccessible holes.
 # A 300m buffer is a proposal, not exact pixel reconstruction.
 keep=MultiPoint(points).convex_hull.buffer(buffer_cm,quad_segs=8)
 for key,pts in groups.items():
  if not all(keep.covers(Point(p)) for p in pts):raise AssertionError(key+' cut by envelope')
 m,ts=load_tiles(tiles)
 orig=ret=0.;partial=0;full=0;zero=0
 for _,xyz,t,_,_ in ts:
  tr=polygons(xyz[t][:,:,:2])
  orig+=float(area(tr).sum());cut=intersection(tr,keep);aa=area(cut);ret+=float(aa.sum())
  partial+=int(np.sum((aa>1e-6)&(aa<area(tr)-1e-6)));full+=int(np.sum((aa>1e-6)&(aa>=area(tr)-1e-6)));zero+=int(np.sum(aa<=1e-6))
 return dict(schema=1,status='PROPOSAL ONLY; no terrain removal or native clearance',scope='future-reserve' if future else 'active-playable',
   polygon_world_cm=list(keep.exterior.coords),bounds_world_cm=keep.bounds,
   source_terrain_area_km2=orig/1e10,retained_terrain_area_km2=ret/1e10,removed_terrain_area_km2=(orig-ret)/1e10,
   removed_fraction=1-ret/orig,source_triangles=dict(retained_full=full,intersected=partial,excluded=zero),
   scenic_buffer_cm=buffer_cm,coverage={k:len(v) for k,v in groups.items()},all_active_routes_covered=True,
   note='Only clip existing Zermatt static terrain, never another district. Future unused guides remain source assets. Exact private route and rail SHA supplied, no raw path data public. User crop is not georeferenced. Real native terrain-only preview and visual/accessibility checks pending.',
   guide_sha=sha(guide),rail_sha=sha(rail),terrain_manifest_sha=sha(tiles/'manifest.json'))
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__)
 for n in ('tiles','source','rail','guide','out'):p.add_argument(n,type=Path)
 p.add_argument('--future',action='store_true');p.add_argument('--buffer-cm',type=float,default=30000)
 a=p.parse_args();d=build(a.tiles,a.source,a.rail,a.guide,a.future,a.buffer_cm)
 with a.out.open('x',encoding='utf8') as f:json.dump(d,f,indent=2,allow_nan=False);f.write('\n')
 print(json.dumps({k:v for k,v in d.items() if k not in ('polygon_world_cm',)},indent=2))

