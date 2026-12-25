// Original Classic Coil shot keys. Game thread only. #110 evaluates the
// captured FFrame on its worker, using the same rig, bounds and arm solve.
#pragma once
#include "EBMBandShot.h"
#include "../EBMWorld.h"
#include "../CoilStretch/CoilStretchPose.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

namespace EBMBandShot
{
inline EBMCoilReach::FFrame Sample(USkeletalMeshComponent* Mesh,bool bFree,
    FVector (*Limit)(AEBMCharacter&,const FVector&,const FVector&))
{
    EBMCoilReach::FFrame Out;
    auto* Hero=IsValid(Mesh)?Cast<AEBMCharacter>(Mesh->GetOwner()):nullptr;
    if(!IsValid(Hero) || Hero->GetMesh()!=Mesh || Hero->BandShot.At<0.) return Out;
    FCue& Cue=Hero->BandShot;
    UWorld* World=Hero->GetWorld();
    const double Age=World?World->GetTimeSeconds()-Cue.At:-1.;
    const bool Heavy=Cue.Special;
    const double Duration=Heavy?.53:.44;
    const FVector Origin=Hero->GetActorLocation(),Up=FVector::UpVector;
    const FTransform Basis=Mesh->GetComponentTransform();
    // bFree comes only from the existing grounded, idle traversal branch.
    // Cancel, never defer a shot until after a climb, ride, death or warp.
    if(!bFree || Age<0. || Age>=Duration || !FMath::IsFinite(Age) ||
       Origin.ContainsNaN() || Cue.Origin.ContainsNaN() || Cue.Destination.ContainsNaN() ||
       FVector::DistSquared(Origin,Cue.Origin)>320.*320. ||
       Basis.ContainsNaN() || Basis.GetScale3D().GetMin()<=0.)
    {
        Cue.Clear();
        return Out;
    }

    const FVector Chest=Origin+Up*(Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.4);
    const FVector Ray=Cue.Destination-Chest;
    FVector Ahead=Ray.GetSafeNormal2D();
    if(Ahead.IsNearlyZero()) Ahead=Hero->GetActorForwardVector().GetSafeNormal2D();
    const FVector Side=FVector::CrossProduct(Up,Ahead);
    const FVector Aim=Ray.GetSafeNormal();
    if(Aim.IsNearlyZero() || Side.IsNearlyZero()) {Cue.Clear();return Out;}
    const auto Ease=[](double X){X=FMath::Clamp(X,0.,1.);return X*X*(3.-2.*X);};
    const double T=Age/Duration;
    const double Weight=Ease(T/.15)*Ease((1.-T)/.28);
    const double Snap=Ease((T-.22)/.19);
    const double Kick=Ease((T-.47)/.17);
    const double Return=Ease((T-.64)/.14);
    const double Bend=Snap-Kick+.24*Return;
    const double Wind=1.-Snap;
    const double Twist=FMath::DegreesToRadians(FMath::UnwindDegrees(
        Ahead.Rotation().Yaw-Hero->GetActorRotation().Yaw));

    Out.Active=true;
    Out.Up=Basis.InverseTransformVectorNoScale(Up);
    Out.Side=Basis.InverseTransformVectorNoScale(Side);
    Out.Ahead=Basis.InverseTransformVectorNoScale(Ahead);
    Out.Aim=Basis.InverseTransformVectorNoScale(Aim);
    Out.Turn=FMath::Clamp(Twist+(Heavy?0.:.41*Wind-.24*Bend),-1.18,1.18)*Weight;
    Out.Lean=((Heavy?.39:.26)*Bend-(Heavy?.21:.14)*Wind-.10*(Kick-Return))*Weight;
    Out.Length=1.+Weight*((Heavy?.23:.14)*Bend-(Heavy?.19:.12)*Wind-.10*(Kick-Return));

    for(int32 I=0;I<2;++I)
    {
        const FVector Wing=Side*(I?1.:-1.);
        const bool Draw=Heavy || I==1;
        const double Span=FMath::Min(Ray.Size(),Draw?(Heavy?205.:165.):106.);
        const FVector Back=Draw
            ? Chest+Wing*(Heavy?86.:68.)-Ahead*(Heavy?101.:77.)-Up*19.
            : Chest+Wing*31.+Aim*(Span*.81);
        // Both hands curl outside the face. The left sights a normal shot,
        // the right whips past it. Special throws two long parallel arms.
        const FVector Front=Chest+Wing*(Heavy?23.:(I?17.:28.))+
            Aim*(Span*(1.-.58*Kick+.19*Return));
        const FVector Loop=Draw?(Wing*55.+Up*(Heavy?66.:38.))*(4.*Snap*Wind):FVector::ZeroVector;
        const FVector Base=Chest+Wing*16.;
        const FVector Wrist=Limit(*Hero,Base,FMath::Lerp(Back,Front,Snap)+Loop);
        Out.Wrist[I]=Basis.InverseTransformPosition(Wrist);
        Out.Grip[I]=Weight*Ease((FVector::Dist(Base,Wrist)-13.)/25.);
    }
    return Out;
}
}

