#include "EBMWoodlandRules.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace EBMWoodland;
int main() {
    static_assert(UniqueIds());
    int stations=0,resources=0,scrap=0,logs=0,enemy=0;
    for (const auto& b:Bindings) {
        const std::string_view role=b.Role;
        if (role=="station_use") {++stations;assert(b.Quantity==0);}
        else if (role=="resource") {++resources;assert(b.Quantity==1);}
        else {assert(role=="encounter_spawn");++enemy;}
        if(b.Type==Kind::Tree) ++logs;
        if(b.Type==Kind::Scrap) ++scrap;
    }
    assert(stations==5&&resources==6&&scrap==3&&logs==2&&enemy==1);
    assert(WithinLeash(1000,0,LeashCm));assert(!WithinLeash(1000.01,0,LeashCm));
    assert(WithinLeash(600,800,LeashCm));assert(!WithinLeash(800,800,LeashCm));
    assert(!WithinLeash(0,0,0));assert(!WithinLeash(0,0,-1));
    assert(!WithinLeash(std::numeric_limits<double>::infinity(),0,LeashCm));
    assert(!WithinLeash(0,0,std::numeric_limits<double>::quiet_NaN()));
    int cases=0;
    for(int x=-1100;x<=1100;x+=10)for(int y=-1100;y<=1100;y+=10){
        const bool expected=1LL*x*x+1LL*y*y<=1000000;
        assert(WithinLeash(x,y,LeashCm)==expected);++cases;
    }
    std::cout<<cases<<" leash grid checks and marker catalogue PASS\n";
}
