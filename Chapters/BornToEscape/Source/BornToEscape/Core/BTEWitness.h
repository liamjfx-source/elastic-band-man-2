#pragma once
#include "BTEArchive.h"

// Read-only progress observations for the development build. There is no
// command to set state, trigger any action, select a goal or move a player.
namespace bte::qa {
struct Witness {
    template<class Sink>
    void observe(const Play& now,bool filmSkipped,Sink emit){
        const auto& p=now.p;
        if(now.intro()){
            int cut=index(frame(now.movie).cut);
            if(cut!=shot){emit("shot",cut);shot=cut;}
            return;
        }
        if(shot>=0){
            if(filmSkipped)emit("skip",1);
            emit("handover",now.room()==Room::Chamber&&p.clamp&&!p.free&&!p.spare&&!p.ammo&&
                 now.hand.mode==Work::Free&&distance(now.pos,chamberSpawn)<.001?1:0);
            shot=-1;
        }
        bool moved=room!=index(now.room());
        if(moved){
            room=index(now.room());emit("room",room);
            action=motion=phase=problem=-1;
            for(size_t i=0;i<rigs;++i){
                // Mounting a retained chamber after practice or a load
                // must not log a historical stop as another live stroke.
                stops[i]=p.mechanisms[i].stops;
                fires[i]=p.mechanisms[i].fires;
            }
        }
        // In practice only the exercise rack and its own camera have meaning.
        if(p.lessons!=lessons){lessons=p.lessons;emit("practice",int(lessons));}
        if(now.room()==Room::Training)return;
        auto diff=[&](int& old,int value,const char* name){
            if(old!=value){emit(name,value);old=value;}
        };
        diff(action,index(now.hand.mode),"hand");
        diff(problem,index(now.trouble),"failure");
        diff(motion,index(now.pose.motion),"motion");
        for(size_t i=0;i<rigs;++i){
            const auto& m=p.mechanisms[i];
            if(rigRoom(asRig(i))!=p.room)continue;
            if(m.stops>stops[i])emit("stopped",int(i));
            if(m.fires>fires[i])emit("fired",int(i));
            stops[i]=m.stops;fires[i]=m.fires;
        }
        int cams=0,bands=0;
        for(size_t i=0;i<cameras;++i)if(p.eyes[i].dead)cams|=1<<i;
        for(size_t i=0;i<rigs;++i)if(p.mechanisms[i].tied)bands|=1<<i;
        diff(camerasOff,cams,"lenses");diff(loops,bands,"ties");
        if(p.room==Room::Chamber)
            diff(cuff,int(!p.clamp)|(int(p.found)<<1)|(int(p.free)<<2),"cuff");
        if(p.room==Room::Workshop){
            diff(drawer,int(p.drawer),"drawer");
            diff(ammo,p.ammo,"balls");
        }
        if(p.room==Room::Archive)diff(file,int(p.archive),"file");
        if(p.room==Room::Collector){
            diff(phase,index(p.boss.phase),"phase");
            diff(disabled,p.boss.stage,"arms");
        }
        if(p.room==Room::Pursuit){
            diff(shutter,int(p.cover),"shutter");
            if(!lower&&now.pos.x<28.&&now.pos.z< -8.9&&now.pose.motion==Motion::Ground){
                lower=true;emit("canal",1);
            }
        }
        if(p.room==Room::Bridge)
            diff(bridge,int(p.joined)|(int(p.met)<<1)|(int(p.waved)<<2)|(int(p.offer)<<3),"welcome");
        if(p.room==Room::Island){
            const auto& h=p.home;
            diff(camp,int(h.owned)|(int(h.packed)<<1)|(int(h.chest)<<2)|(int(h.stored)<<3)|
                      (int(h.rested)<<4)|(int(h.expanded)<<5)|(int(h.roofed)<<6),"camp");
            diff(box,h.stash,"stash");
            diff(timber,h.timber,"timber");
            if(!awake&&h.rested&&!now.resting()){awake=true;emit("awake",1);}
        }
    }
private:
    int shot=-1,room=-1,action=-1,motion=-1,phase=-1,problem=-1,disabled=-1;
    int file=-1,camerasOff=-1,loops=-1,cuff=-1,drawer=-1,ammo=-1,shutter=-1,bridge=-1,camp=-1,box=-1,timber=-1;
    uint32_t lessons=0,stops[rigs]{},fires[rigs]{};
    bool lower=false,awake=false;
};
}
