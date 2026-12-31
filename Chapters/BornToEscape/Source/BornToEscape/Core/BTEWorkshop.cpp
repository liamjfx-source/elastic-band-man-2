#include "BTEWorld.h"
namespace bte {
void World::fittings(Rig r,double reach){
    auto pair=anchors(r);
    node({Kind::First,r},pair.a,pair.launcher?"Brass post":"Release arm",reach);
    node({Kind::Second,r},pair.b,pair.launcher?"Brass post":"Fixed hook",reach);
    if(pair.useGuide)node({Kind::Guide,r},pair.guide,"Guide wheel",reach);
    if(pair.launcher&&tied(s.p,r))node({Kind::Sling,r},pair.centre(),
        r==Rig::Giant?"Climb into the sling":"Load a ball",2.24);
}
void World::scene(){
    using K=Kind;
    if(s.room()==Room::Chamber){
        node(K::Vice,{1.72,-.97,1.09},s.p.clamp?"Open the brass clamp":"Close the clamp",3.);
        node(K::Spool,{1.76,-1.2,1.15},s.p.found?"Refill spare loops":"Reach for a spare loop",3.);
        node(K::ToggleLamp,{1.86,1.15,1.23},s.p.lamp?"Switch lamp off":"Switch lamp on",3.3);
        node(K::TurnReel,{1.94,-1.51,1.12},"Turn the reel",3.4);
        node(K::Notes,{1.64,.99,1.02},"Read the lab notes",3.);
        node(K::Release,{1.65,.73,1.12},"Press the open-cuff button",3.);
        fittings(Rig::Cuff,3.1);
        if(s.p.free)node(K::Training,practiceLift+V{0,-.92,1.04},"Training room downstairs",2.48);
        if(s.p.free)node({K::Catch,Rig::Cuff},{3.07,1.92,1.0},"Lock the safety catch");
    }
    if(s.room()==Room::Workshop){
        node(K::Drawer,{3.09-.45*ease(s.clock.drawer),-.53,.69},s.p.drawer?"Close drawer":"Open drawer");
        if(s.clock.drawer>.91&&s.p.drawer){
            if(s.p.tray&&s.p.ammo<ammoMax)
                node(K::Balls,{2.802,-.53,.821},"Take practice balls");
            if(s.p.tray<ammoMax){
                if(s.p.ammo)node(K::Bin,{2.676,-.89,.784},"Put one ball back");
                node(K::Tap,{2.683,-.113,.78},"Restock from hopper");
            }
        }
        node(K::Cabinet,{3.018-.45*ease(s.clock.cabinet),.62,.685},s.p.cabinet?"Close spares drawer":"Open spares drawer");
        if(s.clock.cabinet>.96&&s.p.cabinet&&!s.p.fuse)
            node(K::Fuse,{2.784,.62,.739},"Take the fuse");
        node(K::Spool,{3.39,-1.19,1.17},"Refill spare loops");
        node(K::ToggleLamp,{3.45,1.23,1.14},s.p.lamp?"Switch lamp off":"Switch lamp on");
        node(K::Radio,{3.61,1.56,1.12},s.p.radio?"Quiet the radio":"Tune to Freedom Bridge");
        auto& c=s.clock;
        if(c.cart==0.||c.cart==1.){
            if(c.transfer==0.||c.transfer==1.){
                if(!tied(s.p,Rig::Bench)){
                    node(K::Trolley,repairCart(c.cart)+V{-.49,0,.98},s.p.cart?"Park beside workbench":"Roll to second stripe");
                    if(!s.p.cart)node(K::Fold,{3.227,-1.613,1.063},s.p.jig?"Fit posts to bench":"Fit posts to trolley");
                }
                fittings(Rig::Bench);
            }
        }else if(!s.p.jig)fittings(Rig::Bench);
    }
}
bool World::interact(const Node& n){
    using K=Kind;auto& p=s.p;K k=n.key.kind;
    if(k==K::Training)return training();
    if(isEnd(k)||k==K::Guide)return bind(n);
    if(k==K::Sling)return load(n);
    if(k==K::Pickup){
        if(p.ammo>=ammoMax)return reject("Your ball pouch is full.");
        s.balls.erase(s.balls.begin()+n.key.item);++p.ammo;contact(n.p,Sound::Pickup);changed();return true;
    }
    if(task(s.hand.mode))return reject("Tie the loop or cancel first.");
    if(loaded(s.hand.mode))return reject("Relax the sling before doing that.");
    Sound cue=Sound::Click;
    switch(k){
    case K::Vice:
        if(p.found)return reject("The clamp is empty.");
        p.clamp=!p.clamp;cue=Sound::Latch;break;
    case K::Spool:
        if(s.room()==Room::Chamber&&p.clamp)return reject("Release the little brass clamp first.");
        if(p.spare>=capacity)return reject("Your loops are full.");
        if(!p.found){p.found=true;++p.spare;}else p.spare=capacity;
        p.reel=!p.reel;cue=Sound::Unwind;break;
    case K::ToggleLamp:p.lamp=!p.lamp;break;
    case K::TurnReel:p.reel=!p.reel;cue=Sound::Whirr;break;
    case K::Notes:p.notes=true;s.clock.pageTurn=1.;say("Test 001. Hold the lever with a loop. Press the open cuff.",6.5);cue=Sound::Page;break;
    case K::Release:
        if(s.mech(Rig::Cuff).attempt>0)return reject("Let it spring back.");
        lever(Rig::Cuff);cue=Sound::Hydraulic;break;
    case K::Catch:
        if(s.room()==Room::Press){
            if(!s.safe(Rig::West)||!s.safe(Rig::East)||s.pos.x<9.4)return reject("Secure both sides and cross first.");
            setCatch(Rig::West);setCatch(Rig::East);
        }else setCatch(n.rig());
        cue=Sound::Latch;break;
    case K::Drawer:case K::Cabinet:{
        bool& opened=k==K::Drawer?p.drawer:p.cabinet;
        if(!opened&&s.room()==Room::Workshop&&s.pos.x>2.345&&s.pos.x<3.1&&
            std::abs(s.pos.y-(k==K::Drawer?-.53:.62))<.807)
            return reject("Step back to pull the drawer out.");
        opened=!opened;cue=Sound::Slide;break;}
    case K::Balls:
        if(p.ammo>=ammoMax)return reject("The pouch is full.");
        if(s.room()==Room::Workshop){
            int batch=std::min(ammoMax-p.ammo,p.tray);
            if(!batch)return reject("Turn the little wheel to refill it.");
            p.tray-=batch;p.ammo+=batch;
        }else p.ammo=ammoMax;
        cue=Sound::Pickup;break;
    case K::Bin:
        if(!p.ammo||p.tray>=ammoMax)return false;
        --p.ammo;++p.tray;cue=Sound::Knock;break;
    case K::Tap:
        if(p.tray>=ammoMax)return false;
        p.tray=ammoMax;s.clock.feed=.62;cue=Sound::Whirr;break;
    case K::Fold:
        if(s.room()==Room::Island)return homeAction(n);
        if(p.cart||s.clock.cart>0.||tied(p,Rig::Bench))return false;
        p.jig=!p.jig;cue=Sound::Latch;
        say(p.jig?"Two posts on the trolley. Roll it or tie here.":"Brass posts locked on the bench.",3.25);break;
    case K::Radio:p.radio=!p.radio;cue=Sound::Crackle;break;
    case K::Fuse:p.fuse=true;cue=Sound::Pickup;say("A good fuse. Keep it for the lift.",3.6);break;
    case K::Trolley:
        if(s.room()!=Room::Workshop)return lateAction(n);
        if(tied(p,Rig::Bench))return reject("Untie the loop before you roll the trolley.");
        if(std::abs(s.pos.y+2.54)<.4+playerRadius&&s.pos.x>4.14-.535-playerRadius&&s.pos.x<5.83+.535+playerRadius)
            return reject("Stand behind the handle or beside the rail.");
        p.cart=!p.cart;cue=Sound::Slide;break;
    default:return s.room()==Room::Training?lessonUse(n):lateAction(n);
    }
    contact(n.p,cue);changed();return true;
}
bool World::open()const{
    if(s.room()==Room::Training)return false;
    if(s.room()==Room::Chamber)return s.p.free;
    if(s.room()==Room::Workshop)return s.down(Camera::Door);
    return lateOpen();
}
std::string World::verb(Key k)const{
    auto* n=get(k);if(!n)return "";
    auto w=s.hand.mode;
    if(isEnd(k.kind)){
        if(tied(s.p,n->rig()))return "Untie loop";
        if(w==Work::Draping)return "Wind round this end";
        if(w==Work::Wound)return s.hand.wound<1.?"Winding...":"Secure the loop";
        return w==Work::Selected?"Attach first end":"Choose a loop";
    }
    if(k.kind==Kind::Guide)return "Pass round wheel";
    if(k.kind==Kind::Sling&&loaded(w))return w==Work::Drawing?"Release":"Pull back";
    return n->label;
}
Tip World::bindTip(Rig r,const char* why)const{
    const auto& t=s.hand;
    if(!s.p.spare)return {"Take a loop from the striped reel.",Kind::Spool,why};
    if(t.mode==Work::Free)return {"Choose a spare loop.",{},why,true};
    if(t.mode==Work::Selected)return {r==Rig::Cuff?"Attach to hook one.":"Attach the first end.",{Kind::First,r},why};
    if(t.rig!=r)return {"Finish this tie or cancel.",{},why};
    if(t.mode==Work::Draping&&r==Rig::Blower&&!t.guided)
        return {"Pass the loop round the high wheel.",{Kind::Guide,r},why};
    if(r==Rig::Cuff){
        Key end{t.reverse?Kind::First:Kind::Second,r};
        if(t.mode==Work::Wound)return {"Secure the loop to stop the cuff.",end,"It can still snap shut until you secure it."};
        return {t.reverse?"Wind round hook one.":"Wind round hook two.",end,
                "The cuff is still armed. Follow the loose end."};
    }
    return {t.mode==Work::Wound?"Secure the loop.":"Wind round the other hook.",
            {t.reverse?Kind::First:Kind::Second,r},why};
}
Tip World::shotTip(Rig r)const{
    if(!s.p.ammo){
        for(const auto& n:objects)if(n.key.kind==Kind::Pickup&&reachable(n))
            return {"Pick up your practice ball.",n.key,"You can always refill from the drawer."};
        if(!s.p.drawer)return {"Open the ball drawer.",Kind::Drawer,"Look under the work surface."};
        if(r==Rig::Bench&&!s.p.tray)
            return {"Turn the hopper wheel to refill.",Kind::Tap,"It feeds free practice balls into the drawer."};
        return {"Take some practice balls.",Kind::Balls,"The drawer restocks for free."};
    }
    if(r==Rig::Bench&&!get({Kind::First,r}))
        return {"Watch the posts lock into place.",{},"Stand behind the trolley or bench."};
    if(!tied(s.p,r))return bindTip(r,"Make a sling between the two brass posts.");
    if(s.hand.mode==Work::Drawing)return {"Aim the dotted arc. Release to shoot.",{},"Hold longer for a faster shot. Cancel to relax."};
    if(s.hand.mode==Work::Loaded)return {"Pull the ball back.",{Kind::Sling,r},"Line up the ring on the camera."};
    return {"Load a ball in the middle.",{Kind::Sling,r},"Stand on the striped side of the posts."};
}
Tip World::hint()const{
    if(s.intro())return {"Follow the lights",{},""};
    if(s.room()==Room::Training)return lessonHint();
    if(s.room()==Room::Chamber&&s.p.free&&s.pos.x<6.9)
        return {"Exit now, or practise first. You choose.",Kind::Training,"The optional lift is on the left. You can learn as you go."};
    if(s.recover)return {s.message,{},""};
    if(open()&&index(s.room())<index(Room::Collector))
        return {"Walk through the lit doorway.",{},"You can come off the controls now."};
    if(s.room()==Room::Chamber){
        if(s.p.clamp)return {"Reach through to open the clamp.",Kind::Vice,"Look through the opening towards the yellow reel."};
        if(!s.p.found)return {"Take the loose loop. You stay whole.",Kind::Spool,"Take the loop from the peg."};
        if(!s.safe(Rig::Cuff))return bindTip(Rig::Cuff,"Tie both hooks to stop the cuff.");
        return {"Press the button with the open cuff.",Kind::Release,"The same shape is on your cuff."};
    }
    if(s.room()==Room::Workshop)return shotTip(Rig::Bench);
    return lateTip();
}
}
