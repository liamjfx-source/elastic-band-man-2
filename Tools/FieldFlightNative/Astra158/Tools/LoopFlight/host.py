"""Create a private two-file review patch against Dot's joined copy."""
import argparse
import difflib
from pathlib import Path
import re


def emit(copy, dest):
    root=copy.resolve(strict=True)
    if dest.exists() or dest.suffix!='.patch' or dest.resolve().is_relative_to(root):
        raise ValueError('Use a fresh patch path outside the project')
    changes=[]
    for ext in ('h','cpp'):
        name='Source/ElasticBandManV2/EBMWorld.'+ext
        old=(root/name).read_text(encoding='utf-8-sig')
        if 'UEBMLoopFlight::' in old or 'LoopFlight/EBMLoopFlight.h' in old:
            raise ValueError('Already has a flight adapter')
        if ext=='h':
            token='#include "EBMWorld.generated.h"'
            if old.count(token)!=1:
                raise ValueError('Review generated header')
            new=old.replace(token,'#include "LoopFlight/EBMLoopFlight.h"\n'+token)
            hit=re.findall(r'void\s+CancelElasticPowers\(\)\s*\{([^{}]*)\}',new)
            if len(hit)!=1 or 'Swing.Cancel(*this);' not in hit[0] or 'WallSpring.Clear();' not in hit[0]:
                raise ValueError('Review traversal cancellation after #135 or #153')
            if new.count(hit[0])!=1:
                raise ValueError('Ambiguous interruption owner')
            new=new.replace(hit[0],hit[0]+'UEBMLoopFlight::Cancel(*this);')
        else:
            start=old.index('void AEBMCharacter::Ping(bool bSpecial)')
            end=old.index('void AEBMCharacter::Heal()', start)
            ping=old[start:end]
            parts=['const auto Kit = EBMKit::Worn(*this);','const auto Strike = Kit.Roll(',
                   'BandShot.Fire(Origin,Destination,Now,bSpecial);',
                   'if (Strike.damage == 0)','Target->HP -= Strike.damage;']
            if any(ping.count(x)!=1 for x in parts):
                raise ValueError('Expected the single #145 battle equipment and shot path')
            pos=[ping.index(x) for x in parts]
            if pos!=sorted(pos):
                raise ValueError('Unexpected attack order')
            gap=ping[pos[2]+len(parts[2]):pos[3]]
            draw=r'DrawDebugLine\(\s*GetWorld\(\),\s*Origin\s*\+\s*FVector\(0,\s*0,\s*30\),\s*Destination,\s*bSpecial\s*\?\s*FColor::Cyan\s*:\s*FColor::Yellow,\s*false,\s*\.17f,\s*0,\s*3\);'
            if not re.fullmatch(draw,gap.strip()):
                raise ValueError('Check existing native visual between accepted shot and Miss')
            replacement='\n    if(!UEBMLoopFlight::Accepted(*this,Strike,Kit.Launcher))\n    {\n'
            replacement+=''.join('        '+line.strip()+'\n' for line in gap.strip().splitlines())
            replacement+='    }\n    '
            new=old[:start]+ping.replace(gap,replacement,1)+old[end:]
        for line in difflib.unified_diff(old.splitlines(True),new.splitlines(True),'a/'+name,'b/'+name,n=2):
            changes.append(line if line.endswith('\n') else line+'\n\\ No newline at end of file\n')
    with dest.open('x',encoding='utf-8',newline='\n') as f:
        f.writelines(changes)
    print('Keep the review diff private',dest)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('copy',type=Path)
    p.add_argument('dest',type=Path)
    arg=p.parse_args()
    emit(arg.copy,arg.dest)
