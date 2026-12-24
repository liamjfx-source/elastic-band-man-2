"""Apply one guarded HUD hook to the current private native EBMWorld.cpp."""
from pathlib import Path
import sys
p=Path(sys.argv[1]); source=p.read_text(encoding='utf-8-sig')
inc='#include "EBMAssetShowroom.h"'
needle='DrawWoodlandMiniMap(*P);DrawInteractionKeyMarkers(*P);'
hook='if(auto* Showroom=GetWorld()->GetSubsystem<UEBMAssetShowroom>())if(auto* C=Cast<AEBMController>(GetOwningPlayerController());C&&!C->bKeyMarkerSettingsOpen)Showroom->DrawOverlay(*this,*C,W,H,Font);'
if hook in source:
    assert source.count(hook)==1 and source.count(inc)==1
    print('SHOWROOM HUD hook already present');sys.exit(0)
assert source.count(needle)==1, 'Current native HUD anchor differs; never replace whole file.'
if inc not in source:source=inc+'\n'+source
source=source.replace(needle,needle+'\n'+hook)
p.write_text(source,encoding='utf-8')
print('SHOWROOM HUD exact scoped hook applied')
