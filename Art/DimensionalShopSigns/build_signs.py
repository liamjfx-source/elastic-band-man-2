"""Original EB2 dimensional signage. Blender 4.3+. Fonts are local OFL/DejaVu
inputs; no font binaries or third-party art are bundled. Coordinates metres,
X width, Z height, front -Y, rear mounting plane Y=0. No native placement.
"""
from pathlib import Path
import bpy, json, math, os, sys
from mathutils import Vector
root=Path(__file__).resolve().parent
output=root/'Ready'
output.mkdir(exist_ok=True)
catalog=json.loads((root/'catalog.json').read_text())
FONTS=Path(os.getenv('EBM_SIGN_FONT_ROOT','/usr/share/fonts/truetype'))
def lin(v): return v/12.92 if v<=0.04045 else ((v+0.055)/1.055)**2.4
def rgb(h):
    return tuple(lin(int(h[i:i+2],16)/255) for i in (1,3,5))+(1,)
def shader(name,h,metal=0,rough=.42,emit=0):
    m=bpy.data.materials.new(name); m.diffuse_color=rgb(h); m.use_nodes=True
    p=m.node_tree.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=rgb(h)
    p.inputs['Metallic'].default_value=metal;p.inputs['Roughness'].default_value=rough
    if emit:
        p.inputs['Emission Color'].default_value=rgb(h);p.inputs['Emission Strength'].default_value=emit
    return m
def addmat(o,m):o.data.materials.append(m);return o
def outline(w,h,shape):
    if shape=='rect':return [(-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2)]
    if shape=='corner':
        r=min(w,h)*.12
        return [(-w/2+r,-h/2),(w/2-r,-h/2),(w/2,-h/2+r),(w/2,h/2-r),(w/2-r,h/2),(-w/2+r,h/2),(-w/2,h/2-r),(-w/2,-h/2+r)]
    if shape=='arch':
        return [(-w/2,-h/2),(w/2,-h/2),(w/2,h*.20)]+[(w/2*math.cos(i*math.pi/20),h*.20+h*.30*math.sin(i*math.pi/20)) for i in range(20)]+[(-w/2,h*.20)]
    return [(-w*.38,-h*.42),(0,-h*.5),(w*.38,-h*.42),(w*.5,-h*.24),(w*.5,h*.28),(w*.35,h*.43),(0,h*.5),(-w*.35,h*.43),(-w*.5,h*.28),(-w*.5,-h*.24)]
def prism(name,points,y_back,depth,mat,bevel=.005):
    n=len(points)
    vs=[(x,y,z) for y in (y_back,y_back-depth) for x,z in points]
    fs=[tuple(reversed(range(n))),tuple(range(n,2*n))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
    mesh=bpy.data.meshes.new(name);mesh.from_pydata(vs,[],fs);mesh.update()
    o=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(o);addmat(o,mat)
    if bevel:
        m=o.modifiers.new('Soft manufactured edge','BEVEL');m.width=bevel;m.segments=2
        o.modifiers.new('Weighted normals','WEIGHTED_NORMAL')
    return o
def rect(name,x,z,w,h,y,depth,mat,bevel=.004):return prism(name,[(x-w/2,z-h/2),(x+w/2,z-h/2),(x+w/2,z+h/2),(x-w/2,z+h/2)],y,depth,mat,bevel)
def text(name,body,fn,x,z,maxw,maxh,mat,y=-.104,depth=.014):
    c=bpy.data.curves.new(name,'FONT');c.body=body;c.align_x='CENTER';c.align_y='CENTER'
    p=FONTS/('artifacts/'+fn if not fn.startswith('dejavu/') else fn)
    c.font=bpy.data.fonts.load(str(p),check_existing=True);c.size=1
    c.extrude=depth;c.bevel_depth=0;c.resolution_u=4 if depth>=0.01 else 2
    o=bpy.data.objects.new(name,c);bpy.context.collection.objects.link(o);o.rotation_euler.x=math.pi/2
    addmat(o,mat)
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    bpy.ops.object.convert(target='MESH');o=bpy.context.object
    bpy.context.view_layer.update()
    def bounds():
        a=[o.matrix_world@Vector(v) for v in o.bound_box]
        return ([min(v[i] for v in a) for i in range(3)],[max(v[i] for v in a) for i in range(3)])
    lo,hi=bounds()
    f=min(maxw/max(.001,hi[0]-lo[0]),maxh/max(.001,hi[2]-lo[2]))
    o.scale=(f,f,f)
    bpy.context.view_layer.update()
    lo,hi=bounds()
    o.location+=(Vector((x-(lo[0]+hi[0])/2,y-hi[1],z-(lo[2]+hi[2])/2)))
    bpy.context.view_layer.update()
    lo,hi=bounds()
    assert hi[0]-lo[0]<=maxw+.002 and hi[2]-lo[2]<=maxh+.002
    return o
def poly(name,pts,x,z,s,mat,y=-.105):
    return prism(name,[(x+a*s,z+b*s) for a,b in pts],y,.024,mat,.002)
def ellipse(name,x,z,rx,rz,mat):
    return prism(name,[(x+rx*math.cos(i*math.tau/32),z+rz*math.sin(i*math.tau/32)) for i in range(32)],-.105,.024,mat,.002)
def stroke(name,pts,x,z,s,mat,th=.035):
    c=bpy.data.curves.new(name,'CURVE');c.dimensions='3D';c.resolution_u=1;c.bevel_depth=th*s;c.bevel_resolution=3;c.fill_mode='FULL'
    sp=c.splines.new('POLY');sp.points.add(len(pts)-1)
    for p,(u,v) in zip(sp.points,pts):p.co=(x+s*u,-.125,z+s*v,1)
    o=bpy.data.objects.new(name,c);bpy.context.collection.objects.link(o);addmat(o,mat);return o
def icon(kind,x,z,s,fg,accent,bg):
    def P(a,b=fg):return poly('Icon',a,x,z,s,b)
    def S(a,b=fg,t=.034):return stroke('Icon stroke',a,x,z,s,b,t)
    def E(a,b,c,d,m=fg):return ellipse('Icon disc',x+a*s,z+b*s,c*s,d*s,m)
    if kind=='produce':
        E(-.11,0,.13,.16,accent);E(.055,0,.12,.15,accent);S([(-.02,.12),(.03,.27)],fg);P([(.02,.18),(.19,.28),(.16,.15)],fg)
    elif kind=='fuel':
        P([(-.19,-.24),(-.19,.26),(.09,.26),(.09,-.24)]);P([(-.14,.07),(-.14,.21),(.04,.21),(.04,.07)],bg);S([(.09,.12),(.22,.12),(.25,-.13),(.18,-.20),(.12,-.13)])
    elif kind=='wheat':
        S([(-.15,-.25),(.15,.28)],fg,.025)
        for i in range(4):
            u=-.13+i*.073;v=-.13+i*.108
            P([(u,v),(u-.12,v+.11),(u-.13,v+.025)])
            P([(u,v),(u+.15,v+.11),(u+.10,v-.025)])
    elif kind in ('cup','tea'):
        if kind=='tea': E(0,0,.30,.30,accent)
        S([(-.18,.02),(-.16,-.16),(.12,-.16),(.17,.02),(-.18,.02)],fg,.035)
        S([(.17,.0),(.29,.03),(.29,-.08),(.17,-.08)],fg,.026);S([(-.22,-.22),(.23,-.22)],fg,.022)
        S([(-.07,.09),(-.09,.16),(-.03,.24)],fg,.023);S([(.07,.09),(.04,.16),(.12,.25)],fg,.023)
    elif kind=='mountains':
        P([(-.31,-.17),(-.08,.24),(.03,.07),(.14,.23),(.32,-.17)])
        P([(-.08,.24),(-.15,.10),(-.08,.13),(-.02,.07)],bg)
        P([(.14,.23),(.07,.10),(.14,.14),(.20,.08)],bg)
    elif kind=='skis':
        S([(-.22,-.28),(.22,.27)],fg,.065);S([(.22,-.28),(-.22,.27)],accent,.065)
        S([(-.08,-.12),(.08,.12)],bg,.018);S([(.08,-.12),(-.08,.12)],bg,.018)
    elif kind=='pines':
        for a in [-.18,.18]:
            P([(a,-.27),(a+.10,-.27),(a+.06,-.08),(a+.18,-.08),(a+.08,.04),(a+.13,.04),(a-.01,.3),(a-.15,.04),(a-.1,.04),(a-.20,-.08),(a-.08,-.08)])
    elif kind=='lantern':
        P([(-.18,-.18),(-.23,.15),(0,.26),(.23,.15),(.18,-.18)],accent)
        P([(-.13,-.12),(-.17,.12),(0,.19),(.17,.12),(.13,-.12)],fg)
        S([(0,.21),(0,-.18)],bg,.02);S([(-.19,-.18),(.19,-.18)],fg,.028)
    elif kind=='golf':
        S([(0,-.15),(0,.28)],fg,.025);P([(0,.28),(.26,.19),(0,.10)]);S([(-.24,-.19),(-.14,-.23),(.15,-.23),(.25,-.19)],fg,.031)
    elif kind=='gamepad':
        E(-.13,0,.16,.13,accent);E(.13,0,.16,.13,accent);rect('Icon bridge',x,z,.25*s,.16*s,-.105,.023,accent)
        S([(-.20,0),(-.06,0)],bg,.025);S([(-.13,-.07),(-.13,.07)],bg,.025);E(.15,.04,.031,.031,bg);E(.22,-.035,.031,.031,bg)
def make_sign(d):
    bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
    w,h=d['width'],d['height'];s=d['shape'];ident=d['id'];metal=.45 if d['style'] in ('modern channel letters','brushed steel condensed','black steel and warm channel','retro neon marquee') else 0
    base=shader('Base_'+ident,d['bg'],metal,.44)
    trim=shader('Trim_'+ident,d['trim'],.62 if metal else .35,.36, .55 if d['id'] in ('old_terrace_services','rivercrest_arcade') else 0)
    face=shader('Letters_'+ident,d['face'],.24 if d['emission']<.3 else 0,.34,d['emission'])
    accent=shader('Icon_'+ident,'#D98D3D' if d['icon']=='produce' else d['trim'],.1,.40,.35 if d['emission']>.3 else 0)
    prism('Back plate',outline(w,h,s),0,.07,base,.009)
    prism('Edge reveal',outline(w*.982,h*.962,s),-.07,.012,trim,.005)
    prism('Face panel',outline(w*.952,h*.90,s),-.082,.016,base,.005)
    # Raised channels and recessed inner face are separate material slots.
    icx=-w*.36;iz=0;isc=min(h*.85,w*.16)
    icon(d['icon'],icx,iz,isc,face,accent,base)
    # Subtle contrast and individual mounting models; sign origin rear Y=0.
    cx=w*.075;span=w*.73
    upper=h*.18
    if len(d['text'])==1:
        text('Wordmark',d['text'][0],d['font'],cx,h*.065,span,h*.34,face)
        subz=-h*.27
    else:
        text('Wordmark upper',d['text'][0],d['font'],cx,upper,span,h*.225,face)
        text('Wordmark lower',d['text'][1],d['font'],cx,-h*.07,span,h*.225,face)
        subz=-h*.345
    text('Descriptor',d['sub'],'raleway/Raleway_700Bold.ttf',cx,subz,span*.90,h*.085,trim,depth=.006)
    if d['id'] in ('rivercrest_arcade','old_terrace_services'):
        rect('Lower luminous strip',0,-h*.45,w*.89,h*.03,-.10,.014,trim)
    if s=='rect':
        for xx in (-w*.46,w*.46):
            for zz in (-h*.42,h*.42):
                ellipse('Mount bolt',xx,zz,h*.019,h*.019,trim)
    # Bake modifiers and typography into one rigid mesh, all original geometry.
    for ob in list(bpy.context.scene.objects):
        if ob.type!='MESH':
            bpy.ops.object.select_all(action='DESELECT');ob.select_set(True);bpy.context.view_layer.objects.active=ob
            bpy.ops.object.convert(target='MESH')
    for ob in list(bpy.context.scene.objects):
        bpy.ops.object.select_all(action='DESELECT');ob.select_set(True);bpy.context.view_layer.objects.active=ob
        for mod in list(ob.modifiers):
            bpy.ops.object.modifier_apply(modifier=mod.name)
    objects=list(bpy.context.scene.objects);bpy.ops.object.select_all(action='SELECT');bpy.context.view_layer.objects.active=objects[0]
    bpy.ops.object.join();o=bpy.context.object;o.name='SM_Sign_'+ident
    bpy.context.scene.cursor.location=(0,0,0);bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
    bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
    o.data.calc_loop_triangles()
    bpy.ops.export_scene.gltf(filepath=str(output/(ident+'.glb')),export_format='GLB',use_selection=True,export_materials='EXPORT',export_extras=False)
    bpy.ops.export_scene.fbx(filepath=str(output/(ident+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,bake_anim=False,add_leaf_bones=False)
    print('SIGN_READY',ident,len(o.data.loop_triangles),list(o.dimensions),flush=True)
    return {'id':ident,'triangles':len(o.data.loop_triangles),'bounds_m':list(o.dimensions),'materials':[m.name for m in o.data.materials],'glb':ident+'.glb','fbx':ident+'.fbx','native_import':'PENDING'}
receipts=[]
bpy.context.scene.unit_settings.system='METRIC';bpy.context.scene.unit_settings.scale_length=1.0
for d in catalog: receipts.append(make_sign(d))
(output/'receipt.json').write_text(json.dumps(receipts,indent=2))
