"""Read the private donor and emit only the optional in-game HUD hook."""
from pathlib import Path
import argparse
import difflib

def make(old):
    header='#include "EBMWorld.h"'
    site='if(EBMArcade::Draw(*this,W,H,Font))return;'
    if 'EBMGripCoach' in old or old.count(header)!=1 or old.count(site)!=1:
        raise ValueError('Review existing DrawHUD and include location')
    prior=old[:old.index(site)]
    body=prior[prior.rindex('void AEBMHUD::DrawHUD()'):]
    if 'GetOwningPawn()' not in body or 'Cast<AEBMCharacter>' not in body or 'P=' not in body:
        raise ValueError('Confirm this AEBMHUD uses the local hero P')
    result=old.replace(header,header+'\n#include "GripCoach/EBMGripCoach.h"')
    return result.replace(site,site+'\nif(P && P->Swing.Active()) EBMGripCoach::Draw(*this,*P,Font,W,H);\n')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('project',type=Path)
    p.add_argument('out',type=Path)
    a=p.parse_args()
    if a.out.suffix!='.patch' or a.out.resolve().is_relative_to(a.project.resolve()):
        raise ValueError('Choose a fresh private patch outside the project')
    file='Source/ElasticBandManV2/EBMWorld.cpp'
    old=(a.project/file).read_text(encoding='utf-8-sig')
    result=make(old)
    with a.out.open('x',encoding='utf-8',newline='\n') as f:
        for line in difflib.unified_diff(old.splitlines(True),result.splitlines(True),'a/'+file,'b/'+file,n=1):
            f.write(line if line.endswith('\n') else line+'\n\\ No newline at end of file\n')
