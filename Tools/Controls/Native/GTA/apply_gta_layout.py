"""Apply only to an isolated native project with exact normalized donor hashes."""
import sys,json,hashlib,subprocess,tempfile
from pathlib import Path
bundle=Path(__file__).resolve().parent
target=Path(sys.argv[1]).resolve()
manifest=json.loads((bundle/'manifest.json').read_text())
src=target/'Source'/'ElasticBandManV2'
def norm(p):return p.read_bytes().decode('utf-8-sig').replace('\r\n','\n').encode()
def sha(b):return hashlib.sha256(b).hexdigest()
states={}
for n,h in manifest['files'].items():
 p=src/n
 data=norm(p)
 digest=sha(data)
 assert digest in {h['before_normalized_sha256'],h['after_normalized_sha256']},f'Conflicting source: {n} {digest}'
 states[n]=digest==h['after_normalized_sha256']
if all(states.values()):print('Already applied: all five files match');sys.exit(0)
assert not any(states.values()),'Partial overlay; restore coherent candidate before applying'
with tempfile.TemporaryDirectory(prefix='ebm_gta_layout_') as tmp:
 shadow=Path(tmp)
 for n in manifest['files']:
  p=shadow/'Source'/'ElasticBandManV2'/n
  p.parent.mkdir(parents=True,exist_ok=True)
  p.write_bytes(norm(src/n))
 for args in [('--check',),()]:
  subprocess.run(['git','apply',*args,str(bundle/'gta_layout.patch')],cwd=shadow,check=True)
 replacements={}
 for n,h in manifest['files'].items():
  data=(shadow/'Source'/'ElasticBandManV2'/n).read_bytes()
  assert sha(data)==h['after_normalized_sha256'],f'Post-apply mismatch: {n}'
  replacements[src/n]=data
 if '--check' not in sys.argv:
  for p,data in replacements.items():p.write_bytes(data)
 print('All five hashes verified; '+('dry run' if '--check' in sys.argv else 'candidate updated'))
