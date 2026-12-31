#pragma once
#include "CoreMinimal.h"
#include "../Core/BTEArchive.h"
#include "../Core/BTEWriter.h"
struct FBTEBookmark
{
    FString Folder;
    FDateTime Touched{};
    bte::Snapshot Safe{};
    bte::archive::Journal Journal;
};
// A new chapter allocates its own GUID. No save manager or path is shared
// with any parent game. Only strict child folder names are ever resolved.
struct FBTERecords
{
    TArray<FBTEBookmark> Profiles;
    FBTEBookmark Active;
    uint64 Confirmed=0;
    int32 Cursor=0;
    FString Notice;
    double NoticeTime=0.;
    bool bError=false;
    bool bUnusable=false;
    void Find();
    bool Resume(bte::World& W);
    void New();
    bool Save(const bte::World& W,bool bManual=false);
    void Step(double Dt){NoticeTime=FMath::Max(0.,NoticeTime-Dt);}
private:
    bte::archive::Writer Owner;
    bool bFreshRun=false;
    bool Reject(const TCHAR* Why);
};
