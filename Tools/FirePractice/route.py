"""Generate a LOCAL review diff for E delivery only when no native vendor binding exists."""
import argparse
import difflib
from pathlib import Path

FILE='Source/ElasticBandManV2/EBMBuildingInteractions.cpp'

def route(text):
    include='#include "EBMWorld.h"'
    start='void AEBMController::BuildingInteractPressed()\n{'
    if 'EBMFirePractice' in text or text.count(include)!=1 or text.count(start)!=1:
        raise ValueError('Review exact building interaction owner before adding the optional E route')
    text=text.replace(include,include+'\n#include "FirePractice/EBMFirePractice.h"')
    # Existing arcade owns its accepted use. Keep it first.
    arcade='\n    if(EBMArcade::Use(*this))return;'
    if 'EBMArcade::Use(*this)' in text:
        if (start+arcade) not in text:
            raise ValueError('Arcade priority changed. Review local host before insertion.')
        start+=arcade
    return text.replace(start,start+'\n    if(AEBMFirePractice::Route(*this))return;')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('project',type=Path)
    p.add_argument('patch',type=Path)
    a=p.parse_args()
    if a.patch.suffix!='.patch' or a.patch.resolve().is_relative_to(a.project.resolve()):
        raise ValueError('Choose a new private patch outside the project')
    old=(a.project/FILE).read_text(encoding='utf-8-sig')
    new=route(old)
    with a.patch.open('x',encoding='utf-8',newline='\n') as f:
        for line in difflib.unified_diff(old.splitlines(True),new.splitlines(True),'a/'+FILE,'b/'+FILE,n=2):
            f.write(line if line.endswith('\n') else line+'\n\\ No newline at end of file\n')

if __name__=='__main__':
    main()
