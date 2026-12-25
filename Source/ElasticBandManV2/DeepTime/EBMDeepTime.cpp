#include "EBMDeepTime.h"
#if __has_include("../Workshop/EBMWorkshop.h") && __has_include("../FieldHands/EBMFieldHands.h") && __has_include("../Reclaim/EBMReclaim.h")
#define EBM_DEEP_TIME_HOST 1
#include "EBMDigGround.h"
#include "../EBMWoodlandGameMode.h"
#include "../FieldHands/EBMFieldGesture.h"
#include "../Reclaim/EBMReclaim.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMDig
{
struct FPlots
{
    FPatch Plots[Count+1];
    FGuid Session;
    // Remember the scheduler's deadline even across deselection and
    // packing. Select() clears NextAction when the same site is tapped.
    double NotBefore=0.;

    void Reset(AEBMCharacter* H)
    {
        for(auto& Plot:Plots) Plot.Clear(H);
        Session.Invalidate();
        NotBefore=0.;
    }

    void Visit(AEBMCharacter& H,UEBMJourney& Run,const FModels& Library)
    {
        const double Now=H.GetWorld()->GetTimeSeconds();
        Session=Run.Ticket().Session;
        for(int32 I=0;I<=Count;++I)
        {
            auto& P=Plots[I];
            const bool Show=Field(Run) && (I==Count?Run.Get(Page,TEXT("case"))!=0:!Wait(Run,Sites[I]));
            if(!Show){P.Clear(&H);continue;}
            if(Now<P.Next) continue;
            const int32 Row=I==Count?0:Depth(Run,Sites[I]);
            if(Row<0 || Row>=Layers) continue;
            auto* Model=Library[I*Layers+Row].Get();
            if(P.Display.IsValid())
            {
                auto* N=P.Node();
                if(P.Sound(H) && P.Art->GetStaticMesh()==Model && (I==Count ||
                  (N && !N->bDepleted && N->HP==Layers-Row && N->ActorHasTag(FName(Mark)) &&
                   P.Pick.IsValid() && P.Pick->IsQueryCollisionEnabled())))
                {
                    P.Next=Now+1.;
                    continue;
                }
                P.Clear(&H);
            }
            auto* Ref=P.Source.Get();
            if(!Ref || P.Wedge%12==0) Ref=Landmark(H,I);
            if(!Ref){P.Source.Reset();P.Next=Now+4.;continue;}
            P.Source=Ref;
            if(P.Place(H,*Ref,Plots,I,Row,Model)) P.Next=Now+1.;
            else
            {
                P.Wedge=(P.Wedge+1)%36;
                P.Next=Now+(P.Wedge?.2:8.);
            }
        }
    }

    static bool Beside(AEBMCharacter& H,const FPatch& P)
    {
        auto* W=H.GetWorld();
        auto* M=H.GetCharacterMovement();
        const auto* Cap=H.GetCapsuleComponent();
        if(!W || W->IsPaused() || !M || !M->IsMovingOnGround() || !M->CurrentFloor.IsWalkableFloor() ||
           !Cap || H.bIsCrouched || M->bWantsToCrouch || H.Bands<=0 || H.bCharging || H.bGrappling ||
           H.IsHidden() || H.GetAttachParentActor() || H.IsPlayingRootMotion() || !H.GetActorEnableCollision() ||
           !H.Aggro.IsEmpty() || H.PendingSpecial.IsValid() || !H.IsLocallyControlled() || !H.HasAuthority() ||
           H.GetNetMode()!=NM_Standalone || !AEBMController::CanFreeSwing(H) ||
           H.GetVelocity().SizeSquared()>100. || !P.Pick.IsValid() || !P.Pick->IsQueryCollisionEnabled() ||
           !P.Sound(H)) return false;
        const FVector Centre=H.GetActorLocation(),Feet=Centre-Z*Cap->GetScaledCapsuleHalfHeight();
        const FVector Dir=P.Foot-Feet;
        if(Dir.ContainsNaN() || Dir.Size2D()<76. || Dir.Size2D()>240. || FMath::Abs(Dir.Z)>24. ||
           FVector::DotProduct(Dir.GetSafeNormal2D(),H.GetActorForwardVector())<-.18) return false;
        FHitResult Hit;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMDigSight),false,&H);
        return W->LineTraceSingleByChannel(Hit,Centre+Z*35.,P.Foot+Z*18.,ECC_Visibility,Q) &&
            Hit.GetComponent()==P.Pick.Get() && Hit.GetActor()==P.Node();
    }

    void Hit(AEBMCharacter& H,UEBMJourney& Run,const FModels& Library,int32 I)
    {
        auto& P=Plots[I];
        auto* N=P.Node();
        const auto Stop=[&](const FString& Note){H.Target=nullptr; H.Notify(Note);};
        if(!N || H.Target.Get()!=N || !Beside(H,P))
            return Stop(TEXT("Face the stripes from one or two steps away. Stand still and select them again."));
        if(P.Source.Get()!=Landmark(H,I) || !Field(Run) || Run.Ticket().Session!=Session ||
           !N->ActorHasTag(FName(Mark))) return Stop(TEXT("Open the Fossil Club again."));
        const double Now=H.GetWorld()->GetTimeSeconds();
        if(!FMath::IsFinite(Now) || !FMath::IsFinite(H.NextAction) || double(H.NextAction)<=Now)
            return Stop(TEXT("Select the patch once to start."));
        if(Now<NotBefore){H.NextAction=float(NotBefore);return;}
        FString Note;
        if(!Excavate(H,Run,I,*N,Note)) return Stop(Note);
        NotBefore=double(H.NextAction);
        UEBMFieldHands::Worked(H,*N);
        --N->HP;
        if(N->HP<=0)
        {
            // Keep the final surface under the tool through the impact.
            N->bDepleted=true;
            H.Target=nullptr;
            N->SetActorEnableCollision(false);
            N->SetLifeSpan(.86f);
            P.Display.Reset();
            P.Clear(&H);
        }
        else
        {
            auto* Model=Library[I*Layers+Depth(Run,Sites[I])].Get();
            P.Art->SetStaticMesh(Model);
            if(P.Art->GetStaticMesh()!=Model) P.Clear(&H);
        }
        H.Notify(Note);
    }
};
}
#endif

UEBMDeepTime::UEBMDeepTime()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    PrimaryComponentTick.TickGroup=TG_PostPhysics;
    PrimaryComponentTick.TickInterval=.2f;
}

void UEBMDeepTime::Install(AEBMCharacter& H)
{
#if defined(EBM_DEEP_TIME_HOST)
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMDeepTime")) || !EBMReclaim::Enabled() ||
       !EBMFieldHands::Enabled() || !H.HasAuthority() || H.GetNetMode()!=NM_Standalone ||
       H.FindComponentByClass<UEBMDeepTime>() || !H.GetWorld() ||
       !H.GetWorld()->GetAuthGameMode<AEBMWoodlandGameMode>()) return;
    EBMDig::FModels Data;
    for(const auto* Id:EBMDig::Models)
    {
        const FString Name=FString::Printf(TEXT("/Game/Generated/DeepTime/D01/SM_%s.SM_%s"),Id,Id);
        auto* Model=LoadObject<UStaticMesh>(nullptr,*Name,nullptr,LOAD_NoWarn);
        auto* Finish=IsValid(Model)?Model->GetMaterial(0):nullptr;
        if(!IsValid(Finish) || Model->GetPathName()!=Name ||
           Finish->GetPathName()!=TEXT("/Game/Generated/DeepTime/D01/M_Meridian_Metal.M_Meridian_Metal"))
        {
            UE_LOG(LogTemp,Warning,TEXT("Fossil Club needs D01 mesh and finish for %s"),Id);
            return;
        }
        Data.Add(Model);
    }
    auto* C=NewObject<UEBMDeepTime>(&H,NAME_None,RF_Transient);
    C->Library=MoveTemp(Data);
    C->Plots=MakeShared<EBMDig::FPlots>();
    H.AddInstanceComponent(C);
    C->RegisterComponent();
#endif
}

bool UEBMDeepTime::Act(AEBMCharacter& H)
{
#if defined(EBM_DEEP_TIME_HOST)
    auto* N=H.Target.Get();
    if(!IsValid(N)) return false;
    auto* C=H.FindComponentByClass<UEBMDeepTime>();
    if(C && C->Plots)
        for(int32 I=0;I<EBMDig::Count;++I)
        {
            if(C->Plots->Plots[I].Node()!=N) continue;
            auto* Run=UEBMJourney::Find(H);
            if(Run && C->Library.Num()==int32(UE_ARRAY_COUNT(EBMDig::Models)))
                C->Plots->Hit(H,*Run,C->Library,I);
            else H.Target=nullptr;
            return true;
        }
    if(N->ActorHasTag(FName(EBMDig::Mark))){H.Target=nullptr;return true;}
#endif
    return false;
}

AEBMNode* UEBMDeepTime::Marker(int32 Id) const
{
#if defined(EBM_DEEP_TIME_HOST)
    auto* H=Cast<AEBMCharacter>(GetOwner());
    auto* Run=H?UEBMJourney::Find(*H):nullptr;
    if(!Run || !Plots || Plots->Session!=Run->Ticket().Session || Id<0 || Id>=EBMDig::Count ||
       !EBMDig::Field(*Run) || EBMDig::Wait(*Run,EBMDig::Sites[Id])) return nullptr;
    const auto& P=Plots->Plots[Id];
    if(P.Sound(*H)) return P.Node();
#endif
    return nullptr;
}

void UEBMDeepTime::TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* F)
{
    Super::TickComponent(Dt,Group,F);
#if defined(EBM_DEEP_TIME_HOST)
    auto* H=Cast<AEBMCharacter>(GetOwner());
    auto* Run=H?UEBMJourney::Find(*H):nullptr;
    if(!Plots) return;
    if(Plots->Session.IsValid() && (!Run || Plots->Session!=Run->Ticket().Session)) Plots->Reset(H);
    if(!Run || !H->GetWorld() || H->GetWorld()->bIsTearingDown ||
       !H->IsLocallyControlled() || Library.Num()!=int32(UE_ARRAY_COUNT(EBMDig::Models))) return;
    Plots->Visit(*H,*Run,Library);
#endif
}

void UEBMDeepTime::EndPlay(const EEndPlayReason::Type Reason)
{
#if defined(EBM_DEEP_TIME_HOST)
    if(Plots) Plots->Reset(Cast<AEBMCharacter>(GetOwner()));
    Plots.Reset();
#endif
    Library.Reset();
    Super::EndPlay(Reason);
}
#if defined(EBM_DEEP_TIME_HOST)
#undef EBM_DEEP_TIME_HOST
#endif
