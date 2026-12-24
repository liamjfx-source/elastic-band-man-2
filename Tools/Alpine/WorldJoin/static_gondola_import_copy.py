"""Create static-only native import copies; keep original animated GLBs intact."""
import argparse, hashlib, json, struct
from pathlib import Path
def make(source, destination):
    b=source.read_bytes();n=struct.unpack_from('<I',b,12)[0];d=json.loads(b[20:20+n])
    assert len(d.get('animations',[]))==2
    d.pop('animations');binary=b[20+n:];j=json.dumps(d,separators=(',',':')).encode();j+=b' '*((-len(j))%4)
    out=struct.pack('<4sII',b'glTF',2,20+len(j)+len(binary))+struct.pack('<II',len(j),0x4e4f534a)+j+binary
    destination.write_bytes(out);print(hashlib.sha256(out).hexdigest(),len(d['meshes']))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('destination',type=Path);a=p.parse_args();make(a.source,a.destination)
