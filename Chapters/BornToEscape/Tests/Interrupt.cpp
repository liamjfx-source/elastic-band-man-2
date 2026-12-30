#include "Finish.h"
#include <limits>
using namespace run;
using namespace bte::archive;

// Staging bytes are invisible until publish. Also simulate a file API which
// leaves any prefix of the new page visible, including a zero-byte page.
struct Interrupt:EndToEnd {
    int prefixes=0,resumes=0,watched=0;
    void stable(const Snapshot& a,const Snapshot& b){
        for(int previous:{0,1}){
            Bytes disk[2];
            disk[previous]=encode(a,126);Bytes next=encode(b,127);
            check(!next.empty()&&next.size()==disk[previous].size(),"encodable page");
            auto last=disk[previous];
            for(size_t cut=0;cut<=next.size();++cut){
                disk[1-previous].assign(next.begin(),next.begin()+cut);
                Journal j;Snapshot restored;bool full=cut==next.size();
                check(j.read(disk[0],disk[1],restored),"missing last good page");
                check(j.slot==(full?1-previous:previous)&&j.next()!=j.slot,"next write preserves winner");
                check(encode(restored,j.sequence)==(full?next:last),"partial state leaked");
                if(!full){
                    int target=j.next();disk[target]=next;
                    check(j.commit(next,disk[target])&&j.slot==target&&disk[previous]==last,"lost good page on repair");
                    ++prefixes;
                }
            }
        }
    }
    World suspend(){
        auto paused=w;
        Director d;d.reset(paused);d.focusLost(paused);
        check(paused.state().paused,"application suspend");
        const auto data=encode(paused.snapshot(),34);Snapshot loaded;
        World fresh;Journal j;
        check(!data.empty()&&j.read({},data,loaded)&&j.slot==1&&fresh.resume(loaded),"suspend and reload");
        check(!fresh.state().paused&&fresh.state().hand.mode==Work::Free&&!fresh.state().recover,
              "gesture or old failure on restart");
        check(encode(fresh.snapshot(),34)==data,"unstable cold page");++resumes;
        return fresh;
    }
    void practice(){
        key(Action::Skip);use(K::Vice);use(K::Spool);auto free=w.snapshot();
        key(Action::Select);use({K::First,Rig::Cuff});
        auto reset=suspend();
        check(!reset.state().safe(Rig::Cuff)&&reset.state().p.spare==1&&
              !reset.state().p.free,"single hook disables nothing");
        stable(free,w.snapshot());
        use({K::Second,Rig::Cuff},.53);
        check(!suspend().state().safe(Rig::Cuff),"unconfirmed second end");
        use({K::Second,Rig::Cuff});use(K::Release,1.06);
        go(.15,-2.49);go(5.33,-3.11);
        auto main=w.snapshot();use(K::Training,1.01);
        auto verify=[&](){
            World saved=suspend();
            auto shadow=main;
            shadow.progress.lessons=s().p.lessons;shadow.revision=w.revision();
            check(encode(saved.snapshot(),5)==encode(shadow,5),"practice leaked stock or lift state");
        };
        verify();wait(1.71);use({K::Drill,index(Lesson::Reach)});
        go(2.,-3.834);knot(Rig::Cushion);
        check(s().p.spare==capacity-1&&s().p.lessons&&s().p.ammo!=main.progress.ammo,"used different stock");
        verify();auto prev=w.snapshot();key(Action::LeaveTraining,1.012);verify();wait(1.59);
        check(s().room()==Room::Chamber,"returned to chamber");verify();
        stable(main,prev);stable(prev,w.snapshot());
        auto again=suspend();
        w=again;go(.15,-2.49);go(5.33,-3.11);use(K::Training,2.67);
        check(s().room()==Room::Training&&s().p.lessons==prev.progress.lessons,"repeatable lift access after reload");
    }
    void wrist(){
        w=World{};lab(true,false);auto entry=w;
        go(.52,-2.68,true);go(3.37,-2.68,true);go(4.6,-3.2,true);
        phase(Boss::NetAim,1.46);go(4.6,-1.73,true);phase(Boss::Reach);go(4.6,-3.2,true);
        phase(Boss::Snag);knot(Rig::ClawL);phase(Boss::Exposed);
        auto before=w.snapshot();use(K::Cable);
        check(milestone(before.progress,s()),"first arm must flush now");stable(before,w.snapshot());
        auto complete=w.snapshot();w=suspend();
        go(.52,2.68,true);go(3.37,2.68,true);go(6.6,3.2,true);
        phase(Boss::NetAim,1.46);go(6.6,1.73,true);phase(Boss::Reach);go(6.6,3.2,true);
        phase(Boss::Snag);int loops=s().p.spare;
        key(Action::Select);use({K::First,Rig::ClawR});
        auto partial=suspend();
        check(partial.state().p.boss.stage==1&&partial.state().safe(Rig::ClawL)&&
            !partial.state().safe(Rig::ClawR)&&partial.state().p.spare==loops&&
            partial.state().p.boss.phase==Boss::Seek,"partial second arm altered progress");
        partial.advance(1.);
        check(partial.state().p.boss.phase==Boss::Seek&&partial.state().active(),"attack before settling");
        stable(complete,w.snapshot());
        use({K::Second,Rig::ClawR},.48);use({K::Second,Rig::ClawR},0.);
        // Interrupt on every simulation tick through the payment, spring
        // attempt and pop-open. No refund, lost payment, or stuck second arm.
        for(int i=0;i<106;++i){
            auto restored=suspend();
            check(restored.state().safe(Rig::ClawR)&&restored.state().p.spare==loops-1,"lost wrist payment");
            restored.advance(1.05);
            check(restored.state().p.boss.phase==Boss::Exposed&&restored.get(K::Cable)&&
                restored.state().mech(Rig::ClawR).stops==1,"resumed jam cannot open");
            wait(tick);
        }
        w=suspend();go(.52,2.68,true);go(3.37,2.68,true);go(6.6,3.2,true);
        use(K::Cable);check(s().p.boss.phase==Boss::Down&&s().p.spare==loops,"actual plug after restart");
        auto invalid=w.snapshot();invalid.progress.boss.stage=0;
        check(!w.resume(invalid),"wrong arm count rejected");
        w=entry;collector();skyline();bridge();
    }
    void homeCases(){
        go(11.92,0.);use(K::Deed);
        auto deedPage=w.snapshot();Bytes a=encode(deedPage,41),b;
        go(10.91,2.184);use({K::Branch,1});
        auto one=w.snapshot();stable(deedPage,one);
        b=encode(one,42);b.resize(702);
        Journal pages;Snapshot load;World recovered;
        check(pages.read(a,b,load)&&pages.next()==1&&recovered.resume(load),"first torn gather");
        check(recovered.state().p.home.timber==0&&recovered.get({K::Branch,1}),"bundle lost or double-counted");
        w=recovered;go(11.92,0.);go(10.91,2.184);use({K::Branch,1});b=encode(w.snapshot(),42);
        check(b==encode(one,42)&&pages.commit(b,b)&&pages.next()==0&&a==encode(deedPage,41),
              "repair overwrote last good generation");
        go(8.95,1.77);use({K::Branch,0});auto two=w.snapshot();stable(one,two);
        a=encode(two,43);a.resize(999);Journal restart;
        check(restart.read(a,b,load)&&restart.next()==0&&recovered.resume(load),"second torn gather");
        check(recovered.state().p.home.timber==2&&!recovered.get({K::Branch,1})&&
              recovered.get({K::Branch,0}),"wrong harvested resources after second fault");
        w=recovered;go(11.92,0.);go(8.95,1.77);use({K::Branch,0});a=encode(w.snapshot(),43);
        check(restart.commit(a,a)&&b==encode(one,42)&&a==encode(two,43),"second repair provenance");
        go(14.025,3.186);use(K::Tools);use(K::Plan);auto materials=w.snapshot();use(K::Build);
        key(Action::Rotate);stable(materials,w.snapshot());w=suspend();
        check(s().p.home.packed&&!s().p.home.chest&&s().p.home.timber==1&&s().p.home.used==3,
              "pending first placement must keep kit");
        go(11.59,0);go(14.24,3.384);use(K::Build);go(14.12,.62);go(15.13,.62);key(Action::Rotate);
        use(K::Place);use(K::Stow);auto full=w.snapshot();use(K::Move);go(14.719,.214);go(15.499,.214);
        key(Action::Rotate);check(w.canPlace(),"valid unconfirmed spot");
        check(distance(s().p.home.at,w.candidate())>.24&&s().angle!=full.progress.home.angle,"distinct rotated preview");
        stable(full,w.snapshot());auto old=suspend();auto& h=old.state().p.home;
        check(h.chest&&!h.packed&&h.angle==full.progress.home.angle&&
              distance(h.at,full.progress.home.at)<1.e-6&&h.stash==1&&h.stored&&!h.timber&&h.used==3,
              "unconfirmed chest relocation changed committed inventory");
        use(K::Place);auto moved=suspend();
        check(moved.state().p.home.stash==1&&distance(moved.state().p.home.at,h.at)>.24&&
              moved.state().p.home.used==3,"relocation commits exactly once");
        auto malformed=full;
        malformed.progress.home.timber=std::numeric_limits<int>::max();
        check(!w.resume(malformed),"integer overflow");
        malformed=full;malformed.progress.home.at.z=506.;
        check(!w.resume(malformed),"floating chest");
        malformed=full;malformed.progress.home.angle=.31;
        check(!w.resume(malformed),"off-grid chest");
        malformed=full;malformed.progress.home.plan=false;
        check(!w.resume(malformed),"no plan behind craft");
        check(encode(full,0).empty()&&encode(full,UINT64_MAX).empty(),"reserved generation");
        Journal conflict;check(!conflict.read(encode(full,45),encode(two,45),load),"conflicting generation");
    }
    void watch(){
        capture=[&](Player& p){
            if(p.s().intro())return;
            auto a=p.w.snapshot();
            if(!valid(a))check(false,"unsaveable frame");
            ++watched;
        };
        practice();wrist();homeCases();
        std::cout<<"Interruptions: "<<resumes<<" suspend snapshots, "<<prefixes<<" interrupted writes, "
                 <<watched<<" safe frame snapshots, "<<checks<<" checks\n";
    }
};
int main(){Interrupt{}.watch();}
