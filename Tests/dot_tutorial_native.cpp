#include "EBMWoodlandGuideRules.h"
#include <cassert>
#include <cstdio>
using namespace EBMWoodlandGuide;
using namespace EBMAdventure;
using H=EHint; using D=EDestination;
static int Checks=0;
static void expect(const FSituation& s, H h, D d=D::None){auto goal=NextGoal(s);assert(goal.Hint==h);assert(goal.Destination==d);++Checks;}
int main(){
 FSituation s{};
 expect(s,H::Walk); s.Book.Record(Lesson::Move);
 expect(s,H::Launch); s.Book.Record(Lesson::Launch);
 expect(s,H::GatherLog,D::FallenLog);s.Book.Record(Lesson::Log);s.Bag.Logs=1;
 expect(s,H::GatherScrap,D::Scrap);s.Book.Record(Lesson::Scrap);s.Bag.Scrap=3;
 expect(s,H::Process,D::Sawmill);s.Book.Record(Lesson::Timber);s.Bag.Timber=2;s.Bag.Logs=0;
 expect(s,H::Craft,D::Bench);s.Book.Record(Lesson::Craft);s.Bag={};s.Bag.Axes=1;
 expect(s,H::Equip);s.Book.Record(Lesson::Equip);
 expect(s,H::FirstHit,D::Experiment);s.Book.Record(Lesson::Hit);
 expect(s,H::Defeat,D::Experiment);s.Book.Record(Lesson::Defeat);
 expect(s,H::FightAgain,D::Experiment);s.Bag.AtRisk=true;
 expect(s,H::Sell,D::Shop);s.bInCombat=true;expect(s,H::Escape);s.bInCombat=false;
 s.Book.Record(Lesson::Secure);s.Bag.AtRisk=false;s.Bag.CanUseBundle=true;
 expect(s,H::KeepBundle,D::Experiment);s.bHurt=true;expect(s,H::Heal);
 s.Book.Record(Lesson::Heal);s.Bag.CanUseBundle=false;
 expect(s,H::Settle);s.bAtRest=true;s.bWritable=false;expect(s,H::ReadOnly);
 s.bWritable=true;s.bSupportedPack=false;expect(s,H::UnsupportedPack);
 s.bSupportedPack=true;expect(s,H::Save);s.Book.Saved(false);expect(s,H::Save);
 s.Book.Saved(true);expect(s,H::ReturnToCamp,D::Camp);s.bAtCamp=true;
 expect(s,H::Reload);s.Book.Restored(s.Book.Earned);expect(s,H::Finished);
 for(Flags bits=0;bits<BeforeSave;++bits){FSituation p{};p.Book.Earned=bits;auto a=NextGoal(p);assert(a.Hint!=H::Finished);assert(a.Step<Lesson::Count);assert(p.Book.Earned==bits);++Checks;}
 FLaunchWitness w;assert(!w.Observe(1,100,100,true));++Checks;
 w.Arm(2,100);assert(!w.Observe(2.1,115,-1,true));assert(!w.Observe(2.2,115,10,false));assert(!w.Observe(2.3,110,10,true));assert(w.Observe(2.4,111,10,true));assert(!w.Observe(2.5,150,10,true));Checks+=5;
 w.Arm(4,100);assert(!w.Observe(5.51,150,10,true));assert(!w.Observe(5.52,160,10,true));Checks+=2;
 w.Arm(8,100);assert(!w.Observe(7.99,120,10,true));++Checks;
 std::printf("Woodland tutorial: %d portable assertions/cases passed (full lesson route, combat/loot, save gates, 2047 incomplete journal subsets and launch witness).\n",Checks);
}
