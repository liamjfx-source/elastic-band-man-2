#pragma once
#include "BTEFoundry.h"
namespace bte::art {
struct Production {
    SetPieces scene{};
    Room room=Room::Chamber;
    // The workshop boss and chase have one resident set across the launch.
    // Group identities and component arrays stay intact until the bridge.
    static Room setFor(Room location){return location==Room::Pursuit?Room::Collector:location;}
    void build(Room where,int quality=2);
    void prologue(int quality=2);
    void moving(const World& w,SetPieces& parts,int quality=2)const;
};
Cue cueFor(const World& w,double vocal=0.);
void gym(Mill& m);
void liftEntrance(Mill& m);
void chamber(Mill& m,bool broadcast=false);
void atelier(Mill& m);
void architecture(Mill& m,Room r);
void gallery(Mill& m,Room r);
void skyline(Mill& m,int radius);
void suspension(Mill& m,bool water=true);
void ladderQuay(Mill& m);
void shore(Mill& m,Room room);
void equipment(Mill& m,Room r);
void animated(Mill& m,const World& w);
void broadcast(Mill& m,const World& w);
void pump(Mill& m,V p,double size,Ink paint);
void pipeRack(Mill& m,V a,V b,double radius,Ink c,int brackets);
void gauge(Mill& m,V p,double r,double value);
void articulated(Mill& m,V p,bool flip=false);
void locker(Mill& m,V p,int rows,int cols,Ink skin);
void drawer(Mill& m,V p,double width,double depth,Ink paint,bool isLive,bool spare=false,bool hopper=false);
void loopSpool(Mill& m,V p,double r,double height,Ink rubber);
void toolbox(Mill& m,V p,Ink color);
void teacup(Mill& m,V p);
void vise(Mill& m,V p);
void tap(Mill& m,V p,double radius,Ink color);
void ballTray(Mill& m,Room r,V p);
void bulletLamp(Mill& m,V p,Ink color);
void cable(Mill& m,V a,V b,double sag,Ink c,double r=.018);
void mechanism(Mill& m,Rig r);
void watchman(Mill& m,Camera c);
void bollard(Mill& m,V p,double z);
void cart(Mill& m,Room r);
void gripArm(Mill& m,V a,V b,double r,Ink base);
void wheel(Mill& m,V p,V n,double radius,Ink color);
void keyLight(Mill& m,V p,double r,Ink color);
void shackle(Mill& m,V p,int side);
void notepad(Mill& m,V p);
void station(Mill& m,V p,double width,double depth,Ink paint);
void pliers(Mill& m,V p);
void hammer(Mill& m,V p);
void wrenches(Mill& m,V p,double w);
void brassFrame(Mill& m,V p,V size,Ink paint);
void logbook(Mill& m,V p);
void spiral(Mill& m,V a,V b,double turnRadius,double thickness,double turns,Ink ink);
void supply(Mill& m,V p);
void rubber(Mill& m,const World& w,Rig r);
void label(Mill& m,V p,std::string_view name,double h,Ink c);
}
