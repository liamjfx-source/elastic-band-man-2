#pragma once
#include "BTEEncounters.h"
namespace bte {
enum class Device : uint8_t { Keys, Xbox, Touch };
enum class Button : uint8_t {
    Interact, Loop, Jump, Grip, Pull, Aim, Back, Next, Prev, Center, Menu, Skip,
    ToggleHint, Confirm, Up, Down, Left, Right, Resume, Fresh, Return, Count
};
inline uint32_t bit(Button b){return 1u<<index(b);}
struct Input {
    V move{}; // forward and right, camera-relative and unclamped
    double yaw=0,pitch=0,zoom=0; // deltas in radians / metres
    bool run=false;
    uint32_t held=0,pressed=0;
    Device device=Device::Keys;
    void hold(Button b,bool flag=true){if(flag)held|=bit(b);}
    void press(Button b){pressed|=bit(b);}
    bool hit(Button b)const{return (pressed&bit(b))!=0;}
};
enum class Choice : uint8_t {
    Resume, PracticeExit, Retry, Help, Subtitles, Large, Guide, Toggle, Motion, Light, Sensitivity,
    Voice, Ambience, Effects, Controls, Keepsakes, Save, Quit, Count
};
struct Discovery {
    Kind kind;
    const char* tab;
    const char* title;
    const char* first;
    const char* second;
};
std::vector<Discovery> discoveries(const Play& s);
struct Panel {
    bool open=false,teach=false;
    int page=-1;
    double replay=-1.; // a paused reading, never part of the adventure save
    int cursor=0;double sensitivity=1.,voice=1.,ambience=.8,effects=.88;
    bool requestSave=false,requestQuit=false,confirmQuit=false,quitWarning=false;
    // Called only after an explicit, confirmed quit attempt. A first failed
    // write never closes the window. The wording must change before retry.
    bool acceptExit(bool saved){
        requestQuit=false;
        if(!confirmQuit)return false;
        if(saved||quitWarning)return true;
        quitWarning=true;return false;
    }
    std::vector<Choice> rows(const Play& p)const;
    std::string row(Choice c,const World& w)const;
};
struct Prompt {
    Key target{};
    std::string action;
    Button button=Button::Interact;
    Tip tip{};
    bool focusable=false;
    int nearby=0;
    std::string hint;
    V guidePoint{};
    bool marker=false;
};
struct Director {
    Panel menu{};
    Device device=Device::Keys;
    Lens lens=initialView; // in world metres, includes cinematic cuts
    V aimHere{};
    bool stretching=false,help=false,filmSkipped=false;
    Curve arc{};
    Prompt prompt{};
    double yaw=0,pitch=-.196,boom=3.38,range=5.85;
    double drawAge=0;
    void reset(World& w);
    void drive(World& w,Input state,double dt);
    bool paused(const World& w)const{return menu.open||w.state().paused;}
    void focusLost(World& w);
    void pick(World& w,Choice c,int move=1);
    void track(const World& w,double dt=0.);
    static const char* glyph(Device d,Button b);
private:
    Key selected{};
    double linger=0.,zoomHome=0.,feedback=0.;
    Room set=Room::Count;
    bool wasIntro=true,handsOff=false,pulled=false,aimLock=false;
    uint32_t previous=0;
    int attempts=0;
    void updatePrompt(const World& w);
    void orbit(const World& w,double dt);
    void stepMenu(World& w,const Input& now);
    void steer(World& w,const Input& now,double dt);
    void turn(const World& w,int sign);
    Key primary(const World& w)const;
    void aimAtFloor(const World& w);
    void relax(World& w);
};
}
