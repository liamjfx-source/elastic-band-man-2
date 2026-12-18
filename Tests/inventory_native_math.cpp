#include "../Source/ElasticBandManV2/EBMInventory.h"
#include <cassert>
#include <iostream>
using namespace EBMInventory;
int main()
{
    Count result = 99;
    assert(TryAdd(0,1,result) && result==1);
    assert(!TryAdd(MaxCount,1,result) && result==1);
    assert(!TryAdd(1,-1,result) && !TryAdd(-1,1,result));
    assert(!TryAdd(1,0,result));
    assert(TryTake(1,1,result) && result==0);
    assert(!TryTake(0,1,result) && result==0);
    assert(!TryTake(1,-1,result) && !TryTake(-1,1,result) && !TryTake(1,0,result));
    auto empty=ProcessLogs(0,7); assert(empty.Status==Outcome::MissingMaterials && empty.Timber==7 && empty.Xp==0);
    auto logs=ProcessLogs(3,0); assert(logs.Status==Outcome::Success && logs.Logs==0 && logs.Timber==6 && logs.Processed==3 && logs.Xp==30);
    auto axe=CraftAxe(logs.Timber,3,0); assert(axe.Status==Outcome::Success && axe.Timber==4 && axe.Scrap==0 && axe.Axes==1 && axe.Xp==50);
    auto again=CraftAxe(axe.Timber,axe.Scrap,axe.Axes); assert(again.Status==Outcome::MissingMaterials && again.Timber==4 && again.Axes==1 && again.Xp==0);
    auto full=ProcessLogs(1,MaxCount-1); assert(full.Status==Outcome::CountOverflow && full.Logs==1 && full.Timber==MaxCount-1 && full.Xp==0);
    auto exact=ProcessLogs(1,MaxCount-2); assert(exact.Status==Outcome::Success && exact.Timber==MaxCount);
    auto large=ProcessLogs(MaxCount/2,0); assert(large.Status==Outcome::Success && large.Timber==MaxCount-1 && large.Xp==MaxCount);
    assert(ProcessLogs(-1,0).Status==Outcome::InvalidInventory);
    assert(ProcessLogs(1,-1).Status==Outcome::InvalidInventory);
    auto axeFull=CraftAxe(2,3,MaxCount); assert(axeFull.Status==Outcome::CountOverflow && axeFull.Timber==2 && axeFull.Scrap==3 && axeFull.Axes==MaxCount && axeFull.Xp==0);
    assert(CraftAxe(-1,3,0).Status==Outcome::InvalidInventory);
    assert(CraftAxe(2,-1,0).Status==Outcome::InvalidInventory);
    assert(CraftAxe(2,3,-1).Status==Outcome::InvalidInventory);
    for(Count logs=0;logs<200;++logs) for(Count timber=0;timber<200;++timber) {
        auto r=ProcessLogs(logs,timber);
        if(logs==0) assert(r.Status==Outcome::MissingMaterials && r.Timber==timber);
        else assert(r.Status==Outcome::Success && r.Logs==0 && r.Timber==timber+2*logs && r.Xp==10*logs);
    }
    for(Count t=0;t<20;++t) for(Count s=0;s<20;++s) for(Count a=0;a<20;++a) {
        auto r=CraftAxe(t,s,a);
        if(t>=2&&s>=3) assert(r.Status==Outcome::Success && r.Timber==t-2 && r.Scrap==s-3 && r.Axes==a+1 && r.Xp==50);
        else assert(r.Status==Outcome::MissingMaterials && r.Timber==t && r.Scrap==s && r.Axes==a && r.Xp==0);
    }
    std::cout << "PASS: inventory bounds, 40,000 sawmill cases, 8,000 axe cases, starter gameplay transaction sequence\n";
}
