#include "EBMRecovery.h"
#include <cassert>
#include <iostream>
int main(){using namespace EBMRecovery; int cases=0;
for(int l=1;l<=1000;++l)for(int m: {0,1,27,100,1000,2147483647})for(int loot:{0,1,999,2147483647}){auto d=OnDeath(m,loot,7,l);assert(d.Paid<=m && d.Money+d.Paid==m && d.Paid<=Fee(l));assert(d.LostMoney==loot&&d.LostBundles==7&&d.Bands==EBMProgression::MaxBands(l));++cases;}
for(int b=1;b<100;++b)for(int s=0;s<4;++s)for(int u=0;u<4;++u){auto r=Heal(b,100,s,u);assert(r.Success==(s+u>0));if(r.Success){assert(r.Bands>b&&r.Bands<=100&&r.Secured+r.Unsecured==s+u-1);if(u)assert(r.Secured==s);}++cases;}
assert(!Heal(100,100,1,0).Success);assert(!Heal(0,100,1,0).Success);
assert(!Secure(2147483647,1,0,0).Success);assert(!Secure(0,0,2147483647,1).Success);auto a=Secure(20,10,2,3);assert(a.Success&&a.Money==30&&a.Bundles==5);assert(!Secure(-1,0,0,0).Success);
std::cout<<cases<<" recovery combinations passed\n";}
