#include "CoilSkiMotion.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
using namespace CoilSki;
static int checks=0;
static void valid(const Frame& f) {
 float sum=0;
 assert(std::isfinite(f.Coverage) && f.Coverage>=0 && f.Coverage<=1);
 assert(f.KitFrame>=0 && f.KitFrame<=Mark::Complete);
 for(const auto& s:f.Samples){assert(std::isfinite(s.T) && s.T>=0 && s.T<=1 && std::isfinite(s.Weight) && s.Weight>=0);sum+=s.Weight;}
 assert(!f.Any() || std::abs(sum-1.f)<1.e-4f);
 ++checks;
}
static Frame drive(Player& p,Input in,int steps=60,float dt=1.f/60.f) { Frame f;for(int i=0;i<steps;++i){f=p.Advance(in,dt);valid(f);}return f; }
int main() {
 static_assert(Count==26); static_assert(Clips[Index(Action::Fit)].Intervals==144); static_assert(Duration(Action::Fit)==4.8f);
 Player p; Input i; i.Supported=true;
 assert(!drive(p,i).Any());
 i.Equipment=Kit::Carry;i.Speed=0;assert(drive(p,i).Weight(Action::Carry)>.99f);
 i.Speed=250;assert(drive(p,i).Weight(Action::CarryWalk)>.99f);
 i.Speed=600;assert(drive(p,i).Weight(Action::CarryRun)>.99f);
 i.Speed=0;i.Equipment=Kit::Mounted;
 auto f=p.Advance(i,1.f/60.f);valid(f);assert(f.Transition && f.Weight(Action::Fit)>.99f);
 float old=f.KitFrame;f=drive(p,i,80);assert(f.Transition && f.KitFrame>old);
 i.Equipment=Kit::Carry;f=p.Advance(i,1.f/60);valid(f);assert(f.Transition && f.Weight(Action::Remove)>.99f);
 f=drive(p,i,300);assert(!f.Transition && f.KitFrame==0);
 i.Equipment=Kit::Mounted;f=drive(p,i,330);assert(!f.Transition && f.KitFrame==Mark::Complete && f.Weight(Action::Ready)>.99f);
 i.Speed=300;f=drive(p,i);assert(f.Weight(Action::Glide)>.9f);
 i.Speed=1300;f=drive(p,i);assert(f.Weight(Action::Tuck)>.9f);
 i.Speed=700;i.Steering=-1;f=drive(p,i,180);assert(f.Weight(Action::CarveLeft)>.5f && f.Weight(Action::CarveRight)==0);
 i.Steering=1;f=drive(p,i,180);assert(f.Weight(Action::CarveRight)>.5f && f.Weight(Action::CarveLeft)==0);
 i.Steering=0;i.Brake=true;i.Speed=200;f=drive(p,i,180);assert(f.Weight(Action::Plough)>.8f);
 i.Speed=900;f=drive(p,i,180);assert(f.Weight(Action::CheckRight)+f.Weight(Action::CheckLeft)>.8f);
 i.Brake=false;i.Powder=true;f=drive(p,i,180);assert(f.Weight(Action::Powder)>.7f);
 i.Powder=false;i.LipLoad=1;f=drive(p,i,60);assert(f.Weight(Action::Load)>.95f);
 i.Supported=false;i.Vertical=240;i.LipLoad=0;bool takeoff=false,air=false;for(int j=0;j<25;++j){f=p.Advance(i,1.f/60);valid(f);takeoff|=f.Weight(Action::Takeoff)>.1f;air|=f.Weight(Action::Air)>.1f;}assert(takeoff&&air);
 i.Vertical=-280;i.LandingIn=.02f;f=drive(p,i,8);assert(f.Weight(Action::Reach)>.5f);
 i.Supported=true;i.Vertical=0;f=drive(p,i,1);assert(f.Weight(Action::Land)>.1f);
 i.OtherAction=true;assert(!drive(p,i).Any());
 i.OtherAction=false;i.Equipment=Kit::Stowed;assert(!drive(p,i).Any());
 i.Equipment=Kit::Mounted;i.Discontinuity=true;f=drive(p,i,1);assert(f.KitFrame==Mark::Complete&&!f.Transition);i.Discontinuity=false;
 i.Speed=std::numeric_limits<float>::quiet_NaN();assert(!p.Advance(i,.01f).Any());
 for(Ride ride:{Ride::Chair,Ride::Cabin}) {
   Seat s;s.Vehicle=ride;s.State=Stage::Boarding;s.Progress=.5f;
   assert(!Passenger(s).Any());s.Confirmed=true;auto g=Passenger(s);valid(g);assert(g.Any()&&g.Equipment==Kit::Stowed);
   s.State=Stage::Rising;s.Progress=.8f;s.ExitCleared=false;g=Passenger(s);valid(g);assert(g.Weight(ride==Ride::Chair?Action::ChairRide:Action::CabinRide)>.99f);
   s.ExitCleared=true;g=Passenger(s);valid(g);assert(g.Weight(ride==Ride::Chair?Action::ChairExit:Action::CabinExit)>.99f);
 }
 std::cout<<"Ski motion: "<<checks<<" finite normalized frame checks; carry, reversible fit, glide, tuck, both carves, both brake styles, powder, lip, flight, impact, priority, stow, seat clearance passed\n";
}
