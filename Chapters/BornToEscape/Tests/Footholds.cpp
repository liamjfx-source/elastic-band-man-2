#include "Finish.h"
#include "Core/BTEPerformance.h"
namespace run {
struct Footholds:EndToEnd{
    void unsafe(double x,double y=0.){
        V spot{x,y,0};spot.z=w.floor(spot);
        check(!w.travel(spot).allowed,"no promise of a safe landing at "+std::to_string(x));
    }
    void sleep(){
        check(s().resting()&&!s().active(),"bed cue started");
        auto receipt=archive::encode(w.snapshot(),13);
        auto skip=w;World cold;
        check(cold.resume(w.snapshot())&&cold.state().active()&&!cold.state().resting(),"rest is cosmetic on disk");
        check(skip.act({Action::Skip})&&skip.state().active(),"waking is optional");
        check(archive::encode(skip.snapshot(),13)==receipt&&archive::encode(cold.snapshot(),13)==receipt,"cold and skip resolve to same campsite");
        check(!w.act({Action::Jump})&&!w.use(K::Move),"leave the inventory alone during sleep");
        double r=s().clock.rest;
        key(Action::Pause,.87);check(s().clock.rest==r,"sleep can pause");key(Action::Pause,0.);
        Director d;
        wait(1.57,{X});auto rest=directCoil(w,d);
        check(rest.somersault<-1.54&&distance(s().pos,sleepHere)<.001,"body, not the save point, lies down");
        wait(r-1.50);
        check(s().active()&&!s().resting()&&std::abs(directCoil(w,d).somersault)<.001,"wake up");
        check(archive::encode(w.snapshot(),13)==receipt,"no new reward or lost item");
    }
    void play(){
        continuous=true;escape(true);unsafe(6.42);press();unsafe(5.43);grid();
        unsafe(8.);unsafe(11.15);turbine();flood(false);
        unsafe(4.74);unsafe(7.1);current();unsafe(6.21);burner();
        auto empty=w.snapshot();empty.progress.spare=0;
        check(w.resume(empty),"arrive with no spare bands");
        go(1.632,.14);use(K::Brake,.18);use(K::Hook,1.75);
        check(s().pose.motion==Motion::Ground&&s().pos.z>2.5,"reached service ledge");
        auto refill=w.get(K::Spool);
        check(refill&&distance(refill->p,rescueSpool)<.001,"a reel on the beam, not at the bottom");
        use(K::Spool);check(s().p.spare>0,"can finish emergency catch");
        unsafe(1.4);unsafe(10.8);
        knot(Rig::Catch);use({K::Hook,1},1.82);exit(Room::Archive);
        file();collector();skyline();
        unsafe(7.02);unsafe(9.02);bridge();
        unsafe(.91,3.43);home();sleep();
        std::cout<<"footholds and rest checks="<<checks<<"\n";
    }
};
}
int main(){run::Footholds f;f.play();}
