"""Optional railway setting in Blender. No game or map writes.

Shells from swissBUILDINGS3D by the Federal Office of Topography swisstopo.
The window and finish choices are art direction. They are not surveys.
"""
import bpy
import numpy as np


def material(index,hex_code):
    mat=bpy.data.materials.new('Valley / '+str(index))
    mat.use_nodes=True
    colour=tuple((int(hex_code[k:k+2],16)/255.)**2.2 for k in (0,2,4))+(1.,)
    mat.diffuse_color=colour
    nt=mat.node_tree
    bs=nt.nodes['Principled BSDF']
    bs.inputs['Base Color'].default_value=colour
    bs.inputs['Roughness'].default_value=.78
    if index in (14,15,16):
        bs.inputs['Roughness'].default_value=.18
        bs.inputs['Metallic'].default_value=.45
        if index==15:
            bs.inputs['Emission Color'].default_value=(1.,.50,.175,1.)
            bs.inputs['Emission Strength'].default_value=2.8
    if index<=12:
        where=nt.nodes.new('ShaderNodeTexCoord')
        grain=nt.nodes.new('ShaderNodeTexNoise')
        grain.inputs['Scale'].default_value=.78 if index==11 else 3.4
        grain.inputs['Detail'].default_value=4.
        nt.links.new(where.outputs['Object'],grain.inputs['Vector'])
        bump=nt.nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value=.42
        bump.inputs['Distance'].default_value=.052 if index==11 else .022
        nt.links.new(grain.outputs['Fac'],bump.inputs['Height'])
        nt.links.new(bump.outputs['Normal'],bs.inputs['Normal'])
        blend=nt.nodes.new('ShaderNodeMixRGB')
        blend.blend_type='MULTIPLY'
        blend.inputs[0].default_value=.12 if index==11 else .33
        blend.inputs[1].default_value=colour
        nt.links.new(grain.outputs['Fac'],blend.inputs[2])
        nt.links.new(blend.outputs[0],bs.inputs['Base Color'])
    return mat


def batch(name,coords,colours,palette):
    mesh=bpy.data.meshes.new(name)
    n,k,_=coords.shape
    mesh.vertices.add(n*k)
    mesh.vertices.foreach_set('co',coords.astype(np.float32).ravel())
    mesh.loops.add(n*k)
    mesh.loops.foreach_set('vertex_index',np.arange(n*k,dtype=np.int32))
    mesh.polygons.add(n)
    mesh.polygons.foreach_set('loop_start',np.arange(n,dtype=np.int32)*k)
    for mat in palette:
        mesh.materials.append(mat)
    mesh.polygons.foreach_set('material_index',np.asarray(colours,np.int32).ravel())
    mesh.update(calc_edges=True)
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    return obj


def frames(rows,origin,eye,palette,ledges,dusk):
    p=rows[:,:3]-origin
    n=np.column_stack((rows[:,3:5],np.zeros(len(p))))
    right=np.column_stack((-n[:,1],n[:,0],n[:,2]))
    up=np.array([0.,0.,1.])
    ident=rows[:,5].astype(np.int64)
    seed=(ident*71+rows[:,6].astype(np.int64)*1291+np.floor(rows[:,1]*1.61).astype(np.int64))%65521
    colour=np.where(seed%(3 if dusk else 15)==0,15,np.where(seed%7==3,16,14))
    shutter=np.where(ident%5==1,19,np.where(ident%5==3,18,17))
    distance=np.linalg.norm(p-eye,axis=1)
    facing=np.sum(n*(eye-p),axis=1)>-.5
    fine=(distance<168.)&facing
    middle=(distance<560.)&facing
    faces=[]
    indices=[]

    def panel(mask,x,y,z,w,h,c):
        if not np.any(mask):return
        pivot=p[mask]+x*right[mask]+y*n[mask]+z*up
        r=right[mask]*w*.5
        u=up*h*.5
        faces.append(np.stack([pivot-r-u,pivot+r-u,pivot+r+u,pivot-r+u],axis=1))
        indices.append(c[mask] if isinstance(c,np.ndarray) else np.full(len(pivot),c))
    panel(facing,0.,.038,0.,1.34,1.60,13)
    panel(middle,0.,.063,0.,1.12,1.36,colour)
    panel(fine,0.,.084,0.,.06,1.41,20)
    panel(fine,0.,.087,.24,1.16,.052,20)
    panel(fine,0.,.102,-.80,1.55,.089,11)
    for side in (-1.,1.):
        panel(fine & (ident%4!=0),side*.9,.052,0.,.398,1.55,shutter)
    # Across the valley the timber fascias set the scale. Near the rail
    # include the slab, rail returns, a snow lip and individual balusters.
    visible=ledges & (distance<720.) & facing
    close=visible & (distance<194.)
    panel(visible,0.,.99,-.93,2.12,.52,17)
    panel(visible,0.,1.004,-1.29,2.16,.17,10)
    panel(visible,0.,1.019,-.65,2.18,.078,11)

    def boards(use,dx,dy,dz,right_axis,top_axis,tint):
        if not np.any(use):return
        q=p[use]+dx*right[use]+dy*n[use]+dz*up
        u,v=right_axis[use]*.5,top_axis[use]*.5
        faces.append(np.stack([q-u-v,q+u-v,q+u+v,q-u+v],axis=1))
        indices.append(np.full(len(q),tint))
    vertical=np.broadcast_to(up,n.shape)
    boards(visible,0.,.49,-1.213,right*2.14,-n*1.04,11)
    boards(visible,0.,.49,-1.37,right*2.12,n*1.04,10)
    for side in (-1.,1.):
        boards(visible,side*1.06,.49,-.937,-n*side,vertical*.53,17)
        boards(visible,side*1.06,.49,-1.28,-n*side,vertical*.18,10)
        boards(close,side*1.06,.49,-.65,-n*side,vertical*.08,11)
        panel(close,side*.975,1.05,-1.,.099,.72,10)
    for j in range(11):
        panel(close,(j-5)*.171,1.041,-.935,.087,.488,20)
    panel(close,0.,1.062,-.732,2.15,.065,10)
    if faces:
        batch('Design study / illustrative windows',np.concatenate(faces),np.concatenate(indices),palette)


def install(path,zero,eye,dusk=False):
    origin=zero*np.array([.01,-.01,.01])
    with np.load(path,allow_pickle=False) as data:
        table=data['palette']
        palette=[material(i,str(c)) for i,c in enumerate(table)]
        batch('Swiss station study / buildings and roofs',data['tri']-origin,data['materials'],palette)
        frames(data['windows'],origin,np.asarray(eye),palette,data['ledges'],dusk)
        print('Station study',len(data['records']),'survey solids,',len(data['tri']),'triangles',flush=True)

def winter(scene):
    # Local design lighting for the review images. Keep the standard game
    # comparison shader intact when no concept setting was requested.
    nt=bpy.data.materials['Slope / snow, scree and forest'].node_tree
    bs=nt.nodes.get('Principled BSDF')
    previous=bs.inputs['Base Color'].links[0].from_socket
    geometry=nt.nodes.new('ShaderNodeNewGeometry')
    xyz=nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(geometry.outputs['Normal'],xyz.inputs[0])
    snow=nt.nodes.new('ShaderNodeMapRange')
    snow.inputs['From Min'].default_value=.57
    snow.inputs['From Max'].default_value=.97
    snow.inputs['To Max'].default_value=.94
    nt.links.new(xyz.outputs['Z'],snow.inputs['Value'])
    noise=nt.nodes.new('ShaderNodeTexNoise')
    noise.inputs['Scale'].default_value=.081
    noise.inputs['Detail'].default_value=6.
    nt.links.new(geometry.outputs['Position'],noise.inputs['Vector'])
    tone=nt.nodes.new('ShaderNodeMixRGB')
    tone.inputs[1].default_value=(.32,.43,.59,1.)
    tone.inputs[2].default_value=(.99,1.0,1.,1.)
    nt.links.new(noise.outputs['Fac'],tone.inputs[0])
    mix=nt.nodes.new('ShaderNodeMixRGB')
    nt.links.new(snow.outputs[0],mix.inputs[0])
    nt.links.new(previous,mix.inputs[1])
    nt.links.new(tone.outputs[0],mix.inputs[2])
    nt.links.new(mix.outputs[0],bs.inputs['Base Color'])
    scene.world.node_tree.nodes['Background'].inputs[1].default_value=.85
    scene.view_settings.exposure=-.91

def routes(path,zero):
    origin=zero*np.array([.01,-.01,.01])
    with np.load(path,allow_pickle=False) as data:
        palette=[material(i,str(c)) for i,c in enumerate(data['dyes'])]
        layers=data['layers']
        channels=np.repeat(layers[:,0].astype(int),layers[:,1].astype(int))
        pack=data['routes']-origin
        if layers.shape!=(7,4) or len(pack)!=len(channels):
            raise ValueError('Unexpected walking layer')
        # Colour and glints only. This is not a fluid simulation.
        water=palette[5].node_tree.nodes['Principled BSDF']
        water.inputs['Roughness'].default_value=.19
        water.inputs['Metallic'].default_value=.24
        batch('Valley / ways and Matter Vispa',pack,channels,palette)
        print('Village ways',len(pack),'triangles',flush=True)

def air(scene,dusk):
    # Apply a camera-only veil to the distant valley for scale. Keep the
    # vehicle and local window details visible without changing collisions.
    if dusk:
        from mathutils import Vector
        sun=next(o for o in scene.objects if o.type=='LIGHT')
        sun.rotation_euler=Vector((.98,.49,-.28)).to_track_quat('-Z','Y').to_euler()
        sun.data.color=(1.,.565,.318)
        sun.data.energy=5.7
        sun.data.angle=.045
        sky=scene.world.node_tree
        stops=next(n for n in sky.nodes if n.type=='VALTORGB').color_ramp.elements
        for s,c in zip(stops,[(2.1,1.13,.83,1.),(.475,.603,1.01,1.),(.055,.14,.42,1.)]):
            s.color=c
        sky.nodes['Background'].inputs[1].default_value=.74
        scene.view_settings.exposure=-.24
        lamps=bpy.data.materials.get('P.interior.lamp')
        if lamps:
            lamps.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value=12.
    for material in bpy.data.materials:
        nt=material.node_tree
        if nt is None or 'Material Output' not in nt.nodes:continue
        end=nt.nodes['Material Output'].inputs['Surface']
        if not end.is_linked:continue
        original=end.links[0].from_socket
        location=nt.nodes.new('ShaderNodeCameraData')
        strength=nt.nodes.new('ShaderNodeMapRange')
        strength.inputs['From Min'].default_value=96.
        strength.inputs['From Max'].default_value=6100.
        strength.inputs['To Max'].default_value=.30 if dusk else .235
        nt.links.new(location.outputs['View Distance'],strength.inputs['Value'])
        path=nt.nodes.new('ShaderNodeLightPath')
        op=nt.nodes.new('ShaderNodeMath')
        op.operation='MULTIPLY'
        nt.links.new(path.outputs['Is Camera Ray'],op.inputs[0])
        nt.links.new(strength.outputs[0],op.inputs[1])
        glow=nt.nodes.new('ShaderNodeEmission')
        glow.inputs['Color'].default_value=(.40,.40,.56,1.) if dusk else (.85,1.04,1.46,1.)
        mix=nt.nodes.new('ShaderNodeMixShader')
        nt.links.new(op.outputs[0],mix.inputs[0])
        nt.links.new(original,mix.inputs[1])
        nt.links.new(glow.outputs[0],mix.inputs[2])
        nt.links.new(mix.outputs[0],end)

def hotel_pins(scene,cam,zero):
    """Project the two survey references into a camera-space key."""
    import json
    from pathlib import Path
    from mathutils import Vector
    from bpy_extras.object_utils import world_to_camera_view

    ref=json.loads((Path(__file__).parent/'Data'/'findelbach.json').read_bytes())
    base=ref['origin_m']-np.array([2624080.,1094420.])
    ring=next(row for i,_,row in ref['ways'] if i==ref['named_way'])
    named=base+np.mean(ring[:-1],axis=0)
    origin=zero*np.array([.01,-.01,.01])
    bpy.context.view_layer.update()
    scale=cam.data.sensor_width/cam.data.lens/1000.
    height=1000.*scene.render.resolution_y/scene.render.resolution_x

    def ink(name,colour):
        mat=bpy.data.materials.new('Study legend / '+name)
        mat.use_nodes=True
        nt=mat.node_tree
        emit=nt.nodes.new('ShaderNodeEmission')
        emit.inputs['Color'].default_value=colour+(1.,)
        nt.links.new(emit.outputs[0],nt.nodes['Material Output'].inputs['Surface'])
        return mat
    dark=ink('Dark',(.023,.056,.08))
    white=ink('Paper',(4.,4.35,4.7))
    rose=ink('Pin',(2.8,.092,.12))
    gold=ink('Outline',(3.,1.2,.17))

    def put(obj,material):
        obj.parent=cam
        obj.visible_shadow=False
        obj.visible_diffuse=False
        obj.visible_glossy=False
        obj.visible_transmission=False
        obj.data.materials.append(material)
        bpy.context.collection.objects.link(obj)

    def xyz(x,y,d):
        return ((x-500.)*d*scale,(y-.5*height)*d*scale,-d)

    def polygon(points,material,depth):
        mesh=bpy.data.meshes.new('Locator')
        mesh.from_pydata([xyz(x,y,depth) for x,y in points],[],[list(range(len(points)))])
        mesh.update()
        put(bpy.data.objects.new('Location',mesh),material)

    def bar(x,y,width,hue,thick,z):
        polygon([(x,y),(x+width,y),(x+width,y+thick),(x,y+thick)],hue,z)

    def word(x,y,caption,size,hue,depth):
        face=bpy.data.curves.new(caption,'FONT')
        face.body=caption
        face.align_x='CENTER'
        face.align_y='CENTER'
        face.size=size*scale*depth
        label=bpy.data.objects.new(caption,face)
        put(label,hue)
        label.location=xyz(x,y,depth)

    def pin(xy,z,title,fill,square):
        q=Vector(np.asarray([*xy,z])-origin)
        pct=world_to_camera_view(scene,cam,q)
        x,y=pct.x*1000.,pct.y*height
        if not (113.<x<887. and 100.<y<height-115. and pct.z>0.):
            raise ValueError('Check location projection')
        print('Study label',title,x,y,flush=True)
        level=height-93.
        bar(x-2.,y,4.,dark,level-y,1.14)
        bar(x-1.,y,2.,white,level-y,1.13)
        bar(x-105.,level,210.,dark,38.,1.12)
        bar(x-105.,level,210.,fill,3.,1.11)
        word(x,level+20.,title,20.,white,1.10)
        for radius,colour,depth in [(11.,dark,1.09),(9.,white,1.08),(6.5,fill,1.07)]:
            if square:
                bar(x-radius,y-radius,2.*radius,colour,2.*radius,depth)
            else:
                polygon([(x+radius*np.cos(a),y+radius*np.sin(a)) for a in np.arange(48)*np.pi/24.],colour,depth)
    # Vertical intersections with the retained Swiss roof triangles.
    pin(named,-1124.476,'Named outline',gold,True)
    pin(base,-1132.892,'Hotel pin',rose,False)
    bar(0.,0.,1000.,dark,35.,1.08)
    word(500.,17.,'UNTERE TUFTRA   /   Reference locations only       © OpenStreetMap contributors   /   ©swisstopo',
         14.,white,1.07)
