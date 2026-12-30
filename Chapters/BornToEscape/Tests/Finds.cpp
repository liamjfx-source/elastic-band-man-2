#include "Core/BTEScreen.h"
#include "Finish.h"
using namespace run;
using namespace bte::ui;
using B=Button;

struct Read:EndToEnd {
    Director pad;
    Layout screen;
    Glass panel;
    Device device{};
    int shots=0,interactions=0;
    void update(){screen.render(w,pad,{});++shots;}
    void press(B button,int row=-1){
        update();Input in;in.device=device;
        if(device==Device::Touch){
            auto it=std::find_if(screen.buttons.begin(),screen.buttons.end(),
                [=](const Target& t){return t.button==button&&(row<0||t.choice==row);});
            check(it!=screen.buttons.end(),"available touch action");
            check(it->box.h>=44.&&it->box.w>=44.,"minimum touch action size");
            panel.feed(screen,in,0,true,it->box.centre()*screen.units,true);
            if(panel.chosen>=0)pad.menu.cursor=panel.chosen;
        }else in.hold(button);
        ++interactions;
        pad.drive(w,in,.02);in={};in.device=device;
        if(device==Device::Touch)panel.feed(screen,in,0,false,{},true);
        pad.drive(w,in,.02);update();
    }
    void inspect(const Discovery& item){
        std::string text;
        for(auto& op:screen.graphics)if(op.kind==Ink::Type){
            const auto& r=op.box;
            check(r.y>=0&&r.y+r.h<=screen.height,"page text on canvas");
            if(r.y>=254&&r.y<570)check(r.y+r.h<546,"body text above page edge");
            text+=" "+op.words;
        }
        for(const char* key:{item.tab,item.title,item.first,item.second})
            check(text.find(key)!=std::string::npos,"all discovered words shown");
    }
    void browse(int expected){
        auto entries=discoveries(s());
        check(int(entries.size())==expected,"no spoilers, no duplicate pages");
        for(Device dev:{Device::Keys,Device::Xbox,Device::Touch}){
            device=dev;pad.reset(w);pad.device=dev;w.options.textScale=1.4;
            screen.size(dev==Device::Touch?1024:1280,dev==Device::Touch?768:720);
            auto menu=pad.menu.rows(s());
            auto found=std::find(menu.begin(),menu.end(),Choice::Keepsakes);
            check((found!=menu.end())==bool(expected),"no empty album");
            if(!expected)continue;
            press(B::Menu);
            auto snapshot=archive::encode(w.snapshot(),4);
            check(!snapshot.empty()&&s().paused,"reading is safe");
            int row=int(found-menu.begin());
            if(device!=Device::Touch)for(int k=0;k<row;++k)press(B::Down);
            press(B::Confirm,row);
            check(pad.menu.page==expected-1,"last sheet selected");
            for(int i=0;i<expected;++i){
                if(expected>1)press(B::Right);
                check(pad.menu.page==i,"page forward wraps");
                inspect(entries[i]);
                if(entries[i].kind==Kind::Slide){
                    press(B::Confirm);
                    check(pad.menu.replay>0.&&s().paused,"play technician tape while paused");
                    double local=s().clock.elapsed;
                    for(int tickIndex=0;tickIndex<32;++tickIndex)pad.drive(w,Input{},.125);
                    check(pad.menu.replay>3.97&&s().clock.elapsed==local,"replay clock independent of trap clock");
                    pad.focusLost(w);
                    check(pad.menu.replay<0.&&s().paused,"background silences replay");
                    press(B::Confirm);
                    for(int tickIndex=0;tickIndex<114;++tickIndex)pad.drive(w,Input{},.125);
                    check(pad.menu.replay<0.&&s().clock.elapsed==local,"natural stop");
                    press(B::Confirm);press(B::Confirm);
                    check(pad.menu.replay<0.&&s().paused,"stop from page");
                    press(B::Confirm);
                }
                else check(pad.menu.replay<0.,"paging stops old audio");
            }
            if(expected>1){
                press(B::Left);check(pad.menu.page==expected-2,"previous sheet");
            }
            check(archive::encode(w.snapshot(),4)==snapshot,"reading cannot spend, unlock or move progress");
            press(B::Back);check(s().paused&&pad.menu.page==-1,"return to panel");
            press(B::Back);check(!s().paused,"return to play");
        }
    }
    void verify(){
        browse(0);key(Action::Skip);
        browse(0);
        for(auto field:{&Progress::photo,&Progress::record,&Progress::prototype,&Progress::archive}){
            auto bad=w.snapshot();bad.progress.*field=true;
            check(!archive::valid(bad)&&archive::encode(bad,41).empty(),"reject premature record");
        }
        auto start=s().p;
        use(K::Notes);check(archive::milestone(start,s()),"write on discovery");
        use(K::Notes);
        reload("retained lab note");browse(1);
        w=World{};escape(true);pressRoom();grid();turbine();
        World chamber=w;
        go(.69,1.683);
        auto p=s().p;use(K::Photograph,.7);
        check(s().clock.photoTurn>.99&&s().p.photo&&archive::milestone(p,s()),"photo turns to map");
        use(K::Photograph,.7);
        check(s().clock.photoTurn<.01&&s().p.photo,"portrait faces us again");
        reload("retained photograph");browse(2);
        w=chamber;flood(false);current();burner();lift();
        World arrival=w;go(3.49,-2.27);p=s().p;use(K::Slide,.91);
        check(s().onTape()&&archive::milestone(p,s()),"pickup starts the recorder");
        auto elapsed=s().clock.tapeAt;
        key(Action::Pause);wait(2.);
        check(s().clock.tapeAt==elapsed,"pause stops tape");
        key(Action::Pause);use(K::Slide);
        check(!s().onTape()&&s().p.record,"stop preserves the recording");
        use(K::Slide,.45);check(s().onTape()&&s().clock.tapeAt<.55,"rewind");
        wait(13.5);check(!s().onTape(),"reels stop at tail");
        use(K::Slide);reload("tape starts only on request");
        check(!s().onTape()&&s().p.record,"no auto replay");
        w=arrival;file();
        reload("retained file");browse(5);
        collector();skyline();bridge();home();
        reload("retained deed");browse(6);
        std::cout<<"Things found: "<<checks<<" checks, "<<shots<<" layouts, "<<interactions<<" inputs\n";
    }
    void pressRoom(){Route::press();}
};
int main(){Read reader;reader.verify();}
