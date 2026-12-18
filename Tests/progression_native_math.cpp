#include "EBMProgression.h"
#include <cassert>
#include <limits>
#include <iostream>
int main(){
 using namespace EBMProgression;
 for(int l=1;l<=MaxLevel;++l){
  auto xp=RequiredXp(l); assert(LevelForXp(xp)==l);
  if(l>1){assert(xp>RequiredXp(l-1));assert(LevelForXp(xp-1)==l-1);assert(MaxBands(l)>MaxBands(l-1));assert(MaxHit(l)>MaxHit(l-1));assert(AttackRangeCm(l)>AttackRangeCm(l-1));assert(GrappleRangeCm(l)>GrappleRangeCm(l-1));assert(EfficiencyBonusBasisPoints(l)>EfficiencyBonusBasisPoints(l-1));}
 }
 for(auto a:Anchors) assert(RequiredXp(a.Level)==a.TotalXp);
 assert(RequiredXp(0)==0); assert(RequiredXp(1001)==MaxXp);
 assert(LevelForXp(-1)==1);assert(LevelForXp(std::numeric_limits<Xp>::max())==1000);
 assert(AwardXp(42,-12)==42);assert(AwardXp(-42,10)==10);assert(AwardXp(MaxXp-1,std::numeric_limits<Xp>::max())==MaxXp);assert(AwardXp(MaxXp,100)==MaxXp);
 assert(RestoreBandsOnLevelUp(70,1,3)==90);assert(RestoreBandsOnLevelUp(100,1,1000)==10090);
 std::cout<<"PASS: 1,000 exact level boundaries, 999 below-threshold boundaries, all milestone anchors, benefit monotonicity, saturation and healing cases\n";
}
