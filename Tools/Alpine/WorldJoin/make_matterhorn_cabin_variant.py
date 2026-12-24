"""Game-specific Matterhorn Express cabin variant of the approved Q geometry.
Preserves original seated geometry, separate doors and animations; removes Q-specific 3D names.
This is a distinct EB2 livery, not a claim of exact operator reproduction.
"""
import argparse, hashlib, json, pathlib, struct
Q_SHA='947bcc9f16589506682d2e7bbc83673ac86f7427752d90ff521c3196b0981e52'
def build(src,dst):
 raw=src.read_bytes();assert hashlib.sha256(raw).hexdigest()==Q_SHA
 magic,version,size=struct.unpack_from('<4sII',raw);assert (magic,version,size)==(b'glTF',2,len(raw))
 n,t=struct.unpack_from('<II',raw,12);assert t==0x4e4f534a
 doc=json.loads(raw[20:20+n]);binary=raw[20+n:]
 assert len(doc['nodes'])==12 and len(doc['meshes'])==11 and doc['nodes'][2]['children']==[10,11]
 assert all('Q_Name' in x['name'] for x in doc['nodes'][10:])
 doc['nodes'][2].pop('children');doc['nodes']=doc['nodes'][:10];doc['meshes']=doc['meshes'][:9]
 doc['nodes'][0]['name']='MatterhornExpress_EB2'
 for x in doc['nodes'][1:]+doc['meshes']:
    assert x['name'].startswith('Q_');x['name']='ME_'+x['name'][2:]
 mats=doc['materials']
 assert [mats[i]['name'] for i in (25,26)]==['Riffelberg_Silver','Riffelberg_Silver_Trim']
 for idx,name,color,metal,rough in [(25,'ME_Body_Red',[.55,.022,.035,1],.30,.28),(26,'ME_Trim_Silver',[.68,.71,.73,1],.7,.24)]:
    mat=mats[idx];mat['name']=name;mat['pbrMetallicRoughness'].update(baseColorFactor=color,metallicFactor=metal,roughnessFactor=rough)
 assert all(channel['target']['node']<10 for a in doc.get('animations',[]) for channel in a['channels'])
 d=json.dumps(doc,separators=(',',':')).encode();d+=b' '*((-len(d))%4)
 out=struct.pack('<4sII',b'glTF',2,20+len(d)+len(binary))+struct.pack('<II',len(d),0x4e4f534a)+d+binary
 dst.write_bytes(out)
 print('sha256',hashlib.sha256(out).hexdigest(),'nodes',len(doc['nodes']),'meshes',len(doc['meshes']),'animations',len(doc['animations']))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('source',type=pathlib.Path);p.add_argument('destination',type=pathlib.Path);a=p.parse_args();build(a.source,a.destination)
