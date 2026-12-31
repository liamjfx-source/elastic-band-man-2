#include "BTEScreen.h"
namespace bte::ui {
void Glass::release(){fingers={};chosen=-1;stick={};look=false;}
void Glass::feed(const Layout& l,Input& input,int i,bool down,Point pixel,bool pad){
    if(i<0||i>=int(fingers.size())||!std::isfinite(pixel.x)||!std::isfinite(pixel.y))return;
    auto& f=fingers[i];Point p=pixel*(1./l.units);
    if(!down){
        if(f.mode==1)stick={};
        if(f.mode==2)look=false;
        f={};return;
    }
    if(!f.mode){
        f.start=f.last=p;
        for(auto it=l.buttons.rbegin();it!=l.buttons.rend();++it){
            if(!it->box.inside(p))continue;
            f.button=it->button;f.mode=3;
            if(it->choice>=0){chosen=it->choice;input.press(Button::Confirm);}
            break;
        }
        if(!f.mode){
            if(!pad){f.mode=4;return;}
            if(p.x<.44*l.width&&p.y>.41*l.height){f.mode=1;f.start=l.stick();}
            else f.mode=2;
        }
    }
    if(f.mode==1){
        auto diff=p-f.start;double size=diff.length();
        if(size>5.){
            auto v=diff*(1./std::max(size,48.));
            stick=v*48.;input.move={-v.y,v.x,0};input.run=size>64.;
        }else stick={};
    }else if(f.mode==2){
        look=true;
        auto diff=p-f.last;input.yaw+=diff.x*.0058;input.pitch-=diff.y*.0051;
    }else if(f.mode==3&&f.button!=Button::Count)input.hold(f.button);
    f.last=p;
}
}
