#include "EBMFieldHands.h"
#if __has_include("../Journey/EBMJourney.h") && __has_include("../Workshop/EBMWorkshop.h")
#include "EBMFieldGesture.h"
#include "../EBMCoilAnim.h"
#include "../Journey/EBMJourney.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#define EBM_WORK_HOST 1

namespace EBMFieldHands
{
bool Enabled()
{
    static const bool Use=FParse::Param(FCommandLine::Get(),TEXT("EBMFieldHands")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("EBMNoStretchPose"));
    return Use && AEBMController::UnifiedStretchEnabled();
}

static UEBMFieldHands* OwnerFor(AEBMCharacter& H)
{
    if(!Enabled() || !IsInGameThread() || !IsValid(&H) || !H.GetWorld() ||
       H.GetNetMode()!=NM_Standalone || !H.HasAuthority() || !H.IsLocallyControlled() ||
       !H.GetMesh() || !UEBMCoilAnim::Find(H)) return nullptr;
    if(auto* Prev=H.FindComponentByClass<UEBMFieldHands>()) return Prev;
    auto* Fresh=NewObject<UEBMFieldHands>(&H,NAME_None,RF_Transient);
    H.AddInstanceComponent(Fresh);
    Fresh->RegisterComponent();
    Fresh->AddTickPrerequisiteComponent(H.GetMesh());
    if(!Fresh->IsRegistered()){Fresh->DestroyComponent();return nullptr;}
    return Fresh;
}

const TCHAR* FGesture::Model() const
{
    switch(Task)
    {
        case ETask::Chop:return TEXT("WoodAxe");
        case ETask::Sift:return TEXT("RiverSieve");
        case ETask::Retrieve:return TEXT("LoopMagnet");
        case ETask::Mill:return TEXT("FreshTimber");
        case ETask::Assemble:return TEXT("BenchMallet");
        default:return nullptr;
    }
}
}

void UEBMFieldHands::Worked(AEBMCharacter& H,const AEBMNode& Node)
{
    if(!IsValid(&Node) || H.Target.Get()!=&Node || H.GetWorld()!=Node.GetWorld()) return;
    if(auto* C=EBMFieldHands::OwnerFor(H)) C->Accept(H,&Node,false);
}

void UEBMFieldHands::Crafted(AEBMCharacter& H)
{
    if(auto* C=EBMFieldHands::OwnerFor(H)) C->Accept(H,nullptr,true);
}

void UEBMFieldHands::Cancel(AEBMCharacter& H)
{
    if(EBMFieldHands::Enabled())
        if(auto* C=H.FindComponentByClass<UEBMFieldHands>()) C->Clear();
}

void UEBMFieldHands::Accept(AEBMCharacter& H,const AEBMNode* Node,bool Bench)
{
    using namespace EBMFieldHands;
    Clear();
    FGesture G;
    if(!G.Prepare(H,Node,Bench)) return;
    if(const TCHAR* Id=G.Model())
    {
        const auto Path=FString::Printf(TEXT("/Game/Generated/FieldHands/H01/SM_%s.SM_%s"),Id,Id);
        auto* Model=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        auto* Finish=IsValid(Model)?Model->GetMaterial(0):nullptr;
        if(!IsValid(Finish) || Model->GetPathName()!=Path ||
           Finish->GetPathName()!=TEXT("/Game/Generated/FieldHands/H01/M_Meridian_Metal.M_Meridian_Metal"))
        {
            // A skipped art import cannot move or undo a gameplay action.
            if(G.Task==ETask::Chop) G.Task=ETask::Pull;
            else if(G.Task==ETask::Sift) G.Task=ETask::Scoop;
            else if(G.Task==ETask::Retrieve) G.Task=ETask::Sort;
            else return;
        }
        else
        {
            if(!IsValid(Prop.Get()))
            {
                Prop=NewObject<UStaticMeshComponent>(&H,NAME_None,RF_Transient);
                H.AddInstanceComponent(Prop.Get());
                Prop->SetupAttachment(H.GetRootComponent());
                Prop->SetAbsolute(true,true,true);
                Prop->SetMobility(EComponentMobility::Movable);
                Prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Prop->SetGenerateOverlapEvents(false);
                Prop->SetCanEverAffectNavigation(false);
                Prop->SetVisibility(false);
                Prop->SetCastShadow(true);
                Prop->RegisterComponent();
            }
            if(!Prop->IsRegistered()) return;
            if(Prop->GetStaticMesh()!=Model) Prop->SetStaticMesh(Model);
            if(Prop->GetStaticMesh()!=Model) return;
        }
    }
    Active=MakeShared<FGesture>(MoveTemp(G));
    SetComponentTickEnabled(true);
}

bool UEBMFieldHands::Capture(USkeletalMeshComponent* Mesh,bool Available,EBMCoilReach::FFrame& Out)
{
    if(!IsInGameThread() || !IsValid(Mesh) || !EBMFieldHands::Enabled()) return false;
    auto* H=Cast<AEBMCharacter>(Mesh->GetOwner());
    if(!IsValid(H) || H->GetMesh()!=Mesh || !H->GetWorld()) return false;
    auto* C=H->FindComponentByClass<UEBMFieldHands>();
    if(!C || !C->Active) return false;
    if(H->GetWorld()->IsPaused()) return false;
    if(!Available || !C->Active->Sample(*H,Out)){C->Clear();return false;}
    return true;
}
#endif

UEBMFieldHands::UEBMFieldHands()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=false;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

void UEBMFieldHands::Clear()
{
#if defined(EBM_WORK_HOST)
    if(IsValid(Prop.Get())) Prop->SetVisibility(false);
    Active.Reset();
#endif
    SetComponentTickEnabled(false);
}

void UEBMFieldHands::TickComponent(float Dt,ELevelTick Mode,FActorComponentTickFunction* Function)
{
    Super::TickComponent(Dt,Mode,Function);
#if defined(EBM_WORK_HOST)
    auto* H=Cast<AEBMCharacter>(GetOwner());
    if(!Active || !IsValid(H) || !Active->Current(*H)){Clear();return;}
    if(IsValid(Prop.Get()))
    {
        const bool Show=Active->Model() && Active->Present(*H,*Prop.Get());
        if(Prop->IsVisible()!=Show) Prop->SetVisibility(Show);
    }
#endif
}

void UEBMFieldHands::EndPlay(const EEndPlayReason::Type Reason)
{
    Clear();
#if defined(EBM_WORK_HOST)
    if(IsValid(Prop.Get()) && Reason!=EEndPlayReason::Destroyed &&
       Reason!=EEndPlayReason::Quit) Prop->DestroyComponent();
    Prop=nullptr;
#endif
    Super::EndPlay(Reason);
}
#if defined(EBM_WORK_HOST)
#undef EBM_WORK_HOST
#endif

