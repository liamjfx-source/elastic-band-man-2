"""Stage source hooks strictly against the current Windows candidate (never maps).
Run from this directory, specifying another checkout path; use --check first.
"""
from pathlib import Path
import argparse

def render(root):
    here=Path(__file__).resolve().parent
    stage=root/'Source'/'ElasticBandManV2'
    edits={}
    def hook(fn, pairs):
        p=stage/fn
        b=p.read_bytes()
        crlf=b.count(b'\r\n')
        s=b.decode('utf-8-sig').replace('\r\n','\n')
        for a,c in pairs:
            if s.count(a)!=1: raise RuntimeError(f'Expected one {fn} anchor: {a!r}')
            s=s.replace(a,c,1)
        if crlf: s=s.replace('\n','\r\n')
        edits[p]=s.encode('utf-8')
    hook('EBMWorld.cpp',[
        ('#include "EBMWorld.h"','#include "EBMWorld.h"\n#include "EBMArcade.h"'),
        ('void AEBMController::ClickAt(float X,float Y){','void AEBMController::ClickAt(float X,float Y){if(EBMArcade::Active(*this))return;'),
        ('void AEBMController::PlayerTick(float Dt){Super::PlayerTick(Dt);','void AEBMController::PlayerTick(float Dt){Super::PlayerTick(Dt);\nif(EBMArcade::Tick(*this))return;'),
        ('void AEBMHUD::DrawHUD(){Super::DrawHUD();auto* P=Cast<AEBMCharacter>(GetOwningPawn());if(!P||!Canvas)return;float W=Canvas->ClipX,H=Canvas->ClipY;auto* Font=GEngine->GetSmallFont();',
         'void AEBMHUD::DrawHUD(){Super::DrawHUD();auto* P=Cast<AEBMCharacter>(GetOwningPawn());if(!P||!Canvas)return;float W=Canvas->ClipX,H=Canvas->ClipY;auto* Font=GEngine->GetSmallFont();\nif(EBMArcade::Draw(*this,W,H,Font))return;')
    ])
    hook('EBMBuildingInteractions.cpp',[
        ('#include "EBMWorld.h"','#include "EBMWorld.h"\n#include "EBMArcade.h"'),
        ('    if(auto* Coaster=RivercrestCoasterPrompt())','    if(auto* Arcade=EBMArcade::Prompt(*this)){Anchor=Arcade->GetActorLocation()+FVector(0,0,147);Verb=TEXT("Play arcade");if(Target)*Target=Arcade;return true;}\n    if(auto* Coaster=RivercrestCoasterPrompt())'),
        ('    else if(Target->ActorHasTag(TEXT("EBM_RIVERCREST_COASTER")))','    else if(Target->ActorHasTag(TEXT("EBM_RIVERCREST_ARCADE")))EBMArcade::Use(*this,Target);\n    else if(Target->ActorHasTag(TEXT("EBM_RIVERCREST_COASTER")))'),
        ('    if(IsSkiCounter(Hit))return UseSkiCounter(*this,Hit);','    if(Hit->ActorHasTag(TEXT("EBM_RIV_ARCADE_CABINET")))return EBMArcade::Use(*this,Hit);\n    if(IsSkiCounter(Hit))return UseSkiCounter(*this,Hit);'),
        ('void AEBMController::BuildingInteractPressed()\n{','void AEBMController::BuildingInteractPressed()\n{\n    if(EBMArcade::Use(*this))return;')
    ])
    for n in ['EBMArcade.cpp','EBMArcade.h','EBMArcadeRules.h']:
        p=stage/n
        local=here/n
        if not local.is_file(): local=here.parents[2]/'Source'/'ElasticBandManV2'/n
        data=local.read_bytes()
        if p.exists() and p.read_bytes()!=data:raise RuntimeError('Refusing to overwrite '+str(p))
        edits[p]=data
    p=root/'Saved'/'BuildRivercrestArcade.py'
    data=(here/p.name).read_bytes()
    if p.exists() and p.read_bytes()!=data:raise RuntimeError('Refusing to overwrite '+str(p))
    edits[p]=data
    terrain=root/'Saved'/'northern_reach_plan.py'
    if not terrain.exists(): edits[terrain]=(here/terrain.name).read_bytes()
    return edits

if __name__=='__main__':
    a=argparse.ArgumentParser()
    a.add_argument('checkout',type=Path);a.add_argument('--apply',action='store_true')
    b=a.parse_args()
    changes=render(b.checkout.resolve())
    for p,data in changes.items():
        if b.apply:
            tmp=p.with_name(p.name+'.arcade_stage.tmp')
            tmp.write_bytes(data);tmp.replace(p)
        print(('WROTE ' if b.apply else 'CHECKED ')+str(p))
