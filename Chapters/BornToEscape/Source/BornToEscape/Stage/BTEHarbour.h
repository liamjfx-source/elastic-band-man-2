#pragma once
#include "BTEMount.h"
#include "../Core/BTEEncounters.h"
namespace bte::art::dock {
inline constexpr Ink masonry{0x6d4740,Finish::Brick}, soot{0x44373b,Finish::Brick},
  roofTile{0x324849,Finish::Slate}, runnel{0x183c51,Finish::Water}, lightSteel{0x90a6ab,Finish::Steel};
void smokestack(Mill& m,V base,double tall,int seed,bool cloud);
void cranes(Mill& m,V p,double reach,double angle,double elevation);
void chopper(Mill& m,V origin,double radius,int id);
void search(Mill& m,V p,V direction,double breadth,double throwLen);
void vapour(Mill& m,V spout,double size,int seed);
void beacons(Mill& m,V end);
void harbourBlock(Mill& m,int seed,V dimensions,bool rich);
void squall(Mill& m,V centre,double w,double h,double depth,int density);
void lampPost(Mill& m,V root);
void steamPipe(Mill& m,V root,Ink colour);
void hall(Mill& m,double width,double high,bool close);
void sky(Mill& m,V centre,bool morning);
void nightEstuary(Mill& m);
void lamplight(Mill& m,V p,double strength);
void trains(Mill& m,V start,double yaw,bool far);
void scout(Mill& m,int id);
void river(Mill& m,V p,double dx,double dy,Ink water,bool coast);
}
