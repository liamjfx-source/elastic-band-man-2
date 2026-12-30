#pragma once
#include "BTEStage.h"
namespace bte::art {
// A room is built in authored local metres. Move an entire group tree without
// baking offsets into pivots of doors, helicopter rotors, or watches.
void placeAll(SetPieces& into,SetPieces&& local,V shift);
void compress(SetPieces& art);
void cityChase(Mill& m);
void sentinel(Mill& m);
void terminal(Mill& m);
void escapeEffects(Mill& m,const World& w);
void sentinelEffects(Mill& m,const World& w);
void islandEffects(Mill& m,const World& w);
void protest(Mill& m,bool studio);
void parade(Mill& m,bool studio);
void crossing(Mill& m);
void estuary(Mill& m);
void boat(Mill& m,V anchor,bool moving);
void coast(Mill& m,bool full);
void labCast(Mill& m);
void distantCity(Mill& m);
void weather(Mill& m,Room r);
void audience(Mill& m,const World& w);
void cloudDeck(Mill& m,V axis,bool dawn);
}
