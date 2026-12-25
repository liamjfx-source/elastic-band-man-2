"""Dot's read-only UE 5.9 editor survey. Never modifies the open world.

Set EBM_CALDERWICK_WORK to a fresh private folder containing request.json.
Load the latest isolated combined map first. Use the editor, with no PIE.
"""
import hashlib
import json
import math
import os
from pathlib import Path
import unreal as u

work=Path(os.environ['EBM_CALDERWICK_WORK']).resolve()
request=work/'request.json'
req=json.loads(request.read_text(encoding='utf-8-sig'))
out=work/'survey.json'
draft=work/'site_editor.json'
probe=work/'probe.json'
if any((work/name).exists() for name in ('site.json','runtime.json','live_profile.json')) or out.exists() or draft.exists() or probe.exists():raise FileExistsError('Use a fresh survey folder')
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
if editor.get_game_world() or u.EditorLoadingAndSavingUtils.get_dirty_map_packages():
    raise RuntimeError('Survey requires the saved candidate open outside PIE')
world=editor.get_editor_world()
src=world.get_path_name().split('.')[0]
if not src.startswith('/Game/'):raise RuntimeError('Open the current content map before surveying')
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
package=root/(src[6:]+'.umap')
def digest(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda:f.read(1048576),b''):h.update(block)
    return h.hexdigest()
angle=math.radians(req['yaw'])
c,s=math.cos(angle),math.sin(angle)
ox,oy,oz=req['origin_cm']

def coords(x,y):
    return ox+(x*c-y*s)*100,oy+(x*s+y*c)*100

probes=[]
def trace(x,y,identity):
    a,b=coords(x,y)
    probes.append([identity,a,b])
    for detail in (False,True):
        h=u.SystemLibrary.line_trace_single_by_profile(world,u.Vector(a,b,oz+70000),
            u.Vector(a,b,oz-18500),u.Name('Pawn'),detail,[],u.DrawDebugTrace.NONE,True)
        if not h:continue
        t=h.to_tuple()
        if t[0] and not t[1] and t[9]:
            return dict(z=round((float(t[5].z)-oz)/100,4),normal=round(float(t[7].z),4),
                        label=t[9].get_actor_label(),complex=detail)
    return None

samples=[];profile=[]
for i,row in enumerate(req['approach']):
    x,y=row['at']
    a=math.radians(row['heading'])
    t=i/(len(req['approach'])-1)
    width=4.25-.55*t
    blend=min(1.,i/5)
    verge=width+3.75+5.85*blend
    if i==0:
        # Probe 5 cm behind the last #37 triangle. The connector starts at
        # the exact edge to avoid changing its surface or overlapping it.
        x-=.05*math.cos(a);y-=.05*math.sin(a)
    observations={}
    for name,k in [('left',-verge),('lane_left',-width),('centre',0),
                   ('lane_right',width),('right',verge)]:
        observations[name]=trace(x-k*math.sin(a),y+k*math.cos(a),f'road.{i}.{name}')
    if i==0:
        for j,k in enumerate([-7.995,-6.80,-5.50,-4.875,-4.25,0.,4.25,4.875,5.50,6.80,7.995]):
            # Sample the two outside edges 5 mm inboard of a collision boundary.
            observations['seam'+str(j)]=trace(x-k*math.sin(a),y+k*math.cos(a),f'road.0.seam{j}')
    samples.append(dict(**row,**observations))
    def height(key):
        return observations[key]['z'] if observations[key] is not None else None
    profile.append(dict(**row,road_z=height('centre'),left_z=height('left'),right_z=height('right')))
    if i==0:
        profile[0]['seam_z']=[height('seam'+str(j)) for j in range(11)]

# Include the space between grid probes. Large terrain actors and native
# buildings get their own rows even if their pivot lies outside the overlap.
footprint=[coords(x,y) for x,y in req['outline']]
xx,yy=zip(*footprint)
bounds=[min(xx)-5000,min(yy)-5000,max(xx)+5000,max(yy)+5000]
corridor=[coords(*r['at']) for r in req['approach']]
cx,cy=zip(*corridor)
approach=[min(cx)-1500,min(cy)-1500,max(cx)+1500,max(cy)+1500]
occupied=[]
all_actors=actors.get_all_level_actors()
for actor in all_actors:
    p,e=actor.get_actor_bounds(False)
    if max(e.x,e.y,e.z)<1:continue
    def touches(r):
        return (p.x+e.x>=r[0] and p.y+e.y>=r[1] and p.x-e.x<=r[2] and p.y-e.y<=r[3])
    if not(touches(bounds) or touches(approach)):continue
    occupied.append(dict(name=actor.get_actor_label(),kind=actor.get_class().get_name(),
        centre_cm=[p.x,p.y,p.z],extents_cm=[e.x,e.y,e.z],city=touches(bounds),turn=touches(approach)))

grid=[]
for x in range(0,2641,60):
    for y in range(-1040,1041,60):
        hit=trace(x,y,f'grid.{x}.{y}')
        if hit:grid.append(dict(at=[x,y],hit=hit))
anchors=[]
for index,(tag,point) in enumerate(req['anchors']):
    wx,wy=coords(*point[:2])
    anchors.append(dict(label=tag,at_cm=[wx,wy,oz+100*point[2]],highest=trace(*point[:2],f'anchor.{index}')))
# Surface blocking and existing underground geometry are distinct checks.
# Manual review of actors and loaded cells is required even with no trace hits.
owned=[str(t) for a in all_actors for t in a.get_editor_property('tags')
       if str(t) in ('EBM_HOSTILE_LAB_LIFT','EBM_HOSTILE_CITY_ROAD','EBM_HOSTILE_FREIGHT_ENEMY')]
record=dict(schema=1,source=src,source_sha256=digest(package),request_sha256=digest(request),
            actors=len(all_actors),city_box_cm=bounds,approach_box_cm=approach,
            occupied=occupied,samples=samples,grid_hits=grid,landmarks=anchors,
            old_road_markers=owned.count("EBM_HOSTILE_CITY_ROAD"),b1_lifts=owned.count("EBM_HOSTILE_LAB_LIFT"),
            former_combat_markers=owned.count("EBM_HOSTILE_FREIGHT_ENEMY"))
out.write_text(json.dumps(record,indent=2,allow_nan=False),encoding='utf8')
site=dict(schema=1,revision='C01',survey_sha256=digest(out),reviewed_by='',verified_surface='',
          footprint_clear=False,corridor_reviewed=False,resort_clear=False,meridian_clear=False,
          underground_clear=False,airspace_clear=False,freight_retained=False,approach=profile)
draft.write_text(json.dumps(site,indent=2,allow_nan=False),encoding='utf8')
capture=dict(schema=1,source=src,source_sha256=record['source_sha256'],
    request_sha256=record['request_sha256'],editor_sha256=digest(out),datum=oz,
    bounds=[op(bounds[i],approach[i]) for i,op in enumerate((min,min,max,max))],probes=probes)
probe.write_text(json.dumps(capture,indent=2,allow_nan=False),encoding='utf8')
u.log('Calderwick editor survey written. Use probe.json for the separate runtime capture before fitting.')
