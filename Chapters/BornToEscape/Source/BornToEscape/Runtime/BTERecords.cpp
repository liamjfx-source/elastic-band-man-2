#include "BTERecords.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
using FRecord=bte::archive::Bytes;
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
FRecord PageBytes(const FString& Path)
{
    TArray<uint8> Data;
    const int64 Size=IFileManager::Get().FileSize(*Path);
    if(Size<=0||Size>4096||!FFileHelper::LoadFileToArray(Data,*Path)||Data.Num()!=Size)return {};
    return FRecord(Data.GetData(),Data.GetData()+Data.Num());
}
bool ReadPair(FBTEBookmark& Book)
{
    if(!IsChapterName(Book.Folder))return false;
    if(!Book.Journal.read(PageBytes(Page(Book.Folder,0)),PageBytes(Page(Book.Folder,1)),Book.Safe))return false;
    Book.Touched=IFileManager::Get().GetTimeStamp(*Page(Book.Folder,Book.Journal.slot));
    return true;
}
}
void FBTERecords::Find()
{
    Profiles.Reset();Cursor=0;bUnusable=false;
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
    Active=FBTEBookmark{};Confirmed=0;
    Active.Folder=FGuid::NewGuid().ToString(EGuidFormats::Digits);
    bFreshRun=true;bError=false;NoticeTime=0.;
}
bool FBTERecords::Resume(bte::World& W)
{
    if(!Profiles.IsValidIndex(Cursor))return false;
    auto Fresh=Profiles[Cursor];
    if(!ReadPair(Fresh)||!W.resume(Fresh.Safe))return Reject(TEXT("That chapter has changed. Please choose another."));
    Active=MoveTemp(Fresh);Confirmed=W.revision();bFreshRun=false;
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
            Active.Folder=FGuid::NewGuid().ToString(EGuidFormats::Digits);
            Folder=FPaths::Combine(Volume(),Active.Folder);
        }
        if(Disk.DirectoryExists(*Folder)||!Disk.MakeDirectory(*Folder,true))
            return Reject(TEXT("Choose a new chapter folder. Existing files were left alone."));
    }
    else
    {
        // Fail closed if another instance or an outside edit advanced this chapter.
        auto Latest=Active;
        if(!ReadPair(Latest)||Latest.Journal.slot!=Journal.slot||Latest.Journal.sequence!=Journal.sequence||
           bte::archive::encode(Active.Safe,Journal.sequence)!=bte::archive::encode(Latest.Safe,Journal.sequence))
            return Reject(TEXT("Another copy changed this chapter. Your last save is protected."));
    }
    const auto Snapshot=W.snapshot();
    auto Bytes=bte::archive::encode(Snapshot,Journal.sequence+1);
    if(Bytes.empty())return Reject(TEXT("Please return to a safe spot before saving."));
    const FString Final=Page(Active.Folder,Journal.next());
    const FString Temp=Final+TEXT(".")+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT(".part");
    TArray<uint8> Buffer;
    Buffer.Append(Bytes.data(),int32(Bytes.size()));
    // Read the staged bytes first. Only retire the older sibling. The last
    // confirmed page remains in place through interruption at either step.
    if(!FFileHelper::SaveArrayToFile(Buffer,*Temp,FILEWRITE_NoReplaceExisting)||PageBytes(Temp)!=Bytes)
        return Reject(TEXT("Save could not be staged. Check free space and try again."));
#if !UE_BUILD_SHIPPING
    // QA can stop a *new* chapter between verified temp write and publish.
    // Never attach this test hook to an existing profile. Do not exit the app.
    int32 BeforePublish=0;
    if(bFreshRun&&!bManual&&FParse::Value(FCommandLine::Get(),TEXT("BTETestStopBefore="),BeforePublish)
       &&BeforePublish>=2&&uint64(BeforePublish)==Journal.sequence+1)
        return Reject(TEXT("Test break before publish. The previous page remains live."));
#endif
    if(!Disk.Move(*Final,*Temp,true,false,false,true)||!Journal.commit(Bytes,PageBytes(Final)))
        return Reject(TEXT("Save could not be verified. Check free space and try again."));
    Confirmed=Snapshot.revision;Active.Safe=Snapshot;bError=false;
    Notice=TEXT("Saved at your safe spot");NoticeTime=bManual?2.5:.79;
    UE_LOG(LogTemp,Display,TEXT("BTE SAVED %s generation %llu room %d rev %llu"),
           *Active.Folder,static_cast<unsigned long long>(Journal.sequence),
           bte::index(Snapshot.progress.room),static_cast<unsigned long long>(Confirmed));
    return true;
}
