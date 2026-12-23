"""Apply the B1 lab interaction/exposure to the already-built Hostile City D native source.
The patch data contains only the changed source, not unrelated local project code.
"""
from pathlib import Path
import json, sys
root=Path(sys.argv[1])/'Source'/'ElasticBandManV2'
patches=json.loads(Path(__file__).with_name('overseer_adapter.json').read_text(encoding='utf-8-sig'))
texts={}
for patch in patches:
    p=root/patch['file']
    if p not in texts:
        texts[p]=p.read_text(encoding='utf-8-sig')
    t=texts[p]; old=patch['old']; new=patch['new']
    if new in t: continue
    assert t.count(old)==1,(p.name,t.count(old),old[:100])
    texts[p]=t.replace(old,new)
for p,t in texts.items():p.write_text(t,encoding='utf-8')
print('Prototype Overseer phased shockwave encounter and art-map smoke support installed')
