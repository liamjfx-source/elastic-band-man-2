#include "BTEWorld.h"
namespace bte {
namespace {
constexpr V exitPaddle{0,-.92,1.04};
constexpr V practiceTree{8.14,-7.25,.97},practiceScrap{10.66,-7.25,.99},
            practiceKit{13.18,-7.25,1.05},practiceDock{15.72,-7.25,.75};
constexpr Key id(Lesson x){return {Kind::Drill,index(x)};}
constexpr std::array<V,14> spot{{
    {3.27,1.85,2.04},{4.79,0,.41},practicePad,{13.81,0,4.45},{20.6,.25,1.11},
    {17.,4.36,.72},{20.48,4.35,.88},{3.55,-3.31,1.09},{4.13,6.42,1.29},
    {5.63,-7.26,1.15},practiceTree,practiceScrap,practiceKit,practiceDock
}};
}
bool World::training(){
    if(s.room()==Room::Chamber&&s.p.free){
        if(!idle(s)||horizontal(s.pos,practiceLift)>1.29)return reject("Stand on the lift mat empty-handed.");
        prior=s.p;uint32_t completed=prior.lessons;
        s=Play{};s.movie=duration;s.p.room=Room::Training;s.p.lessons=completed;
        s.p.notes=prior.notes; // read-only lab note on the lift and in practice
        s.p.spare=capacity;s.p.ammo=ammoMax;s.p.found=true;s.p.clamp=false;
        s.lesson.lift=1.;s.lesson.direction=-1;s.pos=Z*9.4;s.pose.motion=Motion::Seat;
        for(int i=0;i<index(Lesson::Count);++i)if(!(completed&(1u<<i))){s.lesson.choose=i;break;}
        sound(Sound::Hydraulic,s.pos);collect();changed();return true;
    }
    if(s.room()!=Room::Training||s.lesson.direction)return false;
    // A panic return first recalls the player to the protected lift mat.
    s.hand={};s.pose={};s.pose.motion=Motion::Seat;s.pos={};s.vel={};
    s.lesson.direction=1;s.lesson.lift=0;
    sound(Sound::Hydraulic,s.pos);return true;
}
void World::teach(Lesson d){
    if(s.room()!=Room::Training)return;
    auto mask=1u<<index(d);bool first=(s.p.lessons&mask)==0;
    s.p.lessons|=mask;s.lesson.rack|=mask;
    if(first||s.lesson.choose==index(d)){
        for(int k=1;k<=index(Lesson::Count);++k){
            int i=(index(d)+k)%index(Lesson::Count);
            if(!(s.p.lessons&(1u<<i))){s.lesson.choose=i;break;}
        }
        std::string message=std::string(drillNames[index(d)])+" practised. ";
        message+=s.p.lessons==lessonMask?"All stations tried!":"Try any station or ride back up.";
        say(message.c_str(),2.8);sound(Sound::Chime,s.pos,.71);changed();
    }
}
void World::lessonTick(){
    auto& l=s.lesson;
    if(l.direction){
        l.lift=clamp(l.lift+l.direction*tick/2.5);
        s.pos.z=ease(l.lift)*9.4;
        if(l.direction<0&&l.lift==0.){
            l.direction=0;s.pose.motion=Motion::Ground;
            say("Practice only. Pick a station. Return upstairs any time.",4.);
            sound(Sound::Bell,s.pos);
        }else if(l.direction>0&&l.lift==1.){
            prior.lessons=s.p.lessons;
            s=Play{};s.movie=duration;s.p=prior;s.pos=practiceLift;s.clock.door=1.;
            s.yaw=0;changed();say("Back in containment. Your kit is just as you left it.",3.5);
            sound(Sound::Bell,s.pos);collect();
        }
        return;
    }
    l.soft=std::max(0.,l.soft-tick);
    if(s.pose.motion==Motion::Ground&&s.pose.settle>.13&&s.pos.z>.36&&s.pos.x<6.)
        teach(Lesson::Jump);
    auto& m=s.p.mechanisms[index(Rig::Cushion)];
    if(m.stops&&l.pulled){l.pulled=false;teach(Lesson::Tie);}
    if(m.fires&&l.pulled&&m.travel>.81){
        l.soft=.71;l.pulled=false;
        say("Just foam! Tie the red arm to the ring and test again.",3.);
    }
    if(s.pos.z<-.85)recover();
}
void World::lessonLayout(){
    obstacle({1.92,-2.035,1.31},{.134,1.28,1.68},Mount::Furniture,true,true,false);
    obstacle({8.24,-10.13,.956},{6.24,.56,1.912},Mount::Furniture);
    obstacle({14.37,-10.1,1.1},{3.71,1.,2.2},Mount::Furniture);
    obstacle({4.13,6.42,.48},{1.25,3.43,.96},Mount::Furniture);
    obstacle({3.93,-4.87,.48},{.38,.42,.96},Mount::Furniture);
    obstacle({20.85,.25,1.61},{.37,3.,3.22});
    obstacle({3.55,1.85,1.02},{.426,.424,2.04},Mount::Furniture);
    for(int j=9;j<14;++j){
        V p=spot[j];obstacle({p.x+.26,p.y,.376},{.36,.9,.748},Mount::Furniture);
    }
    for(int i:{-1,1})obstacle({15.4,4.36+i*.72,.84},{.43,.18,1.7});
    if(s.pose.motion!=Motion::Roll)obstacle({15.4,4.36,1.531},{.39,1.39,.51});
    for(int i:{-1,1})obstacle({21.62,4.35+i*.73,.95},{.626,.97,1.9});
    // A deliberately narrow gap, with a controlled elastic traversal.
    if(s.pose.motion==Motion::Squeeze)solids.resize(solids.size()-2);
    if(s.pose.motion==Motion::Roll)cameraBox({15.4,4.36,1.531},{.43,1.43,.51});
    cameraBox({12.83,6.45,1.822},{.17,.17,3.644});
    for(double k:{-1.,1.})cameraBox({1.15*k,-1.29,2.4},{.19,.34,4.8});
    for(int k:{-1,1})obstacle({11.6,10.96*k,2.61},{28.,.32,5.3});
    for(double k:{-1.,1.})obstacle({23.718,10.295*k,1.086},{2.107,.537,2.173},Mount::Furniture);
    obstacle({25.12,0,2.61},{.72,22.,5.3});
    obstacle({-2.08,0,2.61},{.36,22.,5.3});
}
void World::lessonObjects(){
    using K=Kind;
    if(s.lesson.direction)return;
    node(K::Training,exitPaddle,"Return upstairs",3.);
    node(K::Mark,{1.78,-2.035,.558},"Choose another station",3.7);
    node(K::Spool,{3.821,5.09,1.12},"Refill practice loops");
    node(K::Drawer,{3.38,5.98,.728},s.p.drawer?"Close drawer":"Open practice drawer");
    if(s.p.drawer&&s.clock.drawer>.9)node(K::Balls,{3.135,5.97,.82},"Refill practice balls");
    fittings(Rig::Cushion);fittings(Rig::Practice);
    node(K::Test,spot[index(Lesson::Tie)],"Test the foam pad");
    if(s.down(Camera::Target))node(K::Rewind,{3.45,7.6,1.076},"Raise target again");
    node(id(Lesson::Reach),spot[0],"Reach for the switch",4.26);
    node(K::Hook,spot[3],"Swing over the foam",5.74);
    node(id(Lesson::Rebound),spot[4],"Plant hands and spring back",2.18);
    node(id(Lesson::Roll),spot[5],"Roll under the arch",1.75);
    node(id(Lesson::Squeeze),spot[6],"Squeeze through",1.8);
    for(int i=9;i<14;++i)node({K::Drill,i},spot[i],drillNames[i]);
}
bool World::lessonUse(const Node& n){
    auto& l=s.lesson;Sound fx=Sound::Chime;
    using K=Kind;
    if(!idle(s))return reject("Land and put your loop away first.");
    if(n.key.kind==K::Mark){
        l.choose=(l.choose+1)%index(Lesson::Count);
        say(drillNames[l.choose],2.);
    }else if(n.key.kind==K::Rewind){
        s.p.eyes[index(Camera::Target)]={};s.p.ammo=ammoMax;fx=Sound::Whirr;
    }else if(n.key.kind==K::Test){
        if(!lever(Rig::Cushion))return false;
        l.pulled=true;fx=Sound::Click;
    }else if(n.key.kind==K::Hook){
        if(horizontal(s.pos,practicePad)>1.3)return reject("Stand in the landing ring first.");
        advanceArc({},V{17.,0,0},1.57,Motion::Swing,n.p);return true;
    }else if(n.key.kind==K::Drill){
        switch(Lesson(n.key.item)){
        case Lesson::Reach:
            if(distance(n.p,s.pos+Z*1.24)<1.41)return reject("Back up to give your arm room.");
            teach(Lesson::Reach);fx=Sound::Click;break;
        case Lesson::Rebound:{
            if(s.pos.x<18.6)return reject("Move up to the padded wall.");
            V dest{17.26,4.31,0};
            advanceArc(toPoint(s.pos,dest,1.37),dest,1.37,Motion::Bounce,n.p);
            sound(Sound::Bounce,n.p);return true;}
        case Lesson::Roll:
            if(s.pos.x<16.1||std::abs(s.pos.y-4.36)>.63)return reject("Start on the striped mat.");
            advanceArc({},V{13.85,4.36,0},.72,Motion::Roll);return true;
        case Lesson::Squeeze:
            if(s.pos.x>21.26||std::abs(s.pos.y-4.35)>.51)return reject("Line up with the slit.");
            advanceArc({},V{23.12,4.35,0},1.1,Motion::Squeeze);return true;
        case Lesson::Capacity:
            l.absorb=!l.absorb;teach(Lesson::Capacity);fx=Sound::Pickup;
            say("A loose band tops up your body. Spare loops stay separate.",4.);break;
        case Lesson::Wood:
            l.wood=2;teach(Lesson::Wood);fx=Sound::Knock;break;
        case Lesson::Scrap:
            l.part=1;teach(Lesson::Scrap);fx=Sound::Whirr;break;
        case Lesson::Make:
            if(l.wood<2||!l.part)return reject("Collect the wood and the old hinge first.");
            l.wood-=2;--l.part;l.kit=1;teach(Lesson::Make);fx=Sound::Saw;break;
        case Lesson::Fit:
            if(!l.kit)return reject("Make a folding stool on the practice bench first.");
            l.kit=0;l.fitted=true;teach(Lesson::Fit);fx=Sound::Hammer;break;
        default:return false;
        }
    }else return false;
    contact(n.p,fx);return true;
}
Tip World::lessonHint()const{
    auto& t=s.lesson;
    if(t.direction)return {"Riding the practice lift",{},""};
    if(s.p.lessons==lessonMask)return {"All stations tried. Return whenever you're ready.",Kind::Training,"Use Return in Pause from anywhere."};
    if(loaded(s.hand.mode)||s.hand.rig==Rig::Practice)return shotTip(Rig::Practice);
    if(s.hand.rig==Rig::Cushion)return bindTip(Rig::Cushion,"A good tie holds the pad back.");
    switch(Lesson(t.choose)){
    case Lesson::Reach:return {"Reach for the high switch.",id(Lesson::Reach),"Use it from behind the stripe."};
    case Lesson::Jump:return {"Jump onto the low mat.",{},"Run towards the yellow pad and jump."};
    case Lesson::Stretch:return {"Aim a stretch at the gold circle.",{},"Hold until the landing ring is clear, then release."};
    case Lesson::Swing:return {"Swing from the high bar.",Kind::Hook,"Start on the round mat."};
    case Lesson::Rebound:return {"Spring off the padded wall.",id(Lesson::Rebound),"Stand in front of it."};
    case Lesson::Roll:return {"Roll under the foam arch.",id(Lesson::Roll),"Use the arrow mat."};
    case Lesson::Squeeze:return {"Slip through the narrow slot.",id(Lesson::Squeeze),"Stand in the middle."};
    case Lesson::Tie:return s.safe(Rig::Cushion)?Tip{"Test your restraint.",Kind::Test,"Watch the bumper stop."}:bindTip(Rig::Cushion,"Try it with or without a tie.");
    case Lesson::Launch:return shotTip(Rig::Practice);
    case Lesson::Capacity:return {"Absorb a loose practice band.",id(Lesson::Capacity),"It is separate from your spare loops."};
    case Lesson::Wood:return {"Gather two pieces of wood.",id(Lesson::Wood),"Practice stock stays here."};
    case Lesson::Scrap:return {"Salvage a hinge.",id(Lesson::Scrap),"Try the old machine."};
    case Lesson::Make:return {"Craft a folding stool.",id(Lesson::Make),"Use two wood and the hinge."};
    case Lesson::Fit:return {"Set the stool on the pad.",id(Lesson::Fit),"No supplies leave this room."};
    default:return {"Try a station.",Kind::Mark,""};
    }
}
}
