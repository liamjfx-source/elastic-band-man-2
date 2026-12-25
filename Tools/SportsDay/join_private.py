"""Emit one review-only nine-file host diff, outside the private candidate.

Read the selected public overlay and the matching private text files only.
Never copy a reference host over the native game or write into the project.
"""
from __future__ import annotations
import argparse
import difflib
import hashlib
import json
from pathlib import Path
import re
import sys

sys.dont_write_bytecode=True
from local_prompt import BASE, prompt

HERE=Path(__file__).resolve().parent
HOSTS=(
    'CoilStretch/CoilStretchPose.h','CoilStretch/CoilStretchPlayer.h',
    'StretchTargeting/EBMPingMovement.h','StretchTargeting/EBMPingMovement.cpp',
    'VillageJoin/EBMVillage.h','VillageJoin/EBMShelves.cpp',
    'Storybook/EBMStorybook.cpp','Storybook/EBMStorybook.h',
)
PROMPT='EBMBuildingInteractions.cpp'


def overlay(which):
    """Read only the regular one-to-one text hunks authored for this handoff."""
    patch=HERE/('from_'+which+'.patch')
    data=patch.read_text(encoding='utf-8-sig')
    chunks={}
    for block in ('\n'+data).split('\n--- a/')[1:]:
        old,new,rest=block.split('\n',2)
        if not old.startswith(BASE) or new!='+++ b/'+old:raise ValueError('Unexpected host path')
        rel=old[len(BASE):]
        if rel not in HOSTS or rel in chunks:raise ValueError('Unexpected or repeated host '+rel)
        edits=[]
        for part in ('\n'+rest).split('\n@@ ')[1:]:
            head,body=part.split('\n',1)
            if not re.fullmatch(r'-\d+(?:,\d+)? \+\d+(?:,\d+)? @@',head):
                raise ValueError('Unexpected edit header in '+rel)
            lines=body.splitlines(keepends=True)
            if any(x[0] not in ' +-' for x in lines):raise ValueError('Invalid text edit in '+rel)
            # The separator consumed the preceding LF at the next hunk.
            before='\n'.join(x[1:].removesuffix('\n') for x in lines if x[0] in ' -')
            after='\n'.join(x[1:].removesuffix('\n') for x in lines if x[0] in ' +')
            if not before or before==after:raise ValueError('Empty host edit in '+rel)
            edits.append((before,after))
        if not edits:raise ValueError('Missing host edits in '+rel)
        chunks[rel]=edits
    if set(chunks)!=set(HOSTS):raise ValueError('Incomplete host overlay')
    return chunks


def digest(s):
    return hashlib.sha256(s.encode('utf-8')).hexdigest()


def adapt(source,edits,rel):
    if 'EBMSportsDay' in source or 'bFromSports' in source or 'bool bSportAir' in source:
        raise ValueError('Sports Day already present in '+rel)
    # Locate the old context only in the original, before making any changes.
    # Refuse a second copy, partial overlay or a reordered host.
    spans=[]
    for index,(before,after) in enumerate(edits,1):
        positions=list(re.finditer('^'+re.escape(before)+'$',source,re.M))
        if len(positions)!=1 or (spans and positions[0].start()<spans[-1][1]):
            raise ValueError(f'Review {rel} edit {index} against your native host. No fuzzy replacement.')
        spans.append((*positions[0].span(),after))
    for start,end,replacement in reversed(spans):
        source=source[:start]+replacement+source[end:]
    return source


def emit(root,out,which):
    root=root.resolve(strict=True)
    if out.suffix!='.patch' or out.is_symlink() or out.exists() or out.resolve().is_relative_to(root):
        raise ValueError('Use a new private .patch file outside the project')
    chunks=overlay(which)
    refs=json.loads((HERE/'JOINS.json').read_text(encoding='utf-8-sig'))
    lines=[]
    for rel in (*HOSTS,PROMPT):
        name=BASE+rel
        path=(root/name).resolve(strict=True)
        if not path.is_relative_to(root) or path.stat().st_size>8_000_000:
            raise ValueError('Expected local native text at '+name)
        raw=path.read_bytes().decode('utf-8')
        lf=raw.removeprefix('\ufeff').replace('\r\n','\n')
        if '\0' in lf or '\r' in lf or ('\r\n' in raw and '\n' in raw.replace('\r\n','')):
            raise ValueError('Review encoding or mixed newlines in '+name)
        if rel==PROMPT:
            if 'EBMMeadowGolf' in lf:raise ValueError('Golf already connected in '+name)
            joined=prompt(lf)
        else:
            joined=adapt(lf,chunks[rel],rel)
            if digest(lf)==refs[which][rel] and digest(joined)!=refs['sportsday'][rel]:
                raise ValueError('Unexpected joined source at '+name)
        if rel=='StretchTargeting/EBMPingMovement.cpp':
            for method in ('CalcVelocity','PhysWalking','PhysFalling'):
                if len(re.findall(r'\bUEBMPingMovement\s*::\s*'+method+r'\s*\(',joined))!=1:
                    raise ValueError('Preserve the existing movement owner for '+method)
        if rel=='VillageJoin/EBMShelves.cpp' and 'UEBMTugGate::Find' not in joined:
            raise ValueError('Start with the joined Camp and Combat shelf')
        if rel=='CoilStretch/CoilStretchPlayer.h':
            if 'UEBMFieldHands::Capture' not in joined or joined.count('EBMSportsDay::Capture(')!=1:
                raise ValueError('Preserve Field Hands and a single Sports Day capture')
            if any(k in joined for k in ('UEBMInlineSkates::Capture','UEBMHopStick::Capture',
                                        'UEBMRideClub::Capture','AEBMMeadowGolf::Capture','AEBMCopperMX::Capture')):
                raise ValueError('A separate sports pose remains in the proxy')
        if '\r\n' in raw:joined=joined.replace('\n','\r\n')
        if raw.startswith('\ufeff'):joined='\ufeff'+joined
        for line in difflib.unified_diff(raw.splitlines(True),joined.splitlines(True),'a/'+name,'b/'+name,n=3):
            lines.append(line if line.endswith('\n') else line+'\n\\ No newline at end of file\n')
    with out.open('x',encoding='utf-8',newline='') as f:
        f.writelines(lines)
    print('Review the private Sports Day host patch locally. No project files changed.')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('project',type=Path,help='Private copy of the integrated candidate')
    parser.add_argument('out',type=Path,help='A new local-only review patch outside the project')
    parser.add_argument('--host',choices=('camp','skating'),required=True)
    args=parser.parse_args()
    emit(args.project,args.out,args.host)

