#pragma once
#include "BTEMount.h"
#include "../Core/BTEEncounters.h"
namespace bte::art::testhall {
void deck(Mill& m,double left,double right,double width,double z,bool edge=true);
void overhead(Mill& m,V at);
void pedal(Mill& m,V centre,Rig mech,std::string_view caption,bool standalone=true);
void podium(Mill& m);
void compressor(Mill& m);
void grid(Mill& m);
void turbines(Mill& m);
void cistern(Mill& m);
void generators(Mill& m);
void hearth(Mill& m);
void cage(Mill& m);
void records(Mill& m);
void drawing(Mill& m,V centre,V right,V up,double tall);
void print(Mill& m,V centre,bool desk);
void arc(Mill& m,V start,V end,double radius,unsigned seed);
void sparks(Mill& m,V p,double age,double spread,int count);
}
