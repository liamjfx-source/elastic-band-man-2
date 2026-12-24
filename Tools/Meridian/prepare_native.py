"""Create a source overlay from the current UE working copy, without writing it.

Usage: python prepare_native.py <isolated-project-root> <fresh-private-output>
Only the Meridian classes and a guarded one-line input handoff are staged.
Diff the overlay against the donor before applying it on Dot's integration branch.
"""
from pathlib import Path
import argparse
import difflib
import hashlib
import json
import re
import shutil

REPO=Path(__file__).resolve().parents[2]
MODULE=Path('Source')/'ElasticBandManV2'
FOLDER=MODULE/'Meridian'
HOOK='#include "Meridian/EBMMeridianCar.h"'
GUARD='if(AEBMMeridianCar::Drives(*this)) return;'

def sha(data):return hashlib.sha256(data).hexdigest()

def overlay(donor,dest):
    if not (donor/'ElasticBandManV2.uproject').is_file():raise FileNotFoundError('Expected UE project')
    if dest.exists() or dest.is_relative_to(donor) or dest.is_relative_to(REPO):
        raise ValueError('Choose an empty private staging path outside both sources')
    world=MODULE/'EBMWorld.cpp'
    data=(donor/world).read_bytes()
    codec='utf-8-sig' if data.startswith(b'\xef\xbb\xbf') else 'utf8'
    nl='\r\n' if b'\r\n' in data else '\n'
    text=data.decode(codec)
    if HOOK in text or GUARD in text:raise ValueError('Meridian hook already exists. Reconcile it in place.')
    # No broad text substitution. The donor's control, camera, travel, menu
    # and tutorial handlers remain untouched after this early ownership check.
    include=re.compile(r'^#include\s+"EBMWorld\.h"(?=\r?\n)',re.M)
    tick=re.compile(r'void\s+AEBMController::PlayerTick\s*\(\s*float\s+(\w+)\s*\)\s*'
                    r'\{\s*Super::PlayerTick\s*\(\s*\1\s*\)\s*;')
    if len(include.findall(text))!=1 or len(tick.findall(text))!=1:
        raise ValueError('Reconcile the include and first PlayerTick statement manually on this revision')
    staged=include.sub(lambda m:m[0]+nl+HOOK,text)
    staged=tick.sub(lambda m:m[0]+nl+'    '+GUARD+nl,staged)
    files={str(world.as_posix()):dict(before=sha(data),after=sha(staged.encode(codec)))}
    changed={}
    for src in sorted((REPO/FOLDER).glob('EBMMeridian*')):
        if src.suffix not in ('.cpp','.h'):continue
        name=src.relative_to(REPO)
        before=(donor/name).read_bytes() if (donor/name).exists() else None
        if before is not None and before!=src.read_bytes():
            raise ValueError('Reconcile existing local Meridian changes before overlaying '+str(name))
        changed[name]=src
        files[name.as_posix()]=dict(before=sha(before) if before is not None else None,after=sha(src.read_bytes()))
    (dest/FOLDER).mkdir(parents=True,exist_ok=False)
    (dest/world).write_bytes(staged.encode(codec))
    for name,src in changed.items():shutil.copyfile(src,dest/name)
    patch=difflib.unified_diff(text.splitlines(True),staged.splitlines(True),fromfile='a/'+world.as_posix(),
                               tofile='b/'+world.as_posix(),n=3)
    (dest/'controller.diff').write_bytes(''.join(patch).encode('utf8'))
    (dest/'receipt.json').write_text(json.dumps(files,indent=2),encoding='utf8')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('donor',type=Path)
    parser.add_argument('output',type=Path)
    args=parser.parse_args()
    overlay(args.donor.resolve(),args.output.resolve())
