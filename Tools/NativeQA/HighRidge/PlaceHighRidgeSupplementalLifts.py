"""Add two supplemental ski lift station pairs to the caller's private map candidate."""
from pathlib import Path
import math,sys
PAIRS=(
 ('MEADOW',(-2700.,56000.),(-5350.,64600.),-70.),
 ('PARK',(-10500.,76900.),(-25400.,80820.),-18.),
)
def place_supplemental_lifts(u,actors,world,folder,rec=None):
    assert 'AlpineSkiTrade' in world.get_path_name(),world.get_path_name()
    project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    if str(project/'Saved') not in sys.path:sys.path.insert(0,str(project/'Saved'))
    sys.path.append(str(Path.home()/'Documents/ChatGPT/Eb2/FabSample-013F/RoofPilotV2/Saved'))
    import northern_reach_plan as n
    all_rows=[]
    def ground(x,y):
        z=n.height(x,y)
        zs=[]
        for dx,dy in ((0,0),(55,0),(-55,0),(0,55),(0,-55)):
            h=u.SystemLibrary.line_trace_single_by_profile(world,u.Vector(x+dx,y+dy,z+190),u.Vector(x+dx,y+dy,z-230),
                        u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
            assert h,(x,y,z)
            t=h.to_tuple()
            assert t[0] and t[7].z>.76 and abs(t[5].z-z)<145,(x,y,t[5].z,z)
            zs.append(float(t[5].z))
        assert max(zs)-min(zs)<48,(x,y,zs)
        return zs[0]
    existing=actors.get_all_level_actors()
    for key,base,top,summit_yaw in PAIRS:
        z0=ground(*base);z1=ground(*top);assert z1-z0>250.
        for slot,xy,z,yaw in [('BASE',base,z0,summit_yaw+180.),('SUMMIT',top,z1,summit_yaw)]:
            tag=u.Name('EBM_EXTRA_LIFT_'+slot+'_'+key)
            assert not any(o.actor_has_tag(tag) for o in existing)
            all_rows.append((key,slot,tag,*xy,z,yaw))
    out=[]
    for key,slot,tag,x,y,z,yaw in all_rows:
        o=actors.spawn_actor_from_class(u.TargetPoint,u.Vector(x,y,z),u.Rotator(yaw=yaw));assert o
        o.set_actor_label('Supplemental ski lift | '+key+' '+slot)
        o.set_folder_path(str(folder).rstrip('/')+'/Ski Lifts/Stations')
        o.set_editor_property('tags',[tag])
        o.set_actor_enable_collision(False)
        out.append({'route':key,'station':slot,'xyz':(x,y,z),'exit_yaw':yaw})
    if isinstance(rec,dict):rec['supplemental_ski_lift_stations']=out
    return out

if __name__=='__main__' and '--check' in sys.argv:
    # Terrain model comes from prior full Northern Reach stage, rather than flat placeholders.
    fallback=Path.home()/'Documents/ChatGPT/Eb2/FabSample-013F/RoofPilotV2/Saved'
    sys.path.append(str(fallback))
    import northern_reach_plan as n
    for key,a,b,_ in PAIRS:
        z0,z1=n.height(*a),n.height(*b)
        assert z1-z0>250 and math.dist(a,b)>5000
        print(key,round(z0),round(z1),round(math.dist(a,b)/100,1),'metres')

