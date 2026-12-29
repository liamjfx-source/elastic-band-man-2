"""Read a private native source copy and write one PRIVATE review diff."""
from pathlib import Path
import argparse
import difflib
import re


def build(project, out):
    if out.exists() or out.suffix!='.patch' or out.resolve().is_relative_to(project.resolve()):
        raise ValueError('Choose a new patch outside the project')
    prefix='Source/ElasticBandManV2/'
    result=[]
    for file in ('EBMWorld.h','EBMWorld.cpp'):
        name=prefix+file
        old=(project/name).read_text(encoding='utf-8-sig')
        if 'UEBMFieldHands::' in old or 'FieldHands/EBMFieldHands.h' in old:
            raise ValueError('Already contains hand work '+file)
        def add(s, token, replacement):
            if s.count(token)!=1:raise ValueError('Review native location '+token)
            return s.replace(token,replacement)
        if file.endswith('.h'):
            s=add(old,'#include "EBMWorld.generated.h"',
                '#include "FieldHands/EBMFieldHands.h"\n#include "EBMWorld.generated.h"')
            s=add(s,'void CancelElasticPowers(){Swing.Cancel(*this);',
                'void CancelElasticPowers(){UEBMFieldHands::Cancel(*this);Swing.Cancel(*this);')
        else:
            gather='EBMWorkshop::Gathered(*this,*Target);'
            s=add(old,gather,gather+'\n        if(IsValid(Target.Get())) UEBMFieldHands::Worked(*this,*Target);')
            # Both existing successes write their XP before the final notice.
            # This single routine is the only scope allowed to schedule work.
            a=s.index('void AEBMCharacter::Act()')
            b=s.index('void AEBMCharacter::Ping(bool bSpecial)',a)
            action=s[a:b]
            cases=[action.index('case EEBMKind::'+kind+':') for kind in ('Sawmill','Workbench','Shop')]
            if cases!=sorted(cases):raise ValueError('Unexpected station order')
            for i in (1,0):
                start,end=cases[i:i+2]
                part=action[start:end]
                if 'EBMInventory::Outcome::Success' not in part:
                    raise ValueError('Missing station success')
                awards=re.findall(r'Award\(\s*EEBMSkill::Crafting\s*,\s*Result\.Xp\s*\);',part)
                if len(awards)!=1:raise ValueError('Review axe or sawmill Crafting XP')
                part=add(part,awards[0],awards[0]+'\n            if(IsValid(Target.Get())) UEBMFieldHands::Worked(*this,*Target);')
                action=action[:start]+part+action[end:]
            s=s[:a]+action+s[b:]
        for line in difflib.unified_diff(old.splitlines(True),s.splitlines(True),'a/'+name,'b/'+name,n=2):
            result.append(line if line.endswith('\n') else line+'\n\\ No newline at end of file\n')
    with out.open('x',encoding='utf-8',newline='\n') as stream:
        stream.writelines(result)
    print('Review privately',out)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('copy',type=Path)
    parser.add_argument('patch',type=Path)
    args=parser.parse_args()
    build(args.copy,args.patch)

