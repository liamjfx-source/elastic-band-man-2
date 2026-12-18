#include "EBMCombat.h"
#include <cassert>
#include <iostream>
int main(){
    using namespace EBMCombat;
    int cases=0;
    for(int level=1;level<=1000;++level){
        for(int enemy: {1,50,250,1000}){
            for(int hp: {1,5,10000}){
                for(bool special: {false,true}){
                    auto miss=Resolve(level,enemy,hp,100,1,1,special);
                    assert(miss.damage==0 && miss.ElasticXp()==0 && miss.CapacityXp()==0);
                    auto hit=Resolve(level,enemy,hp,AccuracyPercent(level,enemy),100,EBMProgression::MaxHit(level),special);
                    assert(hit.damage>0 && hit.damage<=hp && hit.ElasticXp()==hit.damage*4 && !hit.critical);
                    auto crit=Resolve(level,enemy,hp,1,1,EBMProgression::MaxHit(level),special);
                    assert(crit.critical && crit.damage>=hit.damage && crit.damage<=hp);
                    ++cases;
                }
            }
        }
        assert(AttackInterval(level)>=.55 && AttackInterval(level)<=1.0);
        if(level>1)assert(AttackInterval(level)<AttackInterval(level-1));
    }
    float energy=100;assert(SpendSpecial(energy)&&energy==50);assert(SpendSpecial(energy)&&energy==0);assert(!SpendSpecial(energy)&&energy==0);
    assert(Recharge(energy,25)==50);assert(Recharge(50,1000)==100);assert(Recharge(50,-1)==50);assert(Recharge(50,std::numeric_limits<float>::infinity())==50);
    assert(AddLoot(std::numeric_limits<int>::max(),1000)==std::numeric_limits<int>::max());
    assert(Resolve(1,1,0,1,1,1,false).damage==0);
    std::cout<<cases<<" combat combinations plus energy, loot and interval checks PASS\n";
}
