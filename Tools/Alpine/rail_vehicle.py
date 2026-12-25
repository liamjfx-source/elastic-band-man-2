"""Bake the reviewed POLARIS source GLB into centred UE runtime sections.

This converter accepts only this project's closed, hash-locked GLB. It is
intentionally not a general GLTF importer. The published art master is read
only. Local wheel, door, bogie and collector pivots drive RailMotion.h.
"""
import argparse
from collections import defaultdict
import hashlib
import json
from pathlib import Path
import struct
import numpy as np

ROOT=Path(__file__).resolve().parents[2]
GLB=ROOT/'Art/Alpine/Train/POLARIS-3091.glb'
EXPECTED='e8e7c2e2ef677936ee18454a813bc56dd48688522fbc797600f25150d200838d'
HEADER=struct.Struct('<4s7I')
CHUNK=struct.Struct('<5I')
VERTEX=np.dtype([('point','<f4',3),('normal','<i2',3),('pad','<u2')])
GROUPS=27
WHEEL_HEIGHT=35.3077490736439
BOGIES=(1315.,-1315.,0.)
COLLECTORS=(1255.,275.,-1255.)
GLAZING={'P.cab.Laminated screen','P.cab.Thermal film','P.shell.Glass','P.shell.Slider'}


def read(path):
    data=Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest()!=EXPECTED:
        raise ValueError('Expected reviewed POLARIS-3091.glb. Retrieve the original Git LFS object.')
    if struct.unpack_from('<4sII',data)!=(b'glTF',2,len(data)):raise ValueError('GLB header')
    length,name=struct.unpack_from('<I4s',data,12)
    root=json.loads(data[20:20+length])
    size,kind=struct.unpack_from('<I4s',data,20+length)
    block=memoryview(data)[28+length:]
    if (name,kind,size)!=(b'JSON',b'BIN\0',len(block)):raise ValueError('GLB data blocks')
    if root.get('images') or len(root['meshes'])!=101:raise ValueError('Unexpected external asset')

    def load(index,vector):
        a=root['accessors'][index]
        v=root['bufferViews'][a['bufferView']]
        if 'byteStride' in v or v['buffer']!=0:raise ValueError('Unexpected vertex format')
        info=(a['componentType'],a['type'])
        if info!=((5126,'VEC3') if vector else (5123,'SCALAR')):raise ValueError(info)
        buf=block[v.get('byteOffset',0):][:v['byteLength']]
        count=a['count']*(3 if vector else 1)
        return np.frombuffer(buf,'<f4' if vector else '<u2',count,
                             offset=a.get('byteOffset',0)).reshape((-1,3))
    return root,load


def colour(material):
    rgba=material.get('pbrMetallicRoughness',{}).get('baseColorFactor',[1.,1.,1.,1.])
    def srgb(f):
        return max(0,min(255,round(255.*(12.92*f if f<=.0031308 else 1.055*f**(1/2.4)-.055))))
    r,g,b=map(srgb,rgba[:3])
    flag=1 if material['name'] in GLAZING else 2 if any(material.get('emissiveFactor',())) else 0
    return (r<<16)+(g<<8)+b,flag


def pivot(node,frame):
    name=node['name']
    extra=node.get('extras',{})
    zero=(0.,0.,0.)
    if extra.get('side_y')==-1:
        if frame not in (0,1) or abs(extra['slide_m'])!=.9:raise ValueError(name)
        return 2+2*frame+int(extra['slide_m']>0.),zero
    if name.startswith(('DriveA','DriveB','Jacobs')):
        i=('DriveA','DriveB','Jacobs').index(name.split(' ')[0])
        if 'Bolster' in name:return 7+i,(BOGIES[i],0.,0.)
        j=int(name[-1])-1
        axle=2*i+j
        host=10 if 'rolling_radius_m' in extra else 16
        if host==16 and ('pitch_radius_m' not in extra or axle==5):raise ValueError(name)
        return host+axle,(BOGIES[i]+(-90. if j==0 else 90.),0.,WHEEL_HEIGHT)
    if ' / Collector ' in name:
        j=int(name.split()[-2])-1
        side=int(name.endswith('starboard'))
        return 21+2*j+side,(COLLECTORS[j],42. if side else -42.,350.)
    return frame,zero


def fit(name,points,normals):
    """Raise the low fixture equipment only on the operational derivative."""
    z=points[:,2]
    if 'Automatic coupler' in name:
        z+=9.8
    elif 'Bearers and equipment' in name or name.endswith(' / Shoe'):
        top=80.4 if 'Bearers' in name else 78.
        bottom=10.2 if 'Bearers' in name else 19.7
        factor=(top-24.5)/(top-bottom)
        below=z<top
        z[below]=top+(z[below]-top)*factor
        normals[below,2]/=factor
    norms=np.linalg.norm(normals,axis=1)
    if np.min(norms)<.8 or not np.all(np.isfinite(points)):raise ValueError(name)
    normals/=norms[:,None]


def batches(source):
    root,load=read(source)
    groups=defaultdict(list)
    trained=0
    for parent in root['nodes']:
        frame={'01 | Uphill coach':0,'02 | Valley coach':1,'03 | Articulation':6}.get(parent['name'])
        if frame is None:continue
        for child in parent['children']:
            n=root['nodes'][child]
            trained+=1
            if any(k in n for k in ('rotation','matrix','scale')):raise ValueError(n['name'])
            host,base=pivot(n,frame)
            translation=np.array(n.get('translation',[0.,0.,0.]))
            for sub in root['meshes'][n['mesh']]['primitives']:
                # GLB X / Y / Z becomes Unreal X / Z / Y. This reflection
                # also turns CCW triangles into Unreal's clockwise order.
                xyz=(load(sub['attributes']['POSITION'],True)+translation)[:,[0,2,1]]*100.
                nrm=load(sub['attributes']['NORMAL'],True)[:,[0,2,1]].astype(float)
                idx=load(sub['indices'],False).astype('<u4')
                fit(n['name'],xyz,nrm)
                if host<7 and n['extras']['assembly'] in ('Cabs','Running gear'):
                    if np.min(xyz[:,2])<24.4:raise ValueError('Low body fixture '+n['name'])
                packed=np.zeros(len(xyz),VERTEX)
                packed['point']=xyz-np.array(base)
                packed['normal']=np.rint(nrm*32760)
                rgb,kind=colour(root['materials'][sub['material']])
                groups[(host,rgb,kind)].append((packed,idx))
    if trained!=101 or {key[0] for key in groups}!=set(range(GROUPS)):
        raise ValueError('Missing train articulation')
    for key in sorted(groups):
        verts=[];faces=[];count=0
        for v,idx in groups[key]:
            if np.max(idx)>=len(v):raise ValueError('Missing vertex')
            verts.append(v)
            faces.append(idx+count)
            count+=len(v)
        yield key,np.concatenate(verts),np.concatenate(faces)


def encode(source=GLB):
    sections=vertices=faces=glass=0
    counts=[0]*GROUPS
    data=bytearray()
    for key,v,f in batches(source):
        sections+=1
        vertices+=len(v)
        faces+=len(f)
        glass+=len(f) if key[2]==1 else 0
        counts[key[0]]+=len(f)
        data.extend(CHUNK.pack(*key,len(v),len(f)))
        data.extend(v.tobytes())
        data.extend(f.tobytes())
    if faces!=329224 or min(counts)<100 or not 50<glass<50000:raise ValueError('Stock count')
    raw=HEADER.pack(b'R48V',1,3091,GROUPS,sections,vertices,faces,glass)+data
    report=dict(schema=1,source='Art/Alpine/Train/'+GLB.name,source_sha256=EXPECTED,
                bytes=len(raw),sha256=hashlib.sha256(raw).hexdigest(),sections=sections,vertices=vertices,
                faces=faces,glazing_faces=glass,groups=GROUPS,group_triangles=counts,
                note='Centimetres. Operating copy with revised lower equipment and coupler.',
                units='cm')
    return raw,report


def build(output):
    if output.resolve().is_relative_to(ROOT):raise ValueError('Keep derived binaries outside the worktree')
    output.mkdir(parents=True,exist_ok=True)
    data,report=encode()
    (output/'POLARIS.r48v').write_bytes(data)
    (output/'POLARIS.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
    print('Runtime vehicle',report)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('output',type=Path)
    build(cli.parse_args().output)
