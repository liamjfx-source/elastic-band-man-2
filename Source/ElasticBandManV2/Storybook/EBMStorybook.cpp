#if __has_include("../Journey/EBMJourney.h")
#include "EBMStorybook.h"
#include "../EBMWorld.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace EBMBook
{
namespace Detail
{
TArray<const FSection*>& Sections()
{
    static TArray<const FSection*> Values;
    return Values;
}

const FSection* Provider(const FString& Key)
{
    const FSection* Found=nullptr;
    for(const auto* P:Sections())
    {
        if(!P || !P->Id || Key!=P->Id) continue;
        if(Found || !P->Show || !P->Use || !P->Label) return nullptr;
        Found=P;
    }
    return Found;
}

struct FStop
{
    const TCHAR* Tag;
    EEBMKind Kind;
    const TCHAR* Caption;
};
constexpr FStop Places[]={
    {TEXT(""),EEBMKind::Scenery,TEXT("the path")},
    {TEXT("EBM_BOUND=station.tent"),EEBMKind::Tent,TEXT("the Woodland tent")},
    {TEXT("EBM_BOUND=station.sawmill"),EEBMKind::Sawmill,TEXT("the sawmill")},
    {TEXT("EBM_BOUND=station.workbench"),EEBMKind::Workbench,TEXT("the workbench")},
    {TEXT("EBM_BOUND=station.shop"),EEBMKind::Shop,TEXT("the Woodland shop")},
    {TEXT("EBM_BOUND=station.clinic"),EEBMKind::Hospital,TEXT("the clinic")}
};
constexpr int32 PerPage=5;
}

FRegister::FRegister(FSection Model):Item(Model)
{
    Detail::Sections().Add(&Item);
}
FRegister::~FRegister(){Detail::Sections().RemoveSingle(&Item);}

bool Ready(const AEBMCharacter& Hero)
{
    const auto* M=Hero.GetCharacterMovement();
    auto* Run=UEBMJourney::Find(Hero);
    return Run && Run->Writable() && Hero.Bands>0 && !Hero.IsHidden() && Hero.GetActorEnableCollision() &&
        !Hero.GetAttachParentActor() && !Hero.bCharging && !Hero.bGrappling &&
        !Hero.PendingSpecial.IsValid() && !Hero.Target && Hero.Aggro.IsEmpty() && M &&
        M->IsMovingOnGround() && Hero.GetVelocity().SizeSquared()<100.;
}

const TCHAR* Location(EStation Which)
{
    const int32 I=int32(Which);
    return Detail::Places[I>=0 && I<int32(UE_ARRAY_COUNT(Detail::Places))?I:0].Caption;
}

AEBMNode* Bound(AEBMCharacter& Hero,EStation Which)
{
    if(Which==EStation::None || int32(Which)>=int32(UE_ARRAY_COUNT(Detail::Places)) || !Hero.GetWorld())
        return nullptr;
    const auto& Stop=Detail::Places[int32(Which)];
    const FName Id(Stop.Tag);
    AEBMNode* One=nullptr;
    for(TActorIterator<AEBMNode> It(Hero.GetWorld());It;++It)
    {
        if(!It->ActorHasTag(Id)) continue;
        if(One || It->Kind!=Stop.Kind || It->bDepleted) return nullptr;
        One=*It;
    }
    return One;
}

bool Beside(AEBMCharacter& Hero,AActor& Station,double Range)
{
    UWorld* W=Hero.GetWorld();
    if(!W || W!=Station.GetWorld() || !IsValid(&Station) || !Ready(Hero) ||
       !FMath::IsFinite(Range) || Range<=0. || Range>450.) return false;
    const FVector At=Station.GetActorLocation(),Eye=Hero.GetActorLocation()+FVector(0,0,42);
    if(At.ContainsNaN() || Eye.ContainsNaN() || FMath::Abs(At.Z-Hero.GetActorLocation().Z)>165. ||
       FVector::Dist2D(At,Eye)>Range) return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMBookSight),false,&Hero);
    Query.AddIgnoredActor(&Station);
    return !W->LineTraceTestByChannel(Eye,At+FVector(0,0,64),ECC_Visibility,Query);
}

bool FContext::At(EStation Which) const
{
    auto* Site=Bound(Hero,Which);
    return Site && Beside(Hero,*Site);
}

FString FContext::Route(EStation Which) const
{
    const FString Name=Location(Which);
    auto* Site=Bound(Hero,Which);
    if(!Site) return TEXT("Look for ")+Name+TEXT(" in Woodland. This area is unavailable here.");
    if(Beside(Hero,*Site)) return TEXT("You are beside ")+Name+TEXT(".");
    const FVector V=Site->GetActorLocation()-Hero.GetActorLocation();
    const double Metres=V.Size2D()*.01;
    if(Metres<3.26) return TEXT("Stand still by ")+Name+TEXT(" with a clear view and no fight in progress.");
    const double Bearing=FMath::UnwindDegrees(V.Rotation().Yaw-Hero.GetActorRotation().Yaw);
    const TCHAR* Way=FMath::Abs(Bearing)<29.?TEXT("ahead"):FMath::Abs(Bearing)>145.?TEXT("behind you"):
                    Bearing<0.?TEXT("to your left"):TEXT("to your right");
    return FString::Printf(TEXT("Face %s. It is %.0f m %s as your hero stands."),*Name,Metres,Way);
}

bool FPanel::Back()
{
    Offset=0;
    if(!Question.Id.IsEmpty()){Question={};return true;}
    if(!Topic.IsEmpty()){Topic.Reset();return true;}
    if(!Category.IsEmpty()){Category.Reset();return true;}
    return false;
}

void FPanel::Contents(const FContext& C,FView& Out) const
{
    if(!Category.IsEmpty())
    {
        if(const auto* P=Detail::Provider(Category)) P->Show(C,Topic,Out);
        else Out.Heading=TEXT("This activity is unavailable");
        return;
    }
    Out.Tag=TEXT("YOUR ADVENTURE");
    Out.Heading=TEXT("Stories and local jobs");
    Out.Text=TEXT("Follow a lead or go exploring. You can come back to these pages whenever you like.");
    Out.Hint=C.Session.Writable()?TEXT("Visit a place to use its tools or talk to someone there.")
                                 :TEXT("This adventure is read only. Your files are safe.");
    auto List=Detail::Sections();
    List.Sort([](const FSection& A,const FSection& B){
        if(A.Order!=B.Order) return A.Order<B.Order;
        return FCString::Strcmp(A.Id,B.Id)<0;
    });
    for(const auto* P:List) if(Detail::Provider(P->Id)==P) Out.Link(P->Id,P->Label);
}

const FView& FPanel::Display(AEBMCharacter& Hero,uint32 Lessons)
{
    Shown={};
    auto* Run=UEBMJourney::Find(Hero);
    if(!Run) {Shown.Heading=TEXT("Choose an adventure first");return Shown;}
    if(!Stamp.Matches(Run->Ticket())) Question={};
    Stamp=Run->Ticket();
    Contents({Hero,*Run,Lessons},Shown);
    if(!Question.Id.IsEmpty())
    {
        Shown.Tag=TEXT("CHECK YOUR CHOICE");
        Shown.Hint=Question.Label;
        Shown.Choices.Reset();
        Shown.Offer(TEXT("@no"),TEXT("Go back"));
        Shown.Offer(TEXT("@yes"),TEXT("Confirm"));
    }
    else if(Shown.Choices.Num()>Detail::PerPage)
    {
        const int32 Count=Shown.Choices.Num();
        Offset=FMath::Clamp(Offset,0,(Count-1)/Detail::PerPage*Detail::PerPage);
        auto All=MoveTemp(Shown.Choices);
        Shown.Choices.Reset();
        for(int32 I=Offset;I<FMath::Min(Count,Offset+Detail::PerPage);++I)
            Shown.Choices.Add(MoveTemp(All[I]));
        if(Offset>0) Shown.Offer(TEXT("@prev"),TEXT("Previous page"));
        if(Offset+Detail::PerPage<Count) Shown.Offer(TEXT("@next"),TEXT("More"));
    }
    else Offset=0;
    return Shown;
}

FString FPanel::Choose(AEBMCharacter& Hero,uint32 Lessons,int32 Index)
{
    auto* Run=UEBMJourney::Find(Hero);
    if(!Run || !Shown.Choices.IsValidIndex(Index) || !Stamp.Matches(Run->Ticket()))
    {
        Question={};
        return TEXT("Your adventure changed. Choose again.");
    }
    FChoice Pick=Shown.Choices[Index];
    if(Pick.Id==TEXT("@prev")){Offset=FMath::Max(0,Offset-Detail::PerPage);return {};}
    if(Pick.Id==TEXT("@next")){Offset+=Detail::PerPage;return {};}
    if(Pick.Id==TEXT("@no")){Question={};return {};}
    const bool bConfirmed=Pick.Id==TEXT("@yes");
    if(bConfirmed){Pick=Question;Question={};}
    FContext C{Hero,*Run,Lessons};
    FView Current;
    Contents(C,Current);
    int32 Matches=0;
    for(const auto& Item:Current.Choices) if(Item.Same(Pick)) ++Matches;
    if(Pick.Id.IsEmpty() || Matches!=1) return TEXT("That choice changed. Read the page again.");
    if(Pick.bLink)
    {
        if(Category.IsEmpty()) Category=Pick.Id;
        else Topic=Pick.Id;
        Offset=0;
        return {};
    }
    const auto* Page=Detail::Provider(Category);
    if(!Page || !Run->Writable()) return TEXT("This adventure is read only.");
    if(!Ready(Hero)) return TEXT("Finish your action, then stand still to take part.");
    if(Pick.bConfirm && !bConfirmed){Question=Pick;return {};}
    return Page->Use(C,Topic,Pick.Id);
}
}
#endif

