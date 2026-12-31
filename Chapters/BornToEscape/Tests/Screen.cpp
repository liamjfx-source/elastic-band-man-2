#include "Core/BTEScreen.h"
#include "Finish.h"
using namespace run;
using namespace bte::ui;
using B=Button;
struct TouchCheck:EndToEnd {
    Glass glass{};
    Layout screen{};
    Director direction{};
    Intro title{};
    int visits=0,buttons=0;
    void audit(double width,double height){
        screen.size(width,height);
        screen.render(w,direction,title);++visits;
        for(size_t j=0;j<screen.buttons.size();++j){
            auto& t=screen.buttons[j];auto& b=t.box;
            check(b.x>=0&&b.y>=0&&b.x+b.w<=screen.width&&b.y+b.h<=screen.height,"hit target in frame");
            check(b.w>=44&&b.h>=44,"touch size");
            ++buttons;
            for(size_t i=0;i<j;++i){
                auto& a=screen.buttons[i].box;
                check(!(a.x<b.x+b.w&&a.x+a.w>b.x&&a.y<b.y+b.h&&a.y+a.h>b.y),
                    std::string("overlap ")+Director::glyph(Device::Touch,t.button)+" and "+
                    Director::glyph(Device::Touch,screen.buttons[i].button));
            }
            Input sim;
            Glass renderer;renderer.feed(screen,sim,1,true,b.centre()*screen.units,true);
            check(sim.held&bit(t.button),"logical pixel to action");
            if(t.choice>=0)check(sim.hit(B::Confirm)&&renderer.chosen==t.choice,"menu hit");
        }
        for(auto& item:screen.graphics){
            auto& b=item.box;
            check(std::isfinite(b.x)&&std::isfinite(b.y)&&std::isfinite(b.w)&&std::isfinite(b.h),"valid projected location");
            if(item.kind==Ink::Type){
                check(b.x>=0&&b.y>=0&&b.x<screen.width&&b.y<=screen.height,"label origin");
                check(!item.words.empty(),"visible words");
            }
        }
    }
    void audit(){
        direction.device=Device::Touch;direction.track(w);
        audit(1024,768);audit(1280,720);audit(2340,1080);
    }
    void down(B control,int finger=0){
        for(auto& t:screen.buttons)if(t.button==control){
            Input in;in.device=Device::Touch;
            glass.feed(screen,in,finger,true,t.box.centre()*screen.units,true);
            direction.drive(w,in,.02);return;
        }
        check(false,std::string("missing button ")+Director::glyph(Device::Touch,control));
    }
    void tap(B control,double elapsed=.15){
        audit();down(control);Input in;in.device=Device::Touch;
        glass.feed(screen,in,0,false,{},true);direction.drive(w,in,elapsed);
        audit();
    }
    bool says(const std::string& text){
        for(auto& item:screen.graphics)if(item.kind==Ink::Type&&item.words==text)return true;
        return false;
    }
    void actual(){
        direction.reset(w);tap(B::Skip);check(!s().intro(),"tap skips");
        check(says("Use")&&!says("Jump")&&!says("Grip")&&!says("Stretch")&&!says("Loop"),"one featured reach");
        tap(B::Interact);tap(B::Interact);tap(B::Loop);
        tap(B::Interact);tap(B::Interact,.52);tap(B::Interact);tap(B::Interact,1.3);
        check(s().p.free,"touch cuff sequence");
        tap(B::Menu);
        check(s().paused,"screen pause");
        tap(B::Back);check(s().active(),"screen unpause");
        title.title=true;title.total=2;audit();title={};audit();
        Input in;Point stick=screen.stick();
        glass.feed(screen,in,0,true,(stick+Point{0,-88})*screen.units,true);
        glass.feed(screen,in,1,true,Point{859,333}*screen.units,true);
        glass.feed(screen,in,1,true,Point{900,305}*screen.units,true);
        check(in.move.x>.99&&in.run&&in.yaw>.01&&in.pitch>.01,"two fingers look and run");
        glass.release();
        check(says("Stretch")&&!says("Pull"),"stretch label");
        go(.17,-2.47);go(4.,-2.47);go(4.,0.);
        wait(1.81,{X,true});check(s().leaving(),"touch stop");
        tap(B::Back);check(!s().leaving(),"tap stay");
        go(10.7,0);wait(.64,{X,true});check(s().leaving(),"touch re-enter");
        audit();check(says("Stay")&&says("Go to workshop"),"both choices visible");
        tap(B::Confirm);wait(.62,{X,true});check(s().room()==Room::Workshop,"tap go");
        go(2.08,0);use(K::Drawer,.5);use(K::Balls);knot(Rig::Bench);use({K::Sling,Rig::Bench});audit();
        check(says("Pull")&&!says("Stretch"),"sling label");
        w.options.toggle=true;tap(B::Pull);check(says("Release")&&!says("Pull"),"tap-release mode");
    }
};
int main(){
    TouchCheck first;first.actual();
    TouchCheck road;road.continuous=true;
    road.w.options.textScale=1.4;
    road.capture=[&](Player&){road.audit();};
    road.lab(false,true);road.collector();road.skyline();road.bridge();road.home();
    std::cout<<"screen layouts "<<road.visits+first.visits<<" targets "<<road.buttons+first.buttons<<"\n";
}
