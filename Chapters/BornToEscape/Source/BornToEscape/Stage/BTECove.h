#pragma once
#include "BTEHarbour.h"
namespace bte::art::cove {
constexpr Ink bark{0x654328,Finish::Timber},needles{0x485e2e,Finish::Foliage},lichen{0x9eac51,Finish::Foliage},
    moss{0x788e39,Finish::Foliage},cloth{0xdaa051,Finish::Cloth},sand{0xe5c697,Finish::Slate},
    gneiss{0x776f64,Finish::Slate},bunting{0xcc5d79,Finish::Foliage},twine{0xd2ae78,Finish::Cloth},
    rope{0xb89161,Finish::Cloth},linen{0xecd3a2,Finish::Cloth},ocean{0x237b8a,Finish::Water};
void lantern(Mill& m,V root,double scale,bool lit,bool supplied=true);
void seat(Mill& m,V p);
void shack(Mill& m);
void craftTable(Mill& m);
void seaBirds(Mill& m,bool sailing);
void beach(Mill& m,bool near);
void cliffWalk(Mill& m);
void rocks(Mill& m,V origin,V extent,int seed);
void pineTree(Mill& m,V at,double size,int seed,bool close);
void velvet(Mill& m,V p,int seed,int leaves);
void islandClutter(Mill& m);
void firepit(Mill& m);
void newTitle(Mill& m);
void plots(Mill& m);
void crate(Mill& m,V here,double angle,Ink wood,bool preview);
void crown(Mill& m,V c,V half,int seed,bool near);
void field(Mill& m);
}
