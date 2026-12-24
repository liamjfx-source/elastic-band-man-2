"""Native proof of a localized blended shoulder along the surveyed Village Park seam."""
import math, json, sys, time
from pathlib import Path
import unreal as u
S=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))
E=u.get_editor_subsystem(u.EditorAssetSubsystem)
A=u.get_editor_subsystem(u.EditorActorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
V=u.Vector
def main():
    audit=json.loads((S/'HighRidgeSnowSeamAudit.json').read_text(encoding='utf-8-sig'))
    src=audit.get('source_unchanged',audit['map'])
    suffix='VillageShoulder03'
    dst=src+suffix
    assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
    assert not E.does_asset_exist(dst),(dst,'choose a fresh suffix')
    clone=E.duplicate_asset(src,dst); assert clone and E.save_loaded_asset(clone,False) and L.load_level(dst)
    world=W.get_editor_world();assert world.get_path_name().split('.')[0]==dst
    path=[a for a in A.get_all_level_actors() if a.get_actor_label()=='Village_Park_Approach']
    assert len(path)==1,len(path)
    path=path[0]
    mat=path.get_component_by_class(u.StaticMeshComponent).get_material(0)
    # Query the existing ground (never infer its elevation from roof or from
    # the analytic terrain), then locate the real southern mesh edge per row.
    def cast(x,y,ignore=()):
        h=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,1450),V(x,y,150),
                    u.Name('Pawn'),True,list(ignore),u.DrawDebugTrace.NONE,False)
        return h.to_tuple() if h else None
    def same(h,who):return h and h[9]==who
    def edge(x):
        low=59570.; high=60065.
        assert not same(cast(x,low),path) and same(cast(x,high),path),(x,'invalid initial edge bracket')
        for _ in range(12):
            m=(low+high)*.5
            if same(cast(x,m),path):high=m
            else:low=m
        return high
    def ease(t):
        t=max(0.,min(1.,t));return t*t*(3.-2.*t)
    rows=[]
    for x in range(7825,8626,25):
        e=edge(x)
        path_z=cast(x,e+13.)[5].z
        terrain=cast(x,e-16.,(path,))
        assert terrain and 'NorthernReach_Terrain' in terrain[9].get_actor_label(),(x,e,'unexpected base floor')
        lift=path_z-terrain[5].z
        blend=ease((x-7825.)/220.)*ease((8625.-x)/175.)
        assert -12.<lift<113.,(x,e,lift)
        width=255.
        row=[]
        for offset in range(-255,41,15):
            y=e+offset
            old=cast(x,y,(path,))
            assert old and 'NorthernReach_Terrain' in old[9].get_actor_label(),(x,y,'unexpected shoulder floor')
            z=old[5].z
            w=ease((offset+width)/(width-9.))
            if offset>=0.:
                c=cast(x,y)
                assert same(c,path),(x,y,'unexpected path overlap')
                pz=c[5].z
            else:pz=z+lift
            z=max(z,z+(pz-z)*w*blend)
            # Near-zero shoulders duck below adjacent authored surfaces and
            # the inner overlap avoids a hard lip or crossing a coplanar seam.
            z+=-2.+4.*w*blend
            row.append((x,y,z))
        rows.append((x,e,lift,blend,row))
    assert all(sum(1 for q in rows if abs(q[0]-x)<30. and q[2]>42.) for x in (8125,8275,8425))
    P=[p for _,_,_,_,row in rows for p in row]; N=len(rows[0][-1]);T=[]
    for i in range(len(rows)-1):
        for j in range(N-1):
            a=i*N+j;b=a+N
            T.extend(((a,a+1,b),(a+1,b+1,b)))
    origin=P[0]
    mesh=u.DynamicMesh()
    buf=u.GeometryScriptSimpleMeshBuffers()
    buf.set_editor_property('vertices',[V(*[v-o for v,o in zip(p,origin)]) for p in P])
    buf.set_editor_property('uv0',[u.Vector2D(x/350.,y/350.) for x,y,z in P])
    buf.set_editor_property('triangles',[u.IntVector(*t) for t in T])
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh,buf)
    assert mesh.get_triangle_count()==len(T)
    folder='/Game/Generated/ValleyPark/VillageSeam'
    E.make_directory(folder)
    opt=u.GeometryScriptCreateNewStaticMeshAssetOptions()
    opt.set_editor_property('enable_collision',True)
    opt.set_editor_property('collision_mode',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    opt.set_editor_property('enable_recompute_normals',True)
    opt.set_editor_property('enable_recompute_tangents',True)
    assetpath=folder+'/SM_Village_Park_South_Shoulder_'+suffix
    assert not E.does_asset_exist(assetpath)
    asset,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh,assetpath,opt)
    assert asset and E.save_loaded_asset(asset,False)
    actor=A.spawn_actor_from_class(u.StaticMeshActor,V(*origin),u.Rotator())
    assert actor
    actor.set_actor_label('Village Park South Shoulder | graded tie')
    actor.set_folder_path('Northern Reach/Village Seams')
    actor.set_editor_property('tags',[u.Name('EBM_VILLAGE_PATH_SHOULDER')])
    c=actor.get_component_by_class(u.StaticMeshComponent)
    c.set_static_mesh(asset);c.set_material(0,mat)
    c.set_editor_property('use_default_collision',False)
    c.set_collision_profile_name(u.Name('BlockAll'))
    proof=[]
    for x in (8100,8125,8200,8275,8350,8425,8450):
        e=next(q[1] for q in rows if q[0]==x)
        floors=[]
        for off in range(-267,76,11):
            y=e+off
            h=cast(x,y)
            assert h and h[7].z>=.77,(x,y,'floor too steep or missing',h[7].z if h else None)
            floors.append((y,h[5].z,h[9].get_actor_label()))
        delta=max(abs(b[1]-a[1]) for a,b in zip(floors,floors[1:]))
        assert delta<12.5,(x,delta,'route still stepped')
        assert any(q[2]==actor.get_actor_label() for q in floors),(x,'no shoulder collision')
        # Verify player-size clear volume over each route and through the seam.
        # Native traces use 38cm radius, 90cm standing half-height.
        for p,q in zip(floors[::2],floors[2::2]):
            z=max(p[1],q[1])+116.
            # Buffers a swept capsule above the sloped floor by 26cm; checks
            # solid lip/pavement, not mouse input or a full playable journey.
            h=u.SystemLibrary.capsule_trace_single_by_profile(world,V(x,p[0],z),V(x,q[0],z),
                 38.,90.,u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,False)
            assert not h,(x,p,q,'standing capsule path obstructed',str(h))
        proof.append({'x':x,'edge_y':round(e,2),'max_11cm_increment':round(delta,2),
                      'native_floor_points':len(floors),'native_capsule_sweeps':len(floors[2::2])})
    assert L.save_current_level()
    rec=dict(map=dst,source=src,actor=actor.get_actor_label(),mesh=asset.get_path_name(),
             proof=proof,source_modified=False,exact_reported_stuck_spot_confirmed=False)
    (S/('VillageShoulder_'+suffix+'.json')).write_text(json.dumps(rec,indent=2),encoding='utf-8')
    u.log('EBM_VILLAGE_SHOULDER_PASS '+repr(rec))
main()


