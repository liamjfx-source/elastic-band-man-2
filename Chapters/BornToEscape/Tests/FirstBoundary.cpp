// First-slice link guard. This test must stop at the workshop door. Never linked in Unreal.
#include "Core/BTEWorld.h"
#include <cstdlib>
namespace bte {
void World::lateLayout(){std::abort();} void World::lateScene(){std::abort();}
void World::lateTick(){std::abort();} bool World::lateAction(const Node&){std::abort();}
bool World::lateOpen()const{std::abort();} Tip World::lateTip()const{std::abort();}
void World::crossCheck(){if(s.room()>Room::Workshop)std::abort();}
double World::support(V)const{return 0;} bool World::swingFree(V)const{return true;}
V World::candidate()const{std::abort();}
}
