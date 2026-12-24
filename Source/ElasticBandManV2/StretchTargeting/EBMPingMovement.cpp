#include "EBMPingMovement.h"

bool UEBMPingMovement::InPing() const
{
    return MovementMode==MOVE_Custom&&CustomMovementMode==PingMode&&Flight.Ready();
}

bool UEBMPingMovement::BeginPing(const EBMStretchNative::FPreview& CheckedPlan)
{
    if(!HasValidData()||!CharacterOwner->HasAuthority()||!IsMovingOnGround()||
       !CheckedPlan.Ready()||!CheckedPlan.Surface.IsValid()||CharacterOwner->GetAttachParentActor()||
       !UpdatedComponent->GetComponentLocation().Equals(EBMStretchNative::ToVector(CheckedPlan.Path.start),.5))
        return false;

    StopMovementImmediately();
    ClearAccumulatedForces();
    CharacterOwner->ConsumeMovementInputVector();
    CharacterOwner->SetBase(nullptr);
    Flight=CheckedPlan;
    Elapsed=0;
    NextSegment=1;
    SetMovementMode(MOVE_Custom,PingMode);
    if(!InPing()) return false;
    Velocity=EBMStretchNative::ToVector(Flight.Path.velocity);
    return true;
}

void UEBMPingMovement::OnMovementModeChanged(EMovementMode PreviousMode,uint8 PreviousCustomMode)
{
    if(PreviousMode==MOVE_Custom&&PreviousCustomMode==PingMode&&!InPing())
    {
        Flight={};
        Elapsed=0;
        NextSegment=1;
    }
    Super::OnMovementModeChanged(PreviousMode,PreviousCustomMode);
}

void UEBMPingMovement::InterruptPing()
{
    if(!InPing()) return;
    StopMovementImmediately();
    ClearAccumulatedForces();
    SetMovementMode(MOVE_Falling);
}

void UEBMPingMovement::PhysCustom(float DeltaSeconds,int32 Iterations)
{
    if(!InPing())
    {
        Super::PhysCustom(DeltaSeconds,Iterations);
        return;
    }
    if(!HasValidData()||DeltaSeconds<MIN_TICK_TIME) return;

    // Use the same world-time samples as preview. Frame boundaries may split
    // a segment but can never skip one. No terminal-velocity clamping,
    // braking or steering can push us past the mark on a long flight.
    const auto Path=Flight.Path;
    const double FrameStart=Elapsed;
    const double FrameEnd=FMath::Min(Path.seconds,Elapsed+double(DeltaSeconds));
    while(Elapsed<FrameEnd&&InPing())
    {
        const double Boundary=NextSegment>=Path.segments?Path.seconds:
            Path.seconds*NextSegment/Path.segments;
        const double Next=FMath::Min(FrameEnd,Boundary);
        const FVector Here=UpdatedComponent->GetComponentLocation();
        if(!Here.Equals(EBMStretchNative::ToVector(Path.At(Elapsed)),.5))
        {
            // An external move has taken ownership. Never drag the pawn back.
            InterruptPing();
            return;
        }
        const FVector Goal=EBMStretchNative::ToVector(Path.At(Next));
        const FVector Delta=Goal-Here;
        Velocity=EBMStretchNative::ToVector(Path.velocity)-FVector(0,0,Path.gravity*Next);
        FHitResult Hit;
        SafeMoveUpdatedComponent(Delta,UpdatedComponent->GetComponentQuat(),true,Hit);
        if(!HasValidData()||!InPing()) return;
        if(Hit.bBlockingHit||!UpdatedComponent->GetComponentLocation().Equals(Goal,.5))
        {
            // Moving obstacles still collide after release. No slide through a
            // wall and no correction to the destination on the far side.
            if(Hit.IsValidBlockingHit()) HandleImpact(Hit,float(Next-Elapsed),Delta);
            InterruptPing();
            return;
        }
        Elapsed=Next;
        if(Next>=Boundary) ++NextSegment;
    }
    if(!InPing()||Elapsed<Path.seconds) return;

    // The plan ends just above the landing surface. Let normal floor finding,
    // Landed and movement bases handle the final two centimetres, including
    // the case where a formerly sound roof has disappeared in flight.
    const float Remaining=FMath::Max(0.f,DeltaSeconds-float(FrameEnd-FrameStart));
    InterruptPing();
    if(Remaining>=MIN_TICK_TIME) StartNewPhysics(Remaining,Iterations+1);
}
