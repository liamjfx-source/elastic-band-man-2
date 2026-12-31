#include "BTEDirector.h"
namespace bte {
const char* Director::glyph(Device d,Button b){
    static constexpr const char* marks[][3]{
        {"E","Y","Use"},{"Q","RB","Loop"},{"Space","A","Jump"},{"RMB","LB","Grip"},
        {"LMB","RT","Stretch"},{"F","LT","Line up"},{"R","B","Back"},{"Tab","Right","Next"},
        {"Shift+Tab","Left","Prev"},{"C","R3","Face"},{"Esc","Menu","Pause"},{"Enter","A","Skip"},
        {"H","Up","Hint"},{"Enter","A","OK"},{"Up","Up","Up"},{"Down","Down","Down"},
        {"Left","Left","Left"},{"Right","Right","Right"},{"Enter","A","Play"},
        {"N","X","New"},{"U","View","Lift"}
    };
    static_assert(sizeof(marks)/sizeof(*marks)==index(Button::Count));
    return marks[index(b)][index(d)];
}
std::vector<Discovery> discoveries(const Play& s){
    // No separate inventory or unlock authority. Rebuild the album from
    // discoveries that already belong to this chapter's own checkpoint.
    std::vector<Discovery> pages;
    if(s.intro())return pages;
    const auto& p=s.p;
    if(p.notes)pages.push_back({Kind::Notes,"LAB BOOK   /   001","The cuff test",
        "Voss wants the cuff to snap shut every time we press the button.",
        "I left a spare loop for you. Tie the lever to the fixed hook. Then press the open cuff."});
    if(p.photo)pages.push_back({Kind::Photograph,"INSIDE THE PHOTO CASE","On the back",
        "A photo of the woman who waved. She drew a bridge on the back, with three little beams of light.",
        "If you get lost, look up. We will shine our torches three times. Keep coming."});
    if(p.record)pages.push_back({Kind::Slide,"NIGHT SHIFT   /   TAPE 7","Her recording",
        "I waved once. He waved back. Then I put my hand down and he waited for me to do it again.",
        "He remembers kindness. If you can hear me, watch for three lights."});
    if(p.prototype)pages.push_back({Kind::Prototype,"ELASTIC TEST BENCH","The first spring",
        "The bands pull tighter as you stretch them. Two fixed posts make a sling.",
        "Tie a moving part to a fixed post instead and it cannot spring shut."});
    if(p.archive)pages.push_back({Kind::File,"CONFIDENTIAL   /   VOSS","Experiment 001",
        "I finished making him at midnight. He made a choice. Reset his memory before the next test. Dr Voss.",
        "Someone has crossed out RESET in red. Underneath is a single word, written very hard. NO."});
    if(p.home.owned)pages.push_back({Kind::Deed,"ARTHUR'S NOTE","Yours to keep",
        "The kettle whistles twice. The second one means tea. The first one is just showing off.",
        "Leave the lamp on if you fancy company. I will see it from the boat."});
    return pages;
}
std::vector<Choice> Panel::rows(const Play& p)const{
    using C=Choice;
    std::vector<C> actions{C::Resume};
    if(p.room()==Room::Training&&!p.lesson.direction)actions.push_back(C::PracticeExit);
    if(!p.intro()&&!p.lesson.direction&&p.room()!=Room::Crossing)actions.push_back(C::Retry);
    if(!discoveries(p).empty())actions.push_back(C::Keepsakes);
    for(C c:{C::Controls,C::Help,C::Subtitles,C::Large,C::Guide,C::Toggle,C::Motion,C::Light,
             C::Sensitivity,C::Voice,C::Ambience,C::Effects})actions.push_back(c);
    if(!p.intro())actions.push_back(C::Save);
    actions.push_back(C::Quit);
    return actions;
}
std::string Panel::row(Choice c,const World& w)const{
    auto yes=[](bool b){return b?"On":"Off";};
    auto percent=[](double n){return std::to_string(int(std::round(n*100)))+"%";};
    using C=Choice;const auto& o=w.options;
    switch(c){
    case C::Resume:return "Back to the game";
    case C::PracticeExit:return "Take the lift back up";
    case C::Retry:return "Back to the last safe spot";
    case C::Keepsakes:return "Things you found    "+std::to_string(discoveries(w.state()).size());
    case C::Controls:return "Show the controls";
    case C::Help:return std::string("Extra hints    ")+yes(o.hints);
    case C::Subtitles:return std::string("Subtitles    ")+yes(o.subtitles);
    case C::Large:return "Text size    "+percent(o.textScale);
    case C::Guide:return std::string("Aim help    ")+yes(o.assist);
    case C::Toggle:return std::string("Tap to pull, tap to release    ")+yes(o.toggle);
    case C::Motion:return std::string("Less motion and steady lights    ")+yes(o.lowerMotion);
    case C::Light:return std::string("Lighter graphics    ")+yes(o.simple);
    case C::Sensitivity:return "Look speed    "+percent(sensitivity);
    case C::Voice:return "Speech    "+percent(voice);
    case C::Ambience:return "Weather and crowds    "+percent(ambience);
    case C::Effects:return "Sound effects    "+percent(effects);
    case C::Save:return "Save at the last safe spot";
    case C::Quit:return quitWarning?"Exit without saving recent changes?":confirmQuit?"Confirm exit from this chapter":"Exit the chapter";
    default:return {};
    }
}
void Director::relax(World& w){
    stretching=pulled=aimLock=false;drawAge=0;arc={};
    if(w.state().hand.mode==Work::Drawing)w.act({Action::Cancel});
}
void Director::focusLost(World& w){
    menu.replay=-1.;menu.quitWarning=menu.confirmQuit=false;
    if(w.state().paused)return;
    relax(w);menu.open=true;menu.cursor=0;menu.page=-1;menu.teach=false;menu.confirmQuit=false;
    w.act({Action::Pause});handsOff=true;
}
void Director::pick(World& w,Choice c,int move){
    if(!menu.open)return;
    auto close=[&](){menu.open=menu.teach=menu.confirmQuit=false;menu.cursor=0;menu.page=-1;menu.replay=-1.;
        if(w.state().paused)w.act({Action::Pause});
        handsOff=true;};
    auto& o=w.options;
    if(c!=Choice::Quit)menu.confirmQuit=menu.quitWarning=false;
    auto slide=[move](double& val,double lo=0.,double hi=1.){
        double next=std::round(val*10.+(move<0?-1.:1.))*.1;
        val=next>hi+1.e-4?lo:(next<lo-1.e-4?hi:clamp(next,lo,hi));
    };
    using C=Choice;
    switch(c){
    case C::Resume:close();break;
    case C::PracticeExit:close();w.act({Action::LeaveTraining});break;
    case C::Retry:close();w.act({Action::Restart});selected={};break;
    case C::Controls:menu.teach=true;break;
    case C::Keepsakes:menu.page=int(discoveries(w.state()).size())-1;break;
    case C::Help:o.hints=!o.hints;break;
    case C::Subtitles:o.subtitles=!o.subtitles;break;
    case C::Large:slide(o.textScale,1.,1.4);break;
    case C::Guide:o.assist=!o.assist;break;
    case C::Toggle:o.toggle=!o.toggle;break;
    case C::Motion:o.lowerMotion=!o.lowerMotion;break;
    case C::Light:o.simple=!o.simple;break;
    case C::Sensitivity:slide(menu.sensitivity,.4,2.);break;
    case C::Voice:slide(menu.voice);break;
    case C::Ambience:slide(menu.ambience);break;
    case C::Effects:slide(menu.effects);break;
    case C::Save:menu.requestSave=true;break;
    case C::Quit:if(menu.confirmQuit)menu.requestQuit=true;else menu.confirmQuit=true;break;
    default:break;
    }
}
void Director::stepMenu(World& w,const Input& in){
    using B=Button;
    if(menu.page>=0){
        auto pages=discoveries(w.state());
        int n=int(pages.size());
        if(menu.page>=n||in.hit(B::Menu)||in.hit(B::Back)){
            menu.page=-1;menu.replay=-1.;return;
        }
        if(in.hit(B::Confirm)||in.hit(B::Interact)){
            if(pages[menu.page].kind==Kind::Slide)menu.replay=menu.replay<0.?0.:-1.;
            else{menu.page=-1;menu.replay=-1.;}
            return;
        }
        int forward=in.hit(B::Right)||in.hit(B::Next)||in.hit(B::Down);
        int backward=in.hit(B::Left)||in.hit(B::Prev)||in.hit(B::Up);
        if(forward||backward)menu.replay=-1.;
        menu.page=(menu.page+n+forward-backward)%n;
        return;
    }
    if(menu.teach){
        if(in.hit(B::Menu)||in.hit(B::Back)||in.hit(B::Confirm)||in.hit(B::Interact))menu.teach=false;
        return;
    }
    if(in.hit(B::Menu)||in.hit(B::Back)){pick(w,Choice::Resume);return;}
    auto rows=menu.rows(w.state());
    int n=int(rows.size());
    int dir=int(in.hit(B::Down))-int(in.hit(B::Up));
    menu.cursor=(menu.cursor+n+dir)%n;
    if(dir)menu.confirmQuit=menu.quitWarning=false;
    Choice choice=rows[menu.cursor];
    int turnBy=int(in.hit(B::Right))-int(in.hit(B::Left));
    if(in.hit(B::Confirm)||in.hit(B::Interact)||
        (turnBy&&choice>=Choice::Help&&choice<=Choice::Effects))pick(w,choice,turnBy);
}
}
