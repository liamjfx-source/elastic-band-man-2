"""Opt-in, no-save UE 5.9 probe in a separate High Ridge project copy.

Launched by Measure-R48Site.ps1 on the native QA host. Only a local numeric
inspection receipt is created. No asset saves, spawning or level duplication.
"""
from collections import Counter
import hashlib
import json
import math
import os
from pathlib import Path
import re
import sys

sys.path.insert(0,str(Path(__file__).resolve().parent))
import ridge_site as site


def winio(path):
    """Use a drive-local extended path for Windows filesystem I/O only."""
    path=Path(path)
    if os.name!='nt':return path
    value=str(path)
    if value.startswith('\\\\?\\'):return path
    if len(path.drive)!=2 or path.drive[1]!=':' or not path.is_absolute():raise ValueError('Local drive path required')
    return Path('\\\\?\\'+value)


def plain(value):
    path=Path(os.path.abspath(value))
    if os.name=='nt' and str(path).startswith('\\\\'):raise ValueError('Local paths required')
    for ancestor in [path,*path.parents]:
        item=winio(ancestor)
        if item.is_symlink() or (item.exists() and
            getattr(item.lstat(),'st_file_attributes',0)&0x400):
            raise ValueError('Linked site path refused')
    # Absolute logical path stays unchanged for Unreal and containment checks.
    return path if os.name=='nt' else path.resolve()


def sha(path):
    digest=hashlib.sha256()
    with winio(path).open('rb') as handle:
        while block:=handle.read(1<<20):digest.update(block)
    return digest.hexdigest()


def inputs(project,reference,level,expected):
    project,reference=plain(project),plain(reference)
    if project==reference or project in reference.parents or reference in project.parents:
        raise ValueError('Separate QA copy required')
    if not re.fullmatch(r'/Game/Maps/(?:[A-Za-z0-9_]+/)*AlpineSkiTrade[A-Za-z0-9_]*',level):
        raise ValueError('Unexpected High Ridge level')
    if not re.fullmatch(r'[0-9a-f]{64}',expected):raise ValueError('Expected verified SHA-256')
    path=Path('Content')/(level[6:]+'.umap')
    for f in [Path('ElasticBandManV2.uproject'),path]:
        candidate,source=winio(plain(project/f)),winio(plain(reference/f))
        if (not candidate.is_file() or not source.is_file() or candidate.samefile(source)
            or candidate.stat().st_nlink>1):
            raise ValueError('Need an independent project and map copy')
    if sha(project/path)!=expected or sha(reference/path)!=expected:
        raise ValueError('Active or candidate map differs from the reviewed receipt')
    return project/path,reference/path


def category(label):
    # Unknown ground is never buildable. Even an eligible ground still
    # requires a free vertical sweep and exclusion from the measured atlas.
    s=label.lower().replace('_',' ')
    if any(word in s for word in ('ceiling','roof','canopy','bridge','bench','wall','loft',
                                   'hut','water','tree','boulder','vehicle','bus stop')):
        return 'reject'
    if any(word in s for word in ('pavement','walk','footpath','path','stairs','road','village',
                  'street','ramp','entrance','hire','trade','floor','shop','lodge','door','house',
                  'lift','station','piste','trail','meadow run','jump','course','park')):
        return 'walk'
    if any(word in s for word in ('terrain','landscape','snow','powder','ground','hillside')):
        return 'ground'
    return 'unclassified'


def inspect(world,actors,ue):
    get=ue.SystemLibrary
    cast=get.line_trace_single_by_profile
    capsule=get.capsule_trace_single_by_profile
    trace=(ue.Name('Pawn'),True,[],ue.DrawDebugTrace.NONE,True)
    v=ue.Vector
    names={}
    tags={}
    for key in site.LIFTS:
        for end in ('BASE','SUMMIT'):
            tag='EBM_ALPINE_VILLAGE_LIFT_'+end if key=='VILLAGE' else 'EBM_EXTRA_LIFT_'+end+'_'+key
            names[tag]=key,end
    for actor in actors:
        for raw in actor.get_editor_property('tags'):
            tag=str(raw)
            if tag not in names:continue
            where=actor.get_actor_location()
            if names[tag] in tags:raise ValueError('Duplicate active lift control')
            tags[names[tag]]=[round(x,2) for x in (where.x,where.y,where.z)]
    if len(tags)!=6:raise ValueError('All three lift endpoints required at both ends')
    lifts={k:[tags[k,'BASE'],tags[k,'SUMMIT']] for k in site.LIFTS}

    counts=Counter()
    def floor(x,y,above,below):
        counts['line']+=1
        hit=cast(world,v(x,y,above),v(x,y,below),*trace)
        if not hit:return None
        t=hit.to_tuple()
        if not t[0] or t[1] or not t[9] or t[7].z<.95:return None
        label=t[9].get_actor_label()
        kind=category(label)
        counts[kind]+=1
        if kind=='reject':return None
        return round(t[5].z,2),kind

    def clear(a,b):
        counts['capsule']+=1
        hit=capsule(world,v(*a),v(*b),46.,96.,*trace)
        if not hit:return True
        data=hit.to_tuple()
        return not data[0] and not data[1]

    hx,hy,hz=site.HIRE
    control=floor(hx,hy,hz+32.,hz-190.)
    if control is None or not 55.<=hz-control[0]<=135.:
        # Diagnostic only: no failed control can be treated as buildable ground.
        for dx,dy in ((0,0),(100,0),(-100,0),(0,100),(0,-100),(200,0),(-200,0)):
            for profile in ('Pawn','BlockAll'):
                h=cast(world,v(hx+dx,hy+dy,hz+500.),v(hx+dx,hy+dy,hz-600.),ue.Name(profile),True,[],ue.DrawDebugTrace.NONE,True)
                t=h.to_tuple() if h else None
                if t and t[0] and t[9]:
                    ue.log('R48_HIRE_DIAG '+str((dx,dy,profile,t[1],t[5].z,t[7].z,t[9].get_actor_label())))
                else:ue.log('R48_HIRE_DIAG '+str((dx,dy,profile,'no hit')))
        for a in actors:
            p,e=a.get_actor_bounds(False)
            if abs(p.x-hx)<=e.x+250. and abs(p.y-hy)<=e.y+250. and e.z>0:
                c=a.get_component_by_class(ue.StaticMeshComponent)
                if c:
                    ue.log('R48_HIRE_ACTOR '+str((a.get_actor_label(),round(p.z-e.z,1),round(p.z+e.z,1),str(c.get_collision_profile_name()),str(c.get_collision_response_to_channel(ue.CollisionChannel.ECC_PAWN)))))
        for dx,dy in ((0,0),(100,0),(-100,0),(0,100),(0,-100),(200,0),(-200,0)):
            h=cast(world,v(hx+dx,hy+dy,22000),v(hx+dx,hy+dy,-1000),ue.Name('Pawn'),True,[],ue.DrawDebugTrace.NONE,False)
            t=h.to_tuple() if h else None
            ue.log('R48_HIRE_BROAD '+(str((dx,dy,t[0],t[1],t[5].z,t[7].z,t[9].get_actor_label() if t[9] else None)) if t else str((dx,dy,'none'))))
        raise ValueError('No verified hire floor. Do not interpret absent collision as empty land.')
    # Prove the capsule trace is actually live before relying on no-hit sweeps.
    if clear((hx,hy,control[0]+135.),(hx,hy,control[0]-80.)):
        raise ValueError('Control capsule could not detect its supporting floor')
    half=site.HALF
    grid={}
    rows=[]
    for j in range(-half,half+1):
        for i in range(-half,half+1):
            x,y=site.xy(i,j)
            local=control if not (i or j) else floor(x,y,hz+1110.,hz-1650.)
            if local is None:continue
            z,kind=local
            if not math.isfinite(z) or not clear((x,y,z+106.),(x,y,z+112.)):continue
            # A 7.5 m vertical sweep leaves room for the overhead power
            # equipment. A roof, lamp, lift chair or ledge can disqualify it.
            vacant=kind=='ground' and clear((x,y,z+106.),(x,y,z+654.))
            grid[i,j]=z
            rows.append([i,j,z,vacant])
    edges=[]
    for (i,j),z in grid.items():
        x,y=site.xy(i,j)
        for k,m in ((i+1,j),(i,j+1)):
            q=grid.get((k,m))
            if q is None or abs(z-q)>site.STEP*.12:continue
            u,w=site.xy(k,m)
            mid=floor((x+u)*.5,(y+w)*.5,max(q,z)+65.,min(q,z)-85.)
            if mid is None or abs(mid[0]-(q+z)*.5)>6.:continue
            if clear((x,y,z+108.),(u,w,q+108.)):edges.append(((i,j),(k,m)))
    report=site.assess(rows,lifts,edges,os.environ['EBM_R48_HASH'],site.SIDE**2)
    report.update(trace_counts=dict(counts),control_z_cm=control[0],lift_endpoints_cm=lifts)
    return report


def run(ue):
    root=plain(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
    if root!=plain(os.environ['EBM_R48_COPY']):raise ValueError('Wrong active project')
    level=os.environ['EBM_R48_LEVEL']
    expected=os.environ['EBM_R48_HASH']
    run_id=os.environ['EBM_R48_ID']
    if not re.fullmatch('[0-9a-f]{32}',run_id):raise ValueError('Invalid session id')
    if '5.9.' not in ue.SystemLibrary.get_engine_version():raise ValueError('UE 5.9 required')
    maps=inputs(root,os.environ['EBM_R48_REFERENCE'],level,expected)
    receipt=plain(root/'Saved'/'R48'/('Site-'+run_id+'.json'))
    if receipt.exists():raise ValueError('Use a fresh local receipt')
    worlds=ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
    levels=ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    actors=ue.get_editor_subsystem(ue.EditorActorSubsystem)
    dirty=ue.EditorLoadingAndSavingUtils.get_dirty_map_packages
    if worlds.get_game_world() or dirty():raise ValueError('No game or modified map can be open')
    if not levels.load_level(level):raise ValueError('Failed to load QA copy')
    world=worlds.get_editor_world()
    if worlds.get_game_world() or dirty() or not world or world.get_path_name().split('.')[0]!=level:
        raise ValueError('Unexpected engine state')
    result=inspect(world,actors.get_all_level_actors(),ue)
    if dirty() or worlds.get_game_world() or any(sha(p)!=expected for p in maps):
        raise ValueError('Map changed. Discard measurements.')
    result.update(run_id=run_id,engine='5.9',source_map_unchanged=True,copy_map_unchanged=True)
    receipt.parent.mkdir(parents=True,exist_ok=True)
    with receipt.open('x',encoding='utf8') as out:
        json.dump(result,out,indent=2,allow_nan=False)
    ue.log('EBM_R48_SITE_INSPECTION '+run_id+' samples='+str(result['samples']))


if __name__=='__main__':
    import unreal
    run(unreal)
