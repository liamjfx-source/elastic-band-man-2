"""Create a centred, individual GLB with embedded verified original PBR maps."""
import copy,json,struct,sys
from pathlib import Path
from geometry import catalogue,READY

def pack(group,out):
    assets,_=catalogue(group)
    original=json.loads((READY/(group+'.gltf')).read_bytes())
    raw=(READY/(group+'.bin')).read_bytes()
    out.mkdir(parents=True,exist_ok=True)
    for i,mesh in enumerate(original['meshes']):
        name=mesh['name']; d=copy.deepcopy(original); b=bytearray(raw)
        # Convert to documented UE-facing orientation; UE maps glTF X,Z,Y.
        for k in ('POSITION','NORMAL'):
            ac=d['accessors'][mesh['primitives'][0]['attributes'][k]]
            v=d['bufferViews'][ac['bufferView']]
            off=v['byteOffset']
            for j in range(ac['count']):
                x,y,z=struct.unpack_from('<fff',b,off+j*12)
                struct.pack_into('<fff',b,off+j*12,-x,y,-z)
            if 'min' in ac:
                lo,hi=ac['min'],ac['max']
                ac['min'],ac['max']=[-hi[0],lo[1],-hi[2]],[-lo[0],hi[1],-lo[2]]
        d['meshes']=[copy.deepcopy(mesh)]; d['nodes']=[dict(name=name,mesh=0)]
        d['scenes']=[dict(nodes=[0])]; d['scene']=0
        for im in d['images']:
            uri=im.pop('uri'); content=(READY/uri).read_bytes()
            b.extend(b'\0'*((-len(b))%4)); off=len(b); b.extend(content)
            im['bufferView']=len(d['bufferViews']); im['mimeType']='image/png' if uri.endswith('.png') else 'image/jpeg'
            d['bufferViews'].append(dict(buffer=0,byteOffset=off,byteLength=len(content)))
        b.extend(b'\0'*((-len(b))%4));d['buffers']=[dict(byteLength=len(b))]
        js=json.dumps(d,separators=(',',':')).encode();js+=b' '*((-len(js))%4)
        h=struct.pack('<4sIIII',b'glTF',2,28+len(js)+len(b),len(js),0x4e4f534a)
        (out/(name+'.glb')).write_bytes(h+js+struct.pack('<II',len(b),0x004e4942)+b)
    return assets

if __name__=='__main__':
    dest=Path(sys.argv[1])
    for group in ('Fittings','Stock','Service'):
        print(group,len(pack(group,dest)))
