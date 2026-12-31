#pragma once
#include "BTELayout.h"
#include "BTEStretch.h"
namespace bte {
struct Snapshot {
    Progress progress{};
    V returnAt=chamberSpawn;
    std::array<uint16_t,rooms> setbacks{};
    uint64_t revision=0;
};
enum class Lesson : uint8_t { Reach, Jump, Stretch, Swing, Rebound, Roll, Squeeze, Tie, Launch, Capacity, Wood, Scrap, Make, Fit, Count };
constexpr uint32_t lessonMask=(1u<<index(Lesson::Count))-1u;
constexpr V practiceLift{5.36,-3.11,0.};
constexpr V practicePad{10.52,0,.5};
constexpr std::array<const char*,size_t(Lesson::Count)> drillNames{{
    "Long reach","Jump and land","Aimed stretch","Swing","Wall bounce","Roll","Squeeze",
    "Tie a release","Catapult","Band capacity","Gathering","Salvaging","Crafting","Construction"
}};
struct Practice {
    double lift=0,soft=0;
    int direction=0,choose=0;
    uint32_t rack=0;
    int wood=0,part=0,kit=0;
    bool fitted=false,absorb=false,pulled=false;
};
inline constexpr double tapeLength=13.8;
struct Play {
    Progress p{};
    Practice lesson{};
    V pos=chamberSpawn,vel{};
    double yaw=0;
    Tie hand{};
    Pose pose{};
    SceneTime clock{};
    std::vector<Ball> balls;
    Cause trouble=Cause::None;
    double recover=0,hintAge=0,messageAge=0;
    std::string message;
    double movie=0;
    V placement{};
    double angle=0;
    bool movingChest=false,awningPreview=false;
    bool paused=false;
    // Leaving the practice wing is an explicit, non-persistent choice.
    enum Exit { Undecided, Ask, Stayed, Cleared };
    Exit doorway=Undecided;
    bool leaving()const{return room()==Room::Chamber&&doorway==Ask;}
    bool onTape()const{return room()==Room::Archive&&p.record&&clock.tapeAt>=0.&&clock.tapeAt<tapeLength;}
    bool resting()const{return room()==Room::Island&&clock.rest>0.;}
    bool intro()const{return movie<duration;}
    bool active()const{return !intro()&&!paused&&!recover&&!lesson.direction&&!resting();}
    Room room()const{return p.room;}
    const Mechanism& mech(Rig r)const{return p.mechanisms[index(r)];}
    bool safe(Rig r)const{return protectedBy(p,r);}
    bool down(Camera c)const{return broken(p,c);}
};
struct Tip {
    std::string objective;
    Key key{};
    std::string extra;
    bool chooseLoop=false;
};
struct Sight {V start,dir;double reach=0,angle=0;bool active=false;};
struct Action {
    enum Type : uint8_t { Use, Select, Cancel, Untie, Draw, Loose, Jump, Grapple, Skip, Restart, Assist, Rotate, Pause, LeaveTraining, Stay, Continue };
    Type type=Use;
    Key key{};
};
struct Limits {double minX,maxX,minY,maxY;};
class World {
public:
    Options options{};
    World();
    const Play& state()const{return s;}
    const auto& nodes()const{return objects;}
    const auto& blocks()const{return solids;}
    const std::vector<Event>& events()const{return sounds;}
    void clearEvents(){sounds.clear();}
    uint64_t revision()const{return rev;}
    int failures()const{return misses[index(s.room())];}
    Snapshot snapshot()const;
    bool resume(const Snapshot& record);
    // Fixed-time simulation and the same command boundary on every platform.
    void advance(double seconds,Control control={});
    bool act(Action action);
    bool use(Key key){return act({Action::Use,key});}
    void aimBy(double yawRadians,double pitchRadians);
    void setAim(V position);
    Curve preview()const;
    Curve travel(V target,double power=1.)const;
    bool stretchTo(V target,double power=1.);
    bool visible(const Node& node)const;
    bool reachable(const Node& node)const;
    const Node* get(Key key)const;
    Key focus(V eye,V forward,bool guided=true)const;
    Tip hint()const;
    std::string verb(Key key)const;
    bool open()const;
    Sight scan()const;
    bool clearLine(V a,V b,bool hand=false)const;
    double floor(V feet)const;
    Limits area()const;
    bool wayClear(V feet)const;
    V launchSpot()const;
    V pullPoint()const;
    Pair anchors(Rig r)const{return pairFor(r,s.clock.cart,s.p.jig);}
    double strain(Rig r,bool guided)const;
    Tension quality(Rig r,bool guided)const;
    bool danger(Rig r)const;
    V candidate()const;
    bool canPlace()const;
    V cameraSafe(V from,V wanted)const;
private:
    Play s{};
    std::array<uint16_t,rooms> misses{};
    uint64_t rev=0;
    double remainder=0,steps=0;
    std::vector<Node> objects;
    std::vector<Block> solids;
    std::vector<Event> sounds;
    void step(Control input);
    void begin();
    void changed(){++rev;s.hintAge=0;}
    void enter(Room room);
    void recover();
    void fail(Cause reason,const char* message);
    void say(const char* text,double seconds=2.5);
    bool reject(const char* text){say(text);return false;}
    void sound(Sound cue,V pos,double volume=1.);
    void contact(V pos,Sound cue);
    Progress prior{};
    void collect();
    bool training();
    void lessonTick();
    void lessonLayout();
    void lessonObjects();
    bool lessonUse(const Node& n);
    Tip lessonHint()const;
    void teach(Lesson d);
    void layout();
    void scene();
    void lateScene();
    void lateLayout();
    void node(Key k,V p,const char* label,double reach=2.65){objects.push_back({k,p,label,reach});}
    void fittings(Rig r,double reach=2.8);
    void obstacle(V p,V size,Mount type=Mount::Solid,bool body=true,bool shot=true,bool hand=true){
        solids.push_back({around(p,size),type,body,shot,hand});
    }
    // An authored camera keep-out does not cost a projectile, block a hand,
    // obstruct a footstep or turn a decorative fixture into a platform.
    void cameraBox(V p,V size){obstacle(p,size,Mount::View,false,false,false);}
    bool interact(const Node& n);
    bool lateAction(const Node& n);
    bool bind(const Node& n);
    bool unbind(const Node& n);
    bool load(const Node& n);
    bool draw();
    bool fire();
    void cancel();
    bool assist();
    bool lever(Rig r,bool sustained=false);
    void release(Rig r);
    void machinery();
    void crossCheck();
    bool landingSafe(V target)const;
    bool passedGap(double before,double after)const;
    void motion(Control in);
    void flight();
    void advanceArc(V velocity,V end,double seconds,Motion motion,V hook={});
    bool hang(const Node& n);
    void lateTick();
    bool lateOpen()const;
    Tip lateTip()const;
    Tip bindTip(Rig rig,const char* why)const;
    Tip shotTip(Rig rig)const;
    void cutAlarm(Camera camera);
    void surveillance();
    void boss();
    void settlement();
    bool homeAction(const Node& n);
    Contact trace(V a,V b)const;
    Curve shot(bool marks)const;
    void ballistics();
    V launchVelocity()const;
    void setCatch(Rig r);
    void checkExit();
    bool swingFree(V at)const;
    V arcPoint(double elapsed)const;
    double support(V feet)const;
    bool ballisticSafe(const stretch::Arc& arc)const;
};
inline bool idle(const Play& s){return s.hand.mode==Work::Free&&s.pose.motion==Motion::Ground;}
inline double scanSpeed(double time){return .55*std::sin(1.31*time);}
}
