#pragma once
#include "CoreMinimal.h"
#include "../Journey/EBMJourney.h"

class AActor;
class AEBMNode;
class AEBMCharacter;

// Content plug-ins contribute to the existing paused Slate menu. The same
// row token drives keyboard, controller, pointer and touch activation.
namespace EBMBook
{
enum class EStation : uint8 { None, Tent, Mill, Bench, Shop, Clinic };

struct FContext
{
    AEBMCharacter& Hero;
    UEBMJourney& Session;
    uint32 Lessons;
    bool At(EStation Station) const;
    FString Route(EStation Station) const;
};

bool Ready(const AEBMCharacter& Hero);
AEBMNode* Bound(AEBMCharacter& Hero,EStation Which);
const TCHAR* Location(EStation Which);
bool Beside(AEBMCharacter& Hero,AActor& Station,double Range=325.);

struct FChoice
{
    FString Id,Label;
    bool bConfirm=false,bLink=false;
    bool Same(const FChoice& B) const
    {
        return Id==B.Id && Label==B.Label && bConfirm==B.bConfirm && bLink==B.bLink;
    }
};

struct FView
{
    FString Tag,Heading,Text,Hint,Detail;
    TArray<FChoice> Choices;
    void Offer(const FString& Id,const FString& Caption,bool Ask=false)
    {
        Choices.Add(FChoice{Id,Caption,Ask,false});
    }
    void Link(const FString& Topic,const FString& Caption)
    {
        Choices.Add(FChoice{Topic,Caption,false,true});
    }
};

struct FSection
{
    const TCHAR* Id;
    const TCHAR* Label;
    int32 Order;
    void (*Show)(const FContext&,const FString& Topic,FView&);
    FString (*Use)(const FContext&,const FString& Topic,const FString& Action);
};

class FRegister
{
    FSection Item;
public:
    explicit FRegister(FSection Model);
    ~FRegister();
    FRegister(const FRegister&)=delete;
    FRegister& operator=(const FRegister&)=delete;
};

class FPanel
{
    FString Category,Topic;
    FChoice Question;
    EBMJourney::FStamp Stamp;
    FView Shown;
    int32 Offset=0;
    void Contents(const FContext& C,FView& Out) const;

public:
    bool Back();
    const FView& Display(AEBMCharacter& Hero,uint32 Lessons);
    FString Choose(AEBMCharacter& Hero,uint32 Lessons,int32 Index);
};

namespace Case
{
    // Actual service callbacks from #102, never triggered by reading a page.
    enum class EEvent : uint8 { Record, Valve, Editor, Print };
    bool Accept(AEBMCharacter& Hero,EEvent Event,const FString& Key);
    FGuid Loaded(const AEBMCharacter* Hero);
    void Restore(const AEBMCharacter* Hero,const TMap<FString,FString>& DistrictFiles,
                 TSet<FString>& Evidence,TSet<FString>& Valves,bool& Released);
    const TCHAR* const* FileIds();
    int32 Count();
    FString NextLead(const UEBMJourney& Session);
}
}

