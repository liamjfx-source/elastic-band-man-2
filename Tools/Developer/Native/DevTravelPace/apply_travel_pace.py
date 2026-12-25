from pathlib import Path
import sys, re
root=Path(sys.argv[1]).resolve()
src=root/'Source'/'ElasticBandManV2'
if not src.is_dir(): raise SystemExit("Expected Unreal project root containing Source/ElasticBandManV2")
rules=[]
def edit(f,a,b): rules.append((f,a,b))
def include(f,path):
    edit(f,'#include "'+path+'"','#include "'+path+'"\n#include "'+('../' if '/' in f else '')+'EBMDevTravelPace.h"')
for f in ['EBMWorld.cpp','EBMZermattGondolas.cpp','EBMAlpineRidgeLift.cpp','EBMRivercrestCoaster.cpp','EBMRivercrestDryRides.cpp','EBMRivercrestSlides.cpp']:
    include(f,'EBMDevAtlas.h' if f=='EBMWorld.cpp' else 'EBMWorld.h')
include('AlpineRail/EBMGornergratRail.cpp','EBMGornergratRail.h')
edit('EBMWorld.cpp','Super::PlayerTick(Dt);EBMZermattExposure::Tick(*this);','Super::PlayerTick(Dt);if(IsLocalController()&&WasInputKeyJustPressed(EKeys::F10))FEBMDevTravelPace::Cycle(GetWorld());EBMZermattExposure::Tick(*this);')
edit('EBMWorld.cpp','if(EBMArcade::Draw(*this,W,H,Font))return;','''if(EBMArcade::Draw(*this,W,H,Font))return;
if(FEBMDevAtlas::Enabled(GetWorld())){
    const FString Pace=FString::Printf(TEXT("DEV TRAVEL %dx  [F10]"),FEBMDevTravelPace::Rate(GetWorld()));
    float SX=0,SY=0;GetTextSize(Pace,SX,SY,Font,1.f);
    const float X=W*.5f-SX*.5f;
    if(W>=700.f){DrawRect(FLinearColor(.02f,.08f,.12f,.92f),X-9.f,8.f,SX+18.f,SY+12.f);
        DrawText(Pace,FLinearColor(.45f,1.f,.82f),X,14.f,Font,1.f);}
}''')
edit('EBMZermattGondolas.cpp','const double Speed=FParse::Param(FCommandLine::Get(),TEXT("EBMZermattGondolaFast20"))?20.:1.;R.Elapsed+=Dt*Speed;', '''const bool FastSmoke=FParse::Param(FCommandLine::Get(),TEXT("EBMZermattGondolaFast20"));
 if(FastSmoke)R.Elapsed+=Dt*20.;
 else R.Elapsed=EBMTravelPaceRules::PhasedElapsed(R.Elapsed,Dt,R.Seconds,FEBMDevTravelPace::Rate(PC.GetWorld()));''')
edit('EBMAlpineRidgeLift.cpp','double Started=0,Travel=31.,Rise=0.,Hook=105.;','double LastRideTick=0.,RideElapsed=0.,Travel=31.,Rise=0.,Hook=105.;')
edit('EBMAlpineRidgeLift.cpp','S->Rider=Hero;S->Started=PC.GetWorld()->GetTimeSeconds();','S->Rider=Hero;S->LastRideTick=PC.GetWorld()->GetTimeSeconds();S->RideElapsed=0.;')
edit('EBMAlpineRidgeLift.cpp','const double U=bRiding?FMath::Clamp((Now-S->Started)/S->Travel,0.,1.):0.;','''if(bRiding){
        S->RideElapsed+=FMath::Max(0.,Now-S->LastRideTick)*FEBMDevTravelPace::Rate(W);
        S->LastRideTick=Now;
    }
    const double U=bRiding?FMath::Clamp(S->RideElapsed/S->Travel,0.,1.):0.;''')
edit('AlpineRail/EBMGornergratRail.cpp','R.Caution.update(T,R.Track,Person,static_cast<double>(DeltaSeconds)*Rate);','''const int32 DevRate=FEBMDevTravelPace::Rate(GetWorld());
        if(!R.Scripted()&&!R.Timetable.enabled&&!R.bAutomatic&&!bFastPreview&&DevRate>1)
        {
            // Use small protected simulation steps. As soon as the train stops,
            // remaining real time advances at 1x (doors and dwell stay real time).
            double Wall=FMath::Max(0.,static_cast<double>(DeltaSeconds));
            while(Wall>UE_DOUBLE_SMALL_NUMBER)
            {
                const double Pace=T.phase()==Phase::Moving?double(DevRate):1.;
                const double Step=FMath::Min(Wall,.025/Pace);
                R.Caution.update(T,R.Track,Person,Step*Pace);
                Wall-=Step;
            }
        }
        else R.Caution.update(T,R.Track,Person,static_cast<double>(DeltaSeconds)*Rate);''')
# Dev overrides manual legacy preview only after choosing a pace; do not touch automated Fast5.
edit('AlpineRail/EBMGornergratRail.cpp','const bool bFastPreview=!R.Scripted() && !R.Timetable.enabled && FParse::Param(FCommandLine::Get(),TEXT("EBMRailFast5"));',
'''const bool bFastPreview=!R.Scripted() && !R.Timetable.enabled && !FEBMDevTravelPace::HasChoice(GetWorld()) && FParse::Param(FCommandLine::Get(),TEXT("EBMRailFast5"));''')
edit('EBMRivercrestCoaster.cpp','double Remaining=FMath::Clamp<double>(Dt,0.,.135);','double Remaining=FMath::Clamp<double>(Dt,0.,.135)*(bSmoke?1:FEBMDevTravelPace::Rate(GetWorld()));')
edit('EBMRivercrestDryRides.cpp','S.Elapsed=FMath::Min(S.Elapsed+FMath::Clamp(double(Dt),0.,.075),R.Duration);','S.Elapsed=FMath::Min(S.Elapsed+FMath::Clamp(double(Dt),0.,.075)*(bQA?1:FEBMDevTravelPace::Rate(GetWorld())),R.Duration);')
edit('EBMRivercrestSlides.cpp','''const double Dt=FMath::Clamp<double>(Delta,0.,.10);
    const FVector Dir=(RivercrestRoute[RivercrestSegment]-RivercrestRoute[RivercrestSegment-1]).GetSafeNormal();
    RivercrestSpeed=FMath::Clamp(RivercrestSpeed+Dt*(-Dir.Z*920.-125.),500.,1580.);
    RivercrestTravel+=RivercrestSpeed*Dt;''','''double Remaining=FMath::Clamp<double>(Delta,0.,.10)*(bSmoke?1:FEBMDevTravelPace::Rate(GetWorld()));
    const int32 Pace=bSmoke?1:FEBMDevTravelPace::Rate(GetWorld());
    while(Remaining>UE_DOUBLE_SMALL_NUMBER&&RivercrestTravel<RivercrestDistances.Last())
    {
        const double Dt=Pace==1?Remaining:FMath::Min(Remaining,.025);
        const FVector Dir=(RivercrestRoute[RivercrestSegment]-RivercrestRoute[RivercrestSegment-1]).GetSafeNormal();
        RivercrestSpeed=FMath::Clamp(RivercrestSpeed+Dt*(-Dir.Z*920.-125.),500.,1580.);
        RivercrestTravel+=RivercrestSpeed*Dt;
        while(RivercrestSegment+1<RivercrestDistances.Num()&&RivercrestTravel>RivercrestDistances[RivercrestSegment])++RivercrestSegment;
        Remaining-=Dt;
    }''')
# Stage and validate all changes before writing; retain each anchor's original line ending.
pending={}
for f,a,b in rules:
    p=src/f
    old=pending.get(p,p.read_bytes())
    candidates=[(a.replace('\n',nl).encode(),b.replace('\n',nl).encode()) for nl in ('\r\n','\n')]
    hits=[(aa,bb) for aa,bb in candidates if old.count(aa)==1]
    if not hits:
        if any(bb in old for aa,bb in candidates): continue
        raise SystemExit(f"Unmatched anchor {f}: {a[:100]}")
    aa,bb=hits[0]
    if bb in old: continue
    pending[p]=old.replace(aa,bb,1)
for name in ('EBMDevTravelPace.h','EBMDevTravelPaceRules.h'):
    p=src/name; data=(Path(__file__).resolve().parent/name).read_bytes()
    if p.exists() and p.read_bytes()!=data: raise SystemExit(f"Conflicting header {p}")
    pending[p]=data
if '--check' not in sys.argv:
    for p,data in pending.items(): p.write_bytes(data)
print(f"Validated {len(pending)} files; {'dry-run' if '--check' in sys.argv else 'applied'}")
