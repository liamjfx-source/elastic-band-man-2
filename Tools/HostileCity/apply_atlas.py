"""Exact guarded native atlas adapter, preserves unrelated private source."""
from pathlib import Path
import sys
root=Path(sys.argv[1])/'Source'/'ElasticBandManV2'
def patch(name,old,new):
 p=root/name;t=p.read_text(encoding='utf-8-sig')
 if new in t:return
 assert t.count(old)==1,(name,t.count(old))
 p.write_text(t.replace(old,new),encoding='utf-8')
patch('EBMCityCartography.cpp',
'''        if(Mesh&&A->ActorHasTag(TEXT("EBM_HOSTILE_ROAD"))){''',
'''        if(Mesh&&(A->ActorHasTag(TEXT("EBM_HOSTILE_CITY_ROAD"))||A->ActorHasTag(TEXT("EBM_HOSTILE_CITY_WALK")))){
            const bool Road=A->ActorHasTag(TEXT("EBM_HOSTILE_CITY_ROAD"));
            Outline(*Mesh,Road?Kind::Road:Kind::Footpath,Road?TEXT("Hostile Boulevard"):TEXT("Hostile City Footway"),TEXT("Street"));
            continue;
        }
        if(Mesh&&A->ActorHasTag(TEXT("EBM_HOSTILE_ROAD"))){''')
patch('EBMMapHUD.cpp',
'''    // The local map and expanded atlas draw from the same cached world inventory.''',
'''    if(GetWorld()&&GetWorld()->GetMapName().Contains(TEXT("HostileCity"))&&
       Origin.X>=164000.&&Origin.X<=202000.&&FMath::Abs(Origin.Y-19510.)<=6600.)
        Area=TEXT("HOSTILE CITY");
    // The local map and expanded atlas draw from the same cached world inventory.''')
print('Hostile boulevard road/footway outlines and localized caption adapter installed')

patch('EBMHostileFreightCombat.cpp',
'''        if(Units.Num()!=7){UE_LOG(LogTemp,Error,TEXT("EBM_HOSTILE_FREIGHT_SMOKE FAIL spawn count=%d"),Units.Num());SmokeStage=2;return;}''',
'''        const bool Expanded=W->GetMapName().Contains(TEXT("HostileCity"));
        const int32 Expected=Expanded?23:7;
        if(Units.Num()!=Expected){UE_LOG(LogTemp,Error,TEXT("EBM_HOSTILE_FREIGHT_SMOKE FAIL spawn count=%d expected=%d"),Units.Num(),Expected);SmokeStage=2;return;}''')
patch('EBMHostileFreightCombat.cpp',
'''            if(!U.IsValid()||U->Level>2)continue;''',
'''            if(!U.IsValid()||U->Level>2||(Expanded&&U->GetActorLocation().X<181000.))continue;''')
print('Hostile City opt-in combat smoke targets a new district enemy')

