"""Rivercrest Grand Coaster: overlay into a newly duplicated editor map only."""
import math as _m

def _curve(points,spacing=275.):
    """Closed uniform Catmull-Rom, densely sampled before evenly spacing tags."""
    dense=[]
    n=len(points)
    for i,p in enumerate(points):
        a=points[(i-1)%n];b=p;c=points[(i+1)%n];d=points[(i+2)%n]
        k=max(12,int(_m.dist(b[:2],c[:2])/75))
        for j in range(k):
            t=j/k
            dense.append(tuple(.5*((2*v)+(-u+w)*t+(2*u-5*v+4*w-q)*t*t+(-u+3*v-3*w+q)*t*t*t)
                         for u,v,w,q in zip(a,b,c,d)))
    dense.append(dense[0]);d=[0.]
    for a,b in zip(dense,dense[1:]):d.append(d[-1]+_m.dist(a,b))
    count=max(300,round(d[-1]/spacing));result=[];j=0
    for i in range(count):
        t=d[-1]*i/count
        while j+1<len(d)-1 and d[j+1]<t:j+=1
        e=(t-d[j])/(d[j+1]-d[j])
        result.append(tuple(a+(b-a)*e for a,b in zip(dense[j],dense[j+1])))
    return result

def _cross(a,b):
    return a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]
def _sub(a,b): return tuple(x-y for x,y in zip(a,b))
def _mix(a,b,t): return tuple(x+(y-x)*t for x,y in zip(a,b))
def _add(a,b): return tuple(x+y for x,y in zip(a,b))
def _mul(a,s): return tuple(x*s for x in a)
def _unit(a):
    return _mul(a,1/max(1e-8,_m.sqrt(sum(x*x for x in a))))
def _clamp(x,a,b):return min(b,max(a,x))

def _route(station_z,ground,overhead):
    # XY in centimetres. Third field is a designed world elevation, below which
    # real terrain and existing attraction clearances will lift the track.
    z=station_z+22.
    control=[
        (28600,53100,z),(30050,53100,z),(31900,52650,z+390),
        (35500,50650,2250),(39100,47400,3590),(44600,45500,3010),
        (49400,45450,4560),(53950,45850,7830),(58100,46800,6500),
        (63200,47600,8320),(67600,49700,11700),(68900,54300,14500),
        (67100,58100,12650),(63400,59800,10470),(59470,60920,9040),
        (59320,66250,9860),(63200,69400,12800),(62450,72400,14200),
        (57600,73700,13600),(52650,71500,10650),(47650,70650,8660),
        (45400,74000,7340),(47750,79000,7590),(50050,84600,9640),
        (48200,90950,10520),(43650,94300,8780),(39000,93450,6810),
        (36800,89600,5920),(38300,85000,6430),(39000,80500,6630),
        (36700,77200,5420),(32500,76150,4100),(29300,73200,3160),
        (26900,69300,2550),(26000,65800,2300),(23100,63800,2850),
        (20150,61120,2460),(19400,57500,2285),(21800,54980,1810),
        (25000,53985,1450),(26600,53100,z),(27500,53100,z)]
    raw=_curve(control)
    count=len(raw)
    low=[]
    for x,y,h in raw:
        h0=ground(x,y)
        # Level station through the first 14m; it shares the rail datum with
        # the platform and its canopy is deliberately open on the rail side.
        station=28450.<x<30100. and abs(y-53100.)<55.
        low.append(z if station else max(h,h0+295.,overhead(x,y)+530.))
    floor=list(low)
    for repeat in range(2):
        for direction in (1,-1):
            for i in (range(count) if direction==1 else reversed(range(count))):
                j=(i-direction)%count
                distance=_m.dist(raw[i][:2],raw[j][:2])
                floor[i]=max(floor[i],floor[j]-.53*distance)
    # Smooth only upwards so obstacle, terrain and roof clearance is retained.
    for repeat in range(5):
        new=floor.copy()
        for i in range(count):
            if abs(raw[i][1]-53100.)<55 and 27980.<raw[i][0]<30350.:continue
            new[i]=max(floor[i],sum(floor[(i+j)%count]*w for j,w in ((-2,.07),(-1,.23),(0,.40),(1,.23),(2,.07))))
        floor=new
    route=[(x,y,h) for (x,y,_),h in zip(raw,floor)]
    # Level throat and clean rail/platform transfer; its track stays fully
    # unobstructed independently of ride clearance raster.
    for i,(x,y,h) in enumerate(route):
        if 27850.<x<30450. and abs(y-53100.)<95.:
            blend=_clamp((x-30100.)/350.,0.,1.)
            route[i]=(x,y,z+(h-z)*blend)
    return route

def build_grand_coaster(u,E,A,W,world,folder,rec,rebuild=None):
    import sys
    from pathlib import Path
    from collections import defaultdict
    saved=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()/'Saved'
    sys.path.insert(0,str(saved))
    import northern_reach_plan as nr
    U=u.Vector
    content_root='/Game/Generated/ValleyPark/GrandCoaster'
    E.make_directory(content_root)
    assert rebuild is not None or not any(a.actor_has_tag(u.Name('EBM_RIVERCREST_COASTER')) for a in A.get_all_level_actors()),'Use a fresh clone'
    gen=u.Name('EBM_VALLEYPARK')
    feature=u.Name('EBM_RIVERCREST_COASTER_GEOMETRY')
    M=u.MaterialEditingLibrary
    asset_tools=u.AssetToolsHelpers.get_asset_tools()
    native_ground=0
    def analytic(x,y):
        xx=_m.floor((x+120000)/600)*600-120000
        yy=_m.floor((y-6600)/600)*600+6600
        s=(x-xx)/600;t=(y-yy)/600
        a=nr.height(xx,yy);b=nr.height(xx+600,yy);c=nr.height(xx,yy+600);d=nr.height(xx+600,yy+600)
        return a+(b-a)*s+(c-a)*t if s+t<=1 else d+(c-d)*(1-s)+(b-d)*(1-t)
    cache={}
    def ground(x,y):
        nonlocal native_ground
        k=(round(x,1),round(y,1))
        if k in cache:return cache[k]
        h=analytic(x,y)
        hit=u.SystemLibrary.line_trace_single_by_profile(world,U(x,y,h+105.),U(x,y,h-175.),u.Name('Pawn'),
            False,[],u.DrawDebugTrace.NONE,True)
        if hit:
            h1=hit.to_tuple()[5].z
            if abs(h1-h)<78.:
                h=h1;native_ground+=1
        cache[k]=h
        return h
    retired=[]
    old_top=None
    def old_actor(label,path):
        s=label.lower()
        old_lab=(s in {'switchback coaster','switchback_coaster_terrace','switchback_coaster_terrace_retainingstone',
                       'switchback coaster signpost','switchback coaster board','switchback coaster label'}
             or s.startswith(('d15 switchback coaster -','coaster queue boundary ')))
        return old_lab or '/Dry Rides / Terrain Integration' in path and 'switchback coaster' in s
    starting_actors=A.get_all_level_actors()
    for a in starting_actors:
        n=a.get_actor_label()
        if n=='Switchback_Coaster_Terrace':old_top=a.get_actor_location().z
        if rebuild is None and old_actor(n,str(a.get_folder_path())):
            assert A.destroy_actor(a),n
            retired.append(n)
    assert rebuild is not None or any(n=='Switchback Coaster' for n in retired),retired
    if old_top is None:
        old_top=max(ground(32350+dx*4260,51500+dy*4100)
            for dx in (-1,-.5,0,.5,1) for dy in (-1,-.5,0,.5,1))+12.
    # Existing Midway ramp and East promenade remain. Keep a station deck at
    # that original approach datum, not the vast coaster platform around it.
    station_z=old_top+2. if rebuild is None else rebuild[0]
    # Use real placed actors as overhead obstacles, not just heightmap. Conserve
    # stable path surfaces by sampling render/collision bounds once, in buckets.
    bins=defaultdict(list)
    counted=0
    for a in A.get_all_level_actors():
        if not (a.actor_has_tag(gen) or a.actor_has_tag(u.Name('EBM_RIVERCREST_WATERPARK'))):continue
        n=a.get_actor_label()
        if rebuild is not None and a.actor_has_tag(feature):continue
        if n.startswith('D15 ') or not isinstance(a,u.StaticMeshActor):continue
        pp,ex=a.get_actor_bounds(False)
        if ex.z<16 or min(ex.x,ex.y)<7 or max(ex.x,ex.y)>21000:continue
        if pp.x+ex.x<18100 or pp.y+ex.y<43500 or pp.x-ex.x>71200 or pp.y-ex.y>98700:continue
        v=(pp.x-ex.x-175,pp.x+ex.x+175,pp.y-ex.y-175,pp.y+ex.y+175,pp.z+ex.z,n)
        for i in range(_m.floor(v[0]/1600),_m.floor(v[1]/1600)+1):
            for j in range(_m.floor(v[2]/1600),_m.floor(v[3]/1600)+1):
                bins[(i,j)].append(v)
        counted+=1
    def nearby(x,y):
        return [q for q in bins.get((_m.floor(x/1600),_m.floor(y/1600)),())
                if q[0]<x<q[1] and q[2]<y<q[3]]
    def overhead(x,y):
        return max((q[4] for q in nearby(x,y)),default=-40000.)
    pts=_route(station_z,ground,overhead) if rebuild is None else rebuild[1]
    n=len(pts)
    length=sum(_m.dist(a,b) for a,b in zip(pts,pts[1:]+pts[:1]))
    biggest=max(_m.dist(a,b) for a,b in zip(pts,pts[1:]+pts[:1]))
    cross_zone=dict(original=sum(x<32000 and y<70000 for x,y,z in pts),
                    east=sum(x>40000 and y<69900 for x,y,z in pts),
                    splash=sum(30200<x<47100 and 70400<y<92700 for x,y,z in pts))
    assert n>=300 and length>100000. and biggest<850.,(n,length,biggest)
    assert all(v>18 for v in cross_zone.values()),cross_zone
    assert abs(pts[0][2]-station_z-22.)<.1,pts[0]

    col={
        'Rail':((.104,.267,.285),.34,.68),'RailRunning':((.51,.55,.49),.28,.77),
        'Spine':((.057,.171,.185),.54,.46),'Tie':((.347,.176,.051),.59,.38),
        'Support':((.146,.206,.225),.48,.44),'Brace':((.295,.335,.312),.48,.38),
        'Concrete':((.315,.286,.226),.88,0.),'Tarmac':((.268,.24,.207),.92,0.),
        'Timber':((.208,.109,.052),.83,0.),'Roof':((.091,.177,.162),.54,.34),
        'Letter':((.89,.51,.14),.46,.25),
    }
    mats={}
    for key,(rgb,rough,met) in col.items():
        ap=content_root+'/M_Grand_'+key
        material=E.load_asset(ap) if E.does_asset_exist(ap) else None
        if not material:
            material=asset_tools.create_asset('M_Grand_'+key,content_root,u.Material,u.MaterialFactoryNew());assert material
            c=M.create_material_expression(material,u.MaterialExpressionConstant3Vector,-360,-50)
            c.set_editor_property('constant',u.LinearColor(*rgb,1.))
            M.connect_material_property(c,'',u.MaterialProperty.MP_BASE_COLOR)
            for y,v,b in ((55,rough,u.MaterialProperty.MP_ROUGHNESS),(135,met,u.MaterialProperty.MP_METALLIC)):
                f=M.create_material_expression(material,u.MaterialExpressionConstant,-350,y);f.set_editor_property('r',v)
                M.connect_material_property(f,'',b)
            if key in ('Tarmac','Roof'):material.set_editor_property('two_sided',True)
            assert E.save_loaded_asset(material,False)
        mats[key]=material
    def actor(cls,name,pos,tags=(),part='Track'):
        a=A.spawn_actor_from_class(cls,U(*pos),u.Rotator());assert a,name
        a.set_folder_path(str(folder)+'/Grand Coaster/'+part)
        a.set_actor_label(name)
        a.set_editor_property('tags',[gen,feature,*tags]);return a
    def spawn_mesh(name,groups,solid=False,part='Track'):
        made=[]
        for mat,(vs,tr) in groups.items():
            if not tr:continue
            origin=vs[0]
            path=content_root+'/SM_'+name+'_'+mat
            existing=E.does_asset_exist(path)
            # Require a unique overlay for the fixed map. Never silently load a
            # stale spline from an earlier layout built under the same asset name.
            ap=path
            idx=1
            while existing:
                ap=path+'_%02d'%idx;idx+=1;existing=E.does_asset_exist(ap)
            b=u.GeometryScriptSimpleMeshBuffers();d=u.DynamicMesh()
            b.set_editor_property('vertices',[U(x-origin[0],y-origin[1],z-origin[2]) for x,y,z in vs])
            b.set_editor_property('uv0',[u.Vector2D(x/330.,y/330.) for x,y,z in vs])
            b.set_editor_property('triangles',[u.IntVector(*t) for t in tr])
            u.GeometryScript_MeshEdits.append_buffers_to_mesh(d,b)
            assert d.get_triangle_count()==len(tr),(name,mat,len(tr),d.get_triangle_count())
            o=u.GeometryScriptCreateNewStaticMeshAssetOptions()
            o.set_editor_property('enable_collision',solid)
            if solid:o.set_editor_property('collision_mode',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            o.set_editor_property('enable_recompute_normals',True);o.set_editor_property('enable_recompute_tangents',True)
            m,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(d,ap,o)
            assert m and E.save_loaded_asset(m,False),name
            a=actor(u.StaticMeshActor,name.replace('_',' ')+' '+mat,origin,part=part)
            c=a.get_component_by_class(u.StaticMeshComponent)
            c.set_static_mesh(m);c.set_material(0,mats[mat]);c.set_editor_property('use_default_collision',False)
            c.set_collision_profile_name(u.Name('BlockAll' if solid else 'NoCollision'));made.append(a)
        return made
    class Batch:
        def __init__(self):self.g=defaultdict(lambda:([],[]))
        def at(self,mat,vs,tr):
            v,t=self.g[mat];k=len(v);v.extend(vs);t.extend((a+k,c+k,b+k) for a,b,c in tr)
        def tube(self,mat,pts,rx,ry=None,rv=None,sides=10,close=False):
            ry=rx if ry is None else ry
            vs=[];tr=[]
            for i,p in enumerate(pts):
                tangent=_unit(_sub(pts[(i+1)%len(pts)] if close else pts[min(i+1,len(pts)-1)],
                                   pts[(i-1)%len(pts)] if close else pts[max(i-1,0)]))
                x=_unit(_cross((0,0,1) if abs(tangent[2])<.96 else (0,1,0),tangent)) if rv is None else rv[i]
                y=_unit(_cross(tangent,x))
                vs.extend(_add(p,_add(_mul(x,rx*_m.cos(j*_m.tau/sides)),_mul(y,ry*_m.sin(j*_m.tau/sides)))) for j in range(sides))
            for i in range(len(pts) if close else len(pts)-1):
                q=i*sides;w=((i+1)%len(pts))*sides
                for k in range(sides):
                    l=(k+1)%sides
                    tr.extend(((q+k,q+l,w+k),(q+l,w+l,w+k)))
            if not close:
                for k in range(1,sides-1):
                    w=(len(pts)-1)*sides
                    tr.extend(((0,k+1,k),(w,w+k,w+k+1)))
            self.at(mat,vs,tr)
        def prism(self,mat,p,dim,yaw=0):
            x,y,z=p;a,b,c=(d/2 for d in dim)
            C,S=_m.cos(yaw),_m.sin(yaw)
            vs=[(x+xx*C-yy*S,y+xx*S+yy*C,z+zz) for zz in (-c,c) for xx,yy in ((-a,-b),(a,-b),(a,b),(-a,b))]
            tr=[(0,2,1),(0,3,2),(4,5,6),(4,6,7)]
            for i in range(4):
                j=(i+1)%4;tr.extend(((i,j,i+4),(j,j+4,i+4)))
            self.at(mat,vs,tr)
        def walk(self,xyz,half):
            vs=[];tr=[]
            for i,(x,y,z) in enumerate(xyz):
                ax,ay,_=xyz[max(0,i-1)];bx,by,_=xyz[min(i+1,len(xyz)-1)]
                d=_m.hypot(bx-ax,by-ay)
                vs.extend(((x+s*(by-ay)/d*half,y-s*(bx-ax)/d*half,z) for s in (1,-1)))
            for i in range(0,len(vs)-2,2):
                # First row begins on the right of the route, outward normal up.
                tr.extend(((i,i+2,i+1),(i+1,i+2,i+3)))
            self.at('Tarmac',vs,tr)
    sections=[]
    for i,p in enumerate(pts):
        f=_unit(_sub(pts[(i+1)%n],pts[(i-1)%n]))
        b=pts[(i-2)%n];a=pts[(i-1)%n];c=pts[(i+1)%n];d=pts[(i+2)%n]
        th=_m.atan2(c[1]-a[1],c[0]-a[0]);hh=_m.atan2(d[1]-b[1],d[0]-b[0])
        left=_unit((-f[1],f[0],0.))
        up=_unit(_cross(f,left))
        roll=_clamp(_m.atan2(_m.sin(hh-th),_m.cos(hh-th))*2.6,-.66,.66)
        # Horizontal rail heads throughout the level station.
        if 27850<p[0]<30600 and abs(p[1]-53100.)<100.:roll=0.
        sections.append((_add(_mul(left,_m.cos(roll)),_mul(up,_m.sin(roll))),
                         _add(_mul(up,_m.cos(roll)),_mul(left,-_m.sin(roll)))))
    track=Batch()
    for sign in (-1.,1.):
        r=[_add(p,_mul(s[0],sign*73.)) for p,s in zip(pts,sections)]
        track.tube('Rail',r,10.5,sides=10,close=True)
        track.tube('RailRunning',[_add(p,_mul(s[1],8.)) for p,s in zip(r,sections)],7.2,4.1,
                   [s[0] for s in sections],sides=6,close=True)
    track.tube('Spine',[_add(p,_mul(s[1],-80.)) for p,s in zip(pts,sections)],22.,24.,
               [s[0] for s in sections],sides=10,close=True)
    for i,p in enumerate(pts):
        a,b=sections[i]
        center=_add(p,_mul(b,-24.))
        track.tube('Tie',[_add(center,_mul(a,-87.)),_add(center,_mul(a,87.))],8.2,8.2,sides=6)
        for sign in (-1.,1.):
            track.tube('Spine',[_add(p,_mul(b,-80.)),_add(center,_mul(a,sign*73.))],7.2,7.2,sides=6)
    track_actors=spawn_mesh('Grand_Coaster_Continuous_Steel',track.g)

    supports=Batch()
    support_count=0;skipped_columns=0;max_height=0.;last=-999999.;distance=0.;span=0.;foundation_min=0.
    for i,p in enumerate(pts):
        if i:distance+=_m.dist(pts[i-1],p)
        x,y,z=p
        if distance-last<1670. or (27850<x<30600 and abs(y-53100.)<125.):continue
        h=ground(x,y);hh=z-h-91.
        if hh<80.:continue
        # Skip planting legs through attraction roofs, slide tubes or decks.
        roof=nearby(x,y)
        if any(q[4]>h+130. for q in roof):
            skipped_columns+=1;continue
        basis=sections[i][0]
        if hh>2600.:width=min(460.,225.+hh*.032);radius=48.
        else:width=min(265.,90.+hh*.08);radius=34.
        Q=[]
        for s in (-1,1):
            px=x+basis[0]*width*s;py=y+basis[1]*width*s
            if any(q[4]>ground(px,py)+134. for q in nearby(px,py)):break
            Q.append((px,py,ground(px,py)))
        if len(Q)!=2:
            skipped_columns+=1;continue
        t=(x,y,z-78.)
        for px,py,g0 in Q:
            sizes=(204,204,224) if hh>2100 else (145,145,148)
            e=(px,py,g0-105.)
            supports.prism('Concrete',(px,py,g0-54.),sizes)
            supports.tube('Support',[e,t],radius,sides=10)
            foundation_min=min(foundation_min,e[2]-g0)
        if hh>850:
            for zz in (min(z-200.,h+hh*.34),min(z-145.,h+hh*.56)):
                q=_clamp((zz-h)/hh,0.,1.)
                P,Q0=[_mix((p0,p1,zz-36.),(x,y,zz),q) for p0,p1,_ in Q]
                supports.tube('Brace',[P,Q0],21.,sides=8)
        if last>0:span=max(span,distance-last)
        max_height=max(max_height,hh);last=distance;support_count+=1
    assert support_count>35,(support_count,skipped_columns)
    support_actors=spawn_mesh('Grand_Coaster_Embedded_Trestles',supports.g,part='Foundations')

    if rebuild is not None:
        marker=rebuild[2]
        tags=[t for t in marker.get_editor_property('tags') if not str(t).startswith('CoasterPoint=')]
        tags.extend(u.Name('CoasterPoint=%04d:%.1f,%.1f,%.1f'%(i,*v)) for i,v in enumerate(pts))
        marker.set_editor_property('tags',tags)
        rec['grand_coaster']={'samples':n,'loop_m':round(length/100.,1),'support_frames':support_count,
                              'rail_actors':len(track_actors),'support_actors':len(support_actors)}
        return rec['grand_coaster']
    # Maintain the present cross-park shortcut on a narrow, gently graded
    # public path where the old giant coaster pad was. 630cm is wide enough for
    # two players without laying stone over the surrounding grass.
    waypoint=[(28090.,53350.,old_top+3.),(29050.,53870.,station_z+2.),
              (30800.,54150.,None),(32500.,54345.,None),(34350.,54200.,None),
              (35800.,53500.,old_top-15.),(36630.,53020.,old_top+4.)]
    route=[];dist=[0.]
    for a,b in zip(waypoint,waypoint[1:]):dist.append(dist[-1]+_m.dist(a[:2],b[:2]))
    ends=[a[2] if a[2] is not None else max(ground(a[0],a[1])+43.,ground(a[0]+160.,a[1])+37.)
          for a in waypoint]
    for k,(a,b) in enumerate(zip(waypoint,waypoint[1:])):
        d=_m.dist(a[:2],b[:2]);N=max(2,_m.ceil(d/133.))
        for i in range(N):
            f=i/N
            x=a[0]+(b[0]-a[0])*f;y=a[1]+(b[1]-a[1])*f
            z0=ends[k]+(ends[k+1]-ends[k])*f
            z0=max(z0,max(ground(x+dx,y+dy) for dx,dy in ((-270.,0.),(270.,0.),(0.,-270.),(0.,270.),(0.,0.)))+15.)
            route.append((x,y,z0))
    route.append((waypoint[-1][0],waypoint[-1][1],ends[-1]))
    # Support the walking ribbon all the way to the local turf. Its only
    # collision is the path slab itself, not the backing/edging.
    walk=Batch();walk.walk(route,315.)
    walk_actors=spawn_mesh('Grand_Coaster_East_Shared_Footpath',walk.g,True,'Station')
    ver=Batch()
    for i,(x,y,z0) in enumerate(route):
        a=route[max(0,i-1)];b=route[min(len(route)-1,i+1)];d=_m.dist(a[:2],b[:2])
        for s in (-1,1):
            X=x-s*313.*(b[1]-a[1])/d;Y=y+s*313.*(b[0]-a[0])/d
            depth=min(ground(X,Y)-22.,z0-45.)
            ver.prism('Concrete',(X,Y,(z0+depth)/2),(158,37,z0-depth),_m.atan2(b[1]-a[1],b[0]-a[0]))
    spawn_mesh('Grand_Coaster_Footpath_Kerb',ver.g,part='Station')
    flat=Batch()
    flat.prism('Tarmac',(29250.,53580.,station_z-35.),(2480,680,70))
    spawn_mesh('Grand_Coaster_Station_Platform',flat.g,True,'Station')
    st=Batch()
    st.prism('Timber',(29250.,53570.,station_z+356.),(2450,730,47))
    st.prism('Roof',(29250.,53615.,station_z+392.),(2620,833,39))
    st.prism('Letter',(28120.,53573.,station_z+348.),(21,785,99))
    for x in (28115.,28680.,29470.,30295.):
        for y in (53256.,53865.):
            gz=ground(x,y)-65.
            st.prism('Concrete',(x,y,gz+42.),(169,169,84))
            st.prism('Support',(x,y,(gz+station_z+356.)/2),(43,43,station_z+356.-gz))
    for x in (28610.,29910.):
        st.prism('Timber',(x,53850.,station_z+49.),(340,50,77))
    for x in (28180.,29250.,30320.):
        for y in (53290.,53843.):
            st.prism('Letter',(x,y,station_z+319.),(39,39,29))
    spawn_mesh('Grand_Coaster_Station_House',st.g,part='Station')
    def signage(name,message,xyz,yaw,size):
        a=actor(u.TextRenderActor,name,xyz,part='Station')
        a.set_actor_rotation(u.Rotator(yaw=yaw),False)
        c=a.get_component_by_class(u.TextRenderComponent)
        c.set_text(message);c.set_world_size(size);c.set_text_render_color(u.Color(243,231,191,255))
        c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    signage('Granite Lightning Station','GRANITE LIGHTNING',(28105.,53571.,station_z+361.),180,54)
    signage('Granite Lightning Boarding','BOARD HERE',(28610.,53680.,station_z+215.),-90,36)
    signage('Granite Lightning Exit','EXIT TO EAST PROMENADE',(30170.,53780.,station_z+215.),-90,30)

    board=(28620.,53545.,station_z+2.)
    exit_floor=(28900.,53790.,station_z+2.)
    marker=actor(u.TargetPoint,'Granite Lightning | Ride Boarding',board,
        (u.Name('EBM_RIVERCREST_COASTER'),u.Name('EBM_MAP_LANDMARK')),part='Station')
    tags=list(marker.get_editor_property('tags'))
    tags.append(u.Name('CoasterExit=%.1f,%.1f,%.1f'%exit_floor))
    # Ordered, only unique loop samples; runtime closes the last→first edge. 
    for i,v in enumerate(pts):tags.append(u.Name('CoasterPoint=%04d:%.1f,%.1f,%.1f'%(i,*v)))
    marker.set_editor_property('tags',tags)
    assert sum(str(t).startswith('CoasterPoint=') for t in marker.get_editor_property('tags'))==n
    floor_checks=[]
    for label,p in [('boarding',board),('exit',exit_floor),('east_join',route[-1]),('west_join',route[0])]:
        xx,yy,zz=p
        r=u.SystemLibrary.line_trace_single_by_profile(world,U(xx,yy,zz+85),U(xx,yy,zz-58),u.Name('Pawn'),
            False,[],u.DrawDebugTrace.NONE,True)
        assert r and abs(r.to_tuple()[5].z-zz)<=58.,(label,p)
        floor_checks.append(label)
    start_proof=rec.setdefault('grand_coaster',{})
    start_proof.update(dict(name='Granite Lightning',loop_m=round(length/100.,1),samples=n,
        longest_segment_cm=round(biggest,1),support_frames=support_count,foundation_min_cm=foundation_min,
        max_trestle_m=round(max_height/100.,1),max_support_span_m=round(span/100.,1),
        towers_avoided=skipped_columns,obstacle_bounds_indexed=counted,native_terrain_hits=native_ground,
        original_retired=len(retired),zones=cross_zone,board=list(board),exit=list(exit_floor),
        closed=True,rail_actors=len(track_actors),support_actors=len(support_actors),
        tested_walk_surfaces=floor_checks,
        overview=[24300,49300,13100,-27,27,0]))
    rec['original_rides']=['Summit Wheel','Cloud Carousel','Granite Lightning']
    u.log('RIVERCREST_GRAND_COASTER_NATIVE_GEOMETRY '+str(start_proof))
    return start_proof
