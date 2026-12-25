"""Dot's read-only UE 5.9 editor survey. Never modifies the open world.

Set EBM_MERIDIAN_WORK to a fresh private folder containing request.json.
Load the latest isolated combined map first. Use the editor, with no PIE.
"""
import hashlib
import json
import math
import os
from pathlib import Path
import unreal as u

work=Path(os.environ['EBM_MERIDIAN_WORK']).resolve()
request=work/'request.json'
req=json.loads(request.read_text(encoding='utf-8-sig'))
out=work/'survey.json'
draft=work/'site.json'
if out.exists() or draft.exists():raise FileExistsError('Use a fresh survey folder')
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

def trace(x,y):
    a,b=coords(x,y)
    for detail in (False,True):
        h=u.SystemLibrary.line_trace_single_by_profile(world,u.Vector(a,b,oz+45000),
            u.Vector(a,b,oz-45000),u.Name('Pawn'),detail,[],u.DrawDebugTrace.NONE,True)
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
    width=3.4+.3*t
    verge=width+9.6*max(.06,min(1.,i/4))
    observations={}
    for name,k in [('left',-verge),('lane_left',-width),('centre',0),
                   ('lane_right',width),('right',verge)]:
        observations[name]=trace(x-k*math.sin(a),y+k*math.cos(a))
    samples.append(dict(**row,**observations))
    def height(key):
        return observations[key]['z'] if observations[key] is not None else None
    profile.append(dict(**row,road_z=height('centre'),left_z=height('left'),right_z=height('right')))

# Include the space between grid probes. Large terrain actors and native
# buildings get their own rows even if their pivot lies outside the overlap.
footprint=[coords(x,y) for x,y in req['outline']]
xx,yy=zip(*footprint)
bounds=[min(xx),min(yy),max(xx),max(yy)]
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
        hit=trace(x,y)
        if hit:grid.append(dict(at=[x,y],hit=hit))
record=dict(schema=1,source=src,source_sha256=digest(package),request_sha256=digest(request),
            actors=len(all_actors),city_box_cm=bounds,approach_box_cm=approach,
            occupied=occupied,samples=samples,grid_hits=grid)
out.write_text(json.dumps(record,indent=2,allow_nan=False),encoding='utf8')
site=dict(schema=1,revision='M01',survey_sha256=digest(out),reviewed_by='',
          footprint_clear=False,corridor_reviewed=False,resort_clear=False,approach=profile)
draft.write_text(json.dumps(site,indent=2,allow_nan=False),encoding='utf8')
u.log('Meridian survey written. Review actor bounds, Zermatt, profile, original junction and both verges.')
