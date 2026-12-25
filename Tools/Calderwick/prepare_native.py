"""Create a source overlay from the current UE working copy, without writing it.

Usage: python prepare_native.py <isolated-project-root> <fresh-private-output>
The existing BuildingInteractPressed route remains the sole owner of Use.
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
FOLDER=MODULE/'Calderwick'
HOOK='#include "Calderwick/EBMCalderwick.h"'
GUARD='AEBMCalderwick::TryCityUse(this)'

def sha(data):return hashlib.sha256(data).hexdigest()

def exposure_patch(donor,dest,files):
    # This optional patch only wraps the exposure target from #37. Leave
    # camera ownership, its smoothing and all newer private logic untouched.
    name=MODULE/'EBMWorld.cpp'
    current=(donor/name).read_bytes()
    codec='utf-8-sig' if current.startswith(b'\xef\xbb\xbf') else 'utf8'
    nl='\r\n' if b'\r\n' in current else '\n'
    text=current.decode(codec)
    include=re.compile(r'^#include\s+"EBMWorld\.h"(?=\r?\n)',re.M)
    anchor='const float DesiredExposure=Underground?-5.25f:HostileInterior?-6.4f:Room?-7.75f:-9.f;'
    if (len(include.findall(text))!=1 or text.count(anchor)!=1 or
        'AEBMCalderwick::InteriorExposure(' in text):
        print('Exposure owner has changed. Use the current camera owner as described in BUILD.md.')
        return
    after=include.sub(lambda m:m[0]+nl+HOOK,text) if HOOK not in text else text
    after=after.replace(anchor,'const float DesiredExposure=AEBMCalderwick::InteriorExposure(this,'+
                       anchor.split('=',1)[1][:-1]+');')
    files[name.as_posix()]=dict(before=sha(current),after=sha(after.encode(codec)),optional=True)
    diff=difflib.unified_diff(text.splitlines(True),after.splitlines(True),fromfile='a/'+name.as_posix(),
                               tofile='b/'+name.as_posix(),n=3)
    (dest/'exposure.diff').write_bytes(''.join(diff).encode('utf8'))

def overlay(donor,dest):
    if not (donor/'ElasticBandManV2.uproject').is_file():raise FileNotFoundError('Expected UE project')
    if dest.exists() or dest.is_relative_to(donor) or dest.is_relative_to(REPO):
        raise ValueError('Choose an empty private staging path outside both sources')
    world=MODULE/'EBMBuildingInteractions.cpp'
    data=(donor/world).read_bytes()
    codec='utf-8-sig' if data.startswith(b'\xef\xbb\xbf') else 'utf8'
    nl='\r\n' if b'\r\n' in data else '\n'
    text=data.decode(codec)
    if HOOK in text or GUARD in text:raise ValueError('Calderwick hook already exists. Reconcile it in place.')
    # Only the handover at the #37 dispatch is changed. Never replace
    # PlayerTick, input mappings, menus, save code or native tests.
    include=re.compile(r'^#include\s+"EBMArcade\.h"(?=\r?\n)',re.M)
    hook=re.compile(r'\bif\s*\(\s*UseHostileLift\s*\(\s*\*this\s*\)\s*\|\|')
    if len(include.findall(text))!=1 or len(hook.findall(text))!=1:
        raise ValueError('Use the existing #37 dispatch after modal/ride guards. Review newer controller manually.')
    staged=include.sub(lambda m:m[0]+nl+HOOK,text)
    staged=hook.sub(lambda m:m[0]+GUARD+'||',staged)
    files={str(world.as_posix()):dict(before=sha(data),after=sha(staged.encode(codec)))}
    changed={}
    for src in sorted((REPO/FOLDER).glob('*')):
        if src.suffix not in ('.cpp','.h'):continue
        name=src.relative_to(REPO)
        before=(donor/name).read_bytes() if (donor/name).exists() else None
        if before is not None and before!=src.read_bytes():
            raise ValueError('Reconcile existing local Calderwick changes before overlaying '+str(name))
        changed[name]=src
        files[name.as_posix()]=dict(before=sha(before) if before is not None else None,after=sha(src.read_bytes()))
    (dest/FOLDER).mkdir(parents=True,exist_ok=False)
    (dest/world).write_bytes(staged.encode(codec))
    for name,src in changed.items():shutil.copyfile(src,dest/name)
    patch=difflib.unified_diff(text.splitlines(True),staged.splitlines(True),fromfile='a/'+world.as_posix(),
                               tofile='b/'+world.as_posix(),n=3)
    (dest/'controller.diff').write_bytes(''.join(patch).encode('utf8'))
    exposure_patch(donor,dest,files)
    (dest/'receipt.json').write_text(json.dumps(files,indent=2),encoding='utf8')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('donor',type=Path)
    parser.add_argument('output',type=Path)
    args=parser.parse_args()
    overlay(args.donor.resolve(),args.output.resolve())
