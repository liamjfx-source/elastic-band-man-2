#include "BTEWriter.h"
#if defined(_WIN32)
#if __has_include("Windows/WindowsHWrapper.h")
#include "Windows/WindowsHWrapper.h"
#else
#include <windows.h>
#endif
#else
#include <cerrno>
#include <cstdio>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace bte::archive {
namespace {
#if defined(_WIN32)
constexpr auto separators=L"/\\";
constexpr auto unsafe=L"/\\:\n\r";
constexpr auto scratchEnd=L".part";
constexpr auto firstPage=L"First.bte";
constexpr auto nextPage=L"Next.bte";
#else
constexpr auto separators="/";
constexpr auto unsafe="/\\:\n\r";
constexpr auto scratchEnd=".part";
constexpr auto firstPage="First.bte";
constexpr auto nextPage="Next.bte";
#endif
}
bool Writer::child(const PathChar* path,bool scratch)const{
    if(!held()||scope.empty())return false;
    Name p(path);
    if(p.size()<=scope.size()||p.compare(0,scope.size(),scope)!=0)return false;
    const auto tail=p.substr(scope.size());
    if(tail.find_first_of(unsafe)!=Name::npos)return false;
    if(!scratch)return tail==firstPage||tail==nextPage;
    return tail.size()>5&&tail.compare(tail.size()-5,5,scratchEnd)==0;
}
bool Writer::publish(const PathChar* scratch,const PathChar* destination,const Bytes& expected)const{
    Bytes check;
    if(!child(scratch,true)||!child(destination,false)||expected.empty()||
       !read(scratch,check)||check!=expected||!allowed(destination,false))return false;
#if defined(_WIN32)
    if(!::MoveFileExW(scratch,destination,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return false;
#else
    int parent=::open(scope.c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    if(parent<0)return false;
    const bool moved=::rename(scratch,destination)==0;
    const bool synced=moved&&(::fsync(parent)==0||errno==EINVAL||errno==ENOTSUP);
    ::close(parent);
    if(!synced)return false;
#endif
    return read(destination,check)&&check==expected;
}
#if defined(_WIN32)
bool Writer::held()const{return handle!=nullptr;}
bool Writer::allowed(const PathChar* path,bool folder){
    DWORD attributes=::GetFileAttributesW(path);
    if(attributes==INVALID_FILE_ATTRIBUTES)return !folder&&::GetLastError()==ERROR_FILE_NOT_FOUND;
    if((attributes&FILE_ATTRIBUTE_REPARSE_POINT)||bool(attributes&FILE_ATTRIBUTE_DIRECTORY)!=folder)return false;
    if(folder)return true;
    auto h=::CreateFileW(path,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                         nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    BY_HANDLE_FILE_INFORMATION info{};
    bool safe=::GetFileInformationByHandle(h,&info)&&info.nNumberOfLinks==1&&
              !(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));
    ::CloseHandle(h);return safe;
}
bool Writer::take(const PathChar* marker){
    if(held()||!allowed(marker,false))return false;
    Name markerName(marker);
    auto split=markerName.find_last_of(separators);
    if(split==Name::npos||!split||!allowed(markerName.substr(0,split).c_str(),true))return false;
    scope=markerName.substr(0,split+1);
    auto h=::CreateFileW(marker,GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,
                        FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    BY_HANDLE_FILE_INFORMATION info{};
    if(!::GetFileInformationByHandle(h,&info)||info.nNumberOfLinks!=1||
       (info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))!=0||
       info.nFileSizeHigh||info.nFileSizeLow){
        ::CloseHandle(h);return false;
    }
    handle=h;return true;
}
bool Writer::read(const PathChar* name,Bytes& result){
    result.clear();
    auto h=::CreateFileW(name,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
                         OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(h==INVALID_HANDLE_VALUE)return ::GetLastError()==ERROR_FILE_NOT_FOUND;
    BY_HANDLE_FILE_INFORMATION info{};
    bool ok=::GetFileInformationByHandle(h,&info)&&info.nNumberOfLinks==1&&
            !(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))&&
            info.nFileSizeHigh==0&&info.nFileSizeLow<=4096;
    if(ok&&info.nFileSizeLow){
        result.resize(info.nFileSizeLow);
        DWORD count=0;
        ok=::ReadFile(h,result.data(),info.nFileSizeLow,&count,nullptr)&&count==info.nFileSizeLow;
    }
    ::CloseHandle(h);
    if(!ok)result.clear();
    return ok;
}
bool Writer::stage(const PathChar* scratch,const Bytes& bytes)const{
    if(!child(scratch,true)||bytes.empty()||bytes.size()>4096)return false;
    auto h=::CreateFileW(scratch,GENERIC_WRITE,0,nullptr,CREATE_NEW,
                         FILE_ATTRIBUTE_NORMAL|FILE_FLAG_WRITE_THROUGH,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    DWORD count=0;
    bool ok=::WriteFile(h,bytes.data(),DWORD(bytes.size()),&count,nullptr)&&
            count==DWORD(bytes.size())&&::FlushFileBuffers(h);
    return ::CloseHandle(h)&&ok;
}
void Writer::release(){
    if(handle){::CloseHandle(handle);handle=nullptr;}
}
#else
bool Writer::held()const{return fd>=0;}
bool Writer::allowed(const PathChar* path,bool folder){
    struct stat entry{};
    if(::lstat(path,&entry)!=0)return !folder&&errno==ENOENT;
    return folder?S_ISDIR(entry.st_mode):S_ISREG(entry.st_mode)&&entry.st_nlink==1;
}
bool Writer::take(const PathChar* marker){
    if(held()||!allowed(marker,false))return false;
    Name markerName(marker);
    auto split=markerName.find_last_of(separators);
    if(split==Name::npos||!split||!allowed(markerName.substr(0,split).c_str(),true))return false;
    scope=markerName.substr(0,split+1);
    int handle=::open(marker,O_CREAT|O_RDWR|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK,0600);
    if(handle<0)return false;
    struct stat info{};
    if(::fstat(handle,&info)!=0||!S_ISREG(info.st_mode)||info.st_nlink!=1||info.st_size!=0||
       ::flock(handle,LOCK_EX|LOCK_NB)!=0){
        ::close(handle);return false;
    }
    fd=handle;return true;
}
bool Writer::read(const PathChar* name,Bytes& result){
    result.clear();
    int file=::open(name,O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);
    if(file<0)return errno==ENOENT;
    struct stat info{};
    bool ok=::fstat(file,&info)==0&&S_ISREG(info.st_mode)&&info.st_nlink==1&&
            info.st_size>=0&&info.st_size<=4096;
    if(ok){
        result.resize(size_t(info.st_size));
        size_t cursor=0;
        while(cursor<result.size()){
            ssize_t n=::read(file,result.data()+cursor,result.size()-cursor);
            if(n<0&&errno==EINTR)continue;
            if(n<=0){ok=false;break;}
            cursor+=size_t(n);
        }
    }
    ::close(file);
    if(!ok)result.clear();
    return ok;
}
bool Writer::stage(const PathChar* scratch,const Bytes& bytes)const{
    if(!child(scratch,true)||bytes.empty()||bytes.size()>4096)return false;
    int file=::open(scratch,O_CREAT|O_WRONLY|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
    if(file<0)return false;
    size_t cursor=0;
    while(cursor<bytes.size()){
        ssize_t n=::write(file,bytes.data()+cursor,bytes.size()-cursor);
        if(n<0&&errno==EINTR)continue;
        if(n<=0)break;
        cursor+=size_t(n);
    }
    bool ok=cursor==bytes.size()&&::fsync(file)==0;
    return ::close(file)==0&&ok;
}
void Writer::release(){
    if(fd>=0){::close(fd);fd=-1;}
}
#endif
}
