#pragma once

// Optional observation helpers for the existing private movement and
// transport owners. Never search a world or decide whether to jump or trade.
#include "CoilSkiDriver.h"

namespace CoilSki
{
// Accepted is the already committed #90 Kit::HasKit() result. Pass the actual
// stow flag for all rail, chair, gondola, transfer and equipment handovers.
inline Kit Presentation(bool Accepted, bool Stowed, bool Mounted)
{
    if (!Accepted) return Kit::Absent;
    if (Stowed) return Kit::Stowed;
    return Mounted ? Kit::Mounted : Kit::Carry;
}

// Use inside the host's existing loop over confirmed jump lips. The distance
// is to the near side of its 58 cm approach gate, not to the centre marker.
// The elapsed load is a cosmetic preparation. TryPisteJump owns takeoff.
inline float LipPreparation(const FVector& RiderCentre, double HalfHeight, const FVector& Velocity,
                            const FVector& Lip, const FVector& LipForward, bool Eligible)
{
    if (!Eligible || !FMath::IsFinite(HalfHeight) || HalfHeight<=0. ||
        RiderCentre.ContainsNaN() || Velocity.ContainsNaN() || Lip.ContainsNaN() ||
        LipForward.ContainsNaN() || Velocity.SizeSquared2D()<520.*520.) return 0.f;
    const FVector Facing = LipForward.GetSafeNormal2D();
    if (Facing.IsNearlyZero() || FVector::DotProduct(Velocity.GetSafeNormal2D(),Facing)<.77)
        return 0.f;
    const FVector Delta = RiderCentre-Lip;
    const double ToGate = -58.-FVector::DotProduct(Delta,Facing);
    const double Speed = FVector::DotProduct(Velocity,Facing);
    const double Eta = ToGate/Speed;
    const double Window = Duration(Action::Load);
    if (Eta<0. || Eta>Window) return 0.f;
    const FVector Predicted = Delta+Velocity*Eta;
    const FVector Side(-Facing.Y,Facing.X,0.);
    if (FMath::Abs(FVector::DotProduct(Predicted,Side))>105. ||
        FMath::Abs(Predicted.Z-HalfHeight)>75.) return 0.f;
    return 1.f-static_cast<float>(Eta/Window);
}

// Optional near-term estimate from an actual walkable landing sample under
// the predicted path. Do not reuse the previous floor while airborne. A miss
// uses -1 and the motion player instead looks at the vertical velocity.
inline float TouchdownSeconds(const FVector& Footprint, const FVector& Velocity,
                              double GravityZ, const FContact& Landing)
{
    if (!Landing.Usable() || Footprint.ContainsNaN() || Velocity.ContainsNaN() ||
        !FMath::IsFinite(GravityZ) || GravityZ>=-.01 || Velocity.Z>0.) return -1.f;
    const double H = Landing.Height(Footprint);
    const double Rate = FVector::DotProduct(Velocity,Landing.Normal);
    if (H<0. || Rate>=0.) return -1.f;
    const double G = -GravityZ*Landing.Normal.Z;
    const double Eta = 2.*H/(FMath::Sqrt(Rate*Rate+2.*G*H)-Rate);
    return Eta<=.60 ? static_cast<float>(Eta) : -1.f;
}
} // namespace CoilSki
