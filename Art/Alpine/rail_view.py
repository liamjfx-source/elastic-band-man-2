"""Render track placement and dispatch from native R48 CSV exports in Blender.

UE centimetres (+Y south) to Blender metres (+Y north). On the authored
vehicle, starboard is the station side. No photographic ground plates.
"""
import argparse
from collections import defaultdict
import math
from pathlib import Path
import sys

import bpy
from mathutils import Euler, Vector
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
import polaris
import terrain_view

CIVIL=('939d9e','685a4c','4c392e','645c55','424b4c','343d3e','a09b90',
       '635f5b','173441','75442d','50707e','e9b332','f6fbff')
TRAIN=('cf4919','dbe1e0','686f70','151c22','374e59','a9b9be','22272b',
       'f7f6ee','bc3021','22445a','e8ece8','4a5154','ffe8c0')
BASIS=np.array([.01,-.01,.01])
CORNERS=np.array([[-1,-1,-1],[1,-1,-1],[1,1,-1],[-1,1,-1],
                  [-1,-1,1],[1,-1,1],[1,1,1],[-1,1,1]],float)/200
FACES=np.array([[0,3,2,1],[4,5,6,7],[0,1,5,4],[1,2,6,5],[2,3,7,6],[3,0,4,7]])


def paint(code):
    name='R48 / '+code
    if name in bpy.data.materials:return bpy.data.materials[name]
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    values=tuple((int(code[k:k+2],16)/255.)**2.2 for k in (0,2,4))+(1.,)
    mat.diffuse_color=values
    nodes=mat.node_tree.nodes
    bs=nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=values
    metal=code in ('939d9e','685a4c','424b4c','343d3e','a9b9be')
    bs.inputs['Roughness'].default_value=.32 if metal else .66
    bs.inputs['Metallic'].default_value=.64 if metal else .08
    if code in ('645c55','a09b90','635f5b','4c392e','75442d'):
        noise=nodes.new('ShaderNodeTexNoise')
        noise.inputs['Scale'].default_value=42 if code=='645c55' else 8
        noise.inputs['Detail'].default_value=5
        tc=nodes.new('ShaderNodeTexCoord')
        mat.node_tree.links.new(tc.outputs['Object'],noise.inputs['Vector'])
        bump=nodes.new('ShaderNodeBump')
        bump.inputs['Distance'].default_value=.06 if code=='645c55' else .012
        bump.inputs['Strength'].default_value=.56
        mat.node_tree.links.new(noise.outputs['Fac'],bump.inputs['Height'])
        mat.node_tree.links.new(bump.outputs['Normal'],bs.inputs['Normal'])
    return mat


def station_material(style):
    code=f'{style:06x}'
    mat=paint(code)
    if mat.get('station_surface'):return mat
    mat['station_surface']=True
    nodes=mat.node_tree.nodes
    links=mat.node_tree.links
    bs=nodes.get('Principled BSDF')
    if code=='a2c4d2':
        # Thin glazing approximation for Blender only. The UE trial
        # uses its own shared M_R48_Glass and keeps pawn collision.
        bs.inputs['Roughness'].default_value=.102
        pane=nodes.new('ShaderNodeBsdfTransparent')
        edge=nodes.new('ShaderNodeFresnel')
        edge.inputs['IOR'].default_value=1.45
        weight=nodes.new('ShaderNodeMapRange')
        weight.inputs['To Min'].default_value=.085
        weight.inputs['To Max'].default_value=.40
        mix=nodes.new('ShaderNodeMixShader')
        links.new(edge.outputs[0],weight.inputs['Value'])
        links.new(weight.outputs[0],mix.inputs[0])
        links.new(pane.outputs[0],mix.inputs[1])
        links.new(bs.outputs[0],mix.inputs[2])
        links.new(mix.outputs[0],nodes.get('Material Output').inputs['Surface'])
    elif code in ('334651','92abb2'):
        bs.inputs['Roughness'].default_value=.38
        bs.inputs['Metallic'].default_value=.68
    elif code in ('ffedbf','ff2918'):
        bs.inputs['Emission Color'].default_value=bs.inputs['Base Color'].default_value
        bs.inputs['Emission Strength'].default_value=2.8 if code=='ff2918' else 1.65
    return mat


def platform_detail(path,origin,limit=340.):
    # The C++ export holds both the physical parts and sign locations.
    # This still samples a stopped service. It is not a running HUD.
    batches(np.loadtxt(path),origin,limit)
    texts=[]
    for line in path.read_text(encoding='utf8').splitlines():
        if not line.startswith('#label\t'):continue
        _,x,y,z,heading,grade,side,size,width,rgb,caption=line.split('\t')
        offset=(np.array([x,y,z],float)-origin)*BASIS
        if np.dot(offset,offset)>limit**2:continue
        yaw=math.radians(float(heading))
        slope=math.radians(float(grade))
        face=int(side)
        curve=bpy.data.curves.new(caption,'FONT')
        curve.body=caption
        curve.size=float(size)*.0126
        curve.align_x='CENTER'
        curve.align_y='CENTER'
        curve.materials.append(paint(f'{int(rgb):06x}'))
        word=bpy.data.objects.new('Information / '+caption,curve)
        bpy.context.collection.objects.link(word)
        word.location=offset
        if face:
            word.rotation_euler=(math.pi/2.,-face*slope,-yaw+(math.pi if face<0 else 0.))
        else:
            word.rotation_euler=(0.,-slope,-yaw)
        texts.append((word,float(width)*.01))
    if not texts:raise ValueError('Station export outside the selected platform')
    bpy.context.view_layer.update()
    for word,width in texts:
        extent=max(v[0] for v in word.bound_box)-min(v[0] for v in word.bound_box)
        if extent>width:word.scale.x=width/extent
    print('Platform labels',len(texts),flush=True)


def batches(rows,zero,limit=300.):
    groups=defaultdict(list)
    for part,style,x,y,z,l,w,h,yaw,pitch,roll in rows:
        origin=(np.array([x,y,z])-zero)*BASIS
        if np.dot(origin,origin)>limit**2: continue
        rotation=Euler(tuple(math.radians(u) for u in (roll,-pitch,-yaw))).to_matrix()
        coords=(CORNERS*[l,w,h])@np.array(rotation).T+origin
        groups[int(part),int(style)].append(coords)
    objects=defaultdict(list)
    for (part,style),rows in groups.items():
        label=f"{'Station' if part<0 else 'Train'} / {part} / {style}"
        mesh=bpy.data.meshes.new(label)
        faces=(FACES+np.arange(len(rows))[:,None,None]*8).reshape(-1,4)
        mesh.from_pydata(np.array(rows).reshape(-1,3).tolist(),[],faces.tolist())
        mesh.update()
        obj=bpy.data.objects.new(label,mesh)
        bpy.context.collection.objects.link(obj)
        mesh.materials.append(station_material(style) if part==-2 else paint((CIVIL if part<0 else TRAIN)[style]))
        objects[part].append(obj)
    return objects


def terrain(png,origin,stride):
    dem=terrain_view.heightmap(png)
    terrain_view.CENTRE=(2624080.+origin[0]/100.,1094420.-origin[1]/100.,0.)
    middle=((origin[:2]+1008000.)/500.).astype(int)
    a,b=map(int,middle//stride*stride)
    n=stride*max(10,int(88/stride))
    # Dense station patch with stitched perimeter, coarser landscape beyond.
    for axis,c,lo,hi in ((0,b,a-n,a+n),(1,a,b-n,b+n)):
        for i in (c-n,c+n):
            index=(i,slice(lo,hi+1)) if axis==0 else (slice(lo,hi+1),i)
            values=dem[index]
            values[:]=np.interp(np.arange(len(values)),np.arange(0,len(values),stride),values[::stride])
    for region,spacing in [((a-n,b-n,a+n,b+n),1),((0,0,4032,b-n),stride),
                           ((0,b+n,4032,4032),stride),((0,b-n,a-n,b+n),stride),
                           ((a+n,b-n,4032,b+n),stride)]:
        ob=terrain_view.mesh_from_dem(dem,spacing,region)
        ob.scale=(1000,1000,1000)
        ob.location.z=-(2800.+origin[2]/100.)
        for node in ob.data.materials[0].node_tree.nodes:
            if node.type=='TEX_NOISE':node.inputs['Scale'].default_value/=1000.
            if node.type=='BUMP':node.inputs['Distance'].default_value=.26


def forest(path,initial,setting=None,cam=None):
    """Instance the actual native C++ bough triangles around the sampled train."""
    import json
    source=Path(__file__).resolve().parent/'Data'/'rail_stand.json'
    rows=np.asarray(json.loads(source.read_bytes())['trees'],float)
    table=np.loadtxt(path)
    mask=np.sum((rows[:,:2]-initial[6:8])**2,axis=1)<33500.**2
    if setting is not None:
        with np.load(setting,allow_pickle=False) as data:
            stand=data['trees'] if 'trees' in data else []
        if len(stand):
            rows=stand.astype(float)
            # Keep the horizon, nearby shadows and a guard band around the
            # view. Use the original train-facing geometry at close range.
            bearing=np.asarray(cam.rotation_euler.to_matrix()@Vector((0.,0.,-1.)))
            delta=(rows[:,:3]-initial[6:9])*BASIS-np.array(cam.location)
            distance=np.linalg.norm(delta,axis=1)
            margin=math.atan(math.hypot(18.,12.)/cam.data.lens)+.16
            mask=((delta@bearing>distance*math.cos(margin)-75.)&(distance<2950.))|(distance<100.)
    prototypes=[]
    for i in range(12):
        m=bpy.data.meshes.new('R48 / forest '+str(i))
        faces=table[table[:,0]==i]
        coords=faces[:,2:].reshape(-1,3)*BASIS
        m.from_pydata(coords.tolist(),[],np.arange(len(coords)).reshape(-1,3).tolist())
        tones,indices=np.unique(faces[:,1].astype(int),return_inverse=True)
        for colour in tones:m.materials.append(paint(f'{colour:06x}'))
        m.polygons.foreach_set('material_index',indices.astype(np.int32))
        m.update()
        prototypes.append(m)
    collection=bpy.data.collections.new('R48 / woodland')
    bpy.context.scene.collection.children.link(collection)
    print('woodland in view radius',mask.sum(),flush=True)
    for x,y,z,h,radius,yaw,kind in rows[mask]:
        tree=bpy.data.objects.new('R48 / tree',prototypes[int(kind)])
        tree.location=(np.array([x,y,z])-initial[6:9])*BASIS
        tree.scale=(radius*.01,radius*.01,h*.001)
        tree.rotation_euler.z=-math.radians(yaw*.01)
        collection.objects.link(tree)
        if np.dot(tree.location,tree.location)<82.**2:
            twig=bpy.data.objects.new('R48 / sprays',prototypes[int(kind)+6])
            twig.location=tree.location
            twig.scale=tree.scale
            twig.rotation_euler=tree.rotation_euler
            twig.visible_shadow=False
            collection.objects.link(twig)


def model(table):
    frames=[polaris.empty('R48 pose '+str(i)) for i in range(3)]
    if table:
        packed=batches(np.loadtxt(table),np.zeros(3))
        moving=[]
        for part,objects in packed.items():
            for obj in objects:
                obj.parent=frames[2 if part==6 else 1 if part in (1,4,5) else 0]
                if part in (2,3,4,5):
                    obj['slide_m']=-.9 if part%2==0 else .9
                    obj['side_y']=-1
                    moving.append(obj)
        return frames,moving
    for obj in frames:bpy.data.objects.remove(obj,do_unlink=True)
    _,frames,objects=polaris.make()
    return frames,objects


def set_pose(rig,row,initial):
    frames,parts=rig
    for axis,i in enumerate((9,11,13)):
        frames[axis].location=(row[6:9]-initial[6:9])*BASIS
        frames[axis].rotation_euler=(0.,-math.radians(row[i+1]),-math.radians(row[i]))
    for obj in parts:
        radius=obj.get('rolling_radius_m',obj.get('pitch_radius_m',0))
        if radius:
            obj.rotation_euler.y=(row[1]-initial[1])*.01/radius
        if 'slide_m' in obj and obj['side_y']==-1:
            obj.location.x=row[3]*obj['slide_m']


def camera(scene,where,aim,lens):
    bpy.ops.object.camera_add(location=where)
    cam=scene.camera=bpy.context.object
    cam.rotation_euler=(Vector(aim)-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=lens
    cam.data.clip_start=.045
    cam.data.clip_end=48000.
    return cam


def passenger(scene,cam,row,initial,side,turn,look,zoom,coach='A',occupied=False):
    """Place a physical camera on the same ray as the C++ rider's eye.

    UE yaw runs towards south, local Y is flipped in this Blender scene.
    Preserve the coach roll about the sight line when climbing a steep rack.
    """
    if abs(turn)>32 or not -13<=look<=19 or not 0<=zoom<=1:
        raise ValueError('Use the in-car camera limits in RailCamera.h')
    # Match EBMRailPlatforms::PassengerCar::frame at the selected car's
    # own articulation angle. Turning the camera also reverses the grade.
    heading,grade=(row[11]+180.,-row[12]) if coach=='B' else (row[9],row[10])
    body=Euler((0.,-math.radians(grade),-math.radians(heading))).to_quaternion()
    pitch=88. if side else 86.
    offset=.92 if occupied and side>0 else .57
    eye=(8.05,-side*offset,2.02) if side else (5.45,0.,2.17)
    fov=87.-55.*zoom if side else 78.-36.*zoom
    local=Euler((math.radians(pitch+look),0.,-math.radians(90.+side*88.+turn))).to_quaternion()
    cam.location=Vector((row[6:9]-initial[6:9])*BASIS)+body@Vector(eye)
    cam.rotation_mode='QUATERNION'
    cam.rotation_quaternion=body@local
    cam.data.sensor_fit='HORIZONTAL'
    cam.data.sensor_width=36.
    cam.data.lens=18./math.tan(math.radians(fov/2.))
    scene.render.resolution_y=round(scene.render.resolution_x*900/1440)


def terminus_cab(scene,cam,row,way,zoom):
    """Neutral end-to-end sightline using R48Cab::eye, pitch and the coach frame."""
    if not 0.<=zoom<=1.:
        raise ValueError('Use a cab zoom from 0 to 1')
    i=9 if way==1 else 11
    body=Euler((0.,-math.radians(row[i+1]),-math.radians(row[i]))).to_quaternion()
    # Mirror UE's local Y. The train and camera have the same origin.
    cam.location=body@Vector((15.63*way,.36*way,2.38))
    # A laminated screen and thermal film each have two physical faces.
    # Use a thin transparent layer per face to approximate the prepared
    # Unreal glazing. Leave the model, frames, seals and wipers intact.
    for name in ('P.cab.Laminated screen','P.cab.Thermal film'):
        mat=bpy.data.materials[name]
        nodes=mat.node_tree.nodes
        links=mat.node_tree.links
        transparent=nodes.new('ShaderNodeBsdfTransparent')
        transparent.inputs['Color'].default_value=(.960,.977,.984,1.)
        mix=nodes.new('ShaderNodeMixShader')
        mix.inputs[0].default_value=.028
        links.new(transparent.outputs[0],mix.inputs[1])
        links.new(nodes['Principled BSDF'].outputs[0],mix.inputs[2])
        links.new(mix.outputs[0],nodes['Material Output'].inputs['Surface'])
    cam.rotation_mode='QUATERNION'
    cam.rotation_quaternion=body@Euler((math.radians(85.),0.,-way*math.pi/2.)).to_quaternion()
    cam.data.sensor_fit='HORIZONTAL'
    cam.data.sensor_width=36.
    cam.data.lens=18./math.tan(math.radians((78.-36.*zoom)/2.))
    scene.render.resolution_y=round(scene.render.resolution_x*900/1440)


def aim_at_matterhorn(scene,cam,initial):
    """The temporary horizon-level follow in RailVista.h, on the same pane."""
    target=Vector((np.array((-703000.,274500.,167706.))-initial[6:9])*BASIS)
    offset=target-cam.location
    pitch=math.atan2(offset.z,math.hypot(offset.x,offset.y))-math.radians(4.)
    yaw=math.atan2(offset.y,offset.x)-math.pi/2.
    cam.rotation_quaternion=Euler((math.pi/2.+pitch,0.,yaw)).to_quaternion()
    cam.data.lens=18./math.tan(math.radians(22.))
    # Approximate the clear PBR trial panes for an optical review. The
    # exported shell and all other views retain the authored roughness.
    for name in ('P.shell.Glass','P.shell.Slider'):
        glass=bpy.data.materials[name]
        glass.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.006
    scene.render.resolution_y=round(scene.render.resolution_x*900/1440)


def boards(rig,initial,runtime,information=None,station_kit=False):
    def label(body,colour,size,position,attitude,parent):
        curve=bpy.data.curves.new(body,'FONT')
        curve.body=body
        curve.align_x='CENTER'
        curve.align_y='CENTER'
        curve.size=size
        curve.extrude=.0003
        curve.materials.append(paint(colour))
        obj=bpy.data.objects.new(body,curve)
        bpy.context.collection.objects.link(obj)
        obj.parent=parent
        obj.location=position
        obj.rotation_euler=attitude
        return obj
    frames=rig[0]
    for side in (1.,-1.):
        end=16.828 if runtime else 16.803
        terminal='ZERMATT GGB' if station_kit and initial[4]==5 else 'GORNERGRAT'
        label('R48  '+terminal,'ffdf94',.124,(side*end,0.,3.226),
              (math.pi/2.,0.,side*math.pi/2.),frames[0 if side>0 else 1])
    if information:
        panels,stop_name,status=information
        for i,parent in enumerate(frames[:2]):
            sign=1. if not i else -1.
            for x,y,z,length,width,height,colour in panels:
                mesh=bpy.data.meshes.new('Cab lining')
                mesh.from_pydata((CORNERS*[length,width,height]).tolist(),[],FACES)
                mesh.materials.append(paint(f'{int(colour):06x}'))
                fixture=bpy.data.objects.new('Cab partition fitting',mesh)
                bpy.context.collection.objects.link(fixture)
                fixture.parent=parent
                fixture.location=Vector((x*sign,-y*sign,z))*.01
            for text,scale,z,code in ((stop_name,.185,2.45,'fffbe6'),(status,.101,2.69,'ffc555')):
                obj=label(text,code,scale,(14.61*sign,0.,z),
                          (math.pi/2.,0.,-sign*math.pi/2.),parent)
                bs=obj.data.materials[0].node_tree.nodes.get('Principled BSDF')
                bs.inputs['Emission Color'].default_value=bs.inputs['Base Color'].default_value
                bs.inputs['Emission Strength'].default_value=2.1
    # The stand-alone actor uses separate text labels on the same boards.
    stop=polaris.empty('Station / platform datum')
    pitch=math.radians(initial[14])
    stop.rotation_euler=(0.,-pitch,-math.radians(initial[13]))
    for side in (() if station_kit else (1.,-1.)):
        x=(side*16.9+2.63*math.cos(pitch)*math.sin(pitch))/math.cos(pitch)
        label('Rotenboden','fbfaf0',.325,(x,-5.99,2.63*math.cos(pitch)),
              (math.pi/2.,0.,math.pi),stop)
    if not runtime:
        # The original clip used vestibule lights only. The new preview
        # distributes local fill at the same four bays as the cabin trial.
        # Blender energy is for composition, not a conversion from UE candela.
        for side in (-1.,1.):
            for x in ((1.65,4.85,8.50,12.40) if information else (4.85,)):
                lamp=bpy.data.lights.new('Aisle strip','AREA')
                lamp.shape='RECTANGLE'
                lamp.size=1.24
                lamp.size_y=.35
                lamp.energy=(46. if x==4.85 else 39.) if information else 44.
                lamp.color=(1.,.89,.78)
                light=bpy.data.objects.new('Aisle light',lamp)
                bpy.context.collection.objects.link(light)
                light.parent=frames[0 if side>0 else 1]
                light.location=(side*x,0.,2.99 if information else 3.03)


def direct(row,initial):
    """Three camera moves over one real-time 24 Hz service export.

    Only the cameras are directed here. Both halves, the door strokes,
    wheel motion and the centre pivot use the actual service state.
    """
    t=row[0]
    shift=Vector((row[6:9]-initial[6:9])*BASIS)
    if t<4.25:
        return Vector((.12+.22*t,-5.82-.17*t,2.87)),Vector((3.45,-3.77,2.54)),23.5
    if t<11.:
        u=(t-4.25)/6.75
        return (Vector((26.4+2*u,-4.+4.1*u,3.27+1.65*u))+shift*.88,
                Vector((8.,-4.45,2.88+.46*u))+shift,30.5)
    u=min(1.,(t-11.)/7.)
    return (Vector((10.+4.*u,28.+3.5*u,13.5+4.1*u))+shift*.84,
            Vector((.4,-.6,2.62))+shift,24.5)


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('replay',type=Path)
    cli.add_argument('height',type=Path)
    cli.add_argument('output',type=Path)
    cli.add_argument('--sequence',default='departure')
    cli.add_argument('--frame',type=int,default=99)
    cli.add_argument('--stride',type=int,choices=(3,4,6,7,8,12,14,16,21,24),default=8)
    cli.add_argument('--width',type=int,default=1440)
    cli.add_argument('--samples',type=int,default=8)
    cli.add_argument('--information',action='store_true',help='Read panels and passenger service display TSV for a still')
    cli.add_argument('--runtime',action='store_true')
    cli.add_argument('--hotel-pins',action='store_true',help='Show the two geographic references on the quarter study')
    cli.add_argument('--dusk',action='store_true',help='Concept lighting for the separate valley study')
    cli.add_argument('--paths',type=Path,help='Optional valley paths from the ODbL context')
    cli.add_argument('--setting',type=Path,help='Optional separate Swiss station study archive')
    cli.add_argument('--track-ends',action='store_true',help='Draw the terminus equipment from termini.tsv')
    cli.add_argument('--station-kit',action='store_true',help='Draw the static station.tsv arrival view')
    cli.add_argument('--station',type=int,choices=range(6),help='Choose 0–5 in --station-kit, default 4 (Rotenboden)')
    cli.add_argument('--surface',type=Path,help='Use fitted R48Ground.r48 triangles and C++ shades.rgb')
    cli.add_argument('--woodland',action='store_true',help='Render the isolated forest trial from spruces.tsv')
    cli.add_argument('--takes',help='Render 24 fps Rotenboden take frames, start:stop:step. End exclusive.')
    cli.add_argument('--camera',choices=('arrival','station','door','car','side','window','opposite','aisle','bend','ridge','viaduct','crossing','landing','platform','square','village','south','quarter','buffer','terminus','endview','endcab'),default='arrival')
    cli.add_argument('--follow',action='store_true',help='Track the real summit from the selected side pane')
    cli.add_argument('--coach',choices=('A','B'),default='A',help='Select the physical car for a passenger view')
    cli.add_argument('--occupied-eye',action='store_true',help='Use the fitted trial window offset without any character')
    cli.add_argument('--turn',type=float,default=0.)
    cli.add_argument('--look',type=float,default=0.)
    cli.add_argument('--zoom',type=float,default=0.)
    args=cli.parse_args(sys.argv[sys.argv.index('--')+1:])
    if args.camera in ('buffer','terminus','endview','endcab') and not args.track_ends:
        raise ValueError('Use --track-ends for end-of-track views')
    if args.camera=='endcab' and (args.turn or args.look or args.runtime):
        raise ValueError('Use the neutral POLARIS end cab without manual rotation')
    if args.track_ends and (not args.station_kit or args.station not in (0,5)):
        raise ValueError('Choose --station-kit with station 0 or 5 for the buffers')
    if args.hotel_pins and args.camera!='quarter':
        raise ValueError('The two reference pins require the quarter camera')
    if (args.dusk or args.paths) and not args.setting:
        raise ValueError('Use the path study with --setting')
    if args.setting and (not args.surface or args.takes):
        raise ValueError('Use the station setting with one frame of the fitted ground')
    sites={'square':0,'village':0,'south':1,'quarter':1}
    if args.camera in sites and (not args.setting or args.station!=sites[args.camera]):
        raise ValueError('Choose the corresponding station and --setting for an overlook')
    if args.coach=='B' and args.camera not in ('window','opposite','aisle'):
        raise ValueError('Select a passenger camera for coach B')
    if args.occupied_eye and args.camera!='window':
        raise ValueError('Only the near window moves to clear the passenger')
    if args.follow and (args.runtime or args.camera!=('opposite' if args.coach=='B' else 'window')
                        or not args.surface or args.turn or args.look or args.zoom):
        raise ValueError('Use an unadjusted platform-side artist window with the fitted surface')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    terrain_view.environment(scene,args.width,args.samples)
    scene.cycles.max_bounces=5
    scene.cycles.transmission_bounces=4
    scene.render.resolution_y=round(args.width*.59)
    sun=next(o for o in scene.objects if o.type=='LIGHT')
    sun.rotation_euler=Vector((-.79,-.23,-.64)).to_track_quat('-Z','Y').to_euler()
    sun.data.energy=5.3
    sun.data.angle=.035
    if args.station_kit:
        if args.takes or args.frame or args.information or args.sequence!='departure':
            raise ValueError('Use --frame 0 for the first stop with open doors, without a separate replay')
        path=args.replay/'station.tsv'
        poses=np.array([row.split('\t')[1:] for row in path.read_text(encoding='utf8').splitlines()
                        if row.startswith('#pose\t')],float)
        if (poses.shape!=(6,15) or not np.isfinite(poses).all() or
                not np.array_equal(poses[:,4],np.arange(6)) or np.any(poses[:,2]!=0.) or np.any(poses[:,3]!=1.)):
            raise ValueError('Rebuild all six stopped poses with replay stations')
        track=poses[[4 if args.station is None else args.station]]
    elif args.station is not None:
        raise ValueError('--station requires --station-kit')
    else:
        track=np.loadtxt(args.replay/(args.sequence+'.tsv'))
    if args.takes and args.woodland:raise ValueError('Use a single sampled view of the forest')
    initial=track[0] if args.sequence=='departure' else track[args.frame]
    rig=model(args.replay/'coach.tsv' if args.runtime else None)
    info=None
    if args.information:
        if args.takes or args.sequence!='departure':
            raise ValueError('Information display is sampled for a single departure frame')
        source=(args.replay/(args.sequence+'-boards.tsv')).read_text().splitlines()
        index,station,seconds,code,name=source[args.frame].split('\t')
        if int(index)!=args.frame or len(source)!=len(track):
            raise ValueError('Re-export passenger displays and train frames at identical times')
        title=('OPEN','CLOSING','NEXT','OPENING','HOLDING')[int(code)]
        remaining=int(seconds)
        caption=f'R48  /  {title}'
        if int(code)!=4:caption+=f'   {remaining//60:02d}:{remaining%60:02d}'
        info=np.loadtxt(args.replay/'panels.tsv'),name,caption
    if args.sequence=='departure': boards(rig,initial,args.runtime,info,args.station_kit)
    set_pose(rig,track[args.frame],initial)
    parts=np.loadtxt(args.replay/'civil.tsv')
    if args.station_kit:
        glass=(parts[:,1]==10)&(parts[:,7]>60.)
        if np.sum(glass)!=20:raise ValueError('Expected all twenty intact shelter panes')
        parts[glass,0]=-2
        parts[glass,1]=0xa2c4d2
        platform_detail(args.replay/'station.tsv',initial[6:9])
    if args.track_ends:
        fittings=np.loadtxt(args.replay/'termini.tsv')
        if (fittings.shape!=(107,11) or not np.isfinite(fittings).all() or
                np.count_nonzero(fittings[:,1]==0xff2918)!=4 or
                np.count_nonzero(np.linalg.norm(fittings[:,2:5]-initial[6:9],axis=1)<3500.)!=(54 if args.station else 53)):
            raise ValueError('Rebuild both complete track ends with replay termini')
        batches(fittings,initial[6:9],340.)
    batches(parts,initial[6:9],2050. if args.setting else 340.)
    if args.surface:
        import trial_view
        trial_view.install(args.surface,args.replay/'shades.rgb',initial[6:9],scene)
    else:
        terrain(args.height,initial[6:9],args.stride)
    angle=math.radians(track[args.frame,13])
    slope=math.radians(track[args.frame,14])
    def relative(x,y,z):
        return (x*math.cos(angle)+y*math.sin(angle),y*math.cos(angle)-x*math.sin(angle),z+x*math.tan(slope))
    sense=1. if args.station==5 else -1.
    settings={
        'buffer':(relative(24.*sense,-3.9,1.75),relative(29.*sense,0.,1.25),34.),
        'terminus':(relative(36.*sense,-4.7,2.75),relative(22.*sense,0.,1.92),33.),
        'endview':(relative(24.*sense,-12.,4.95),relative(22.*sense,-.15,1.6),23.),
        'square':((32.,42.,36.),(-3.,-5.,5.),29.),
        'village':((248.,172.,124.),(-495.,-578.,40.),23.),
        'south':((31.,-12.,22.),(-34.,19.,6.),30.),
        'quarter':((-400.,336.,-47.),(-404.,204.,-105.),36.),
        'landing':(relative(12.3,-21.6,1.06),relative(8.6,-4.3,1.91),30.),
        'platform':(relative(11.5,-3.59,2.22),relative(.9,-4.11,2.15),24.),
        'viaduct':(relative(5.,-15.,2.4),relative(2.,0.,1.83),18.),
        'crossing':(relative(29.,11.,4.25),relative(9.,0.,1.98),32.),
        'bend':(relative(28.,-13.,5.4),relative(6.,0.,2.5),34.),
        'ridge':(relative(17.,24.,11.4),relative(1.,-.7,2.6),31.),
        'arrival':((26.4,-4.,3.2),(8.,-4.45,2.95),34.),
        'station':((30.,-1.4,9.4),(5.7,-3.3,2.33),33.),
        'door':((1.7,-8.95,2.20),(5.,-3.,2.3),30.),
        'car':((7.60,-3.36,3.02),(8.6,-2.62,2.98),21.),
        'side':((14.,21.,6.),(2.,.1,2.55),28.)}
    if args.camera=='endcab':
        cam=camera(scene,*settings['car'])
        terminus_cab(scene,cam,initial,sense,args.zoom)
    elif args.camera in ('window','opposite','aisle'):
        if args.takes:raise ValueError('Use a single time sample for a passenger view')
        cam=camera(scene,*settings['car'])
        passenger(scene,cam,track[args.frame],initial,{'window':1,'opposite':-1,'aisle':0}[args.camera],
                  args.turn,args.look,args.zoom,args.coach,args.occupied_eye)
        if args.follow:
            d=track[args.frame,1]
            if not (534000.<=d<=552000. or 664000.<=d<=689000.):
                raise ValueError('Choose a frame inside one of the two Matterhorn viewing intervals')
            aim_at_matterhorn(scene,cam,initial)
    else:
        cam=camera(scene,*settings[args.camera])
    if args.woodland:forest(args.replay/'spruces.tsv',initial,args.paths,cam)
    if args.setting:
        import valley_view
        valley_view.winter(scene)
        valley_view.install(args.setting,initial[6:9],cam.location,args.dusk)
        if args.paths:valley_view.routes(args.paths,initial[6:9])
        valley_view.air(scene,args.dusk)
        if args.hotel_pins:valley_view.hotel_pins(scene,cam,initial[6:9])
    args.output.parent.mkdir(parents=True,exist_ok=True)
    scene.render.image_settings.file_format='PNG'
    if args.takes:
        if args.sequence!='departure' or abs(track[1,0]-1/24.)>1.e-5 or track[0,4]!=4:
            raise ValueError('Export frames 4 5 24 32 for the Rotenboden departure')
        first,last,step=map(int,args.takes.split(':'))
        if first<0 or first>=last or last>len(track) or step<1:
            raise ValueError('Expected a nonempty range in the source data')
        out=args.output.resolve()
        out.mkdir(parents=True,exist_ok=True)
        scene.render.resolution_y=round(args.width*9/16)
        scene.render.use_persistent_data=True
        scene.cycles.max_bounces=4
        scene.render.fps=24
        for i in range(first,last,step):
            row=track[i]
            scene.view_settings.exposure=.14 if row[0]<4.25 else -.50
            where,aim,lens=direct(row,initial)
            cam.location=where
            cam.rotation_euler=(aim-where).to_track_quat('-Z','Y').to_euler()
            cam.data.lens=lens
            set_pose(rig,row,initial)
            bpy.context.view_layer.update()
            scene.render.filepath=str(out/f'{i:05d}.png')
            print('frame',i,'seconds',row[0],'metres',(row[1]-initial[1])*.01,
                  'speed km/h',row[2]*.036,'door opening',row[3],flush=True)
            bpy.ops.render.render(write_still=True)
        return
    scene.render.filepath=str(args.output.resolve())
    print('service',args.sequence,track[args.frame],'geometry',len(scene.objects),flush=True)
    bpy.ops.render.render(write_still=True)


if __name__=='__main__':main()
