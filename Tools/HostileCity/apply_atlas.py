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


patch('EBMHostileMoodVolume.cpp',
'''#include "Components/BoxComponent.h"''',
'''#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"''')
patch('EBMHostileMoodVolume.cpp',
'''    GetWorld()->AddPostProcessVolume(this);
    StartIlluminatedSignVisuals(*this);''',
'''    GetWorld()->AddPostProcessVolume(this);
    // Building-only practical light fills. Unlike permanently lighting the whole
    // expansion, just three lights follow the active interior on a 16GB machine.
    if(ActorHasTag(TEXT("EBM_HOSTILE_CITY_EXPANSION"))){
        auto Lamps=MakeShared<TArray<TWeakObjectPtr<APointLight>>>();
        auto Active=MakeShared<int32>(-1);
        FTimerHandle InteriorTimer;
        GetWorldTimerManager().SetTimer(InteriorTimer,FTimerDelegate::CreateWeakLambda(this,[this,Lamps,Active]{
            UWorld* W=GetWorld();auto* PC=W?W->GetFirstPlayerController():nullptr;
            if(!PC||!PC->GetPawn())return;
            const FVector Pos=PC->GetPawn()->GetActorLocation();
            const FVector Centres[]={{184200,22810,887.589},{188700,22810,1408.231},
                {193200,22810,1842.311},{197700,22810,1715.757},
                {184200,16210,1457.510},{188700,16210,1669.173},
                {193200,16210,1824.246},{197700,16210,1795.671}};
            int32 Room=-1;
            for(int32 I=0;I<8;++I)
                if(FMath::Abs(Pos.X-Centres[I].X)<1300.&&FMath::Abs(Pos.Y-Centres[I].Y)<1050.
                   &&Pos.Z>Centres[I].Z-10.&&Pos.Z<Centres[I].Z+550.){Room=I;break;}
            if(Room==*Active)return;
            for(auto& Lamp:*Lamps)if(Lamp.IsValid())Lamp->Destroy();
            Lamps->Reset();*Active=Room;
            if(Room<0)return;
            for(double Y:{-720.,0.,720.}){
                if(auto* Lamp=W->SpawnActor<APointLight>(Centres[Room]+FVector(0,Y,280),FRotator::ZeroRotator)){
                    Lamp->Tags.Add(TEXT("EBM_MANUAL"));
                    if(auto* C=Cast<UPointLightComponent>(Lamp->GetLightComponent())){
                        C->SetMobility(EComponentMobility::Movable);
                        C->SetIntensityUnits(ELightUnits::Lumens);
                        C->SetIntensity(300000.f);C->SetLightColor(Room==0||Room==2?FLinearColor(.82f,.91f,1.f):FLinearColor(1.f,.74f,.46f));
                        C->SetAttenuationRadius(1500.f);C->SetCastShadows(false);C->SetVisibility(true);
                    }
                    Lamps->Add(Lamp);
                }
            }
            UE_LOG(LogTemp,Display,TEXT("EBM_HOSTILE_INTERIOR_LIGHTS room=%d active=%d"),Room,Lamps->Num());
        }),.25f,true,1.f);
    }
    StartIlluminatedSignVisuals(*this);''')
print('Active-room hostile practical fill adapter installed')

