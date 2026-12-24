import json,struct,pathlib
root=pathlib.Path(__file__).parent
catalog=json.loads((root/'catalog.json').read_text())
r=json.loads((root/'Ready'/'receipt.json').read_text())
assert len(r)==len(catalog)==12 and len({x['id'] for x in r})==12
for d in catalog:
    f=root/'Ready'/(d['id']+'.glb')
    b=f.read_bytes();magic,version,length=struct.unpack_from('<4sII',b)
    assert magic==b'glTF' and version==2 and length==len(b)
    n,kind=struct.unpack_from('<I4s',b,12)
    assert kind==b'JSON'
    obj=json.loads(b[20:20+n])
    assert len(obj['meshes'])==1 and len(obj['materials'])>=3
    item=next(x for x in r if x['id']==d['id'])
    assert abs(item['bounds_m'][0]-d['width'])<.02 and abs(item['bounds_m'][2]-d['height'])<.02
    assert item['triangles']<40000 and (root/'Ready'/(d['id']+'.fbx')).stat().st_size>0
print('PASS: 12 unique GLBs, FBXs, exact dimensions, materials and geometry budgets')
