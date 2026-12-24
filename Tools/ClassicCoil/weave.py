"""Retain the approved grids' paths, colour IDs and shape-key correspondence.
Author in centimetres so bone translations and FBX units match the UE skeleton.
"""
import bpy as b
import numpy as np
from pathlib import Path
from PIL import Image
from colorsys import hsv_to_rgb
from hashlib import sha256

SOURCE = Path(__file__).resolve().parents[3]/'HeroFour/private/choice-1.blend'
DIGEST = '73d1f9d83e7fc48db83eeabe92afc98f5c2196885f582e31ee6404c482a3ee3b'
PALETTES = {'Classic':(.008,.12,.608),'Candy':(.92,.79,.52),'Ocean':(.52,.46,.64),
            'Galaxy':(.87,.73,.55),'Sunset':(.015,.085,.83),'Forest':(.09,.28,.46)}
KEYS = ['Smile','Surprise','Purse','Close','Squash','Stretch']

def atlas():
    # Continuous edge shading and rubber grain. Packed alpha controls specular.
    y,x=np.mgrid[:256,:256]/255
    grain=np.random.default_rng(471).normal(0,.016,x.shape)
    roughness=np.full((1024,1024),255,dtype=np.uint8)
    normal=np.zeros((1024,1024,3),dtype=np.uint8)
    normal[:]=[128,128,255]
    dy,dx=np.gradient(grain)
    for i,r in enumerate([.39]*9+[.29,.33,.46,1.,.6]):
        region=np.s_[(3-i//4)*256:(4-i//4)*256,(i%4)*256:(1+i%4)*256]
        roughness[region]=np.clip((r+(grain if i<12 else 0))*255,0,255)
        if i<12:
            slope=np.stack((-2*dx,-2*dy,np.ones_like(x)),axis=-1)
            normal[region]=np.rint(127.5*(1+slope/np.linalg.norm(slope,axis=2,keepdims=True)))
    Image.fromarray(roughness).save('T_Rubber_R.png')
    Image.fromarray(normal).save('T_Rubber_N.png')
    for name,hues in PALETTES.items():
        pixels=np.zeros((1024,1024,4),dtype=np.uint8)
        colors=[hsv_to_rgb((h+dh)%1,s,v) for h in hues
                for dh,s,v in [(0,.97,.94),(.018,.89,1),(-.009,.98,.72)]]
        colors.extend(np.array([[.83,.006,.016],[.54,.002,.008],[.12,.0009,.002],
                                [0,0,0],[.018,.012,.029]])**(1/2.2))
        for i,c in enumerate(colors):
            # UV origin at bottom left. Overscan each tile through its gutter.
            tile=pixels[(3-i//4)*256:(4-i//4)*256,(i%4)*256:(1+i%4)*256]
            v=(y-.1)/.8
            shade=1+grain-.105*np.cos(v*4*np.pi)**8 if i<9 else 1+grain*.35
            tile[:,:,:3]=np.clip(shade[:,:,None]*np.array(c)*255,0,255)
            tile[:,:,3]=(82 if i<9 else [104,96,48,0,20][i-9])
        Image.fromarray(pixels).save('T_'+name+'.png')

def read_choice():
    if sha256(SOURCE.read_bytes()).hexdigest()!=DIGEST:
        raise ValueError("Expected the approved, unmodified 01 mesh")
    with b.data.libraries.load(str(SOURCE)) as (src,dst):
        dst.objects=[n for n in src.objects if n.startswith(('Head ','Mouth ','Elastic weave '))]
    assert len(dst.objects)==3
    return {o.name.split()[0]:o for o in dst.objects}

def coords(v):
    a=np.empty(len(v)*3,dtype='f')
    v.foreach_get('co',a)
    return a.reshape(-1,3)*100

def islands(m):
    # Contiguous connected parametric surfaces in the approved generator.
    ed=np.empty(len(m.edges)*2,'i')
    m.edges.foreach_get('vertices',ed)
    lo,hi=np.sort(ed.reshape(-1,2),axis=1).T
    bounds=np.arange(len(m.vertices))
    np.maximum.at(bounds,lo,hi)
    ends=np.where(np.maximum.accumulate(bounds)==np.arange(len(bounds)))[0]+1
    offset=face=0
    for j,end in enumerate(ends):
        p=m.polygons[face]
        width=p.vertices[1]-offset
        n=(end-offset)//width
        assert width in (12,24,80,128) and n*width==end-offset
        loop=bounds[offset]==end-width and n>2
        yield j,np.arange(offset,end).reshape(n,width),loop,p.material_index
        face+=(n-1+int(loop))*width
        offset=end
    assert face==len(m.polygons)

def samples(part,j,grid,loop,lod):
    n,w=grid.shape
    if w==128: return grid[:,::(1,2,4)[lod]]
    if w in (24,80): return grid[::1 if not lod else 2,::(2,4,8)[lod]]
    if part=='Mouth':
        return grid[::(1,2,4)[lod],::(1,2,3)[lod]]
    if lod==2 and ((n==88 and j%2) or (n==46 and j%3==1) or (n==44 and j%3==1)):
        return None
    steps={44:((18,11,7) if loop else (14,9,6)),46:(16,10,7),52:(18,12,8),
           88:(32,20,12),96:(46,26,16),135:(64,40,24)}[n][lod]
    rows=np.rint(np.linspace(0,n-int(not loop),steps,endpoint=not loop)).astype(int)
    cross=[0,1,5,6,7,11] if lod==0 else [1,5,7,11] if lod==1 else [0,4,8]
    return grid[rows][:,cross]

def expressions(part,m,sel,xyz):
    for name in KEYS[:3]:
        yield coords(m.shape_keys.key_blocks[name].data)[sel] if m.shape_keys else xyz
    x,y,z=xyz.T
    # Compress the aperture, retaining a rounded seal on the outer lip.
    dz=z-147.426
    face=np.clip((-y-6)/12,0,1) if part=='Head' else np.ones_like(y)
    face=face*face*(3-2*face) if part!='Elastic' else np.zeros_like(y)
    close=xyz.copy()
    close[:,2]+=face*(-.966*dz+.9*(x/14)**2)
    close[:,0]+=face*.044*x
    if part=='Mouth':
        # Keep the middle lip roll thick as the rims meet.
        roll=(sel>=2048+128*12)&(sel<2048+2*128*12)
        a=((sel-2048)%1536//12)*(2*np.pi/128)
        cross=((sel-2048)%12)*(np.pi/6)
        close[:,2]+=roll*np.sin(a)*(.81+1.28*np.sin(cross))
        close[:,1]-=roll*.6
    yield close
    for amount in (-.18,.145):
        p=xyz.copy()
        f=np.clip((z-120)/12,0,1) if part!='Elastic' else np.zeros_like(y)
        p[:,2]+=amount*(z-132)*f
        p[:,0]-=amount*.54*x*f
        p[:,1]-=amount*.54*(y+4.4)*f
        yield p

def create(objects,lod):
    vs=[]; fs=[]; uv=[]; blocks=[]; shapes=[[] for k in KEYS]
    base=0
    for part in ['Elastic','Head','Mouth']:
        m=objects[part].data
        source=coords(m.vertices)
        indices=[]
        for j,grid,loop,mi in islands(m):
            ids=samples(part,j,grid,loop,lod)
            if ids is None: continue
            a,d=ids.shape
            # Wrap seams have independent UVs, but share position and weights.
            u=np.arange(a+int(loop));v=np.arange(d+1)
            r,c=np.meshgrid(u,v,indexing='ij')
            ix=(r%a)*d+c%d+base
            tex=np.stack(((mi%4+.10+.80*r/u[-1])/4,(mi//4+.10+.80*c/d)/4),axis=-1)
            def faces(t):
                f=np.stack((t[:-1,:-1],t[1:,:-1],t[1:,1:],t[:-1,1:]),2)
                if grid.shape[1]==24: f=f[:,:,::-1]
                return f
            fs.append(faces(ix).reshape(-1,4))
            uv.append(faces(tex).reshape(-1,2))
            indices.append(ids.ravel())
            blocks.append((part,j,base,base+ids.size))
            base+=ids.size
        assert j=={'Elastic':420,'Head':78,'Mouth':10}[part],(part,j)
        sel=np.concatenate(indices)
        xyz=source[sel]
        vs.append(xyz)
        for stack,points in zip(shapes,expressions(part,m,sel,xyz)):
            stack.append(points)
    positions=np.vstack(vs)
    mesh=b.data.meshes.new('CoilSurface'+str(lod))
    mesh.from_pydata(positions.tolist(),[],np.vstack(fs).tolist())
    mesh.polygons.foreach_set('use_smooth',np.ones(len(mesh.polygons),dtype=bool))
    mesh.uv_layers.new(name='Rubber').data.foreach_set('uv',np.vstack(uv).astype('f').ravel())
    mesh.update()
    ob=b.data.objects.new('SK_Coil_LOD'+str(lod),mesh)
    b.context.scene.collection.objects.link(ob)
    ob.shape_key_add(name='Basis')
    for name,stack in zip(KEYS,shapes):
        key=ob.shape_key_add(name=name,from_mix=False)
        key.data.foreach_set('co',np.vstack(stack).astype('f').ravel())
    return ob,positions,blocks
