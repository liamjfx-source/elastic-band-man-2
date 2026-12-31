#include "Core/BTEWriter.h"
#include "Player.h"
#include <filesystem>
#if !defined(_WIN32)
#include <unistd.h>
#include <sys/wait.h>
#endif

using namespace bte;
using namespace bte::archive;
namespace fs=std::filesystem;
struct Test:run::Player{
    void future(){
        key(Action::Skip);
        auto safe=w.snapshot();
        auto known=encode(safe,21),next=encode(safe,22);
        next.resize(next.size()-4);
        next[4]=4;next.insert(next.end(),17,7);
        uint32_t c=~0u;
        for(auto byte:next){
            c^=byte;
            for(int i=0;i<8;++i)c=(c&1)?(c>>1)^0xedb88320u:c>>1;
        }
        for(int i=0;i<4;++i)next.push_back(uint8_t((~c)>>(i*8)));
        Snapshot restore;
        Journal disk;
        check(disk.read({},known,restore)&&disk.slot==1,"initial generation");
        for(int i:{0,1}){
            for(const auto& other:{next,Bytes(4097)}){
                check(!disk.read(i?known:other,i?other:known,restore),"never clobber future payload");
                check(disk.slot==1&&disk.sequence==21,"failed admission kept cursor");
            }
        }
        next.back()^=1;
        check(disk.read(next,known,restore)&&disk.slot==1,"unreadable prefix cannot erase a good generation");
    }
    void confirm(){
        Director d;d.reset(w);d.focusLost(w);
        auto& m=d.menu;
        auto confirmQuit=[&](){
            d.pick(w,Choice::Quit);
            check(m.confirmQuit&&!m.requestQuit,"first press only");
            d.pick(w,Choice::Quit);check(m.requestQuit,"next press requests save");
        };
        confirmQuit();check(!m.acceptExit(false)&&m.open&&w.state().paused,"failure holds the app");
        check(m.row(Choice::Quit,w).find("without saving")!=std::string::npos,"separate loss warning");
        d.pick(w,Choice::Save);
        check(!m.quitWarning&&!m.confirmQuit&&m.requestSave,"retry clears loss acknowledgement");
        confirmQuit();check(m.acceptExit(true),"clean exit");
        d.pick(w,Choice::Save);confirmQuit();
        check(!m.acceptExit(false),"new error gets a fresh warning");
        d.focusLost(w);
        check(!m.quitWarning&&!m.confirmQuit,"no stale consent after focus loss");
        confirmQuit();check(!m.acceptExit(false),"warn on last retry");
        d.pick(w,Choice::Quit);
        check(m.requestQuit&&m.acceptExit(false),"explicit opt-out");
    }
    void files(fs::path parent){
        // The caller owns a fresh scratch directory. Do not follow a profile path.
        check(fs::is_directory(parent)&&fs::is_empty(parent)&&!fs::is_symlink(parent),"scratch only");
        auto slot=parent/"Chapter",other=parent/"Separate";
        check(fs::create_directory(slot)&&fs::create_directory(other),"new directories");
        auto file=slot/"Writer.lock",alt=other/"Writer.lock",text=slot/"Other.txt";
        std::ofstream(text)<<"preserve";
        Writer one,two,three;
        check(!one.take(text.c_str())&&fs::file_size(text)==8,"preserve unfamiliar file");
        check(Writer::allowed(slot.c_str(),true)&&!Writer::allowed(slot.c_str(),false),"folder only");
        check(one.take(file.c_str())&&one.held(),"acquired");
        check(!one.take(alt.c_str())&&!two.take(file.c_str()),"same-slot contention");
        check(three.take(alt.c_str()),"other profile independent");
        one.release();check(two.take(file.c_str()),"normal exit releases marker");
        check(!Writer::allowed(text.c_str(),true)&&fs::file_size(file)==0,"marker contains no data");
        auto p=slot/"First.bte",q=slot/"Next.bte",temp=slot/"pending.part";
        Bytes raw,a=encode(w.snapshot(),1),b=encode(w.snapshot(),2),c=encode(w.snapshot(),3);
        Journal disk;
        check(!one.stage(temp.c_str(),a)&&!two.stage(text.c_str(),a),"require owner and part name");
        check(!two.stage((other/"abc.part").c_str(),a)&&!two.stage((slot/"../a.part").c_str(),a),"no other slot");
        check(!two.stage(temp.c_str(),Bytes(4097))&&two.stage(temp.c_str(),a),"fresh stage");
        check(!two.publish(temp.c_str(),p.c_str(),b),"wrong receipt rejected");
        check(!two.publish(temp.c_str(),text.c_str(),a),"no unrelated file replacement");
        check(!two.stage(temp.c_str(),b),"exclusive create");
        check(two.publish(temp.c_str(),p.c_str(),a)&&Writer::read(p.c_str(),raw)&&disk.commit(a,raw),"publish first");
        check(two.stage(temp.c_str(),b)&&!one.publish(temp.c_str(),q.c_str(),b),"second stage interrupted");
        two.release();
        check(one.take(file.c_str()),"new process can take control");
        Bytes second;
        Snapshot safe;
        check(Writer::read(p.c_str(),raw)&&Writer::read(q.c_str(),second)&&
              disk.read(raw,second,safe)&&disk.sequence==1,"only published page seen");
        auto fresh=slot/"retry.part";
        check(one.stage(fresh.c_str(),b)&&one.publish(fresh.c_str(),q.c_str(),b),"second write");
        check(Writer::read(q.c_str(),second)&&disk.commit(b,second),"second read receipt");
        check(one.stage(fresh.c_str(),c)&&one.publish(fresh.c_str(),p.c_str(),c),"older sibling replaced");
        check(Writer::read(p.c_str(),raw)&&Writer::read(q.c_str(),second)&&raw==c&&second==b&&
              disk.read(raw,second,safe)&&disk.slot==0&&disk.sequence==3,"two-copy journal on disk");
        check(fs::file_size(text)==8&&fs::file_size(temp)==b.size(),"unrelated and interrupted files untouched");
        one.release();
#if !defined(_WIN32)
        fs::create_symlink(text,slot/"Shortcut");
        fs::create_directory_symlink(other,slot/"Sibling");
        check(!Writer::allowed((slot/"Sibling").c_str(),true),"no followed directories");
        check(!one.take((slot/"Shortcut").c_str()),"no followed files");
        fs::create_hard_link(file,slot/"Another");
        two.release();
        check(!one.take(file.c_str()),"hard link rejected");
        auto abandoned=slot/"Interrupted.lock";
        pid_t pid=::fork();
        check(pid>=0,"isolated child start");
        if(!pid){
            Writer child;
            ::_exit(child.take(abandoned.c_str())?0:4);
        }
        int status=-1;
        check(::waitpid(pid,&status,0)==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0,"simulate force-close");
        check(one.take(abandoned.c_str()),"no stale ownership after force-close");
#endif
    }
};
int main(int argc,char** argv){
    if(argc!=2)return 2;
    Test t;t.future();t.confirm();t.files(fs::path(argv[1]));
    std::cout<<"Independent chapter slot and exit checks "<<t.checks<<"\n";
}
