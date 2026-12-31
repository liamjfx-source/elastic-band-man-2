#include "BTEArchive.h"
#include "BTEEncounters.h"
#include <cstring>
namespace bte::archive {
namespace {
constexpr uint32_t signature=0x31455442u;
constexpr uint32_t version=3;
uint32_t crc(const uint8_t* p,size_t n){
    uint32_t c=~0u;
    while(n--){
        c^=*p++;
        for(int i=0;i<8;++i)c=(c>>1)^(0xedb88320u&uint32_t(-int(c&1u)));
    }
    return ~c;
}
struct Format {
    Bytes& data;bool reading=false,ok=true;size_t cursor=0;
    void field(uint8_t& v){
        if(!reading){data.push_back(v);return;}
        if(cursor>=data.size()){ok=false;return;}
        v=data[cursor++];
    }
    void field(bool& b){uint8_t v=b?1:0;field(v);if(v>1)ok=false;b=v==1;}
    template<class T>void integer(T& v){
        T out=0;
        for(unsigned n=0;n<sizeof(T);++n){
            uint8_t part=uint8_t(v>>(n*8));field(part);
            out|=T(part)<<(n*8);
        }
        v=out;
    }
    void field(uint16_t& v){integer(v);}
    void field(uint32_t& v){integer(v);}
    void field(uint64_t& v){integer(v);}
    void field(double& v){uint64_t bits=0;std::memcpy(&bits,&v,8);integer(bits);
        std::memcpy(&v,&bits,8);if(!std::isfinite(v))ok=false;}
    void field(int& v){uint32_t x=uint32_t(v);field(x);if(x>1000000)ok=false;v=int(x);}
    void field(Room& room){uint8_t v=uint8_t(room);field(v);room=Room(v);}
    void field(Boss::Phase& p){uint8_t v=uint8_t(p);field(v);p=Boss::Phase(v);}
    void field(V& v){field(v.x);field(v.y);field(v.z);}
    template<class... Ts>void fields(Ts&... parts){(field(parts),...);}
    void walk(Snapshot& s,uint64_t& sequence){
        uint32_t app=signature,schema=version;
        fields(app,schema,sequence,s.revision,s.returnAt);
        if(app!=signature||(schema!=version&&schema!=2)||!sequence||sequence>0x7fffffffffffffffull)ok=false;
        for(auto& n:s.setbacks)field(n);
        auto& p=s.progress;
        fields(p.room,p.spare,p.ammo,p.visits,p.lessons);
        for(auto& m:p.mechanisms)
            fields(m.tied,m.guided,m.caught,m.held,m.attempt,m.travel,m.ring,m.tries,m.fires,m.stops);
        for(auto& w:p.eyes)fields(w.dead,w.alarm,w.spin,w.sightings);
        fields(p.clamp,p.found,p.lamp,p.reel,p.notes,p.free,p.drawer,p.radio,p.fuse,p.cart,p.locked,
            p.photo,p.opened,p.drained,p.cover,p.archive,p.prototype,p.record,p.signalled,p.met,
            p.waved,p.offer,p.joined);
        auto& b=p.boss;
        fields(b.phase,b.stage,b.target,b.tip,b.net,b.clock);
        auto& h=p.home;
        fields(h.owned,h.tools,h.plan,h.packed,h.chest,h.stored,h.rested,h.lantern,h.fire,
               h.expanded,h.timber,h.stash,h.harvest,h.used,h.at,h.respawn,h.angle);
        // v2 ends here. The default fit is the original fixed workbench and open camp.
        if(schema>=3)fields(p.cabinet,p.jig,p.tray,h.roofed);
        else if(reading&&p.room==Room::Workshop)p.tray=ammoMax-p.ammo;
    }
};
}
bool milestone(const Progress& committed,const Play& current){
    const auto& p=current.p;
    if(p.room==Room::Training)return p.lessons!=committed.lessons;
    if(p.room!=committed.room||p.boss.stage!=committed.boss.stage||
       p.free!=committed.free||p.cover!=committed.cover||p.joined!=committed.joined||p.waved!=committed.waved||
       p.fuse!=committed.fuse||p.jig!=committed.jig||p.offer!=committed.offer||p.archive!=committed.archive||p.found!=committed.found||
       p.opened!=committed.opened||p.lessons!=committed.lessons||
       p.photo!=committed.photo||p.notes!=committed.notes||
       p.prototype!=committed.prototype||p.record!=committed.record)return true;
    for(size_t i=0;i<cameras;++i)if(p.eyes[i].dead!=committed.eyes[i].dead)return true;
    for(size_t i=0;i<rigs;++i)if(p.mechanisms[i].tied!=committed.mechanisms[i].tied||
        p.mechanisms[i].caught!=committed.mechanisms[i].caught)return true;
    auto& a=committed.home;auto& b=p.home;
    return a.owned!=b.owned||a.timber!=b.timber||a.stash!=b.stash||a.used!=b.used||
           a.packed!=b.packed||a.chest!=b.chest||a.rested!=b.rested||
           a.angle!=b.angle||distance(a.at,b.at)>0.;
}
bool valid(const Snapshot& d){
    const auto& p=d.progress;
    if(!d.revision||d.revision>0x7fffffffffffffffull||index(p.room)>=index(Room::Training)||(p.lessons&~lessonMask)!=0||
        p.visits!=((1u<<(index(p.room)+1))-1u)||!d.returnAt.finite())return false;
    if(p.spare<0||p.spare>capacity||p.ammo<0||p.ammo>ammoMax||p.boss.stage<0||p.boss.stage>2||
       p.boss.phase>Boss::Down||p.boss.clock!=0||!p.boss.tip.finite()||!p.boss.net.finite()||
       !p.boss.target.finite())return false;
    if(p.tray<0||p.tray>ammoMax||(p.room!=Room::Workshop&&(p.jig||p.cabinet||p.tray!=ammoMax||p.radio))||
       (p.room<Room::Workshop&&(p.fuse||p.drawer||p.ammo))||
       (p.drawer&&p.room!=Room::Workshop&&p.room!=Room::Flood&&p.room!=Room::Bridge))return false;
    if((p.found&&p.clamp)||(p.free&&!p.found)||(p.room>Room::Chamber&&!p.free)||
        (p.room>Room::Workshop&&!broken(p,Camera::Door))||(p.room>Room::Flood&&!broken(p,Camera::Coolant))||
        (p.room>Room::Collector&&p.boss.phase!=Boss::Down)||(p.room>Room::Bridge&&!p.offer)||
        (p.joined&&!broken(p,Camera::Tracker))||(p.met&&!p.joined)||(p.waved&&!p.met)||
        (p.offer&&!p.waved))return false;
    // Validate the safe checkpoint as a whole, not just the field ranges.
    if((p.room>Room::Archive&&!p.archive)||(p.room<Room::Archive&&p.archive)||
       (p.room<Room::Flood&&p.photo)||(p.room<Room::Archive&&(p.record||p.prototype))||
       (p.room<Room::Bridge&&(p.joined||p.signalled||broken(p,Camera::Tracker)))||
       (p.room<Room::Workshop&&broken(p,Camera::Door))||
       (p.room<Room::Flood&&broken(p,Camera::Coolant))||broken(p,Camera::Target)||
       (p.lessons&&!p.free)||(p.locked&&(!p.cart||p.room!=Room::Flood))||
       (tied(p,Rig::Truck)&&!p.locked))return false;
    const auto& boss=p.boss;
    if(boss.target.len2()||boss.tip.len2()||boss.net.len2()||
       ((boss.stage==2)!=(boss.phase==Boss::Down))||
       (p.room<Room::Collector&&(boss.stage||boss.phase!=Boss::Seek)))return false;
    if(p.room==Room::Collector){
        for(int k=0;k<2;++k){
            auto& arm=p.mechanisms[index(k?Rig::ClawR:Rig::ClawL)];
            if(arm.caught!=(k<boss.stage)||(arm.caught&&!arm.stops))return false;
            if(k!=boss.stage){if(arm.tied)return false;continue;}
            if(arm.tied){
                if(boss.phase!=(arm.stops?Boss::Exposed:Boss::Snag))return false;
            }else if(boss.phase!=Boss::Seek||arm.stops)return false;
        }
        if(boss.stage!=2&&tied(p,Rig::Giant))return false;
    }
    for(size_t i=0;i<rigs;++i){
        const auto& m=p.mechanisms[i];Rig r=asRig(i);
        if((rigRoom(r)<p.room&&!m.caught)||(rigRoom(r)>p.room&&
           (m.tied||m.tries||m.held||m.caught))||m.tries==UINT32_MAX)return false;
        if(m.attempt!=0||m.ring!=0||m.travel!=(m.held&&!m.caught?.31:0.)||
           m.stops>m.tries||m.fires>m.tries-m.stops||
           (m.guided&&(!m.tied||r!=Rig::Blower))||(m.tied&&rigRoom(r)!=p.room)||
           (m.tied&&r==Rig::Blower&&!m.guided)||
           (m.held&&(!p.cart||p.room!=Room::Press||(r!=Rig::West&&r!=Rig::East)||!protectedBy(p,r))))return false;
    }
    for(auto& w:p.eyes)if(w.spin!=0||w.alarm!=0)return false;
    auto& h=p.home;
    if(h.timber<0||h.timber>16||h.stash<0||h.stash>16||h.timber+h.stash>16||h.used<0||h.used>30||h.harvest<0||h.harvest>255||
       !h.at.finite()||!h.respawn.finite()||!std::isfinite(h.angle)||std::abs(h.angle)>2*pi||
       (h.owned&&p.room!=Room::Island)||(h.packed&&h.chest)||((h.packed||h.chest)&&!h.owned)||
       (h.stash&&!h.chest)||(h.stored&&!h.chest)||(h.rested&&(!h.stored||!h.owned))||
       (h.expanded&&!h.chest)||(h.roofed&&(!h.expanded||!h.rested)))return false;
    if((!h.owned&&(h.tools||h.harvest||h.fire))||(h.plan&&!h.tools)||
       ((h.packed||h.chest)&&!h.plan)||(h.stash&&!h.stored)||
       (!h.rested&&h.respawn.len2())||(!h.chest&&(h.at.len2()||h.angle))||
       (h.lantern&&p.room!=Room::Island))return false;
    if(h.chest&&(!spotForChest(h.at,h.expanded)||h.at.z!=0.||
        std::abs(std::remainder(h.angle,pi*.5))>1.e-8||
        std::remainder(h.at.x,.25)!=0.||std::remainder(h.at.y,.25)!=0.))return false;
    int piles=0;
    for(int k=0;k<8;++k)piles+=(h.harvest>>k)&1;
    if(h.used+h.timber+h.stash!=piles*2||h.used!=3*(int(h.packed||h.chest)+int(h.expanded))+4*int(h.roofed))return false;
    V expected=p.room==Room::Bridge&&p.joined?V{14.25,0,0}:spawn(p.room);
    // An older compatible page could have left the shutter down and
    // loaded on the roof. New pages use the protected point by the wheel.
    if(p.cover&&p.room==Room::Pursuit&&distance(d.returnAt,belowShop)<.001)
        expected=belowShop;
    if(h.rested){
        expected={17.4,-2.05,0};
        if(distance(expected,h.respawn)>.001)return false;
    }
    return distance(d.returnAt,expected)<.001;
}
Bytes encode(const Snapshot& d,uint64_t sequence){
    if(!valid(d))return {};
    Snapshot copy=d;Bytes out;out.reserve(1200);
    Format f{out};f.walk(copy,sequence);if(!f.ok)return {};
    auto digest=crc(out.data(),out.size());f.field(digest);return out;
}
bool decode(const Bytes& bytes,Snapshot& d,uint64_t& seq){
    if(bytes.size()<32||bytes.size()>4096)return false;
    Bytes b=bytes;Format f{b,true};Snapshot s{};uint64_t versionNo=0;
    f.walk(s,versionNo);uint32_t stored=0;f.field(stored);
    if(!f.ok||f.cursor!=bytes.size()||stored!=crc(bytes.data(),bytes.size()-4)||!valid(s))return false;
    d=s;seq=versionNo;return true;
}
namespace {
// A complete, checksummed page of a different schema is not a torn write.
// Preserve BOTH slots. A more recent installation may be able to read it.
bool protectedSibling(const Bytes& data){
    if(data.size()>4096)return true;
    if(data.size()<12)return false;
    auto word=[&data](size_t k){
        uint32_t v=0;
        for(int j=0;j<4;++j)v|=uint32_t(data[k+j])<<(8*j);
        return v;
    };
    if(word(0)!=signature||word(4)==2||word(4)==version)return false;
    return word(data.size()-4)==crc(data.data(),data.size()-4);
}
}
bool Journal::read(const Bytes& a,const Bytes& b,Snapshot& out){
    if(protectedSibling(a)||protectedSibling(b))return false;
    Snapshot one{},two{};uint64_t x=0,y=0;
    bool first=decode(a,one,x),second=decode(b,two,y);
    if(!first&&!second)return false;
    if(first&&second&&x==y&&a!=b)return false;
    slot=first&&(!second||x>=y)?0:1;
    sequence=slot==0?x:y;out=slot==0?one:two;return true;
}
bool Journal::commit(const Bytes& expected,const Bytes& disk){
    Snapshot tmp;uint64_t gen=0;
    if(expected!=disk||!decode(disk,tmp,gen)||gen!=sequence+1)return false;
    slot=next();sequence=gen;return true;
}
}
