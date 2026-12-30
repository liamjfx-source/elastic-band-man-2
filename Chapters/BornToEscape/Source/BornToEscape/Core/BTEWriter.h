#pragma once
#include "BTEArchive.h"
#include <string>

namespace bte::archive {
// Directory-local, non-blocking and released on process exit, including a
// force-close. A leftover zero-byte lock marker never implies ownership.
class Writer {
public:
#if defined(_WIN32)
    using PathChar=wchar_t;
#else
    using PathChar=char;
#endif
    Writer()=default;
    Writer(const Writer&)=delete;
    Writer& operator=(const Writer&)=delete;
    ~Writer(){release();}
    bool take(const PathChar* marker);
    void release();
    bool held()const;
    // A new immutable scratch file is flushed and verified independently.
    // Only an older sibling can be retired. Do not publish through SaveGame.
    bool stage(const PathChar* scratch,const Bytes& bytes)const;
    bool publish(const PathChar* scratch,const PathChar* destination,const Bytes& expected)const;
    static bool read(const PathChar* name,Bytes& result);
    // A missing page may be created. A missing parent is an error.
    static bool allowed(const PathChar* path,bool folder);
private:
    using Name=std::basic_string<PathChar>;
    Name scope;
    bool child(const PathChar* path,bool scratch)const;
#if defined(_WIN32)
    void* handle=nullptr;
#else
    int fd=-1;
#endif
};
}
