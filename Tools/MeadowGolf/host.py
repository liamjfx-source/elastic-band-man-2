"""Generate a review-only diff in Dot's private staging folder. No map or project writes."""
import argparse
import difflib
from pathlib import Path

BASE='Source/ElasticBandManV2/'
HEADER='MeadowGolf/EBMMeadowGolf.h'


def once(text,key,value):
    if text.count(key)!=1:raise ValueError('Inspect private host anchor: '+key)
    return text.replace(key,value)


def prompt(s):
    s=once(s,'#include "EBMWorld.h"','#include "EBMWorld.h"\n#include "'+HEADER+'"')
    a='    if(auto* Coaster=RivercrestCoasterPrompt())'
    s=once(s,a,'''    if(auto* Meadow=AEBMMeadowGolf::Prompt(*this))
    {
        Anchor=Meadow->Anchor();
        Verb=Meadow->Verb();
        if(Target)*Target=Meadow;
        return true;
    }
'''+a)
    a='    else if(Target->ActorHasTag(TEXT("EBM_RIVERCREST_COASTER")))'
    s=once(s,a,'    else if(Cast<AEBMMeadowGolf>(Target))AEBMMeadowGolf::Use(*this,Target);\n'+a)
    a='    if(IsSkiCounter(Hit))return UseSkiCounter(*this,Hit);'
    s=once(s,a,'    if(Cast<AEBMMeadowGolf>(Hit))return AEBMMeadowGolf::Use(*this,Hit);\n'+a)
    a='void AEBMController::BuildingInteractPressed()\n{\n    if(EBMArcade::Use(*this))return;'
    if 'AEBMFirePractice::Route(*this)' in s:a+='\n    if(AEBMFirePractice::Route(*this))return;'
    return once(s,a,a+'\n    if(AEBMMeadowGolf::Use(*this))return;')


def hands(s):
    a='#include "../FieldHands/EBMFieldHands.h"'
    s=once(s,a,a+'\n#include "../'+HEADER+'"')
    a='        UEBMFieldHands::Capture(Mesh,bShotFree && Rig.Valid && Rig.Hands && !Firing.Active,Working);'
    return once(s,a,a+'''
        if(!Working.Active && !Pose.Active)
            AEBMMeadowGolf::Capture(Mesh,bShotFree && Rig.Valid && Rig.Hands && !Firing.Active,Working);''')


def shelf(s):
    a='#include "../EBMWorld.h"'
    s=once(s,a,a+'\n#include "../'+HEADER+'"')
    a='bool Available(const EBMBook::FContext& C,const FString& Id)\n{'
    return once(s,a,a+'''
    if(Id==TEXT("meadow"))
    {
        const auto* Course=AEBMMeadowGolf::Find(C.Hero);
        return Course && Course->Card(C.Hero);
    }''')


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('project',type=Path)
    p.add_argument('out',type=Path)
    a=p.parse_args()
    if a.out.suffix!='.patch' or a.out.resolve().is_relative_to(a.project.resolve()):
        raise ValueError('Choose a new private patch outside the project')
    chunks=[]
    for rel,edit in [('EBMBuildingInteractions.cpp',prompt),('CoilStretch/CoilStretchPlayer.h',hands),
                     ('VillageJoin/EBMShelves.cpp',shelf)]:
        f=BASE+rel
        old=(a.project/f).read_text(encoding='utf-8-sig')
        if 'EBMMeadowGolf' in old:raise ValueError('Already has a Meadow hook in '+f)
        new=edit(old)
        for line in difflib.unified_diff(old.splitlines(True),new.splitlines(True),'a/'+f,'b/'+f,n=2):
            chunks.append(line if line.endswith('\n') else line+'\n\\ No newline at end of file\n')
    with a.out.open('x',encoding='utf-8',newline='\n') as stream:stream.writelines(chunks)


if __name__=='__main__':
    main()
