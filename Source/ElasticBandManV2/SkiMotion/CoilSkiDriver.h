#pragma once

// Opt-in source adapter. This header neither registers a component nor changes
// the Classic Coil class. Dot supplies the admitted events in the native host.
#include "CoilSkiGear.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace CoilSki
{
struct FObservation
{
    // Read these after the real input, trade, mount and passenger decisions.
    Kit Equipment = Kit::Absent;
    float Forward = 0.f;
    float Right = 0.f;
    bool Brake = false;
    bool OffPisteSnow = false;
    bool HigherPriorityPose = false;
    bool Reset = false;
    float Anticipation = 0.f;
    float SecondsToGround = -1.f;
    FContact Centre;
    FContact UnderSki[2];
};

class FDriver
{
    FLibrary Library;
    FEquipment Props;
    TWeakObjectPtr<USkeletalMeshComponent> Source;
    Player Movement;
    Frame Current;
    FGround Ground;
    FSurface Surface;
    FSurface LastSupport;
    bool HasVisuals = false;
    bool RiderOnly = false;
    bool OwnsVisuals = false;

    void InvalidatePose()
    {
        Movement.Reset();
        Current = {};
        Ground = {};
        Surface = {};
        LastSupport = {};
        OwnsVisuals = false;
    }

public:
    // Once per existing or temporary seat mesh. The caller decides when its
    // approved private assets are present. Never load or search in Evaluate.
    bool Enable(USkeletalMeshComponent* Mesh, bool ForSeat = false)
    {
        if (!IsInGameThread() || Source.IsValid() || !IsValid(Mesh) || !Library.Load(Mesh))
            return false;
        Source = Mesh;
        RiderOnly = ForSeat;
        return true;
    }

    bool BindKit(const TWeakObjectPtr<UStaticMeshComponent> (&Existing)[2][6])
    {
        if (RiderOnly || !Library.Fits(Source.Get())) return false;
        if (HasVisuals) ReleaseKit();
        HasVisuals = Props.Bind(Source.Get(),Existing);
        return HasVisuals;
    }

    // Call before the host destroys or replaces its components or unloads.
    // Clear references before creating a new per-region kit.
    void ReleaseKit()
    {
        Props.Clear();
        HasVisuals = false;
        InvalidatePose();
    }

    // Run once on the same game-thread tick that drives the existing Coil.
    // True means skip the old static placement for this frame only. The
    // original movement, higher-priority poses and face updates still run.
    bool Observe(ACharacter& Hero, const FObservation& Events, float Dt)
    {
        if (!IsInGameThread() || RiderOnly) return false;
        USkeletalMeshComponent* Mesh = Source.Get();
        if (!Library.Fits(Mesh) || Mesh!=Hero.GetMesh() || !HasVisuals)
        {
            InvalidatePose();
            return false;
        }
        if (Events.Reset) { Props.Stow(); InvalidatePose(); }
        if (Events.Equipment==Kit::Absent || Events.Equipment==Kit::Stowed ||
            Events.HigherPriorityPose || !Mesh->IsVisible())
        {
            Props.Stow();
            InvalidatePose();
            return true;
        }
        const auto* Capsule = Hero.GetCapsuleComponent();
        const auto* Move = Hero.GetCharacterMovement();
        if (!IsValid(Capsule) || !IsValid(Move)) { InvalidatePose(); return false; }
        const FVector V = Hero.GetVelocity();
        const double Yaw = FMath::DegreesToRadians(Hero.GetActorRotation().Yaw);
        Ground = {};
        Ground.Heading = Yaw;
        Ground.Footprint = Capsule->GetComponentLocation()-
                           FVector::UpVector*Capsule->GetScaledCapsuleHalfHeight();
        const bool Grounded = Move->IsMovingOnGround();
        if (Grounded)
        {
            if (Events.Centre.Usable()) Ground.Centre = Events.Centre;
            else if (Move->CurrentFloor.IsWalkableFloor())
            {
                const auto& Hit = Move->CurrentFloor.HitResult;
                Ground.Centre = {Hit.ImpactPoint,Hit.ImpactNormal.GetSafeNormal(),true};
            }
            for (int32 I=0; I<2; ++I) Ground.Ski[I] = Events.UnderSki[I];
        }
        if (!Ground.Usable() || V.ContainsNaN())
        {
            InvalidatePose();
            return false;
        }
        Input Motion;
        Motion.Equipment = Events.Equipment;
        Motion.Supported = Grounded;
        Motion.Speed = float(V.Size2D());
        Motion.Vertical = float(V.Z);
        Motion.Heading = float(Yaw);
        Motion.Lateral = float(FVector::DotProduct(V,FQuat(FVector::UpVector,Yaw).GetRightVector()));
        Motion.Forward = Events.Forward;
        Motion.Steering = Events.Right;
        Motion.Brake = Events.Brake;
        Motion.Powder = Grounded && Events.OffPisteSnow;
        Motion.LipLoad = Events.Anticipation;
        Motion.LandingIn = Events.SecondsToGround;
        Current = Movement.Advance(Motion,Dt);
        Surface = {};
        if (Grounded)
        {
            if (Ground.Centre.Usable())
                Surface = FSurface::FromPlane(Mesh->GetComponentTransform(),Ground.Footprint,Yaw,
                             Ground.Centre.Normal,Ground.Centre.Point,Current.Surface);
            LastSupport = Surface;
        }
        else if (Current.Surface>0.f)
        {
            // Release the previous bank over the same takeoff window as the
            // body. Never keep the old world-space landing point in flight.
            Surface.Pivot = LastSupport.Pivot;
            Surface.Rotation = FQuat::Slerp(FQuat::Identity,LastSupport.Rotation,Current.Surface);
            Surface.Offset = LastSupport.Offset*Current.Surface;
        }
        OwnsVisuals = Current.Any();
        return OwnsVisuals;
    }

    // For an independently registered, already seated Classic Coil mesh only.
    // Seat placement, stow, admission, exit sweep and release belong to the host.
    bool ObserveSeat(const Seat& Events)
    {
        if (!IsInGameThread() || !RiderOnly) return false;
        InvalidatePose();
        if (!Library.Fits(Source.Get())) return false;
        Current = Passenger(Events);
        return Current.Any();
    }

    // From the existing FCoilProxy::PreUpdate. A stale mesh/LOD or released
    // state must not leave an old transport pose in a reused proxy.
    void Capture(FOverlay& Proxy) const
    {
        Proxy.Capture(Library,Source.Get(),Current,Surface);
    }

    // Use a game-thread callback after this component has finalised its bone
    // transforms. Do not read sockets on an animation worker or before evaluation.
    bool Present()
    {
        if (!IsInGameThread() || RiderOnly || !OwnsVisuals) return false;
        if (Props.Apply(Source.Get(),Current,Ground)) return true;
        ReleaseKit();
        return false;
    }
};
} // namespace CoilSki
