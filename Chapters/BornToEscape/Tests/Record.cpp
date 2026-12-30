// Private offscreen evidence generator. Uses the same input driver, actor
// cameras, cues, indexed sets, contact geometry, subtitles and HUD as play.
// No UE packages, profile loading, replacement character or copied images.
#include "Pilot.h"
#include "Stage/BTEMount.h"
#include "Core/BTEMix.h"
#include "Core/BTEPerformance.h"
#include <bit>
#include <filesystem>
#include <iomanip>
#include <sstream>
namespace {
namespace fs=std::filesystem;
using namespace bte;
using namespace bte::art;
struct Performance {
    struct Line {int on,off;std::string text;};
    std::vector<Line> rows;
    std::vector<double> strength;
    void load(fs::path sheet,fs::path mouth,int rowsExpected,int frames){
        std::ifstream words(sheet),values(mouth);
        std::string line;
        while(std::getline(words,line)){
            std::istringstream part(line);Line cue;
            if(!(part>>cue.on>>cue.off)||part.get()!='\t'||!std::getline(part,cue.text))
                throw std::runtime_error("Caption data");
            rows.push_back(cue);
        }
        double v;
        while(values>>v)strength.push_back(v);
        if(rows.size()!=size_t(rowsExpected)||strength.size()!=size_t(frames))
            throw std::runtime_error("Use the prepared dialogue and caption tables");
    }
    std::string caption(double t)const{
        int ms=int(std::floor(1000.*t));
        for(auto& r:rows)if(ms>=r.on&&ms<r.off)return r.text;
        return {};
    }
    double weight(double t)const{
        auto at=size_t(t*50.);
        return at<strength.size()?.61*strength[at]+.39*strength[at?at-1:0]:0.;
    }
};
struct Writer {
    std::ofstream out;
    explicit Writer(fs::path file):out(file,std::ios::binary){
        out.exceptions(std::ios_base::badbit|std::ios_base::failbit);
        static_assert(std::endian::native==std::endian::little);
    }
    void integer(size_t n){
        uint32_t x=uint32_t(n);
        if(n!=size_t(x))throw std::runtime_error("Block overflow");
        out.write(reinterpret_cast<const char*>(&x),4);
    }
    void floats(std::initializer_list<double> values){
        for(double val:values){
            if(!std::isfinite(val))throw std::runtime_error("Nonfinite review value");
            float f=float(val);out.write(reinterpret_cast<const char*>(&f),4);
        }
    }
    void point(V p){floats({p.x,p.y,p.z});}
    void lens(Lens l){point(l.eye);point(l.look);floats({l.fov});}
    void text(const std::string& line){integer(line.size());out.write(line.data(),line.size());}
    void scene(const SetPieces& groups,size_t first){
        std::vector<float> v;
        std::vector<uint32_t> solid,glass;
        auto b=budget(groups);
        v.reserve(16*b.vertices);solid.reserve(3*b.triangles);
        for(size_t i=0;i<groups.size();++i){
            for(auto& [style,patch]:groups[i].sections){
                uint32_t base=uint32_t(v.size()/16);
                for(auto& a:patch.vertices){
                    auto p=a.p,n=a.n,t=a.t;
                    uint32_t c=a.rgb;
                    v.insert(v.end(),{float(p.x),float(p.y),float(p.z),float(n.x),float(n.y),float(n.z),
                        float(t.x),float(t.y),float(t.z),float(a.u),float(a.v),float((c>>16)&255)/255.f,
                        float((c>>8)&255)/255.f,float(c&255)/255.f,float(index(style)),float(first+i)});
                }
                auto& eb=(style==Finish::Beam||style==Finish::Glass)?glass:solid;
                for(uint32_t id:patch.indices)eb.push_back(id+base);
            }
        }
        integer(v.size()/16);integer(solid.size());integer(glass.size());
        if(!v.empty())out.write(reinterpret_cast<const char*>(v.data()),v.size()*4);
        if(!solid.empty())out.write(reinterpret_cast<const char*>(solid.data()),solid.size()*4);
        if(!glass.empty())out.write(reinterpret_cast<const char*>(glass.data()),glass.size()*4);
    }
};
struct Recorder {
    fs::path root;
    Writer movie;
    std::ofstream mix,events,manifest;
    Production stage;
    SetPieces live;
    ui::Layout layout;
    int tier,old=-127,previous=-1,step=2;
    uint32_t buttons=0;
    Performance reporter,friendAtSea,tape;
    double radio=0.;bool receiving=false;
    explicit Recorder(const fs::path& data,const fs::path& dir,int quality,int stride)
    :root(dir),movie(dir/"Run.dat"),mix(dir/"Mix.tsv"),events(dir/"Sounds.tsv"),manifest(dir/"Chapters.tsv"),
     tier(quality),step(stride){
        layout.size(1280.,720.);
        mix<<std::setprecision(10);events<<std::setprecision(10);
        reporter.load(data/"Reporter.tsv",data/"Voice.tsv",18,2250);
        friendAtSea.load(data/"Arthur.tsv",data/"ArthurLevel.tsv",5,875);
        tape.load(data/"Tape.tsv",data/"TapeLevel.tsv",7,690);
        movie.integer(0x42544534);movie.integer(size_t(30/stride));
    }
    void sample(run::Pilot& p){
        auto& s=p.s();auto& w=p.w;auto& d=p.d;
        int room=s.intro()?0:index(s.room())+1;
        if(room!=previous){
            manifest<<p.time<<'\t'<<(s.intro()?"News bulletin":names[room-1])<<'\n';
            previous=room;
        }
        // A separate 30 Hz record carries all sound events, including those
        // which fall between the available video frames.
        if(s.room()==Room::Workshop&&s.p.radio){
            radio=receiving?std::fmod(radio+1./p.hz,45.):0.;receiving=true;
        }else{receiving=false;radio=0.;}
        int talk=s.intro()?1:offering(s)?2:receiving?3:s.onTape()?4:0;
        double at=talk==1?s.movie:talk==2?s.clock.wave:talk==4?s.clock.tapeAt:radio;
        mix<<p.time<<"\t"<<talk<<"\t"<<at;
        for(double x:balance(s).levels())mix<<'\t'<<x*d.menu.ambience;
        mix<<'\n';
        auto right=Z.cross(d.lens.look-d.lens.eye).unit();
        for(auto& ev:w.events()){
            auto delta=ev.p+origin(s.room())-d.lens.eye;
            events<<p.time<<'\t'<<effects[index(ev.sound)]<<'\t'
                <<ev.level*d.menu.effects*(talk==2||talk==4?.29:.85)<<'\t'<<delta.len()<<'\t'
                <<delta.unit().dot(right)<<'\n';
        }
        buttons|=p.controls.held|p.controls.pressed;
        if(p.ticks%step)return;
        auto& dialogue=talk==2?friendAtSea:talk==4?tape:reporter;
        double volume=talk&&talk!=3?dialogue.weight(at):0.;
        auto cue=cueFor(w,volume);
        int code=s.intro()?0:1+index(Production::setFor(s.room()));
        if(old!=code){
            if(!code)stage.prologue(tier);else stage.build(s.room(),tier);
            if(!withinLimits(budget(stage.scene),tier))throw std::runtime_error("Oversize stage");
            Writer cut(root/(std::to_string(code)+".set"));
            cut.scene(stage.scene,0);
            for(auto& g:stage.scene)g.sections.clear();
            old=code;
        }
        stage.moving(w,live,tier);
        if(!withinLimits(budget(live),tier,true))throw std::runtime_error("Live mesh cap");
        auto hero=directCoil(w,d);
        double dawn=s.room()==Room::Island?1.:s.room()==Room::Crossing?firstLight(s.clock.travel):0.;
        double exterior=s.intro()?double(cue.film.set!=Set::Lab):
            s.room()>=Room::Pursuit&&s.room()<=Room::Island?1.:
            s.pose.motion==Motion::Giant?ramp(s.pos.z,3.,8.73):0.;
        bool capture=s.intro()&&s.movie>=38.56;
        movie.integer(code);movie.integer(room);
        movie.floats({p.time,dawn,exterior,capture?1.:0.});
        movie.lens(d.lens);movie.lens(s.movie<returnToReporter?worldLens(frame(38.699,w.options.lowerMotion)):broadcastLens);
        movie.point(hero.world()+Z*1.197);movie.text(hero.clip);
        std::string pressed;
        for(int i=0;i<index(Button::Count);++i)if(buttons&bit(Button(i))){
            if(!pressed.empty())pressed+=" + ";
            pressed+=Director::glyph(p.device,Button(i));
        }
        movie.text(pressed);buttons=0;
        movie.floats({p.controls.move.x,p.controls.move.y,double(p.controls.run)});
        movie.integer(stage.scene.size()+live.size());
        std::vector<Light> lamps;
        for(auto* parts:{&stage.scene,&live})for(auto& g:*parts){
            auto tr=g.animate?g.animate(cue):Transform{};
            for(auto v:{tr.basis.x*tr.scale,tr.basis.y*tr.scale,tr.basis.z*tr.scale,tr.at})movie.point(v);
            if(tr.scale>0.)for(auto l:g.lights){
                l.at=tr.point(l.at);l.direction=tr.basis.turn(l.direction);lamps.push_back(l);
            }
        }
        movie.integer(lamps.size());
        for(auto& l:lamps){
            movie.point(l.at);movie.floats({l.lumens});
            movie.floats({double((l.tint>>16)&255)/255.,double((l.tint>>8)&255)/255.,double(l.tint&255)/255.,l.range});
            movie.point(l.direction);movie.floats({std::cos(l.cone*deg),double(l.shadow)});
        }
        movie.scene(live,stage.scene.size());
        ui::Intro banner;
        if(talk)banner.subtitle=dialogue.caption(at);
        layout.render(w,d,banner);
        movie.integer(layout.graphics.size());
        for(auto& g:layout.graphics){
            auto a=g.box;
            movie.integer(index(g.kind));movie.integer(g.rgb);
            movie.floats({a.x,a.y,a.w,a.h,g.a,g.r});movie.integer(index(g.align)+3*int(g.bold));movie.text(g.words);
        }
    }
};
}
int main(int argc,char** argv){
    if(argc!=6){
        std::cerr<<"Record <private dialogue tsv folder> <new portable run directory> <1|2> <stride 1|2|3> <roof|canal|training>\n";
        return 1;
    }
    int q=std::stoi(argv[3]),stride=std::stoi(argv[4]);
    std::string mode=argv[5];
    if((q!=1&&q!=2)||stride<1||stride>3||(mode!="roof"&&mode!="canal"&&mode!="training"))return 2;
    fs::path dir(argv[2]);if(!fs::create_directory(dir))throw std::runtime_error("Choose an unused private destination");
    Recorder movie(argv[1],dir,q,stride);
    run::Pilot p;p.device=Device::Xbox;p.d.device=p.device;p.d.reset(p.w);p.hz=30.;
    p.practice=mode=="training";p.listen=true;
    p.observer=[&movie](run::Pilot& current){movie.sample(current);};
    movie.sample(p);p.complete(false,mode=="canal");p.frames(.63);
    movie.movie.integer(0xffffffffu);
    movie.movie.out.flush();movie.mix.flush();movie.events.flush();movie.manifest.flush();
    std::cout<<"Unreal not invoked. Scripted "<<mode<<" "<<p.ticks<<" ticks, "<<p.events<<" sound events, "
             <<p.interactions<<" prompted actions, "<<p.time<<" seconds, logical reload OK\n";
}
