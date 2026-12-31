#include "Player.h"
using namespace run;
using K=Kind;
using namespace bte::archive;

// Freeze the byte layout of the previous draft. Simulate both exact pages
// and a torn upgrade without shipping any local profile data.
Bytes v2(const Snapshot& s,uint64_t seq){
    auto page=encode(s,seq);
    if(page.size()!=1102)throw std::logic_error("review schema and migration");
    page.resize(1091);page[4]=2;
    uint32_t c=~0u;
    for(auto v:page){
        c^=v;
        for(int k=0;k<8;++k)c=(c&1)?(c>>1)^0xedb88320u:c>>1;
    }
    for(int k=0;k<4;++k)page.push_back(uint8_t((~c)>>(k*8)));
    return page;
}
struct Jig:Player {
    void kit(){
        opening(true);cycleAudit=true;
        go(2.63,0);check(!w.use(K::Drawer),"drawer cannot pull through feet");go(2.082,0.);
        use(K::Drawer,.073);check(!w.use(K::Balls),"drawer has to open");wait(.442);
        use(K::Balls);check(!s().p.tray&&s().p.ammo==ammoMax,"balls leave their nests");
        auto old=v2(w.snapshot(),19),fresh=encode(w.snapshot(),20);
        Snapshot r;Journal journal;
        check(journal.read(old,Bytes(fresh.begin(),fresh.end()-1),r)&&journal.sequence==19&&
              r.progress.tray==0&&!r.progress.cabinet&&!r.progress.jig&&!r.progress.home.roofed,
              "previous workshop remains loadable after a torn upgrade");
        check(journal.read(fresh,old,r)&&journal.sequence==20,"successful migration");
        use(K::Bin);
        check(s().p.tray==1&&s().p.ammo==ammoMax-1,"stock one");
        use(K::Tap);check(!w.use(K::Tap)&&s().p.tray==ammoMax,"wheel replenishes only empty nests");
        wait(.51);use(K::Balls);
        check(s().p.ammo==ammoMax&&s().p.tray==ammoMax-1,"partial refill respects capacity");
        for(int i=0;i<2;++i)use(K::Cabinet,.55);
        check(!w.use(K::Fuse),"fuse unreached in shut drawer");
        use(K::Cabinet,.125);check(!w.use(K::Fuse),"no reach through half opening");wait(.36);
        reload("open spares");go(2.07,.18);use(K::Fuse);check(!w.use(K::Fuse),"single fuse");
        use(K::Cabinet,.5);use(K::Drawer,.52);
        go(2.451,-1.602);use(K::Fold,.09);
        check(!w.get({K::First,Rig::Bench})&&!w.use(K::Fold),"posts not yet seated");
        wait(.82);reload("two posts fitted to repair cart");
        auto other=w.snapshot();other.progress.tray=ammoMax+1;
        check(!valid(other),"impossible stock");
    }
    void fire(bool roll){
        if(roll){
            go(2.46,-2.52);use(K::Trolley,.19);
            check(!w.get({K::First,Rig::Bench})&&!w.use(K::Trolley),"moving cart interlock");
            wait(1.45);
            go(4.158,-2.584,true);
        }else go(2.46,-2.52);
        auto pair=w.anchors(Rig::Bench);
        check(horizontal(pair.centre(),repairCart(roll?1.:0.))<1.e-8,"pair on actual rail stop");
        knot(Rig::Bench,roll);
        check(!w.use(K::Fold)&&!w.use(K::Trolley),"tied posts resist movement");
        reload("tied mobile support");go(2.421,-2.53);
        if(roll)go(4.163,-2.56,true);
        use({K::Sling,Rig::Bench});key(Action::Draw,1.24);key(Action::Assist);
        Curve prediction=w.preview();
        check(prediction.allowed&&prediction.first.camera==Camera::Door,"oblique arc");
        key(Action::Loose);wait(prediction.time+.08);
        check(s().down(Camera::Door)&&!s().down(Camera::Tracker)&&!s().down(Camera::Coolant),"actual alternate shot");
        reload("trolley camera hit");
    }
};
int main(){
    Jig p;p.kit();World start=p.w;
    for(bool roll:{false,true}){
        p.w=start;p.fire(roll);
    }
    p.w=start; p.go(2.53,-1.52);p.use(K::Fold,.91);
    p.check(!p.s().p.jig&&horizontal(p.w.anchors(Rig::Bench).centre(),pairFor(Rig::Bench).centre())<1.e-8,
            "brass posts return to bench");
    std::cout<<"Workshop two trolley shots, drawer interlocks, ball exchange, v2 recovery checks="<<p.checks<<"\n";
}
