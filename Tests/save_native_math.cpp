#include "EBMSaveRules.h"
#include <cassert>
#include <iostream>
#include <limits>
int main(){
    using namespace EBMSaveRules;
    EBMProgression::Xp xp[6]{};
    assert(ValidFields(1,1,xp,6,100,0,0,0,100));
    assert(!ValidFields(2,1,xp,6,100,0,0,0,100));
    assert(!ValidFields(1,0,xp,6,100,0,0,0,100));
    assert(!ValidFields(1,1,xp,5,100,0,0,0,100));
    assert(!ValidFields(1,1,xp,6,0,0,0,0,100));
    assert(!ValidFields(1,1,xp,6,100,0,-1,0,100));
    assert(!ValidFields(1,1,xp,6,100,0,0,0,std::numeric_limits<float>::quiet_NaN()));
    int cases=0;
    for(int level=1;level<=1000;++level){
        xp[1]=EBMProgression::RequiredXp(level);
        const int max=EBMProgression::MaxBands(level);
        assert(ValidFields(1,1,xp,6,max,0,99,2,50));
        assert(!ValidFields(1,1,xp,6,max+1,0,99,2,50));
        ++cases;
    }
    for(int a=0;a<100;++a)for(int b=0;b<100;++b){
        assert(Latest(a,b)==(a==0&&b==0?-1:a>=b?0:1));
        assert(WriteSlot(a,b)==(a==0&&b==0?0:a>=b?1:0));
        assert(NextSequence(a,b)==(a>b?a:b)+1);
        ++cases;
    }
    assert(NextSequence(MaxSequence,0)==0);
    xp[3]=EBMProgression::MaxXp+1;
    assert(!ValidFields(1,1,xp,6,100,0,0,0,0));
    std::cout<<cases<<" save validation and rotation combinations PASS\n";
}
