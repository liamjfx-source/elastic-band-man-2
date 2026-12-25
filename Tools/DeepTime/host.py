"""Write a new private diff, outside the copy of the joined native project."""
from pathlib import Path
import argparse
import difflib
import re


def build(project, out):
    if out.exists() or out.suffix!='.patch' or out.resolve().is_relative_to(project.resolve()):
        raise ValueError('Choose a new patch outside the project')
    name='Source/ElasticBandManV2/EBMWorld.cpp'
    old=(project/name).read_text(encoding='utf-8-sig')
    include='#include "EBMWorld.h"'
    if old.count(include)!=1 or 'UEBMDeepTime::' in old or 'DeepTime/EBMDeepTime.h' in old:
        raise ValueError('Review EBMWorld ownership or prior installation')
    text=old.replace(include,include+'\n#include "DeepTime/EBMDeepTime.h"')
    matches=list(re.finditer(r'void AEBMCharacter::Act\(\)\s*\{\s*if\(!AEBMController::StandForAction\(\*this\)\) return;',text))
    if len(matches)!=1:
        raise ValueError('Review the #153 Act entry')
    insert=matches[0].end()
    action=text[insert:text.index('void AEBMCharacter::Ping(bool bSpecial)',insert)]
    for expected in ('EBMWorkshop::Gathered(*this,*Target);','UEBMFieldHands::Worked(*this,*Target);'):
        if expected not in action:raise ValueError('Missing #145 or #156 source '+expected)
    if 'EBMWorkshop::NextInterval(' not in text:
        raise ValueError('Verify that native scheduling precedes Act')
    text=text[:insert]+'\n    if(UEBMDeepTime::Act(*this)) return;\n'+text[insert:]
    with out.open('x',encoding='utf-8',newline='\n') as stream:
        for line in difflib.unified_diff(old.splitlines(True),text.splitlines(True),'a/'+name,'b/'+name,n=2):
            stream.write(line if line.endswith('\n') else line+'\n\\ No newline at end of file\n')
    print('Review privately',out)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('copy',type=Path)
    parser.add_argument('patch',type=Path)
    args=parser.parse_args()
    build(args.copy,args.patch)
