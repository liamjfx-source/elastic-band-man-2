#include "BTERecords.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
using FRecord=bte::archive::Bytes;
// The checksum is only a consistency check on this development recording.
// A resumed page and the last verified write must match, including inventory,
// the exact placed transform and the recorded safe spawn.
#if !UE_BUILD_SHIPPING
void RecordPage(const TCHAR* Action,const FBTEBookmark& Book)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("BTEObserve")))return;
    const auto Bytes=bte::archive::encode(Book.Safe,Book.Journal.sequence);
    if(Bytes.size()<4)return;
    uint32 Stamp=0;
    for(size_t I=0;I<4;++I)Stamp|=uint32(Bytes[Bytes.size()-4+I])<<(8*I);
    const auto& P=Book.Safe.progress;
    const int32 Milestone=P.room==bte::Room::Workshop&&bte::broken(P,bte::Camera::Door)?1:
        P.home.rested&&P.home.stash>0?(P.home.roofed?3:2):0;
    UE_LOG(LogTemp,Display,TEXT("BTE PAGE %s %s %llu %d %08X %d"),Action,*Book.Folder,
           static_cast<unsigned long long>(Book.Journal.sequence),
           bte::index(Book.Safe.progress.room),Stamp,Milestone);
}
#endif
FString Volume(){return FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("BornToEscape"),TEXT("LocalV2"));}
FString Page(const FString& Folder,int32 Slot)
{
    return FPaths::Combine(Volume(),Folder,Slot?TEXT("Next.bte"):TEXT("First.bte"));
}
bool IsChapterName(const FString& Name)
{
    FGuid Id;
    return Name.Len()==32&&FGuid::ParseExact(Name,EGuidFormats::Digits,Id)&&Id.IsValid()
           &&Name.Equals(Id.ToString(EGuidFormats::Digits),ESearchCase::CaseSensitive);
}
using FSlotWriter=bte::archive::Writer;
FString Physical(const FString& Input)
{
    FString Name=IFileManager::Get().ConvertToAbsolutePathForExternalAppForWrite(*Input);
    FPaths::NormalizeDirectoryName(Name);
    return Name;
}
bool Ordinary(const FString& Input,bool Directory)
{
    const auto Name=Physical(Input);
#if PLATFORM_WINDOWS
    return FSlotWriter::allowed(*Name,Directory);
#else
    return FSlotWriter::allowed(TCHAR_TO_UTF8(*Name),Directory);
#endif
}
bool SafeRoot()
{
    return Ordinary(FPaths::ProjectSavedDir(),true)&&
           Ordinary(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("BornToEscape")),true)&&
           Ordinary(Volume(),true);
}
bool SafeSlot(const FString& Name)
{
    return IsChapterName(Name)&&SafeRoot()&&Ordinary(FPaths::Combine(Volume(),Name),true)&&
           Ordinary(Page(Name,0),false)&&Ordinary(Page(Name,1),false);
}
bool Acquire(FSlotWriter& Owner,const FString& Slot)
{
    if(!SafeSlot(Slot)||Owner.held())return false;
    const auto Name=Physical(FPaths::Combine(Volume(),Slot,TEXT("Writer.lock")));
#if PLATFORM_WINDOWS
    return Owner.take(*Name);
#else
    return Owner.take(TCHAR_TO_UTF8(*Name));
#endif
}
using FLocalName=std::basic_string<FSlotWriter::PathChar>;
FLocalName FileName(const FString& Input)
{
    const auto Name=Physical(Input);
#if PLATFORM_WINDOWS
    return FLocalName(*Name);
#else
    return FLocalName(TCHAR_TO_UTF8(*Name));
#endif
}
FRecord PageBytes(const FString& Path)
{
    FRecord Bytes;
    if(!FSlotWriter::read(FileName(Path).c_str(),Bytes))return FRecord(4097);
    return Bytes;
}
bool ReadPair(FBTEBookmark& Book)
{
    if(!SafeSlot(Book.Folder))return false;
    if(!Book.Journal.read(PageBytes(Page(Book.Folder,0)),PageBytes(Page(Book.Folder,1)),Book.Safe))return false;
    Book.Touched=IFileManager::Get().GetTimeStamp(*Page(Book.Folder,Book.Journal.slot));
    return true;
}
}
void FBTERecords::Find()
{
    Profiles.Reset();Cursor=0;bUnusable=false;
    if(!IFileManager::Get().DirectoryExists(*Volume()))return;
    if(!SafeRoot()){bUnusable=true;return;}
    TArray<FString> Names;
    IFileManager::Get().FindFiles(Names,*FPaths::Combine(Volume(),TEXT("*")),false,true);
    for(const auto& Name:Names)
    {
        if(!IsChapterName(Name))continue;
        FBTEBookmark Item;Item.Folder=Name;
        if(ReadPair(Item))Profiles.Add(MoveTemp(Item));
        else bUnusable=true;
    }
    Profiles.Sort([](const FBTEBookmark& A,const FBTEBookmark& B){
        return A.Touched==B.Touched?A.Folder<B.Folder:A.Touched>B.Touched;
    });
}
void FBTERecords::New()
{
    Owner.release();Active=FBTEBookmark{};Confirmed=0;
    Active.Folder=FGuid::NewGuid().ToString(EGuidFormats::Digits);
    bFreshRun=true;bError=false;NoticeTime=0.;
}
bool FBTERecords::Resume(bte::World& W)
{
    if(!Profiles.IsValidIndex(Cursor))return false;
    auto Fresh=Profiles[Cursor];
    if(!Acquire(Owner,Fresh.Folder))return Reject(TEXT("Cannot open this save. Check for another game window."));
    if(!ReadPair(Fresh)||!W.resume(Fresh.Safe))
    {
        Owner.release();return Reject(TEXT("That save cannot be opened here. Both copies are safe."));
    }
    Active=MoveTemp(Fresh);Confirmed=W.revision();bFreshRun=false;
#if !UE_BUILD_SHIPPING
    RecordPage(TEXT("read"),Active);
#endif
    Notice=TEXT("Back at your safe spot");NoticeTime=2.;bError=false;
    UE_LOG(LogTemp,Display,TEXT("BTE READ %s generation %llu"),*Active.Folder,
           static_cast<unsigned long long>(Active.Journal.sequence));
    return true;
}
bool FBTERecords::Reject(const TCHAR* Why)
{
    bError=true;Notice=Why;NoticeTime=7.;
    UE_LOG(LogTemp,Error,TEXT("BTE SAVE HOLD %s"),Why);
    return false;
}
bool FBTERecords::Save(const bte::World& W,bool bManual)
{
    if(W.state().intro()||!W.revision())return false;
    if(!bManual&&(bError||Confirmed==W.revision()))return !bError;
    if(!IsChapterName(Active.Folder))return Reject(TEXT("No independent chapter selected."));
    auto& Journal=Active.Journal;
    FString Folder=FPaths::Combine(Volume(),Active.Folder);
    auto& Disk=IFileManager::Get();
    if(Journal.slot<0)
    {
        // Retry of a failed first write must not reuse or delete a directory
        // which may already contain a good page from the failed attempt.
        if(Disk.DirectoryExists(*Folder)&&bFreshRun&&bManual&&bError)
        {
            Owner.release();
            Active.Folder=FGuid::NewGuid().ToString(EGuidFormats::Digits);
            Folder=FPaths::Combine(Volume(),Active.Folder);
        }
        const FString Root=FPaths::ProjectSavedDir();
        const FString Chapter=FPaths::Combine(Root,TEXT("BornToEscape"));
        auto Assure=[&](const FString& Path){
            return (Disk.DirectoryExists(*Path)||Disk.MakeDirectory(*Path,false))&&Ordinary(Path,true);
        };
        if(!Assure(Root)||!Assure(Chapter)||!Assure(Volume())||
           Disk.DirectoryExists(*Folder)||!Disk.MakeDirectory(*Folder,false)||!Acquire(Owner,Active.Folder))
            return Reject(TEXT("Choose a new chapter folder. Existing files were left alone."));
    }
    else
    {
        // Fail closed if another instance or an outside edit advanced this chapter.
        auto Latest=Active;
        if(!Owner.held()||!ReadPair(Latest)||Latest.Journal.slot!=Journal.slot||Latest.Journal.sequence!=Journal.sequence||
           bte::archive::encode(Active.Safe,Journal.sequence)!=bte::archive::encode(Latest.Safe,Journal.sequence))
            return Reject(TEXT("Another copy changed this chapter. Your last save is protected."));
    }
    const auto Snapshot=W.snapshot();
    auto Bytes=bte::archive::encode(Snapshot,Journal.sequence+1);
    if(Bytes.empty())return Reject(TEXT("Please return to a safe spot before saving."));
    const FString Final=Page(Active.Folder,Journal.next());
    const FString Temp=Final+TEXT(".")+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT(".part");
    const auto Pending=FileName(Temp),Destination=FileName(Final);
    // Read the staged bytes first. Only retire the older sibling. The last
    // confirmed page remains in place through interruption at either step.
    if(!Owner.stage(Pending.c_str(),Bytes)||PageBytes(Temp)!=Bytes)
        return Reject(TEXT("Save could not be staged. Check free space and try again."));
#if !UE_BUILD_SHIPPING
    // QA can stop a *new* chapter between verified temp write and publish.
    // Never attach this test hook to an existing profile. Do not exit the app.
    int32 BeforePublish=0;
    if(bFreshRun&&!bManual&&FParse::Value(FCommandLine::Get(),TEXT("BTETestStopBefore="),BeforePublish)
       &&BeforePublish>=2&&uint64(BeforePublish)==Journal.sequence+1)
        return Reject(TEXT("Test break before publish. The previous page remains live."));
#endif
    if(!Owner.held()||!SafeSlot(Active.Folder)||!Ordinary(Temp,false)||
       !Owner.publish(Pending.c_str(),Destination.c_str(),Bytes)||!Journal.commit(Bytes,PageBytes(Final)))
        return Reject(TEXT("Save could not be verified. Check free space and try again."));
    Confirmed=Snapshot.revision;Active.Safe=Snapshot;bError=false;
#if !UE_BUILD_SHIPPING
    RecordPage(TEXT("write"),Active);
#endif
    Notice=TEXT("Saved at your safe spot");NoticeTime=bManual?2.5:.79;
    UE_LOG(LogTemp,Display,TEXT("BTE SAVED %s generation %llu room %d rev %llu"),
           *Active.Folder,static_cast<unsigned long long>(Journal.sequence),
           bte::index(Snapshot.progress.room),static_cast<unsigned long long>(Confirmed));
    return true;
}
