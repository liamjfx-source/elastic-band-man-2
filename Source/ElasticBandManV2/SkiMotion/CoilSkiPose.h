#pragma once

// Header-only, opt-in extension to Tools/ClassicCoil/EBMCoilAnim.cpp.
// Keep FLibrary alive for the entire instance lifetime. Capture on the game
// thread, then only read sequence data and the copied state during evaluation.
#include "CoreMinimal.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "BoneContainer.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "CoilSkiMotion.h"

namespace CoilSki
{
struct FLimb
{
    int32 First = INDEX_NONE;
    int32 Second = INDEX_NONE;
    int32 End = INDEX_NONE;
};

class FLibrary
{
    TArray<TStrongObjectPtr<UAnimSequence>> Library;
    TWeakObjectPtr<USkeletalMesh> Bound;
    std::array<FLimb,4> Chains{};
public:
    // Initialise once in the private candidate, never in a tick or worker.
    // Do not displace any old animation if even one new clip is missing.
    bool Load(USkeletalMeshComponent* Mesh)
    {
        if (!IsInGameThread() || !IsValid(Mesh)) return false;
        USkeletalMesh* Skin = Mesh->GetSkeletalMeshAsset();
        if (!IsValid(Skin) || !IsValid(Skin->GetSkeleton())) return false;
        if (!Library.IsEmpty()) return Skin==Bound.Get();
        const auto& Ref = Skin->GetRefSkeleton();
        if (Ref.GetNum()!=47 || Ref.FindBoneIndex(TEXT("root"))!=0) return false;
        const TCHAR* Names[4][3] = {
            {TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l")},
            {TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r")},
            {TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l")},
            {TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r")}
        };
        for (int32 K=0; K<4; ++K)
        {
            FLimb& L = Chains[K];
            L = {Ref.FindBoneIndex(Names[K][0]),Ref.FindBoneIndex(Names[K][1]),
                 Ref.FindBoneIndex(Names[K][2])};
            if (L.First==INDEX_NONE || L.Second==INDEX_NONE || L.End==INDEX_NONE ||
                Ref.GetParentIndex(L.End)!=L.Second || Ref.GetParentIndex(L.Second)!=L.First)
                return false;
        }
        TArray<TStrongObjectPtr<UAnimSequence>> Candidate;
        Candidate.Reserve(static_cast<int32>(Count));
        for (const ClipInfo& Info : Clips)
        {
            const FString Name = UTF8_TO_TCHAR(Info.Name);
            const FString Path = FString::Printf(TEXT("/Game/Characters/ClassicCoil/Ski/%s.%s"),*Name,*Name);
            auto* Sequence = LoadObject<UAnimSequence>(nullptr,*Path);
            if (!IsValid(Sequence) || Sequence->GetSkeleton()!=Skin->GetSkeleton() ||
                Sequence->GetPathName()!=Path || Sequence->HasRootMotion() ||
                !FMath::IsNearlyEqual(Sequence->GetPlayLength(),Info.Intervals/30.f,.002f))
                return false;
            Candidate.Emplace(Sequence);
        }
        Library = MoveTemp(Candidate);
        Bound = Skin;
        return true;
    }
    bool Fits(const USkeletalMeshComponent* Mesh) const
    {
        return IsValid(Mesh) && Bound.IsValid() && Mesh->GetSkeletalMeshAsset()==Bound.Get() &&
               Library.Num()==static_cast<int32>(Count);
    }
    UAnimSequence* Get(int32 K) const { return Library.IsValidIndex(K) ? Library[K].Get() : nullptr; }
    const auto& Limbs() const { return Chains; }
};

// Animation-space correction only. Pivot is underneath the capsule. Do not
// pitch the capsule, move the actor or feed animation back into movement.
struct FSurface
{
    FQuat Rotation = FQuat::Identity;
    FVector Pivot = FVector::ZeroVector;
    FVector Offset = FVector::ZeroVector;

    static FSurface FromPlane(const FTransform& Component, const FVector& Footprint,
                              double HeadingRad, FVector Normal, FVector Point, float Weight)
    {
        FSurface Result;
        if (Weight<=0.f || Footprint.ContainsNaN() || Point.ContainsNaN() || Normal.ContainsNaN() ||
            !FMath::IsFinite(HeadingRad) || Component.ContainsNaN() || !Normal.Normalize() ||
            Normal.Z<.46) return Result;
        const FQuat Level(FVector::UpVector,HeadingRad);
        const FVector Along = FVector::VectorPlaneProject(Level.GetForwardVector(),Normal).GetSafeNormal();
        if (Along.IsNearlyZero()) return Result;
        const FQuat SurfaceQ = FRotationMatrix::MakeFromZX(Normal,Along).ToQuat();
        const FQuat World = FQuat::Slerp(FQuat::Identity,SurfaceQ*Level.Inverse(),Saturate(Weight));
        const FQuat Basis = Component.GetRotation();
        Result.Rotation = (Basis.Inverse()*World*Basis).GetNormalized();
        Result.Pivot = Component.InverseTransformPosition(Footprint);
        const double Dz = FVector::DotProduct(Point-Footprint,Normal)/Normal.Z;
        Result.Offset = Component.InverseTransformVector(FVector(0.,0.,FMath::Clamp(Dz,-16.,16.)*Weight));
        return Result;
    }
};

namespace PoseDetail
{
using Bone = FCompactPoseBoneIndex;

inline FTransform Global(const FCompactPose& Pose, Bone I)
{
    FTransform X = Pose[I];
    for (auto P = Pose.GetParentBoneIndex(I); P.GetInt()!=INDEX_NONE; P=Pose.GetParentBoneIndex(P))
        X *= Pose[P];
    return X;
}

struct FChain
{
    Bone A{INDEX_NONE}, B{INDEX_NONE}, C{INDEX_NONE};
    bool Present = false;
    FTransform Effector = FTransform::Identity;

    void Bind(const FCompactPose& Pose, const FLimb& Source)
    {
        const auto& Bones = Pose.GetBoneContainer();
        A = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Source.First));
        B = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Source.Second));
        C = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Source.End));
        Present = A.GetInt()!=INDEX_NONE && B.GetInt()!=INDEX_NONE && C.GetInt()!=INDEX_NONE &&
            Pose.GetParentBoneIndex(C)==B && Pose.GetParentBoneIndex(B)==A;
    }

    // Local quaternion blending can lift a boot when both source poses plant
    // it. Interpolate the authored wrist and ankle locations in component
    // space too, then re-solve only those limb chains. Preserve joint lengths
    // and the direction of the animated elbow/knee as the pole vector.
    void Solve(FCompactPose& Pose) const
    {
        if (!Present) return;
        const Bone Parent = Pose.GetParentBoneIndex(A);
        if (Parent.GetInt()==INDEX_NONE) return;
        const FTransform Base = Global(Pose,Parent);
        FTransform Upper = Pose[A]*Base;
        FTransform Lower = Pose[B]*Upper;
        FTransform End = Pose[C]*Lower;
        const FVector Hip = Upper.GetLocation(), Mid = Lower.GetLocation(), OldEnd = End.GetLocation();
        const FVector UpperDelta = Mid-Hip, LowerDelta = OldEnd-Mid;
        const double First = UpperDelta.Size(), Second = LowerDelta.Size();
        const FVector Direction = (Effector.GetLocation()-Hip).GetSafeNormal();
        if (First<.1 || Second<.1 || Direction.IsNearlyZero()) return;
        FVector Pole = FVector::VectorPlaneProject(UpperDelta,Direction);
        if (!Pole.Normalize()) return;
        const double D = FMath::Clamp(FVector::Dist(Effector.GetLocation(),Hip),
                                      FMath::Abs(First-Second)+.01,First+Second-.01);
        const double U = (First*First-Second*Second+D*D)/(2.*D);
        const double V = FMath::Sqrt(FMath::Max(0.,First*First-U*U));
        const FVector Joint = Hip+Direction*U+Pole*V;
        const FVector Tip = Hip+Direction*D;
        Upper.SetRotation((FQuat::FindBetweenVectors(UpperDelta,Joint-Hip)*Upper.GetRotation()).GetNormalized());
        Lower.SetRotation((FQuat::FindBetweenVectors(LowerDelta,Tip-Joint)*Lower.GetRotation()).GetNormalized());
        Lower.SetLocation(Joint);
        End.SetLocation(Tip);
        End.SetRotation(Effector.GetRotation());
        Pose[A] = Upper.GetRelativeTransform(Base);
        Pose[B] = Lower.GetRelativeTransform(Upper);
        Pose[C] = End.GetRelativeTransform(Lower);
    }
};
}

// Owned by the existing FCoilProxy, never the pawn. No UObjects except the
// referenced UAnimSequences are touched from the animation worker.
class FOverlay
{
    struct FTerm { UAnimSequence* Clip = nullptr; float Seconds = 0.f, Amount = 0.f; };
    std::array<FTerm,Count> Terms{};
    std::array<FLimb,4> Limbs{};
    int32 Used = 0;
    float Alpha = 0.f;
    FSurface Alignment;

public:
    void Clear() { Used = 0; Alpha = 0.f; }

    void Capture(const FLibrary& Library, const USkeletalMeshComponent* Mesh,
                 const Frame& Observation, const FSurface& Plane)
    {
        Clear();
        if (!Observation.Any() || !Library.Fits(Mesh)) return;
        for (int32 K=0; K<static_cast<int32>(Count); ++K)
        {
            const auto& S = Observation.Samples[K];
            if (S.Weight<=0.f) continue;
            UAnimSequence* Asset = Library.Get(K);
            if (!IsValid(Asset)) { Clear(); return; }
            Terms[Used++] = {Asset, S.T*Asset->GetPlayLength(), S.Weight};
        }
        Alpha = Saturate(Observation.Coverage);
        Limbs = Library.Limbs();
        Alignment = Plane;
    }

    // Invoke after the existing driver has evaluated its base pose.
    // Retain the original facial curves, attributes, palette and mouth limits.
    void Apply(FPoseContext& Output) const
    {
        if (!Used || Alpha<=0.f || !Output.Pose.GetNumBones()) return;
        FPoseContext Layer(Output);
        FPoseContext Incoming(Output);
        Layer.ResetToRefPose();
        std::array<PoseDetail::FChain,4> Contacts;
        for (std::size_t I=0; I<Contacts.size(); ++I) Contacts[I].Bind(Output.Pose,Limbs[I]);
        float Total = 0.f;
        for (int32 N=0; N<Used; ++N)
        {
            const FTerm& Term = Terms[N];
            Incoming.ResetToRefPose();
            FAnimationPoseData Part(Incoming);
            Term.Clip->GetAnimationPose(Part,FAnimExtractContext(double(Term.Seconds)));
            Total += Term.Amount;
            const float W = Term.Amount/Total;
            for (auto Bone : Layer.Pose.ForEachBoneIndex())
            {
                if (N==0) Layer.Pose[Bone] = Incoming.Pose[Bone];
                else
                {
                    const FTransform Prior = Layer.Pose[Bone];
                    Layer.Pose[Bone].Blend(Prior,Incoming.Pose[Bone],W);
                }
            }
            for (auto& Limb : Contacts)
            {
                if (!Limb.Present) continue;
                const FTransform Target = PoseDetail::Global(Incoming.Pose,Limb.C);
                if (N==0) Limb.Effector = Target;
                else
                {
                    const FTransform Prior = Limb.Effector;
                    Limb.Effector.Blend(Prior,Target,W);
                }
            }
        }
        if (Used>1) for (const auto& Limb : Contacts) Limb.Solve(Layer.Pose);

        auto& Root = Layer.Pose[FCompactPoseBoneIndex(0)];
        Root.SetLocation(Alignment.Pivot+Alignment.Offset+
                         Alignment.Rotation.RotateVector(Root.GetLocation()-Alignment.Pivot));
        Root.SetRotation((Alignment.Rotation*Root.GetRotation()).GetNormalized());
        for (auto Bone : Output.Pose.ForEachBoneIndex())
        {
            const FTransform Base = Output.Pose[Bone];
            Output.Pose[Bone].Blend(Base,Layer.Pose[Bone],Alpha);
        }
    }
};
} // namespace CoilSki
