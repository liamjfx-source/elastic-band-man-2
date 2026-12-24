"""Apply the opt-in native hooks to a private DetailedHeroCandidate copy only.
No content, configuration, input bindings, saves or original project edits.
"""
from pathlib import Path
import sys

here=Path(__file__).resolve().parent
target=Path(sys.argv[1]).resolve()
if target.name!='Coil':
    raise ValueError('Expected isolated Coil project')
source=target/'Source'/'ElasticBandManV2'
edits={}
def hook(file,anchor,replacement):
    path=source/file
    text=edits.get(path,path.read_bytes().decode('utf-8'))
    assert text.count(anchor)==1,(file,anchor)
    eol='\r\n' if '\r\n' in text else '\n'
    edits[path]=text.replace(anchor,replacement.replace('\n',eol))
hook('EBMWorld.cpp','#include "EBMWorld.h"','#include "EBMWorld.h"\n#include "EBMCoilAnim.h"')
hook('EBMWorld.cpp','    if(auto* Skin=LoadObject<USkeletalMesh>',
     '    if(UEBMCoilAnim::Install(*this))return;\n    if(auto* Skin=LoadObject<USkeletalMesh>')
hook('EBMWorld.cpp','if(EBMAlpineSkiGear::Mounted(*this))EBMAlpineSkiGear::HoldSkiPose(*this);',
     'if(auto* Coil=UEBMCoilAnim::Find(*this))Coil->Drive(*this,D,EBMAlpineSkiGear::Mounted(*this));\n'
     'else if(EBMAlpineSkiGear::Mounted(*this))EBMAlpineSkiGear::HoldSkiPose(*this);')
hook('EBMHeroPalette.inl',' auto* Mat=EBMHeroPalette::Material(Index);',
     ' auto* Mat=UEBMCoilAnim::Find(*this) ? LoadObject<UMaterialInterface>(nullptr,\n'
     '     *FString::Printf(TEXT("/Game/Characters/ClassicCoil/M_%s.M_%s"),\n'
     '     EBMHeroPalette::Names[Index],EBMHeroPalette::Names[Index])) : EBMHeroPalette::Material(Index);')
for file,fn,coaster in [('EBMAlpineRidgeLift.cpp','SeatLiftHero','false'),
                         ('EBMRivercrestCoaster.cpp','SetSeatedPose','true')]:
    hook(file,'#include "EBMWorld.h"','#include "EBMWorld.h"\n#include "EBMCoilAnim.h"\n'
         '#include "Components/SkeletalMeshComponent.h"' if coaster=='true' else
         '#include "EBMWorld.h"\n#include "EBMCoilAnim.h"')
    hook(file,'TWeakObjectPtr<UPoseableMeshComponent> SeatedMesh;',
         'TWeakObjectPtr<USkinnedMeshComponent> SeatedMesh;')
    hook(file,'    const FName Hip(TEXT("pelvis"));',
         '    if(auto* Coil=UEBMCoilAnim::Find(Hero))\n'
         '        return Coil->Seat(Hero,'+coaster+',S.bOriginalMeshVisible,S.SeatedMesh);\n'
         '    const FName Hip(TEXT("pelvis"));')
for name in ['EBMCoilAnim.h','EBMCoilAnim.cpp']:
    assert not (source/name).exists()
    edits[source/name]=(here/name).read_text(encoding='utf-8')
for path,text in edits.items():
    path.write_bytes(text.encode('utf-8'))
