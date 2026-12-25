#pragma once

// Game-thread presentation for the existing EBMAlpineSkiGear::FSkiState::Bits.
// No component creation/destruction, gameplay, traces, inputs or inventory writes.
#include "CoilSkiPose.h"
#include "Components/StaticMeshComponent.h"
#include "Math/RotationMatrix.h"

namespace CoilSki
{
struct FContact
{
    FVector Point = FVector::ZeroVector;
    FVector Normal = FVector::UpVector;
    bool Valid = false;

    bool Usable() const
    {
        return Valid && !Point.ContainsNaN() && !Normal.ContainsNaN() && Normal.IsNormalized() && Normal.Z>.46;
    }
    double Height(const FVector& X) const { return FVector::DotProduct(X-Point,Normal); }
};

struct FGround
{
    FVector Footprint = FVector::ZeroVector; // capsule centre minus vertical half height
    double Heading = 0.;                    // radians, same facing as the pose
    FContact Centre;
    FContact Ski[2];                        // optional separate left and right contacts
    FContact Under(int32 Side) const
    {
        if (Ski[Side].Usable()) return Ski[Side];
        if (Centre.Usable()) return Centre;
        return {Footprint,FVector::UpVector,false};
    }
    bool Usable() const { return FMath::IsFinite(Heading) && !Footprint.ContainsNaN(); }
};

namespace KitDetail
{
// Positions at each binding or at the centre of the boot shell. In this
// local frame +X is along the ski, +Y is right and +Z is the top surface.
struct FAnchor
{
    FVector P = FVector::ZeroVector;
    FQuat Q = FQuat::Identity;
    FVector At(double X, double Y, double Z) const { return P+Q.RotateVector(FVector(X,Y,Z)); }
    static FAnchor Between(const FAnchor& A, const FAnchor& B, float T)
    {
        return {FMath::Lerp(A.P,B.P,double(T)),FQuat::Slerp(A.Q,B.Q,T).GetNormalized()};
    }
};

struct FPole
{
    bool Down = false;
    bool Retired = false;
    float LastPhase = 0.f;
    FVector Fixed = FVector::ZeroVector;

    FVector Tip(const FVector& Grip, const FVector& Ahead, const FVector& Right, double Sign,
                const FContact& Ground, const Frame& Pose, float Park, float Worn)
    {
        constexpr double Reach = 104.;
        const auto& Stroke = Pose.Samples[Index(Action::PolePush)];
        const float T = Stroke.T;
        const bool CanPlant = Pose.Supported && Ground.Usable() && !Pose.Transition &&
            Stroke.Weight>.38f && T>=.11f && T<.49f;
        if (!CanPlant || T<LastPhase) { Down = false; Retired = false; }
        LastPhase = T;
        const bool InAir = !Pose.Supported && Pose.Equipment==Kit::Mounted;
        const FVector N = InAir ? FVector::UpVector : Ground.Normal;
        const double Plant = CanPlant ? Smooth(.11f,.17f,T)*(1.f-Smooth(.38f,.49f,T)) : 0.;
        // Keep the whole shaft behind the hand during a tuck. Carry both
        // points up and back. Only planted or parked poles touch the surface.
        const double Rest = 47.+21.*Worn-24.*Pose.Weight(Action::Tuck);
        const double Available = InAir ? Reach : FMath::Clamp(Ground.Height(Grip),0.,Reach);
        const double Drop = FMath::Lerp(FMath::Min(Rest,FMath::Max(0.,Available-8.)),Available,
                                        FMath::Max(Plant,double(Park)));
        const double Spread = .12+.27*Pose.Weight(Action::Powder)+.09*Park;
        const FVector Trail = FVector::VectorPlaneProject(-Ahead+Sign*Spread*Right,N).GetSafeNormal();
        FVector Target = Grip-N*Drop+Trail*FMath::Sqrt(FMath::Max(0.,Reach*Reach-Drop*Drop));
        if (CanPlant && !Down && !Retired && Plant>.98 && Available<Reach-.01)
        {
            Down = true;
            Fixed = Target;
        }
        if (Down)
        {
            // The basket stays in world space for the useful contact portion.
            // Release a fast-moving arm before the shaft would stretch.
            const double Error = FMath::Abs(FVector::Dist(Grip,Fixed)-Reach);
            const double Drift = FVector::Dist(Target,Fixed);
            const double Hold = FMath::Min(FMath::Clamp((4.-Error)/2.,0.,1.),
                                            FMath::Clamp((16.-Drift)/8.,0.,1.));
            if (Hold<=0. || Plant<=0.) { Down = false; Retired = true; }
            else Target = FMath::Lerp(Target,Fixed,Hold*Plant);
        }
        return Target;
    }
};
}

class FEquipment
{
    // Keep the original ordering in EBMAlpineSkiGear.inl.
    enum Part : int32 { Board, Binding, Shell, Cuff, Buckle, Pole, Parts };
    TWeakObjectPtr<UStaticMeshComponent> Bits[2][Parts];
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TWeakObjectPtr<USkeletalMesh> Skin;
    FQuat Neutral[4] = {FQuat::Identity,FQuat::Identity,FQuat::Identity,FQuat::Identity};
    KitDetail::FPole Sticks[2];
    bool Bound = false;
    using FAnchor = KitDetail::FAnchor;

    bool ComponentsReady(const USkeletalMeshComponent* Mesh) const
    {
        if (!Bound || !IsValid(Mesh) || Body.Get()!=Mesh || !Skin.IsValid() ||
            Skin.Get()!=Mesh->GetSkeletalMeshAsset()) return false;
        for (const auto& Side : Bits)
            for (const auto& Ref : Side)
            {
                const auto* C = Ref.Get();
                if (!IsValid(C) || !C->IsRegistered() || C->GetOwner()!=Mesh->GetOwner() ||
                    C->Mobility!=EComponentMobility::Movable) return false;
            }
        return true;
    }

    static void Put(UStaticMeshComponent* C, const FVector& P, const FQuat& Q, FVector Size)
    {
        C->SetWorldTransform(FTransform(Q,P,Size),false,nullptr,ETeleportType::None);
        C->SetVisibility(true,false);
    }

    static FAnchor CarriedSki(const FVector& Left, const FVector& Hand, double Sign,
                              const FVector& Ahead, const FVector& Right, const FVector& Up,
                              const FContact& Plane, const FAnchor& Stand, float F)
    {
        // Hold the pair base-to-base on the left, then use both hands to
        // split and lower them during fitting. Long axis Z on the source mesh.
        const float Share = Smooth(Mark::ParkPoles,Mark::ShareLoad,F);
        const float Split = Smooth(Mark::ShareLoad,Mark::Separate,F);
        const float Down = Smooth(Mark::Separate,Mark::BoardsDown,F);
        const FVector Axis = (Ahead+Up*.23).GetSafeNormal();
        FAnchor A{FMath::Lerp(Left,Hand,double(Share))+Sign*(1.-Share)*Right*2.5,
                  FRotationMatrix::MakeFromXZ(Axis,Right*Sign).ToQuat()};
        A.Q = FQuat::Slerp(A.Q,Stand.Q,Split).GetNormalized();
        A = FAnchor::Between(A,Stand,Down);
        // Clearance includes both ends of the 165 cm asset, not just its pivot.
        const FVector Direction = A.Q.GetForwardVector();
        const double Low = FMath::Min(Plane.Height(A.P-Direction*77.),
                                       Plane.Height(A.P+Direction*79.75));
        A.P += Plane.Normal*FMath::Max(0.,FMath::Lerp(9.,2.,double(Down))-Low);
        return A;
    }

public:
    // Only after CreateVisuals succeeds, and again after a kit/mesh rebuild.
    bool Bind(USkeletalMeshComponent* Mesh,
              const TWeakObjectPtr<UStaticMeshComponent> (&Existing)[2][6])
    {
        if (!IsInGameThread() || !IsValid(Mesh) || !IsValid(Mesh->GetSkeletalMeshAsset())) return false;
        const auto& Ref = Mesh->GetSkeletalMeshAsset()->GetRefSkeleton();
        if (Ref.GetNum()!=47 || Mesh->GetBoneIndex(TEXT("pelvis"))==INDEX_NONE) return false;
        const FName Bones[] = { TEXT("foot_l"),TEXT("foot_r"),TEXT("hand_l"),TEXT("hand_r") };
        FEquipment Candidate;
        for (int32 K=0; K<4; ++K)
        {
            const int32 IndexInMesh = Ref.FindBoneIndex(Bones[K]);
            if (IndexInMesh==INDEX_NONE) return false;
            FTransform Rest = Ref.GetRefBonePose()[IndexInMesh];
            for (int32 P=Ref.GetParentIndex(IndexInMesh); P!=INDEX_NONE; P=Ref.GetParentIndex(P))
                Rest *= Ref.GetRefBonePose()[P];
            // Cancel each side's own bind orientation, including mesh import yaw.
            Candidate.Neutral[K] = (Mesh->GetRelativeTransform().GetRotation()*Rest.GetRotation())
                                       .GetNormalized().Inverse();
        }
        for (int32 I=0; I<2; ++I)
            for (int32 J=0; J<Parts; ++J) Candidate.Bits[I][J] = Existing[I][J];
        Candidate.Body = Mesh;
        Candidate.Skin = Mesh->GetSkeletalMeshAsset();
        Candidate.Bound = true;
        if (!Candidate.ComponentsReady(Mesh)) return false;
        *this = Candidate;
        return true;
    }

    void Stow()
    {
        for (auto& Side : Bits)
            for (auto& Ref : Side)
                if (auto* C = Ref.Get()) C->SetVisibility(false,false);
        Sticks[0] = Sticks[1] = {};
    }

    void Clear()
    {
        Stow();
        *this = FEquipment{};
    }

    // After the actual skeletal pose has finalised on the game thread.
    // Return false to leave the legacy visual owner in charge. A confirmed
    // stow always takes precedence, even during an animation fallback.
    bool Apply(USkeletalMeshComponent* Mesh, const Frame& Pose, const FGround& Ground)
    {
        if (!IsInGameThread()) return false;
        if (Pose.Equipment==Kit::Stowed || Pose.Equipment==Kit::Absent)
        {
            Stow();
            return Bound;
        }
        if (!ComponentsReady(Mesh) || !Ground.Usable()) return false;
        if (!Mesh->IsVisible()) { Stow(); return true; }
        if (!Pose.Any()) return false;
        const float F = Pose.KitFrame;
        const float OnFeet = Smooth(Mark::BootsReady,Mark::Retrieve,F);
        const float Park = Smooth(Mark::Start,Mark::ParkPoles,F)*(1.f-Smooth(Mark::Retrieve,Mark::DividePoles,F));
        const float Both = Smooth(Mark::DividePoles-2.f,Mark::DividePoles+3.f,F);
        const float Boots = Smooth(Mark::ReachBoots-3.f,Mark::ReachBoots+4.f,F);
        const float SetDown = Smooth(Mark::ReachBoots+7.f,Mark::BootsReady,F);
        const float Change = Smooth(Mark::ShareLoad,Mark::BoardsDown,F);
        const FQuat Yaw(FVector::UpVector,Ground.Heading);
        const FVector Vertical = Ground.Centre.Usable() ? Ground.Centre.Normal : FVector::UpVector;
        const FVector Up = FMath::Lerp(FVector::UpVector,Vertical,double(Change)).GetSafeNormal();
        const FVector ParkAhead = FVector::VectorPlaneProject(Yaw.GetForwardVector(),Vertical).GetSafeNormal();
        const FVector ParkRight = FVector::CrossProduct(Vertical,ParkAhead).GetSafeNormal();
        const FVector Ahead = FVector::VectorPlaneProject(Yaw.GetForwardVector(),Up).GetSafeNormal();
        const FVector Right = FVector::CrossProduct(Up,Ahead).GetSafeNormal();
        const FQuat Flat = FRotationMatrix::MakeFromZX(Up,Ahead).ToQuat();
        const FVector Hip = Mesh->GetSocketLocation(TEXT("pelvis"));
        const double Scale = Mesh->GetComponentScale().GetAbs().Z;
        if (Hip.ContainsNaN() || !(Scale>.01) || !FMath::IsFinite(Scale)) return false;

        FAnchor Foot[2];
        FVector Hands[2];
        for (int32 I=0; I<2; ++I)
        {
            const FTransform Hand = Mesh->GetSocketTransform(I ? TEXT("hand_r") : TEXT("hand_l"),RTS_World);
            const FTransform Joint = Mesh->GetSocketTransform(I ? TEXT("foot_r") : TEXT("foot_l"),RTS_World);
            if (Hand.ContainsNaN() || Joint.ContainsNaN()) return false;
            const FQuat Grip = (Hand.GetRotation()*Neutral[I+2]).GetNormalized();
            Hands[I] = Hand.GetLocation()+Grip.RotateVector(FVector(4.,0.,-5.)*Scale);
            Foot[I] = {Joint.GetLocation(),(Joint.GetRotation()*Neutral[I]).GetNormalized()};
        }
        for (int32 I=0; I<2; ++I)
        {
            auto& Pieces = Bits[I];
            const double S = I ? 1. : -1.; // existing gear side zero is anatomical left
            const FContact Plane = Ground.Under(I);
            const FVector StandPoint = Ground.Footprint+S*15.*Right;
            const FAnchor Stand{StandPoint+Plane.Normal*(2.-Plane.Height(StandPoint)),Flat};
            FAnchor Deck;
            if (F<Mark::BoardsDown)
                Deck = CarriedSki(Hands[0],Hands[I],S,Ahead,Right,Up,Plane,Stand,F);
            else Deck = Stand;

            // Follow the final foot, including yaw, inside ski lead, edge roll
            // and in-air tip elevation. No world-plane snapping while airborne.
            const float Latch = I ? Mark::RightLatch : Mark::LeftLatch;
            const float Coupled = Smooth(Latch-4.f,Latch+4.f,F);
            if (Coupled>0.f)
            {
                const FQuat Q = Foot[I].Q;
                FAnchor Locked{Foot[I].P-Q.GetUpVector()*(15.5*Scale-2.),Q};
                if (Pose.Supported && Plane.Usable())
                {
                    const double Edge = FMath::Abs(FVector::DotProduct(Q.GetRightVector(),Plane.Normal));
                    const double Correction = 2.+5.4*Scale*Edge-Plane.Height(Locked.P);
                    Locked.P += Plane.Normal*FMath::Clamp(Correction,-2.,2.);
                }
                Deck = FAnchor::Between(Deck,Locked,Coupled);
            }
            const FQuat BoardAxes = FRotationMatrix::MakeFromZX(Deck.Q.GetForwardVector(),
                                                                  Deck.Q.GetRightVector()).ToQuat();
            Put(Pieces[Board].Get(),Deck.At(-77.,0.,0.),BoardAxes,FVector(1.,1.,.95));
            Put(Pieces[Binding].Get(),Deck.At(0.,0.,4.),Deck.Q,FVector(.24,.125,.05));

            // The boots hang at the back of the hips until the hands reach
            // them. At BootsReady they are aligned over the two bindings.
            const FAnchor Back{Hip-Ahead*23.+Right*(S*21.)-Up*24.,Flat};
            const FAnchor Held{Hands[I]-Up*17.,Flat};
            const FAnchor ShellSeat{Deck.At(0.,0.,7.),Deck.Q};
            const FAnchor Boot = FAnchor::Between(FAnchor::Between(Back,Held,Boots),ShellSeat,SetDown);
            const float Open = SetDown*(1.f-Smooth(Latch-3.f,Latch+1.f,F));
            const FQuat ClipTurn = Boot.Q*FQuat(FVector::RightVector,-.57*Open);
            Put(Pieces[Shell].Get(),Boot.At(4.,0.,0.),Boot.Q,FVector(.39,.24,.13));
            Put(Pieces[Cuff].Get(),Boot.At(-6.,0.,10.),Boot.Q,FVector(.23,.23,.28));
            Put(Pieces[Buckle].Get(),Boot.At(3.+Open,0.,16.+1.8*Open),ClipTurn,FVector(.045,.255,.025));

            // Both poles ride in the right hand until the handoff. Their
            // cylindrical source is 100 cm long, centred and +Z longitudinal.
            const FVector Parked = Ground.Footprint+ParkRight*(48.+S*2.5)+ParkAhead*31.+Vertical*89.;
            const FVector Paired = Hands[1]+Right*(2.5*S);
            const FVector Single = FMath::Lerp(Paired,Hands[I],double(Both));
            const FVector Grip = FMath::Lerp(Single,Parked,double(Park));
            const FContact PolePlane = Park>.5f ? Ground.Under(1) : Plane;
            const FVector Tip = Sticks[I].Tip(Grip,ParkAhead,ParkRight,S,PolePlane,Pose,Park,OnFeet);
            const FVector Shaft = (Grip-Tip).GetSafeNormal();
            const FVector Top = Grip+Shaft*5.;
            Put(Pieces[Pole].Get(),(Top+Tip)*.5,FRotationMatrix::MakeFromZX(Shaft,Right).ToQuat(),
                FVector(.022,.022,FVector::Dist(Top,Tip)/100.));
        }
        return true;
    }
};
} // namespace CoilSki
