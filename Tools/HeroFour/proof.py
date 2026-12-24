"""Render true lip shape-key and turn previews from the four saved mesh studies."""
from studio import *
import numpy as np,json,hashlib
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
out=Path('private')
frames=out/'linked';frames.mkdir(exist_ok=True)
models=[]
qa=[]
s.render.use_persistent_data=True
for num in range(1,5):
    f=out/f'choice-{num}.blend'
    with b.data.libraries.load(str(f.resolve())) as (src,dst):
        dst.objects=[x for x in src.objects if x.startswith(('Head','Mouth','Elastic'))]
    meshes=dst.objects
    assert len(meshes)==3
    for o in meshes:
        s.collection.objects.link(o)
        o.location.x=(num-2.5)*.615
        o.location.z=[0,-.021,.016,.031][num-1]
    mouth=next(o for o in meshes if o.name.startswith('Mouth'))
    keys=mouth.data.shape_keys.key_blocks
    moves={}
    for k in keys:
        co=np.empty(len(k.data)*3,dtype='f')
        k.data.foreach_get('co',co);co=co.reshape(-1,3)
        assert np.isfinite(co).all()
        if k.name=='Basis':
            basis=co
            depth=round(float(co[:,1].max()-co[:,1].min())*100,2)
        else:
            moves[k.name]=round(float(np.linalg.norm(co-basis,axis=1).max())*100,2)
    assert min(moves.values())>0 and depth>15
    qa.append(dict(choice=num,mesh_objects=len(meshes),triangles=sum(len(o.data.loop_triangles) for o in meshes),
        lip_to_back_cm=depth,max_displacement_cm=moves,
        skin=False,ue_test=False,sha256=hashlib.sha256(f.read_bytes()).hexdigest()))
    models.append((meshes,keys))
(out/'mesh-checks.json').write_text(json.dumps(qa,indent=2))
print(qa,flush=True)
n=24
for i in range(n):
    s.frame_set(i+1)
    for objects,keys in models:
        for o in objects:o.rotation_euler.z=.37*sin(2*pi*i/n)
        for name,peak in [('Smile',6),('Purse',12),('Surprise',18)]:
            if i==peak:assert keys[name].value>.99
    render(frames/f'{i:02d}.png',1280,320,2.46,1.475,0,1)
    if 'sample' in sys.argv and i==6:break
    if 'test' in sys.argv:break
if i==n-1:
    seq=[]
    for i in range(n):
        im=Image.open(frames/f'{i:02d}.png').convert('RGBA')
        plate=Image.new('RGB',(1280,380),'#1b293a')
        plate.paste(im,(0,0),im)
        d=ImageDraw.Draw(plate)
        for j,label in enumerate(['01  Classic Coil','02  Slipstream','03  Heavyweight','04  Loopback']):
            d.text((160+j*320,348),label,anchor='mm',font=ImageFont.truetype('C:/Windows/Fonts/segoeuib.ttf',20),fill='#ffdb6a')
        seq.append(plate)
    seq[0].save(out/'linked-lips.gif',save_all=True,append_images=seq[1:],loop=0,duration=135,disposal=2)
