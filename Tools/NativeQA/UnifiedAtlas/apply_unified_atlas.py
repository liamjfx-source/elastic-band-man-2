"""Apply the unified atlas to exact private candidate sources, not an arbitrary checkout."""
import hashlib,json,sys
from pathlib import Path
from shutil import copy2
root=Path(sys.argv[1]).resolve()
here=Path(__file__).resolve().parent
assert (root/'EBMWorld.cpp').is_file()
def sha(s):return hashlib.sha256(s.encode()).hexdigest()
changes=json.loads((here/'AtlasSourceEdits.json').read_text())
results={}
for name,r in changes.items():
    a=(root/name).read_text(encoding='utf-8-sig')
    if sha(a)==r['after']:continue
    assert sha(a)==r['before'],f'{name} differs; merge deliberately'
    lines=a.splitlines(keepends=True)
    for i,j,b in reversed(r['edits']):lines[i:j]=[b]
    out=''.join(lines)
    assert sha(out)==r['after'],name
    results[name]=out
for name in ('EBMUnifiedAtlas.cpp','EBMUnifiedAtlas.h','EBMRegionalCartographyData.inl'):
    target=root/name
    if target.exists():assert target.read_text(encoding='utf-8-sig')==(here/name).read_text(encoding='utf-8-sig'),name
for name,out in results.items():(root/name).write_text(out,encoding='utf-8')
for name in ('EBMUnifiedAtlas.cpp','EBMUnifiedAtlas.h','EBMRegionalCartographyData.inl'):
    if not (root/name).exists():copy2(here/name,root/name)
print('Unified map adapter applied',len(results))
