#pragma once
#include "BTEFilm.h"
#include <utility>

namespace bte {
enum class Room : uint8_t {
    Chamber, Workshop, Press, Laser, Fan, Flood, Current, Furnace, Lift, Archive,
    Collector, Pursuit, Bridge, Crossing, Island, Training, Count
};
enum class Rig : uint8_t {
    Cuff, Bench, West, East, Laser, Blower, Inlet, Truck, Platform, Belt, Burner,
    Catch, ClawL, ClawR, Giant, Rail, Cushion, Practice, Count, None=255
};
enum class Camera : uint8_t { Door, Coolant, Tracker, Target, Count, None=255 };
enum class Kind : uint8_t {
    None, Spool, First, Second, Guide, Sling, Catch, Release, ToggleLamp, TurnReel, Notes, Vice,
    Drawer, Balls, Pickup, Radio, Fuse, Trolley, Switch, Plate, Drain, Photograph, Hatch, Lock,
    Hook, Ladder, Retrieve, BeltDoor, Brake, File, Prototype, Slide, Lever, Socket, Cable, Shelter,
    Arthur, Response, Accept, Boat, Deed, Branch, Tools, Plan, Build, Place, Chest, Bed, Fire,
    Stow, Move, Timber, Beacon, Light, Cabinet, Crate, Tap, Shutter, Plank, Spin, Fold, Seat,
    Bin, Blueprint, Expand, Torch, Seatbelt, Chime, Training, Mark, Check, Drill, Test, Rewind
};
enum class Sound : uint8_t {
    None, Chime, Unwind, Pull, Snap, Creak, Brake, Knock, Gong, Slide, Pickup, Fling,
    Bounce, Crackle, Whirr, Fail, Warning, Hydraulic, Latch, Net, Spark, Splash, Cuff,
    Step, Wave, Cheer, Page, Hammer, Rustle, Whoosh, Click, Saw, Ember, Land, Bell, Salute
};
enum class Motion : uint8_t { Ground, Air, Stretch, Swing, Bounce, Rise, Giant, Seat, Scramble, Roll, Squeeze };
enum class Work : uint8_t { Free, Selected, Draping, Wound, Loaded, Drawing, Placing, Aimed };
enum class Mount : uint8_t { Solid, Furniture, Latch, Dynamic, Partition, Deck, View, Trim };
enum class Cause : uint8_t { None, Caught, Sighting, Pressed, Beam, Draft, Bath, Floor, Heat, Shaft, Net, Water };
enum class Tension : uint8_t { Loose, Sound, Excess, Blocked };
template <typename T> constexpr int index(T x){return static_cast<int>(x);}
inline constexpr size_t rigs=size_t(Rig::Count), cameras=size_t(Camera::Count), rooms=size_t(Room::Count);
inline constexpr double gate=13.6, playerRadius=.285, playerHeight=1.69, eyeHeight=1.4, ballR=.081;
inline constexpr int capacity=6, ammoMax=6;
inline constexpr V safeStart{.05,0,0};
inline constexpr std::array<const char*,rooms> names{{
    "Containment","Experimental workshop","Compression","Laser security","Turbine hall",
    "Coolant control","Live floor","Incinerator","Service lift","Experiment 001",
    "The Collector","Follow the lights","Freedom Bridge","Arthur's boat","Home cove","Underground training"
}};
struct Control {
    V walk{}; // world direction, length 0..1
    bool run=false;
};
struct Key {
    Kind kind=Kind::None; int item=0;
    constexpr Key()=default;
    constexpr Key(Kind k,int i=0):kind(k),item(i){}
    constexpr Key(Kind k,Rig r):kind(k),item(index(r)){}
    bool operator==(Key b)const{return kind==b.kind&&item==b.item;}
    bool operator!=(Key b)const{return !(*this==b);}
    explicit operator bool()const{return kind!=Kind::None;}
};
struct Node {
    Key key{};
    V p{};
    const char* label="";
    double reach=2.65;
    Rig rig()const{return static_cast<Rig>(key.item);}
};
struct Block {
    Box box; Mount type=Mount::Solid;
    bool body=true,shot=true,hand=true;
};
struct Pair {
    V a{},b{},guide{};
    bool useGuide=false,launcher=false;
    double relaxed=1.;
    Camera camera=Camera::None;
    V centre()const{return (a+b)*.5;}
    double span(bool guided)const{return guided?distance(a,guide)+distance(guide,b):distance(a,b);}
};
struct Mechanism {
    bool tied=false,guided=false,caught=false,held=false;
    double attempt=0,travel=0,ring=0;
    uint32_t tries=0,fires=0,stops=0;
};
struct Watch {
    bool dead=false;
    double alarm=0,spin=0;
    uint32_t sightings=0;
};
struct Ball {
    V p{},v{};double age=0;
    bool resting=false;
};
struct Contact {
    Hit hit{};Camera camera=Camera::None;Mount type=Mount::Solid;
    V centre{};
};
struct Curve {
    std::vector<V> marks;
    Contact first{};
    double time=0;
    bool allowed=false;
    V v{};
};
struct Event {
    Sound sound;V p;double level;
};
struct Tie {
    Work mode=Work::Free;
    Rig rig=Rig::None;
    bool reverse=false,guided=false;
    double wound=0,draw=0,yaw=0,pitch=0;
    V stepFrom{};double stepIn=0.;
};
struct Pose {
    V contact{},anchor{},landing{},start{};
    double reach=0,duration=0,elapsed=0,settle=0,wave=0;
    Motion motion=Motion::Ground;
};
struct Boss {
    enum Phase : uint8_t {Seek,NetAim,NetOut,Reach,Grab,Snag,Exposed,Down};
    Phase phase=Seek;
    int stage=0;
    V target{},tip{},net{};
    double clock=0;
};
struct Cabin {
    bool owned=false,tools=false,plan=false,packed=false,chest=false,stored=false,rested=false;
    bool lantern=false,fire=false,expanded=false,roofed=false;
    int timber=0,stash=0,harvest=0,used=0;
    V at{},respawn{};
    double angle=0;
};
struct Progress {
    Room room=Room::Chamber;
    int spare=0,ammo=0;
    std::array<Mechanism,rigs> mechanisms{};
    std::array<Watch,cameras> eyes{}; // surveillance only
    bool clamp=true,found=false,lamp=true,reel=false,notes=false,free=false;
    bool drawer=false,radio=false,fuse=false,cart=false,locked=false,photo=false;
    // Exactly one brass pair. The locking jig can clip to either support.
    bool cabinet=false,jig=false;
    int tray=ammoMax;
    bool opened=false,drained=false,cover=false,archive=false,prototype=false,record=false;
    bool signalled=false,met=false,waved=false,offer=false,joined=false;
    uint32_t visits=1,lessons=0;
    Boss boss{};Cabin home{};
};
struct SceneTime {
    double elapsed=0,door=0,cart=0,shutter=0,drawer=0,water=0,crowd=0,wave=0,travel=0;
    double cabinet=0,transfer=0,feed=0;
    double photoTurn=0,pageTurn=0,tapeAt=-1.;
    bool showSketch=false;
    double attention=0,lift=0,alarm=0,flashAge=1.,rest=0,stepAside=0;
    bool flood=false,falling=false,danger=false;
    int hop=0,missedSockets=0;
};
struct Options {
    bool assist=true,subtitles=true,lowerMotion=false,simple=false,hints=true,toggle=false;
    double textScale=1.;
};
inline Rig asRig(size_t i){return static_cast<Rig>(i);}
inline Camera asCamera(size_t i){return static_cast<Camera>(i);}
inline bool isEnd(Kind k){return k==Kind::First||k==Kind::Second;}
inline bool task(Work w){return w==Work::Selected||w==Work::Draping||w==Work::Wound;}
inline bool loaded(Work w){return w==Work::Loaded||w==Work::Drawing;}
inline bool tied(const Progress& p,Rig r){return r!=Rig::None&&p.mechanisms[index(r)].tied;}
inline bool broken(const Progress& p,Camera c){return c!=Camera::None&&p.eyes[index(c)].dead;}
inline bool protectedBy(const Progress& p,Rig r){
    const auto& m=p.mechanisms[index(r)];
    return m.caught||(m.tied&&(r!=Rig::Blower||m.guided));
}
inline bool sling(Rig r){return r==Rig::Bench||r==Rig::Truck||r==Rig::Rail||r==Rig::Giant||r==Rig::Practice;}
inline double firingLine(Rig r){return r==Rig::Cuff?.68:.8;}
inline double peak(double age,double length){return std::sin(pi*clamp(age/length));}
inline V cameraSpot(Camera c){
    switch(c){
    case Camera::Target:return {12.45,6.45,3.14};
    case Camera::Door:return {11.85,.55,3.04};
    case Camera::Coolant:return {11.72,-.38,3.54};
    case Camera::Tracker:return {9.72,.37,3.25};
    default:return {};
    }
}
inline Camera localCamera(Room r){
    switch(r){
    case Room::Training:return Camera::Target;
    case Room::Workshop:return Camera::Door;
    case Room::Flood:return Camera::Coolant;
    case Room::Bridge:return Camera::Tracker;
    default:return Camera::None;
    }
}
inline V truck(double t){return blend(V{2.28,-2.6,0},V{4.05,0,0},ease(t));}
inline V trolley(double t){return blend(V{3.05,.1,0},V{7.72,.1,0},ease(t));}
inline V playerSocket(int i){return V{4.6+2.*i,i?3.2:-3.2,0};}
inline Room rigRoom(Rig r){
    constexpr Room owner[rigs]={Room::Chamber,Room::Workshop,Room::Press,Room::Press,Room::Laser,
        Room::Fan,Room::Flood,Room::Flood,Room::Current,Room::Furnace,Room::Furnace,Room::Lift,
        Room::Collector,Room::Collector,Room::Collector,Room::Bridge,Room::Training,Room::Training};
    return r==Rig::None?Room::Count:owner[index(r)];
}
inline V giantGrip(V seat,int side){return seat+V{.404,side?.358:-.358,0};}
inline V collectorArm(int side){return {8.7,side?2.55:-2.55,1.45};}
inline V repairCart(double position){return {4.14+1.69*ease(position),-2.54,0};}
inline Pair pairFor(Rig r,double cart=0.,bool jig=false){
    switch(r){
    case Rig::Cushion:return {{3.6,-4.87,1.02},{3.6,-3.87,.43},{},false,false,.93};
    case Rig::Practice:return {{4.13,5.62,1.29},{4.13,7.22,1.29},{},false,true,1.24,Camera::Target};
    case Rig::Cuff:return {{1.78,-.58,1.08},{1.79,.38,1.14},{},false,false,.758};
    case Rig::Bench:
        if(jig)return {repairCart(cart)+V{0,-.58,1.32},repairCart(cart)+V{0,.58,1.32},{},false,true,.90,Camera::Door};
        return {{3.87,-.8,1.29},{3.87,.8,1.29},{},false,true,1.24,Camera::Door};
    case Rig::West:return {{4.35,-2.63,1.03},{4.36,-1.97,.22},{},false,false,.85};
    case Rig::East:return {{4.35,2.63,1.03},{4.36,1.97,.22},{},false,false,.85};
    case Rig::Laser:return {{3.12,-2.32,1.05},{3.1,-1.24,.58},{},false,false,.92};
    case Rig::Blower:return {{3.45,2.32,.92},{3.41,1.56,.66},{3.44,2.06,1.62},true,false,1.52};
    case Rig::Inlet:return {{1.46,2.47,1.5},{1.44,1.66,.72},{},false,false,.89};
    case Rig::Truck:return {truck(cart)+V{0,-.6,1.34},truck(cart)+V{0,.6,1.34},{},false,true,.96,Camera::Coolant};
    case Rig::Platform:return {{1.94,-1.82,1.13},{1.89,-1.,.34},{},false,false,.9};
    case Rig::Belt:return {{2.05,-2.22,1.12},{2.,-1.34,.54},{},false,false,.84};
    case Rig::Burner:return {{3.75,2.23,1.23},{3.74,1.37,.58},{},false,false,.88};
    case Rig::Catch:return {{6.88,1.18,3.7},{6.93,.24,3.24},{},false,false,.86};
    case Rig::ClawL:case Rig::ClawR:{
        int side=r==Rig::ClawR;V s=playerSocket(side);
        return {s+Z*.76,s+Y*(side?-1.:1.)+Z*.43,{},false,false,.81};
    }
    case Rig::Giant:return {collectorArm(0),collectorArm(1),{},false,true,3.85};
    case Rig::Rail:return {{2.72,-1.32,1.32},{2.72,1.32,1.32},{},false,true,2.01,Camera::Tracker};
    default:return {};
    }
}
}
