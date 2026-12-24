"""No Unreal launch: compare offline cartography to actual native receipts + exact source."""
import argparse,math,json,re
from collections import Counter
from pathlib import Path
from ExportRegionalCartography import emit
here=Path(__file__).parent
e=(here/'EBMRegionalCartographyData.inl').read_text()
assert e.strip()==emit().strip()
routes=re.findall(r'\{TEXT\("([\w]+)"\),TEXT\("([^"]+)"\),TEXT\("([^"]+)"\),Map\w+,UE_ARRAY_COUNT\(Map\w+\),([\d.]+)\}',e)
keys={r[0] for r in routes};assert len(keys)==len(routes)==36
assert Counter(r[2] for r in routes if r[2].startswith('Piste'))=={'PisteGreen':2,'PisteBlue':3,'PisteRed':3,'PisteBlack':2}
assert all(200.<=float(r[3])<=550. for r in routes)
parser=argparse.ArgumentParser()
parser.add_argument('receipts',type=Path)
p=parser.parse_args().receipts
def read(f):return json.loads((p/(f+'.json')).read_text(encoding='utf-8-sig'))
s=read('RivercrestResortReceipt')
nums={int(a['name'][2:4]) for a in s['slides']}
assert nums==set(range(1,21))
r=read('RivercrestAllRidesReceipt')
assert all(g['native_board_exit_capsule_clear'] for g in r['dry_rides'])
assert len({g['id'] for g in r['dry_rides']})==14
hr=read('HighRidgeExpandedReceipt')
assert {f['code'] for f in hr['high_ridge_ten_runs']['pistes']}=={f[0] for f in routes if f[2].startswith('Piste')}
assert {f['route'] for f in hr['supplemental_ski_lift_stations']}=={'MEADOW','PARK'}
for r in ('MEADOW','PARK'):
 pts=[g['xyz'] for g in hr['supplemental_ski_lift_stations'] if g['route']==r]
 assert len(pts)==2 and math.dist(*pts)>1000
assert 'coaster_and_slides_preserved' in read('RivercrestAllRidesReceipt')
print('CARTOGRAPHY_RECEIPTS_PASS 36 authored ribbons, 10 actual pistes, 14 actual ride gates, 20 slide markers and 2 supplemental lift pairs')
