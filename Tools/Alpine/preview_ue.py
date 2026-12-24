"""Unreal Editor Python. Visual survey only, in the isolated Zermatt test level.

Execute the EXTRACTED copy next to overlay.json. No world edits or saves.
Lines follow the ground as plan projections. Never drive rolling stock on them.
"""
import json
from pathlib import Path

LEVEL='/Game/Alpine/Survey/L_Zermatt_Survey_01'
CENTRE=(0.,0.,0.)  # cm, geometric XY centre and the 2,800 m base plane
DURATION=180.
# Choose a single group when inspecting dense junctions.
LAYERS={'rail','pistes','lifts'}
COLOURS={'easy':(.01,.22,1.),'intermediate':(1.,.02,.03),'advanced':(.015,.01,.03),
         'freeride':(1.,.28,0.),'connection':(.05,.75,.85),'rack':(1.,.68,.03),
         'valley':(.01,1.,.6),'lift':(.6,.06,.99),'tram':(.87,.76,.24)}


def style(row):
    kind=row['kind']
    if kind in ('rack','valley','tram'): return 'rail',kind,125.
    if kind in ('downhill','connection'): return 'pistes',row['grade'] or 'connection',65.
    return 'lifts','lift',84.


def render(u, data):
    subsystem=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    if subsystem.get_game_world():
        raise RuntimeError('End play before running survey')
    world=subsystem.get_editor_world()
    if not world or world.get_path_name().split('.')[0]!=LEVEL:
        raise RuntimeError('Open only the separate '+LEVEL+' level')
    if data.get('schema')!=1 or not data.get('probes') or not data.get('traces'):
        raise ValueError("Unexpected projection file")
    def v(x,y,z):
        return u.Vector(x+CENTRE[0],y+CENTRE[1],z+CENTRE[2])
    # Test multiple non-collinear landscape vertices. A wrong map offset,
    # Y flip or Z scale should stop the preview before it paints any lines.
    for key,(x,y,z) in data['probes'].items():
        hit=u.SystemLibrary.line_trace_single_by_profile(world,v(x,y,z+4000),v(x,y,z-4000),
              u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
        info=hit.to_tuple() if hit else ()
        if not info or not info[0] or info[1] or not info[9]:
            raise RuntimeError('Load the survey cells and verify collision at '+key)
        actor=info[9]
        if 'Landscape' not in actor.get_class().get_name():
            raise RuntimeError('First hit was not the survey Landscape at '+key)
        dz=info[5].z-CENTRE[2]-z
        u.log(f'Zermatt vertex {key} error {dz:.2f} cm')
        if abs(dz)>20:
            raise RuntimeError('Check height scale, centre, collision LOD or row orientation')
    count=0
    for row in data['traces']:
        group,key,width=style(row)
        if group not in LAYERS:continue
        color=u.LinearColor(*COLOURS[key],1.)
        prev=None
        for x,y,z in row['cm']:
            point=v(x,y,z+375)
            if prev is not None:
                u.SystemLibrary.draw_debug_line(world,prev,point,color,DURATION,width)
                count+=1
            prev=point
    if 'rail' in LAYERS:
        for stop in data['stops']:
            x,y,z=stop['p']
            u.SystemLibrary.draw_debug_sphere(world,v(x,y,z+375),440.,12,
                                              u.LinearColor(1.,.8,.04,1.),DURATION,58.)
    u.log(f"EBM_ZERMATT_SURVEY {count} transient plan segments | no level saved")


if __name__=='__main__':
    import unreal
    render(unreal,json.loads(Path(__file__).with_name('overlay.json').read_bytes()))
