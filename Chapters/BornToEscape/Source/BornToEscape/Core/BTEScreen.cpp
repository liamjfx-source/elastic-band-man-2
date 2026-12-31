#include "BTEScreen.h"
#include "BTEMix.h"
namespace bte::ui {
namespace {
constexpr uint32_t dark=0x081b21, slate=0x17333d, chalk=0xfff4d6, silver=0xb4d0d2,
                   honey=0xffc54d, green=0x73efd4, rose=0xff956f, blue=0x759cec;
using A=Align;
using B=Button;
std::string glyph(const Director& d,B b){return Director::glyph(d.device,b);}
std::string count(int i){return (i<10?"0":"")+std::to_string(i);}
std::string instructions(Device d){
    return d==Device::Touch?"Drag left to move. Drag right to look.":
           d==Device::Xbox?"Left stick to move. Right stick to look.":"W A S D to move. Mouse to look.";
}
}
void Layout::size(double w,double h){
    if(w<16||h<16)return;
    units=std::min(w/960.,h/720.);
    width=w/units;height=h/units;
}
void Layout::box(Rect p,uint32_t colour,double alpha,double r){
    graphics.push_back({Ink::Box,p,colour,alpha,r});
}
void Layout::line(Point p,Point q,double size,uint32_t colour,double alpha){
    graphics.push_back({Ink::Line,{p.x,p.y,q.x,q.y},colour,alpha,size});
}
void Layout::ring(Point p,double r,double size,uint32_t colour,double alpha){
    graphics.push_back({Ink::Ring,{p.x,p.y,r,0},colour,alpha,size});
}
void Layout::disc(Point p,double r,uint32_t colour,double alpha){
    graphics.push_back({Ink::Dot,{p.x,p.y,r,0},colour,alpha,r});
}
void Layout::type(Point p,std::string text,double h,double maxW,uint32_t c,Align a,bool bold,double alpha){
    if(!text.empty()&&maxW>0)
        graphics.push_back({Ink::Type,{p.x,p.y,maxW,h},c,alpha,0,std::move(text),a,bold});
}
double Layout::paragraph(Point p,const std::string& words,double h,double w,uint32_t c,Align a,int maxRows){
    std::string row;double y=p.y;
    int lines=0;
    auto flush=[&](){type({p.x,y},row,h,w,c,a);y+=h*1.18;row.clear();++lines;};
    for(size_t at=0;at<words.size();){
        size_t next=words.find_first_of(" \n",at);
        if(next==std::string::npos)next=words.size();
        auto word=words.substr(at,next-at);
        if((row.size()+word.size()+1)*h*.49>w&&!row.empty()&&lines<maxRows-1)flush();
        if(!row.empty())row+=" ";
        row+=word;
        if(next<words.size()&&words[next]=='\n'&&lines<maxRows-1)flush();
        at=next+1;
    }
    if(!row.empty())flush();
    return y;
}
void Layout::pad(Rect r,std::string text,B b,uint32_t fill,uint32_t c,int row){
    buttons.push_back({r,b,row});box(r,fill,.963,8.);
    type(r.centre()+Point{0,-10.},std::move(text),19,r.w-18,c,A::Middle,true);
}
void Layout::title(const Intro& info,const Director& d){
    const double x=width*.5;
    box({0,0,width,height},dark,.88);
    box({x-314,127,628,457},dark,.92,16);
    for(int i=0;i<3;++i)ring({x-16.+16.*i,174.},18.,4.,i==0?rose:i==1?honey:blue);
    type({x,219},"C H A P T E R    0 1",17,510,green,A::Middle,true);
    type({x,250},"BORN TO ESCAPE",49,544, chalk,A::Middle,true);
    type({x,318},info.label,25,505, chalk,A::Middle);
    type({x,356},info.when,18,526, silver,A::Middle);
    if(info.total>0){
        pad({x-178,403,356,55},glyph(d,B::Resume)+"   Continue",B::Resume,honey,dark);
        if(info.total>1){
            pad({x-249,403,60,55},"<",B::Left,slate,green);
            pad({x+189,403,60,55},">",B::Right,slate,green);
        }
    }
    pad({x-178,470,356,50},glyph(d,B::Fresh)+"   Begin another story",B::Fresh,slate,chalk);
    type({x,539},info.unreadable?"An unreadable record was left alone.":"New chapters keep your other saves.",16,531,silver,A::Middle);
}
void Layout::pause(const World& w,const Director& d){
    double x=width*.5;
    box({0,0,width,height},0x031216,.77);
    box({x-312,50,624,615},dark,.965,16.);
    type({x-275,85},d.menu.page>=0?"Things you found":d.menu.teach?"How to play":"Take a moment",32,428,chalk,A::Left,true);
    pad({x+168,73,111,48},glyph(d,B::Back)+" Back",B::Back,slate,green);
    if(d.menu.page>=0){
        auto pages=discoveries(w.state());
        if(d.menu.page>=int(pages.size()))return;
        const auto& item=pages[d.menu.page];
        constexpr uint32_t fibre=0xffedc6, pen=0x56352b, blueInk=0x18514e;
        box({x-271,153,557,401},0x33291e,.88,9.);
        box({x-276,145,552,401},fibre,1.,8.);
        for(double y:{174.,510.}){
            disc({x-254,y},7.,0xdcbb85);
            disc({x-254,y},4.,dark);
        }
        line({x-234,145},{x-234,546},1.2,0xb98758,.65);
        type({x-215,169},item.tab,17.,338,blueInk,A::Left,true);
        auto kind=item.kind;
        if(kind==Kind::Photograph||kind==Kind::Slide){
            // Only the technician's route. Never draw a surrogate likeness of Coil.
            box({x+108,155,151,74},dark,1.,5.);
            line({x+115,217},{x+252,217},3,fibre);
            for(double sign:{-1.,1.}){
                double p=x+184+sign*45.;
                line({p,188},{p,220},4,silver);
                line({p+sign*21,217},{p,188},2,silver);
                line({p,188},{x+184+sign*17.,207},2,silver);
                line({x+184+sign*17.,207},{x+184,211},2,silver);
            }
            for(int i=-1;i<=1;++i){
                Point p{x+184.+i*19,173.+i*i*6.};
                line({x+184,211},p,2,honey);disc(p,4,honey);
            }
        }else{
            ring({x+210,193},28.,2.5,pen);
            ring({x+210,193},33.,1.4,pen);
            type({x+210,182},kind==Kind::Deed?"HOME":"001",20,49,pen,A::Middle,true);
        }
        type({x-215,200},item.title,28,314,dark,A::Left,true);
        line({x-216,239},{x+247,239},1.2,pen,.58);
        double h=19.5*w.options.textScale;
        double end=paragraph({x-215,254},item.first,h,460,dark,A::Left,4);
        paragraph({x-215,end+14.},item.second,h,460,blueInk,A::Left,4);
        int n=int(pages.size());
        if(n>1){
            pad({x-273,571,161,58},d.device==Device::Touch?"Previous":"<  Previous",B::Left,slate,green);
            pad({x+112,571,161,58},d.device==Device::Touch?"Next":"Next  >",B::Right,slate,green);
        }
        if(kind==Kind::Slide){
            bool play=d.menu.replay>=0.;
            std::string prompt=d.device==Device::Touch?"":glyph(d,B::Confirm)+"  ";
            pad({x-92.,571,184,58},prompt+(play?"Stop tape":"Play tape"),B::Confirm,honey,dark);
            if(play){
                box({x-83.,618,166,4},slate);
                box({x-83.,618,166*clamp(d.menu.replay/tapeLength),4},green);
            }
        }else type({x,586},std::to_string(d.menu.page+1)+" / "+std::to_string(n),21,170,honey,A::Middle,true);
        return;
    }
    if(d.menu.teach){
        type({x-275,145},instructions(d.device),19,542,green);
        const B actions[]={B::Interact,B::Loop,B::Jump,B::Grip,B::Pull,B::Aim,B::Next,B::Back,B::ToggleHint,B::Center};
        const char* help[]={"Use the highlighted object or reach for it","Select a spare band or rotate the chest",
            "Jump. Run towards the edge for distance.","Attach to a swing bar or catch a gutter",
            "Pull a loaded sling or aim a stretch","Line up the drawn shot when help is on",
            "Choose a different object beside you","Cancel the move without spending a loop",
            "Show an extra clue","Face your next goal"};
        for(int i=0;i<10;++i){
            double y=195.+i*44;
            box({x-276,y-4.,99.,32},slate,1.,5.);
            type({x-226,y},actions[i]==B::Pull&&d.device==Device::Touch?"Stretch / Pull":glyph(d,actions[i]),
                 18,83,honey,A::Middle,true);
            type({x-156,y},help[i],18.,429,chalk,A::Left);
        }
        return;
    }
    auto entries=d.menu.rows(w.state());
    int first=std::clamp(d.menu.cursor-4,0,std::max(0,int(entries.size())-8));
    for(int j=0;j<8&&j+first<int(entries.size());++j){
        int at=j+first;bool on=d.menu.cursor==at;double y=143.+j*51.;
        pad({x-276,y,552,46},d.menu.row(entries[at],w),B::Confirm,on?honey:slate,on?dark:chalk,at);
    }
    pad({x-274,567,82,54},"Up",B::Up,slate,chalk);
    pad({x-181,567,82,54},"Down",B::Down,slate,chalk);
    type({x,581},std::to_string(d.menu.cursor+1)+" / "+std::to_string(entries.size()),20,180,silver,A::Middle);
    pad({x+99,567,82,54},"-",B::Left,slate,green);
    pad({x+192,567,82,54},"+",B::Right,slate,green);
    type({x,633},glyph(d,B::Confirm)+"  Choose      "+glyph(d,B::Back)+"  Return",15,520,silver,A::Middle);
}
void Layout::subtitle(std::string speaker,std::string words,const Options& o,bool letterbox){
    if(!o.subtitles||words.empty())return;
    double w=std::min(738.,width*.69),size=23.*o.textScale;
    double y=height-(letterbox?85.:126.)-2.4*size;
    box({(width-w)*.5,y-8.,w,42.+size*2.48},0x081215,.944,8.);
    type({width*.5,y+1.},speaker,15*o.textScale,w-56,green,A::Middle,true);
    paragraph({width*.5,y+27.},words,size,w-49.,0xfbf7e9,A::Middle,2);
}
void Layout::film(const World& w,const Director& d,const Intro& s){
    auto& p=w.state();Frame f=frame(p.movie,w.options.lowerMotion);
    double aperture=48.*(1.-ramp(p.movie,42.5,45.));
    box({0,0,width,aperture},0x010405);box({0,height-aperture,width,aperture},0x010405);
    if(f.live||f.leak){
        box({41,77,81,32},f.live?0xba3832:0x173d42,.97,4);
        type({82,83},f.live?"LIVE":"REC",18,75,chalk,A::Middle,true);
        box({127,77,277,32},dark,.91,4);
        type({141,84},f.live?"FREEDOM BRIDGE":"VOSS   /   TEST 001",17,248,chalk);
        if(f.leak){
            for(int i:{-1,1})for(int j:{-1,1}){
                Point p0{width*.5+(width*.5-41.)*i,height*.5+(height*.5-68.)*j};
                line(p0,p0+Point{-double(i)*21.,0},1.45,silver,.56);
                line(p0,p0+Point{0,-double(j)*21.},1.45,silver,.56);
            }
        }
    }
    if(f.cut==Cut::Storm)type({54,height*.61},"CALDERWICK     /     MIDNIGHT",22.,421,chalk,A::Left,true);
    if(f.cut==Cut::Swing)type({54,height*.61},"LABORATORY DISTRICT",19.,318,chalk,A::Left,true);
    if(f.cut==Cut::Signal&&f.lights.pulse){
        for(int i=0;i<3;++i){
            Point x{width*.5+(i-1)*28.,126.};
            ring(x,7.,2.,honey);
            if(f.lights.pulse>=i+1)disc(x,4.,honey);
        }
    }
    subtitle("BRIDGE NEWS",s.subtitle,w.options,true);
    pad({width-191.,62,143,45},d.device==Device::Touch?"Skip":glyph(d,B::Skip)+"  Skip",B::Skip,dark,chalk);
    if(d.device==Device::Touch)pad({width-276,62,74,45},"II",B::Menu,dark,chalk);
}
}

namespace bte::ui {
void Layout::compass(const World& w,const Director& d){
    const auto& s=w.state();const auto& ui=d.prompt;
    V eye=d.lens.eye-origin(s.room());
    V normal=(d.lens.look-d.lens.eye).unit(),right=Z.cross(normal).unit(),up=normal.cross(right);
    double f=.5*width/std::tan(.5*d.lens.fov*deg);
    auto project=[&](V pt,Point& result){
        V v=pt-eye;double depth=v.dot(normal);if(depth<.086)return false;
        result={width*.5+f*v.dot(right)/depth,height*.5-f*v.dot(up)/depth};
        return result.x>12.&&result.y>12.&&result.x<width-12.&&result.y<height-12.;
    };
    if(s.room()==Room::Chamber&&!s.p.free&&!s.recover){
        Point p{};
        if(s.p.clamp&&!s.p.found&&project({1.76,-1.2,1.15},p)){
            // Outline the independent spare. Do not suggest a stick gesture.
            ring(p,24.,5.1,dark,.9);ring(p,24.,2.4,honey);
        }
        if(task(s.hand.mode)){
            auto pair=w.anchors(Rig::Cuff);
            for(int i=0;i<2;++i){
                if(!project((i?pair.b:pair.a)+Z*.183,p))continue;
                bool next=ui.tip.key.kind==(i?Kind::Second:Kind::First);
                disc(p,13.,dark,.96);ring(p,13.,2.,next?honey:silver);
                type(p+Point{0,-8.},std::to_string(i+1),16.,20.,next?honey:chalk,A::Middle,true);
            }
        }
        if(ui.target.kind==Kind::Release&&s.safe(Rig::Cuff)&&project({1.595,.73,1.12},p)){
            ring(p,23,5.,dark,.9);ring(p,23,2.5,green);
        }
    }
    if(s.room()==Room::Chamber&&s.p.free&&s.pos.x<8.86){
        for(int k:{0,1}){
            Point c{};
            if(!project(k?V{gate,0,2.85}:practiceLift+Z*1.61,c)||
               c.x<72||c.x>width-82||c.y<192||c.y>height-238)continue;
            box({c.x-58,c.y-19,116,38},dark,.9,6.);
            if(k){
                box({c.x-44,c.y-11,17,22},chalk);
                box({c.x-41,c.y-8,11,19},dark);
                line({c.x-35,c.y},{c.x-20,c.y},2.,green);
                for(double v:{-4.,4.})line({c.x-24,c.y+v},{c.x-20,c.y},2.,green);
            }else{
                ring({c.x-35,c.y},10.,2.,honey);disc({c.x-35,c.y},4.,honey);
                line({c.x-18,c.y-8},{c.x-18,c.y+7},2.,honey);
                for(double v:{-4.,4.})line({c.x-18+v,c.y+3},{c.x-18,c.y+7},2.,honey);
            }
            type({c.x+17.,c.y-9.},k?"Exit":"Practice",17.,69.,k?green:honey,A::Middle,true);
        }
    }
    if(ui.marker&&!loaded(s.hand.mode)&&!d.stretching){
        Point p;bool shown=project(ui.guidePoint,p);
        if(!shown||p.x<61||p.x>width-61||p.y<128||p.y>height-142){
            V u=ui.guidePoint-eye;
            double angle=std::atan2(u.dot(right),u.dot(normal));
            p={width*.5+std::sin(angle)*(width*.5-94.),height*.5-std::cos(angle)*(height*.5-170.)};
            Point dir{std::sin(angle),-std::cos(angle)},n{std::cos(angle),std::sin(angle)};
            disc(p,20.,dark,.84);line(p+n*6.-dir*5.,p+dir*7.,3.,honey);line(p-n*6.-dir*5.,p+dir*7.,3.,honey);
        }else{
            double bob=w.options.lowerMotion?0.:std::sin(3.68*s.clock.elapsed)*3.;
            Point tip=p+Point{0,-19.+bob};
            line(tip+Point{-8.,-7.},tip,5.5,dark);line(tip+Point{8.,-7.},tip,5.5,dark);
            line(tip+Point{-8.,-7.},tip,2.65,honey);line(tip+Point{8.,-7.},tip,2.65,honey);
            if(horizontal(ui.guidePoint,s.pos)>3.9){
                box({p.x-30,p.y-56,60.,23.},dark,.91,6.);
                type({p.x,p.y-52},std::to_string(int(std::round(horizontal(ui.guidePoint,s.pos))))+" m",14.,53.,chalk,A::Middle);
            }
        }
    }
    if(s.room()==Room::Collector&&s.p.boss.phase!=Boss::Down&&!s.recover)collectorCues(w,d);
    if(s.room()==Room::Pursuit||s.room()==Room::Bridge){
        auto flash=torches(s.clock.elapsed,w.options.lowerMotion);
        for(int j=0;j<3;++j){
            Point p{width*.5+(j-1)*25.,43.};
            disc(p,10.,dark);ring(p,6.,2.,honey);
            if(j<flash.pulse)disc(p,3.5,honey);
        }
    }
    bool aiming=d.stretching||loaded(s.hand.mode);
    if(aiming){
        const auto& path=d.arc;
        for(size_t i=1;i<path.marks.size();++i){
            Point here;if(!project(path.marks[i],here))continue;
            bool last=i+1==path.marks.size();
            uint32_t pen=last?(path.allowed?green:rose):chalk;
            if(last){
                ring(here,17.,4.,dark);ring(here,17.,2.5,pen);disc(here,4.,pen);
                if(!path.allowed)line(here-Point{12.,12.},here+Point{12.,12.},3.,pen);
            }else if(i%2||d.stretching){
                disc(here,4.47,dark,.69);disc(here,2.87,pen);
            }
        }
        if(loaded(s.hand.mode)&&s.hand.rig!=Rig::Giant){
            Point centre;
            if(project(cameraSpot(w.anchors(s.hand.rig).camera),centre)){
                ring(centre,25.,2,honey);ring(centre,28.,1.3,dark,.91);
            }
        }
        return;
    }
    if(ui.focusable){
        const auto* n=w.get(ui.target);Point p;
        if(n&&project(n->p,p)){ring(p,12.,4.,dark);ring(p,12.,2.61,green);disc(p,3.,chalk);}
    }
}
void Layout::touch(Point stickDelta){
    Point p=stick();
    disc(p,76.,dark,.44);ring(p,73.,2.4,silver,.85);ring(p,52.,1.7,green,.6);
    auto tip=p+stickDelta;
    disc(tip,26.,slate,.92);ring(tip,25.,2.4,green,.94);
    type(p+Point{0,-101.},"RUN",14,70,silver,A::Middle,true);
}
void Layout::touchPad(const World& w,const Director& d){
    auto& s=w.state();bool shot=loaded(s.hand.mode);
    pad({width-92.,27.,65.,51.},"II",B::Menu,dark,chalk);
    pad({width-170.,27.,65.,51.},"?",B::ToggleHint,dark,chalk);
    pad({width-92.,88.,65.,51.},"Face",B::Center,dark,chalk);
    const bool locked=s.room()==Room::Chamber&&!s.p.free;
    if(!shot&&!d.stretching&&s.hand.mode==Work::Free&&!locked){
        pad({width-130.,height-101.,94.,67.},"Jump",B::Jump,slate,chalk);
        if(d.prompt.nearby>1)pad({width-279.,height-100.,108.,58.},"Next",B::Next,dark,silver);
        pad({width-126.,height-194.,91.,68.},"Grip",B::Grip,slate,chalk);
    }
    if(locked&&s.hand.mode==Work::Free&&d.prompt.nearby>1)
        pad({width-130.,height-101.,94.,67.},"Next",B::Next,dark,silver);
    if((!s.awningPreview&&s.hand.mode==Work::Free&&(!locked||s.p.spare))||s.hand.mode==Work::Placing)
        pad({width-270.,height-191.,96.,61.},s.hand.mode==Work::Placing?"Turn":"Loop",B::Loop,slate,honey);
    if(task(s.hand.mode)){
        pad({width-130.,height-102.,94.,62.},"Next",B::Next,slate,silver);
        pad({width-253.,height-102.,94.,62.},"Prev",B::Prev,slate,silver);
    }
    if(s.awningPreview||shot||d.stretching||s.hand.mode!=Work::Free)pad({width-135.,height-277.,105.,58.},"Cancel",B::Back,dark,chalk);
    if(shot&&s.hand.rig!=Rig::Giant&&w.options.assist)pad({width-275.,height-193.,114.,68.},"Line up",B::Aim,dark,honey);
    if(shot)
        pad({width-151.,height-115.,118.,78.},w.options.toggle&&s.hand.mode==Work::Drawing?"Release":"Pull",B::Pull,honey,dark);
    else if(!s.awningPreview&&s.hand.mode==Work::Free&&!(s.room()==Room::Chamber&&!s.p.free))
        pad({width-269.,height-277.,112.,58.},"Stretch",B::Pull,d.stretching?honey:dark,d.stretching?dark:silver);
}
void Layout::overlay(const World& w,const Director& d,const Intro& status){
    const auto& ui=d.prompt;auto& s=w.state();
    bool touchMode=d.device==Device::Touch;
    double centre=width*.5,scale=w.options.textScale;
    if(s.resting()){
        box({centre-313.,height-117.,626.,79.},dark,.86,11.);
        type({centre,height-103.},"Home at last",26*scale,579,honey,A::Middle,true);
        type({centre,height-63.},"Your next adventure starts here.",18*scale,579,chalk,A::Middle);
        pad({width-193.,87.,154.,54.},touchMode?"Wake up":glyph(d,B::Skip)+"  Wake up",B::Skip,dark,chalk);
        if(touchMode)pad({width-101.,26.,73.,50.},"II",B::Menu,dark,chalk);
        return;
    }
    if(s.room()==Room::Crossing){
        // Keep the boat and the sight of the cove clear of the progress panel.
        if(s.clock.elapsed<3.72)
            type({centre,52.},"A new beginning",24*scale,391,chalk,A::Middle,true);
        pad({width-193.,87.,154.,54.},touchMode?"Skip":glyph(d,B::Skip)+"  Skip",B::Skip,dark,chalk);
        if(touchMode)pad({width-101.,26.,73.,50.},"II",B::Menu,dark,chalk);
        return;
    }
    if(s.lesson.direction){
        double y=height*.72;
        box({centre-217,y,434,74},dark,.91,8.);
        type({centre,y+13},"The training lift",23*scale,400,chalk,A::Middle,true);
        box({centre-184,y+54,368,4},slate);
        auto progress=s.lesson.direction<0?1.-s.lesson.lift:s.lesson.lift;
        box({centre-184,y+54,368*progress,4},honey);
        if(touchMode)pad({width-101.,26.,73.,50.},"II",B::Menu,dark,chalk);
        return;
    }
    compass(w,d);
    const bool practise=s.room()==Room::Training;
    const bool home=s.room()==Room::Island;
    const bool artist=offering(s);
    const bool radio=s.room()==Room::Workshop&&s.p.radio;
    const bool tape=s.onTape()&&w.options.subtitles;
    double widest=std::min(width*.46,544.);
    std::string heading=index(s.room())<=index(Room::Archive)?count(index(s.room())+1)+"    /    ":"";
    heading+=names[index(s.room())];
    box({28.,26.,widest,103.*scale},dark,.926,10.);
    box({28.,35.,4.,84.*scale},honey);
    type({48,38},heading,16*scale,widest-46,green,A::Left,true);
    paragraph({48,45.+18.*scale},ui.tip.objective,22*scale,widest-49.,chalk,A::Left,2);
    std::string kit;
    if(practise){
        int badges=0;for(int j=0;j<index(Lesson::Count);++j)badges+=(s.p.lessons>>j)&1u;
        kit=std::to_string(badges)+" / 14 tried     Wood "+std::to_string(s.lesson.wood)+"     Hinge "+std::to_string(s.lesson.part);
    }else if(home)kit="Timber  "+std::to_string(s.p.home.timber)+"     Stored  "+std::to_string(s.p.home.stash);
    else if(index(s.room())<=index(Room::Collector)||(!s.p.joined&&s.room()==Room::Bridge))
        kit="Spare loops  "+std::to_string(s.p.spare)+(s.p.ammo||s.room()==Room::Workshop?"      Balls  "+std::to_string(s.p.ammo):"");
    if(!kit.empty()){
        box({32.,32.+103.*scale,widest*.85,33.*scale},dark,.842,7.);
        type({47,39.+103.*scale},kit,16.*scale,widest*.85-32, chalk,A::Left,true);
    }
    double alert=s.clock.attention;auto lens=localCamera(s.room());
    if(lens!=Camera::None)alert=std::max(alert,s.p.eyes[index(lens)].alarm);
    if(alert>.01){
        box({centre-130,171,260,49},dark,.87,8.);
        type({centre,177},"Break line of sight",17.,224.,rose,A::Middle,true);
        box({centre-104,207,208*clamp(alert),4},rose);
    }
    if(!artist&&!radio&&!tape){
        std::string say=s.messageAge>0?s.message:ui.hint;
        // Two wrong gestures are a request for help even during the first card.
        if(s.p.clamp&&s.room()==Room::Chamber&&!ui.hint.empty()&&!s.recover)say=ui.hint;
        bool big=say==firstGoal;
        if(!say.empty()){
            double sw=std::min(touchMode?width-557.:width*.61,699.);
            double y=big?height*.242:height-212.-24*(scale-1.);
            box({centre-sw/2.,y,sw,64.*scale},dark,.936,9.);
            paragraph({centre,y+8.},say,19.5*scale,sw-20.,big?honey:chalk,A::Middle,2);
        }
    }else if(w.options.subtitles)subtitle(artist?"ARTHUR":tape?"TECHNICIAN":"WORKSHOP RADIO",status.subtitle,w.options,false);
    if(s.recover)return;
    if(loaded(s.hand.mode)||d.stretching||task(s.hand.mode)){
        bool preview=loaded(s.hand.mode)||d.stretching;
        double amount=d.stretching?d.range/14.:loaded(s.hand.mode)?s.hand.draw:s.hand.mode==Work::Wound?s.hand.wound:.18;
        std::string caption;
        if(preview){
            caption=d.stretching?(d.arc.allowed?"Clear landing":"Pick a closer landing"):
                s.hand.rig==Rig::Giant?(d.arc.allowed?"Over the roof":"Pull farther"):
                d.arc.allowed?"On target":w.options.assist?glyph(d,B::Aim)+"   Line up the ball":"Aim the arc at the ring";
        }else if(s.hand.rig!=Rig::None){
            auto q=w.quality(s.hand.rig,s.hand.guided);
            caption=q==Tension::Sound?"=   Good tension":q==Tension::Loose?"~   Slack":q==Tension::Excess?"!   Too tight":"X   Blocked";
            if(s.hand.rig==Rig::Cuff)caption=s.hand.mode==Work::Wound?"Still armed   /   Secure the loop":"Still armed   /   Wind the loose end";
        }
        if(!caption.empty()){
            double y=(artist||radio||tape)?height-111.:height-135.;
            box({centre-158,y,316,42},dark,.938,7.);
            type({centre,y+4},caption,17*scale,298,honey,A::Middle,true);
            box({centre-120,y+33,240,4},slate);box({centre-120,y+33,240*clamp(amount),4},green);
        }
    }
    std::string label=ui.action;
    if(!label.empty()){
        auto key=glyph(d,ui.button);
        if(!touchMode)label=key+"    "+label;
        double span=std::min(width-(touchMode?580.:222.),std::max(292.,215.+label.size()*6.2));
        pad({centre-span*.5,height-86.,span,56.},label,ui.button,green,dark);
        if(touchMode&&ui.button==B::Interact){
            // Round palm, four fingers and a thumb. The button remains labelled.
            Point at{centre-span*.5+31.,height-55.};
            disc(at,10.,dark);
            for(int j=0;j<4;++j){
                Point q=at+Point{-7.5+5.*j,-4.};
                Point tip=q-Point{0,j==1?12.:j==3?7.:10.};
                line(q,tip,3.8,dark);disc(tip,1.9,dark);
            }
            line(at-Point{7.,-3.},at-Point{14.,4.},5.,dark);
            disc(at-Point{14.,4.},2.5,dark);
        }
    }else if(!touchMode){
        std::string cue=s.hand.mode==Work::Placing?glyph(d,B::Loop)+"   Rotate":
           s.room()==Room::Pursuit&&s.pos.x>21.&&s.pos.z>-5.?glyph(d,B::Pull)+"   Aim a stretch":
           practise?glyph(d,B::Return)+"   Back upstairs":instructions(d.device);
        box({centre-214,height-78.,428,43},dark,.804,8.);
        type({centre,height-66.},cue,17.,410,chalk,A::Middle);
    }
    if(touchMode)touchPad(w,d);
    else{
        std::string extra=s.hand.mode==Work::Placing?glyph(d,B::Loop)+"  Turn   "+glyph(d,B::Back)+"  Cancel":
             s.hand.mode!=Work::Free?glyph(d,B::Back)+"  Cancel":
             ui.nearby>1?glyph(d,B::Next)+"  Next item":glyph(d,B::Menu)+"  Pause";
        type({width-35.,height-60.},extra,17.,214.,chalk,A::Right,true);
        type({34.,height-60.},glyph(d,B::ToggleHint)+"  Hint",17.,137.,silver,A::Left);
    }
}
void Layout::render(const World& w,const Director& d,const Intro& info){
    graphics.clear();buttons.clear();
    auto& s=w.state();
    if(!info.fatal.empty()){
        box({0,0,width,height},dark);
        type({width*.5,height*.42},"Chapter held safely",37,698.,honey,A::Middle,true);
        paragraph({width*.5,height*.51},info.fatal,21,width*.8,chalk,A::Middle);
        return;
    }
    if(info.title)title(info,d);
    else if(s.paused)pause(w,d);
    else if(s.intro())film(w,d,info);
    else if(s.leaving()){
        double cx=width*.5,cy=height*.5;
        bool touch=d.device==Device::Touch;
        box({0,0,width,height},dark,.52);
        box({cx-305,cy-125,610,250},dark,.962,18.);
        type({cx,cy-98},"Leaving ends practice. Stay or go?",29.*w.options.textScale,560.,chalk,A::Middle,true);
        type({cx,cy-35},"Your loops and practice stamps are safe.",20.*w.options.textScale,538.,green,A::Middle);
        pad({cx-260,cy+33,247,62},touch?"Stay":glyph(d,B::Back)+"   Stay",B::Back,slate,chalk);
        pad({cx+13,cy+33,247,62},touch?"Go to workshop":glyph(d,B::Confirm)+"   Go to workshop",
            B::Confirm,honey,dark);
    }
    else overlay(w,d,info);
    if(!info.notice.empty()&&!s.intro()&&(info.warning||s.paused||info.title||s.messageAge<=0.)){
        auto y=info.warning?height*.336:12.;
        auto x=info.warning?width*.5:width*.72;
        double widthHint=info.warning?std::min(704.,width*.76):width*.266;
        box({x-widthHint*.5,y,widthHint,33.},dark,.83,6.);
        type({x,y+9.},info.notice,15,widthHint-14.,info.warning?rose:green,A::Middle);
    }
}
}
