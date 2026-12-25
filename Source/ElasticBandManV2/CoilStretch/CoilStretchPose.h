// Copyright Elastic Band Man V2 contributors. Original Classic Coil pose layer.
// This header is evaluated *after* the blended #44 pose. No actor, world,
// timer, collision or asset lookups on the animation worker.
#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimNodeBase.h"
#include "BonePose.h"
#include "Engine/SkeletalMesh.h"

namespace EBMCoilReach
{
enum EJoint : int32
{
    Root, Hips, Low, Mid, High, Neck, Head,
    CollarL, ArmL, ElbowL, PalmL, CollarR, ArmR, ElbowR, PalmR,
    LegL, KneeL, SoleL, LegR, KneeR, SoleR, JointCount
};
inline constexpr int32 Parents[JointCount] = {
    -1, Root, Hips, Low, Mid, High, Neck,
    High, CollarL, ArmL, ElbowL, High, CollarR, ArmR, ElbowR,
    Hips, LegL, KneeL, Hips, LegR, KneeR
};

struct FRig
{
    int32 Index[JointCount]{};
    int32 LongAxis[JointCount]{};
    double Span[JointCount]{};
    FQuat HandBasis[2]{FQuat::Identity,FQuat::Identity};
    bool Hands=false;
    bool Valid=false;
    bool Bind(USkeletalMesh* Asset)
    {
        Valid=false;
        if(!IsValid(Asset)) return false;
        const auto& Skeleton=Asset->GetRefSkeleton();
        if(Skeleton.GetNum()!=47) return false;
        static const TCHAR* const Names[JointCount] = {
            TEXT("root"),TEXT("pelvis"),TEXT("spine_01"),TEXT("spine_02"),
            TEXT("spine_03"),TEXT("neck_01"),TEXT("head"),
            TEXT("clavicle_l"),TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),
            TEXT("clavicle_r"),TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),
            TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l"),
            TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r")
        };
        FTransform Reference[JointCount];
        for(int32 I=0;I<JointCount;++I)
        {
            Index[I]=Skeleton.FindBoneIndex(FName(Names[I]));
            if(Index[I]==INDEX_NONE) return false;
            const FTransform Local=Skeleton.GetRefBonePose()[Index[I]];
            if(Local.ContainsNaN() || Local.GetScale3D().GetMin()<=0.) return false;
            if(I==Root)
            {
                if(Index[I]!=0) return false;
                Reference[I]=Local;
                continue;
            }
            const int32 P=Parents[I];
            if(Skeleton.GetParentIndex(Index[I])!=Index[P]) return false;
            Reference[I]=Local*Reference[P];
            if(I==CollarL || I==CollarR || I==LegL || I==LegR) continue;
            // Anatomical long axis, independent of FBX pre-rotations.
            const FVector D=Local.GetTranslation().GetAbs();
            LongAxis[P]=(D.X>=D.Y && D.X>=D.Z) ? 0 : D.Y>=D.Z?1:2;
            Span[P]=FVector::Dist(Reference[I].GetLocation(),Reference[P].GetLocation());
        }
        for(int32 K:{Low,Mid,High,ArmL,ArmR,ElbowL,ElbowR,LegL,LegR,KneeL,KneeR})
            if(!FMath::IsFinite(Span[K]) || Span[K]<.001) return false;
        // Existing finger bases give a constant palm orientation over the
        // lip. Missing fingers on a different asset never disable flight.
        Hands=true;
        for(int32 S=0;S<2;++S)
        {
            const int32 Palm=Index[S?PalmR:PalmL];
            const int32 M=Skeleton.FindBoneIndex(S?TEXT("middle_01_r"):TEXT("middle_01_l"));
            const int32 K=Skeleton.FindBoneIndex(S?TEXT("ring_01_r"):TEXT("ring_01_l"));
            if(M<0 || K<0 || Skeleton.GetParentIndex(M)!=Palm || Skeleton.GetParentIndex(K)!=Palm)
                {Hands=false;break;}
            const auto& Ref=Skeleton.GetRefBonePose();
            const FVector X=Ref[M].GetLocation(),Y=Ref[K].GetLocation()-X;
            if(FVector::CrossProduct(X,Y).IsNearlyZero()) {Hands=false;break;}
            HandBasis[S]=FRotationMatrix::MakeFromXY(X,Y).ToQuat();
        }
        Valid=true;
        return true;
    }
};

// Rigid end effectors. Directions and targets are in the current mesh frame,
// with absolute positions only for the protected wrist endpoints.
struct FFrame
{
    FVector Up=FVector::UpVector;
    FVector Ahead=FVector::ForwardVector;
    FVector Side=FVector::RightVector;
    FVector Aim=FVector::ForwardVector;
    FVector Wrist[2]{FVector::ZeroVector,FVector::ZeroVector};
    double Grip[2]{};
    double Length=1.;
    double Trail=0.;
    double Stride=0.;
    double Turn=0.;
    double Lean=0.;
    bool Active=false;
    bool Hanging=false;
    FVector Shoulders=FVector::ZeroVector;
    double LegPull=1.;
};

namespace Detail
{
using FBone=FCompactPoseBoneIndex;
inline bool Usable(const FTransform& X)
{
    return !X.ContainsNaN() && X.GetScale3D().GetMin()>1.e-7 && X.GetRotation().IsNormalized();
}

inline FVector Fibre(const FVector& Scale,int32 Axis,double Ratio)
{
    // Modest radial narrowing counteracts the axial pull. A fan of thin
    // separated bands disappears under full inverse-volume compensation.
    Ratio=FMath::Clamp(Ratio,.72,3.65);
    const double Radial=FMath::Clamp(FMath::Pow(Ratio,-.28),.68,1.12);
    FVector Shape(Radial);
    Shape[Axis]=Ratio;
    return Scale*Shape;
}

struct FDeform
{
    const FRig& Rig;
    const FFrame& In;
    FTransform Original[JointCount];
    FTransform Result[JointCount];
    FBone Link[JointCount];

    FDeform(const FRig& InRig,const FFrame& Frame):Rig(InRig),In(Frame) {}

    bool Read(const FCompactPose& Pose)
    {
        const auto& Bones=Pose.GetBoneContainer();
        for(int32 I=0;I<JointCount;++I)
        {
            Link[I]=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Rig.Index[I]));
            if(Link[I].GetInt()==INDEX_NONE) return false;
            if(I!=Root && Pose.GetParentBoneIndex(Link[I])!=Link[Parents[I]]) return false;
            const FTransform& Local=Pose[Link[I]];
            Original[I]=I==Root?Local:Local*Original[Parents[I]];
            if(!Usable(Original[I])) return false;
            Result[I]=Original[I];
        }
        return true;
    }

    // Carry a child without inheriting the parent's radial/axial scale.
    // Local compensation is calculated once, when committing the whole chain.
    void Carry(int32 I,double OffsetScale=1.)
    {
        const int32 P=Parents[I];
        const FQuat Rotation=Result[P].GetRotation()*Original[P].GetRotation().Inverse();
        const FVector Offset=Original[I].GetLocation()-Original[P].GetLocation();
        Result[I].SetLocation(Result[P].GetLocation()+Rotation.RotateVector(Offset*OffsetScale));
        Result[I].SetRotation((Rotation*Original[I].GetRotation()).GetNormalized());
    }

    void Body()
    {
        // The capsule and root stay untouched. Feet keep the underlying
        // animation exactly during charge and contact. Descending energy goes
        // into a short compress-and-rebound along the three weighted spines.
        const FQuat Yaw(In.Up,In.Turn);
        const FQuat Pitch(In.Side,In.Lean);
        const FQuat Chest=(Pitch*Yaw).GetNormalized();
        for(int32 I=Low;I<=High;++I)
        {
            Carry(I,I==Low?1.:In.Length);
            const double Amount=I==Low?.32:I==Mid?.68:1.;
            const FQuat Bend=FQuat::Slerp(FQuat::Identity,Chest,Amount);
            Result[I].SetRotation((Bend*Original[I].GetRotation()).GetNormalized());
            Result[I].SetScale3D(Fibre(Original[I].GetScale3D(),Rig.LongAxis[I],In.Length));
        }
        Carry(Neck,In.Length);
        // Keep the black-hole mouth visible and round. The original head,
        // fingers, shoes and expression curves are never elongated.
        Result[Neck].SetRotation((FQuat::Slerp(FQuat::Identity,Chest,.66)*
                                  Original[Neck].GetRotation()).GetNormalized());
        Carry(Head);
        for(int32 K=CollarL;K<=PalmR;++K) Carry(K);
    }

    bool Limb(int32 A,const FVector& Goal,const FVector& Bend,double Weight,double Limit)
    {
        if(Weight<=.0001) return true;
        const int32 B=A+1,C=A+2;
        FTransform& Upper=Result[A];
        FTransform& Lower=Result[B];
        FTransform& End=Result[C];
        const FVector Base=Upper.GetLocation();
        const FVector OldA=Lower.GetLocation()-Base,OldB=End.GetLocation()-Lower.GetLocation();
        const FVector Delta=Goal-Base;
        const double One=Rig.Span[A],Two=Rig.Span[B],MaxReach=One+Two;
        if(Delta.ContainsNaN() || Delta.SizeSquared()<1.e-9 ||
           OldA.IsNearlyZero() || OldB.IsNearlyZero()) return false;
        const FVector Axis=Delta.GetSafeNormal();
        // Leave a little bend even at maximum tension. Solve against the
        // actual reference lengths, including the asymmetric Classic arms.
        const double Scale=FMath::Clamp(Delta.Size()/(.989*MaxReach),1.,Limit);
        const double L1=One*Scale,L2=Two*Scale;
        const double D=FMath::Clamp(Delta.Size(),FMath::Abs(L1-L2)+.005*MaxReach,
                                    .992*(L1+L2));
        FVector Pole=FVector::VectorPlaneProject(Bend,Axis);
        if(!Pole.Normalize())
        {
            Pole=FVector::VectorPlaneProject(OldA,Axis);
            if(!Pole.Normalize())
            {
                FVector Other;
                Axis.FindBestAxisVectors(Pole,Other);
            }
        }
        const double Along=(L1*L1-L2*L2+D*D)/(2.*D);
        const double Rise=FMath::Sqrt(FMath::Max(0.,L1*L1-Along*Along));
        const FVector Elbow=Base+Axis*Along+Pole*Rise;
        const FVector Target=Base+Axis*D;
        const FQuat AimA=FQuat::FindBetweenVectors(OldA,Elbow-Base);
        const FQuat AimB=FQuat::FindBetweenVectors(OldB,Target-Elbow);
        // Rotate paths instead of cross-fading ends straight through the
        // shoulder when the artist's backswing faces away from the target.
        const FQuat MixA=FQuat::Slerp(FQuat::Identity,AimA,Weight).GetNormalized();
        const FQuat MixB=FQuat::Slerp(FQuat::Identity,AimB,Weight).GetNormalized();
        const FVector SegmentA=MixA.RotateVector(OldA.GetSafeNormal())*
                               FMath::Lerp(OldA.Size(),L1,Weight);
        const FVector SegmentB=MixB.RotateVector(OldB.GetSafeNormal())*
                               FMath::Lerp(OldB.Size(),L2,Weight);
        Upper.SetRotation((MixA*Upper.GetRotation()).GetNormalized());
        Lower.SetRotation((MixB*Lower.GetRotation()).GetNormalized());
        End.SetRotation((MixB*End.GetRotation()).GetNormalized());
        const double Ratio=FMath::Lerp(1.,Scale,Weight);
        Upper.SetScale3D(Fibre(Original[A].GetScale3D(),Rig.LongAxis[A],Ratio));
        Lower.SetScale3D(Fibre(Original[B].GetScale3D(),Rig.LongAxis[B],Ratio));
        Lower.SetLocation(Base+SegmentA);
        End.SetLocation(Base+SegmentA+SegmentB);
        return Usable(Upper) && Usable(Lower) && Usable(End);
    }

    bool Suspend()
    {
        // Re-centre the *visual* skeleton beneath the actual grip. The
        // native capsule, root, roof solver and climb path never move here.
        const FVector Chest=(Original[ArmL].GetLocation()+Original[ArmR].GetLocation())*.5;
        const FVector Across=Original[ArmR].GetLocation()-Original[ArmL].GetLocation();
        const FVector Spine=Original[Neck].GetLocation()-Original[Hips].GetLocation();
        if(FVector::CrossProduct(Spine,Across).IsNearlyZero()) return false;
        const FQuat Source=FRotationMatrix::MakeFromZY(Spine,Across).ToQuat();
        const FQuat Facing=FRotationMatrix::MakeFromZY(In.Up,In.Side).ToQuat();
        const FQuat Turn=(Facing*Source.Inverse()).GetNormalized();
        for(int32 I=Hips;I<JointCount;++I)
        {
            Result[I].SetLocation(In.Shoulders+Turn.RotateVector(Original[I].GetLocation()-Chest));
            Result[I].SetRotation((Turn*Original[I].GetRotation()).GetNormalized());
        }
        for(int32 S=0;S<2;++S)
        {
            const int32 A=S?ArmR:ArmL,L=S?LegR:LegL;
            const FVector Out=In.Side*(S?1.:-1.);
            if(!Limb(A,In.Wrist[S],Out*.54-In.Ahead,1.,3.6)) return false;
            // Both hand bases are exact targets, independent of the bounce.
            Result[A+2].SetLocation(In.Wrist[S]);
            if(Rig.Hands)
            {
                const FQuat Flat=FRotationMatrix::MakeFromXY(In.Ahead+In.Up*.18,Out).ToQuat();
                Result[A+2].SetRotation((Flat*Rig.HandBasis[S].Inverse()).GetNormalized());
            }
            const double Span=Rig.Span[L]+Rig.Span[L+1];
            const FVector Down=(-In.Up+Out*.083-In.Ahead*(S?.14:.07)).GetSafeNormal();
            const FVector Ankle=Result[L].GetLocation()+Down*(Span*In.LegPull);
            if(!Limb(L,Ankle,In.Ahead*.74+Out*.65,1.,1.89)) return false;
        }
        return true;
    }

    bool Shape()
    {
        if(In.Hanging) return Suspend();
        Body();
        for(int32 S=0;S<2;++S)
        {
            const double Sign=S==0?-1.:1.;
            const FVector Wing=In.Side*Sign;
            const int32 A=S==0?ArmL:ArmR;
            const FVector Outside=(Wing*.77-In.Up*.59-In.Ahead*.29).GetSafeNormal();
            if(!Limb(A,In.Wrist[S],Outside,In.Grip[S],3.6)) return false;
            if(In.Trail<=.0001) continue;
            const int32 L=S==0?LegL:LegR;
            const double Span=Rig.Span[L]+Rig.Span[L+1];
            const FVector Drag=(-In.Ahead*.92-In.Up*.55+Wing*(.19+Sign*In.Stride*.08)
                                -In.Aim*.29).GetSafeNormal();
            const double Long=1.36+Sign*.11*In.Stride;
            const FVector Toe=Result[L].GetLocation()+Drag*(Span*Long);
            if(!Limb(L,Toe,In.Ahead+Wing*.39-In.Up*.28,In.Trail,1.52)) return false;
        }
        return true;
    }

    void Write(FCompactPose& Pose)
    {
        // If even one mapped joint is absent from this LOD or a transform is
        // invalid, retain the entire input pose. No half-applied child scale.
        FTransform Prepared[JointCount];
        const int32 First=In.Hanging?Hips:Low;
        const int32 Last=(In.Hanging || In.Trail>.0001)?JointCount:LegL;
        for(int32 I=First;I<Last;++I)
        {
            if(!Usable(Result[I])) return;
            Prepared[I]=Result[I].GetRelativeTransform(Result[Parents[I]]);
            Prepared[I].NormalizeRotation();
            if(!Usable(Prepared[I])) return;
        }
        for(int32 I=First;I<Last;++I) Pose[Link[I]]=Prepared[I];
    }
};
}

inline void Evaluate(const FRig& Rig,const FFrame& In,FCompactPose& Pose)
{
    if(!Rig.Valid || !In.Active) return;
    Detail::FDeform Operation(Rig,In);
    if(Operation.Read(Pose) && Operation.Shape()) Operation.Write(Pose);
}
}

