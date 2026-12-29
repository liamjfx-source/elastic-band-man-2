#include "EBMPaperFlight.h"
#if __has_include("../Storybook/EBMStorybook.h") && __has_include("../StretchTargeting/EBMPingMovement.h")
#define EBM_HAS_PAPER_FLIGHT 1
#include "EBMFoldGround.h"
#include "../StretchTargeting/EBMPingMovement.h"
#include "../EBMWoodlandGameMode.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMFold
{
struct FScene
{
    FPad Pads[Count+1];
    FGuid Session;
    double Clock=0.;
    int32 Visits=0;

    void Reset()
    {
        for(auto& Pad:Pads) Pad.Clear();
        Session.Invalidate();
        Clock=0.;
        Visits=0;
    }

    static bool Sight(AEBMCharacter& H,const FVector& A,const FVector& B)
    {
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMFoldSight),false,&H);
        return !H.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,Q);
    }

    void Meet(AEBMCharacter& H,UEBMJourney& Run,int32 I,double Dt,bool Safe,bool Jump,bool Takeoff)
    {
        auto& Pad=Pads[I];
        const FVector Centre=H.GetActorLocation();
        const FVector Chest=Centre+Up*36.;
        const FVector Feet=Centre-Up*H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        auto* M=H.GetCharacterMovement();
        const double D2=FVector::DistSquared2D(Pad.Foot,Centre);
        if(!M || D2>1500.*1500. || FMath::Abs(Feet.Z-Pad.Foot.Z)>1600.)
        {
            Pad.bContact=false;
            Pad.Hold=0.;
            if((Visits+I)%4==0 || Pad.LastBird.IsNearlyZero())
                Pad.LastBird=Pad.Foot+Pad.Art.Fly(I,Clock,0.);
            return;
        }

        const bool InPlace=Safe && M->IsMovingOnGround() && M->CurrentFloor.IsWalkableFloor() &&
            M->CurrentFloor.HitResult.GetComponent()==Pad.Floor.Get() &&
            D2<=CallRadius*CallRadius && FMath::Abs(Feet.Z-Pad.Foot.Z)<13. &&
            Sight(H,Pad.Foot+Up*142.,Pad.Foot+Up*Flock[I].Height) &&
            H.GetVelocity().SizeSquared()<100. && Sight(H,Chest,Pad.Foot+Up*140.);
        const bool NormalFrame=Dt>0. && Dt<=.18;
        const double Before=Pad.Hold;
        Pad.Hold=InPlace && NormalFrame?FMath::Min(Wait,Before+FMath::Min(.08,Dt)):0.;
        const FVector Bird=Pad.Foot+Pad.Art.Fly(I,Clock,Pad.Hold/Wait);
        bool Caught=false;
        if(Pad.bContact && Jump && NormalFrame && Before==0. && Feet.Z>Pad.Foot.Z+29. &&
           FVector::DistSquared(Pad.Previous,Chest)<=FMath::Square(65.+FMath::Min(320.,H.GetVelocity().Size()*Dt*1.45)))
        {
            // Continuous contact against this bird's motion, including a
            // fast outbound pass. A teleport or a single position cannot win.
            const FVector A=Pad.Previous-Pad.LastBird;
            const FVector B=Chest-Bird;
            const FVector Segment=B-A;
            const double Alpha=FMath::Clamp(-FVector::DotProduct(A,Segment)/FMath::Max(.0001,Segment.SizeSquared()),0.,1.);
            const FVector Hit=FMath::Lerp(Pad.Previous,Chest,Alpha);
            const FVector Wing=FMath::Lerp(Pad.LastBird,Bird,Alpha);
            Caught=FVector::DistSquared(Hit,Wing)<=CatchRadius*CatchRadius &&
                Sight(H,Pad.Previous,Chest) && Sight(H,Hit,Wing);
        }
        Pad.bContact=NormalFrame && (Jump || Takeoff);
        Pad.Previous=Chest;
        Pad.LastBird=Bird;
        if(!Caught && Pad.Hold<Wait) return;
        Pad.Hold=0.;
        Pad.bContact=false;
        if(!Pad.Sound(H) || Site(H,I)!=Pad.Node.Get())
        {
            Pad.Clear();
            return;
        }
        FString Note;
        if(BringHome(H,Run,I,Caught,Note))
        {
            Pad.Lift=.001;
            Pad.LastBird=Bird;
        }
        if(!Note.IsEmpty()) H.Notify(Note);
    }

    void Step(AEBMCharacter& H,UEBMJourney& Run,const FPaperLibrary& Library,double Dt)
    {
        if(!Run.Get(Page,TEXT("start")) || Run.Get(Page,TEXT("rest")) || !Run.Writable())
        {
            if(Session.IsValid()) Reset();
            return;
        }
        Session=Run.Ticket().Session;
        const double Now=H.GetWorld()->GetTimeSeconds();
        Clock=FMath::Fmod(Clock+FMath::Min(Dt,.1),4000.);
        Visits=(Visits+1)%4;
        if(const int64 End=Run.Get(Page,TEXT("end")))
        {
            for(int32 I=0;I<Count;++I) if(Pads[I].Art.Root.IsValid()) Pads[I].Clear();
            auto& Camp=Pads[Count];
            if(Camp.Prepare(H,Library,Count,Now,Pads) && Camp.Art.Ready())
                Camp.Art.Home(Clock,int32(End));
            return;
        }

        const auto* PC=Cast<AEBMController>(H.GetController());
        const auto* M=Cast<UEBMPingMovement>(H.GetCharacterMovement());
        const bool OnFoot=PC && M && PC->GetPawn()==&H && H.Bands>0 && !H.IsHidden() &&
            H.GetActorEnableCollision() && !H.GetAttachParentActor() && !H.bGrappling && !H.Target &&
            !H.PendingSpecial.IsValid() && H.Aggro.IsEmpty() && !H.GetActorLocation().ContainsNaN();
        // CanFreeSwing correctly rejects the solver's own aimed flight.
        // Recognise only its real movement component AND live controller owner.
        const bool Ping=OnFoot && M->InPing() && PC->StretchFlightOwner.Get()==&H;
        const bool Free=OnFoot && !H.bCharging && AEBMController::CanFreeSwing(H);
        const bool Jump=OnFoot && M->IsFalling() && (Free || Ping);
        const bool Takeoff=OnFoot && M->IsMovingOnGround() && (Free || PC->StretchOwner.Get()==&H);
        for(int32 I=0;I<Count;++I)
        {
            auto& Pad=Pads[I];
            if(Run.Get(Page,Flock[I].Id))
            {
                if(Pad.Lift>0. && Pad.Lift<1. && Pad.Art.Ready())
                {
                    Pad.Lift=FMath::Min(1.,Pad.Lift+Dt*2.);
                    const double U=Pad.Lift;
                    const FVector To=Pad.LastBird-Pad.Foot+Up*(54.*U);
                    Pad.Art.Birds[0].Pose(To,540.*U,12.,Clock*19.,0.,1.-.94*U);
                }
                else if(Pad.Art.Root.IsValid()) Pad.Clear();
                continue;
            }
            if(!Pad.Prepare(H,Library,I,Now,Pads)) continue;
            if(!Pad.Art.Ready()){Pad.Clear();continue;}
            Meet(H,Run,I,Dt,Free,Jump,Takeoff);
        }
    }
};
}
#endif

UEBMPaperFlight::UEBMPaperFlight()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    PrimaryComponentTick.TickGroup=TG_PostPhysics;
}

void UEBMPaperFlight::Install(AEBMCharacter& H)
{
#if defined(EBM_HAS_PAPER_FLIGHT)
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMPaperFlight")) || !EBMJourney::Enabled() ||
       !H.HasAuthority() || H.GetNetMode()!=NM_Standalone || H.FindComponentByClass<UEBMPaperFlight>() ||
       !H.GetWorld() || !H.GetWorld()->GetAuthGameMode<AEBMWoodlandGameMode>()) return;
    EBMFold::FPaperLibrary Data;
    for(const auto* Model:EBMFold::Models)
    {
        const FString Name=FString::Printf(TEXT("/Game/Generated/PaperFlight/P01/SM_%s.SM_%s"),Model,Model);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Name,nullptr,LOAD_NoWarn);
        if(!IsValid(Mesh) || Mesh->GetPathName()!=Name)
        {
            UE_LOG(LogTemp,Warning,TEXT("Paper post unavailable. Missing P01 mesh %s"),Model);
            return;
        }
        Data.Add(Mesh);
    }
    auto* Wing=NewObject<UEBMPaperFlight>(&H,NAME_None,RF_Transient);
    Wing->Models=MoveTemp(Data);
    Wing->Scene=MakeShared<EBMFold::FScene>();
    H.AddInstanceComponent(Wing);
    Wing->RegisterComponent();
#endif
}

bool UEBMPaperFlight::Ring(int32 Index,FVector& Position) const
{
#if defined(EBM_HAS_PAPER_FLIGHT)
    auto* H=Cast<AEBMCharacter>(GetOwner());
    auto* Run=H?UEBMJourney::Find(*H):nullptr;
    if(!Run || !Scene || Scene->Session!=Run->Ticket().Session ||
       Index<0 || Index>=EBMFold::Count || !EBMFold::Active(*Run)) return false;
    const auto& Pad=Scene->Pads[Index];
    if(!Pad.Sound(*H) || Pad.Node.Get()!=EBMFold::Site(*H,Index)) return false;
    Position=Pad.Foot;
    return true;
#else
    return false;
#endif
}

bool UEBMPaperFlight::NeedsRelay(int32 Index) const
{
#if defined(EBM_HAS_PAPER_FLIGHT)
    auto* H=Cast<AEBMCharacter>(GetOwner());
    auto* Run=H?UEBMJourney::Find(*H):nullptr;
    return Run && Scene && Scene->Session==Run->Ticket().Session &&
        Index>=0 && Index<EBMFold::Count && EBMFold::Active(*Run) && Scene->Pads[Index].bRelay;
#else
    return false;
#endif
}

void UEBMPaperFlight::TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* F)
{
    Super::TickComponent(Dt,Group,F);
#if defined(EBM_HAS_PAPER_FLIGHT)
    auto* H=Cast<AEBMCharacter>(GetOwner());
    auto* Run=H?UEBMJourney::Find(*H):nullptr;
    if(!Scene) return;
    if(Scene->Session.IsValid() && (!Run || Scene->Session!=Run->Ticket().Session)) Scene->Reset();
    if(!Run || Models.Num()!=int32(UE_ARRAY_COUNT(EBMFold::Models)) ||
       !FMath::IsFinite(Dt) || Dt<=0.f || !H->GetCapsuleComponent() || H->GetWorld()->bIsTearingDown) return;
    Scene->Step(*H,*Run,Models,double(Dt));
#endif
}

void UEBMPaperFlight::EndPlay(const EEndPlayReason::Type Reason)
{
#if defined(EBM_HAS_PAPER_FLIGHT)
    if(Scene) Scene->Reset();
    Scene.Reset();
#endif
    Models.Reset();
    Super::EndPlay(Reason);
}
#if defined(EBM_HAS_PAPER_FLIGHT)
#undef EBM_HAS_PAPER_FLIGHT
#endif
