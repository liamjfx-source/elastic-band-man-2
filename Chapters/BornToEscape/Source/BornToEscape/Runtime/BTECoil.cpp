#include "BTECoil.h"
#include "BTEUnits.h"
#include "../Core/BTEPerformance.h"
#include "../Core/Borrowed/CoilStretchPose.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"

namespace
{
constexpr const TCHAR* States[]={
    TEXT("Idle"),TEXT("Walk"),TEXT("Run"),TEXT("Jump"),TEXT("Fall"),TEXT("Land"),
    TEXT("Grab"),TEXT("Hang"),TEXT("Climb"),TEXT("Release"),TEXT("Grapple"),
    TEXT("Stretch"),TEXT("Lift"),TEXT("Coaster"),TEXT("Ski")
};
bool MovingClip(FName Name){return Name==TEXT("Walk")||Name==TEXT("Run");}
}

// Game-thread copy, no actor access in Evaluate.
struct FBTEPoseChannel
{
    EBMCoilReach::FRig Rig;
    EBMCoilReach::FFrame Targets;
    double Nod=0,Tilt=0,Wave=0,Uncurl=0;
    struct FDigit
    {
        int32 Index=INDEX_NONE;
        FQuat Rest=FQuat::Identity;
        double Lag=0.;
    };
    FDigit Digits[12];
    bool BindRightHand(const USkeletalMesh* Model)
    {
        if(!Rig.Valid||!Rig.Hands)return false;
        const auto& Bones=Model->GetRefSkeleton();
        const TCHAR* Names[]={TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("thumb")};
        for(int32 Finger=0;Finger<4;++Finger)
        {
            int32 Parent=Rig.Index[EBMCoilReach::PalmR];
            for(int32 Joint=0;Joint<3;++Joint)
            {
                FDigit& Sample=Digits[3*Finger+Joint];
                const FName Name(*FString::Printf(TEXT("%s_0%d_r"),Names[Finger],Joint+1));
                Sample.Index=Bones.FindBoneIndex(Name);
                if(Sample.Index==INDEX_NONE||Bones.GetParentIndex(Sample.Index)!=Parent)return false;
                Sample.Rest=Bones.GetRefBonePose()[Sample.Index].GetRotation();
                if(Sample.Rest.ContainsNaN()||!Sample.Rest.IsNormalized())return false;
                // The index starts the first wave. The little lag disappears at full extension.
                Sample.Lag=.041*Finger+.066*Joint;
                Parent=Sample.Index;
            }
        }
        return true;
    }
    void Apply(FCompactPose& Pose)const
    {
        using namespace EBMCoilReach;
        if(!Rig.Valid)return;
        Detail::FDeform Deform(Rig,Targets);
        if(!Deform.Read(Pose)||!Deform.Shape())return;
        const FQuat Tip=FQuat(Targets.Ahead,Tilt)*FQuat(Targets.Side,-Nod);
        Deform.Result[Head].SetRotation((Tip*Deform.Result[Head].GetRotation()).GetNormalized());
        for(int32 S=0;S<2;++S)
        {
            const double W=Targets.Grip[S];
            if(W<=.0001)continue;
            const int32 A=S?ArmR:ArmL;
            const FVector Out=Targets.Side*(S?1.:-1.);
            const FVector Delta=Targets.Wrist[S]-Deform.Result[A].GetLocation();
            const double Nominal=Rig.Span[A]+Rig.Span[A+1];
            const double Required=Delta.Size()/(Nominal*.989);
            // The shared roof layer caps extension at 3.6. The chapter's high
            // suspended bars need greater reach. Solve again from the sampled
            // clip and extend the same axes. Do not widen the palm or fingers.
            if(Required>3.6)
            {
                for(int32 J=A;J<=A+2;++J)Deform.Carry(J);
                if(!Deform.Limb(A,Targets.Wrist[S],Out*.55-Targets.Ahead*.72-Targets.Up*.39,W,18.))return;
                const double Ratio=FMath::Lerp(1.,FMath::Min(18.,Required),W);
                for(int32 J=A;J<=A+1;++J)
                {
                    FVector Scale=Deform.Result[J].GetScale3D();
                    const int32 Axis=Rig.LongAxis[J];
                    Scale[Axis]=Deform.Original[J].GetScale3D()[Axis]*Ratio;
                    Deform.Result[J].SetScale3D(Scale);
                }
            }
            if(Rig.Hands&&S==1&&Wave>.001)
            {
                const FVector Fingers=(Targets.Up+Targets.Side*.096).GetSafeNormal();
                const FQuat Palm=FRotationMatrix::MakeFromXY(Fingers,Targets.Side).ToQuat();
                FTransform& Hand=Deform.Result[PalmR];
                const FQuat Lift=(Palm*Rig.HandBasis[1].Inverse()).GetNormalized();
                Hand.SetRotation(FQuat::Slerp(Hand.GetRotation(),Lift,Wave).GetNormalized());
            }
        }
        Deform.Write(Pose);
        if(Uncurl>.001)
        {
            // PreUpdate carries reference rotations copied from the unchanged mesh.
            // Only existing right finger joints can change. Keep all rest lengths.
            const auto& Bones=Pose.GetBoneContainer();
            for(const FDigit& Sample:Digits)
            {
                if(Sample.Index==INDEX_NONE)continue;
                const auto J=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Sample.Index));
                if(J.GetInt()==INDEX_NONE)continue;
                const double T=FMath::Clamp((Uncurl-Sample.Lag)/(1.-Sample.Lag),0.,1.);
                FTransform& Bone=Pose[J];
                Bone.SetRotation(FQuat::Slerp(Bone.GetRotation(),Sample.Rest,T*T*(3.-2.*T)).GetNormalized());
            }
        }
    }
};

struct FBTESample final : public FAnimInstanceProxy
{
    explicit FBTESample(UAnimInstance* In) : FAnimInstanceProxy(In){}
    FBTEPoseChannel Readback;
    UAnimSequence* Clip=nullptr;
    UAnimSequence* Last=nullptr;
    float T=0,Old=0,Weight=1;
    virtual void PreUpdate(UAnimInstance* In,float Dt) override
    {
        FAnimInstanceProxy::PreUpdate(In,Dt);
        const auto* Source=CastChecked<UBTECoilAnim>(In);
        Clip=Source->Clips.FindRef(Source->Current).Get();
        Last=Source->Clips.FindRef(Source->Previous).Get();
        T=Source->Clock;Old=Source->PreviousTime;Weight=Source->Amount;
        if(Source->Channel)Readback=*Source->Channel;
    }
    virtual bool Evaluate(FPoseContext& Output) override
    {
        Output.ResetToRefPose();
        if(!Clip)return true;
        FAnimationPoseData Destination(Output);
        Clip->GetAnimationPose(Destination,FAnimExtractContext(double(T)));
        if(Last&&Weight<1.f)
        {
            FPoseContext Was(Output);Was.ResetToRefPose();
            FAnimationPoseData From(Was);
            Last->GetAnimationPose(From,FAnimExtractContext(double(Old)));
            FAnimationRuntime::BlendTwoPosesTogetherInPlace(Destination,From,Weight*Weight*(3.f-2.f*Weight));
        }
        Readback.Apply(Output.Pose);
        return true;
    }
};
FAnimInstanceProxy* UBTECoilAnim::CreateAnimInstanceProxy(){return new FBTESample(this);}
void UBTECoilAnim::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete Proxy;}

ABTECoil::ABTECoil()
{
    PrimaryActorTick.bCanEverTick=false;
    auto* Feet=CreateDefaultSubobject<USceneComponent>(TEXT("Soles"));
    SetRootComponent(Feet);
    Coil=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("OriginalCoil"));
    Coil->SetupAttachment(Feet);
    Coil->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Coil->SetGenerateOverlapEvents(false);
    Coil->SetCanEverAffectNavigation(false);
    Coil->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Coil->SetVisibility(false);
}
bool ABTECoil::BindApprovedRig(FString& Error)
{
    auto* Model=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/ClassicCoil/SK_Coil.SK_Coil"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Characters/ClassicCoil/M_Classic.M_Classic"));
    auto State=MakeShared<FBTEPoseChannel>();
    if(!Model||!Paint||Model->GetMaterials().Num()!=1||!Model->GetSkeleton()||!State->Rig.Bind(Model)||!State->BindRightHand(Model))
    {
        Error=TEXT("The approved Classic Coil model and rig are required.");return false;
    }
    const auto Bounds=Model->GetBounds();double H=Bounds.BoxExtent.Z*2.;
    if(!FMath::IsFinite(H)||H<.001){Error=TEXT("Check the height of SK_Coil.");return false;}
    TMap<FName,TObjectPtr<UAnimSequence>> Library;
    for(const TCHAR* Label:States)
    {
        const FString Path=FString::Printf(TEXT("/Game/Characters/ClassicCoil/AN_Coil_%s.AN_Coil_%s"),Label,Label);
        auto* Clip=LoadObject<UAnimSequence>(nullptr,*Path);
        if(!Clip||Clip->GetSkeleton()!=Model->GetSkeleton()||Clip->GetPlayLength()<=0.)
        {
            Error=FString(TEXT("Required Classic Coil animation missing or incompatible. "))+Label;return false;
        }
        Library.Add(FName(Label),Clip);
    }
    Coil->SetSkeletalMesh(Model);Coil->SetMaterial(0,Paint);
    Coil->SetRelativeRotation(FRotator(0,-90,0));
    Coil->SetRelativeScale3D(FVector(170./H));
    Coil->SetRelativeLocation(FVector(0,0,-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*170./H));
    Coil->SetBoundsScale(5.2f);
    Coil->SetAnimInstanceClass(UBTECoilAnim::StaticClass());
    auto* Anim=Cast<UBTECoilAnim>(Coil->GetAnimInstance());
    if(!Anim){Error=TEXT("Cannot attach the chapter to the existing rig.");return false;}
    Anim->Channel=State;Anim->Clips=MoveTemp(Library);Anim->Current=TEXT("Idle");
    // The original open mouth is retained. No static feature or replacement head.
    Coil->SetVisibility(true);
    UE_LOG(LogTemp,Display,TEXT("BTE COIL %d bones %d clips, reference height %.2f"),
           Coil->GetNumBones(),Anim->Clips.Num(),H);
    return true;
}
void ABTECoil::Stage(const bte::Blocking& Beat,const FVector& Camera,float Dt)
{
    auto* Anim=Cast<UBTECoilAnim>(Coil->GetAnimInstance());
    if(!Anim||!Anim->Channel)return;
    const FName Name(*BTEUnits::Text(Beat.clip));
    if(!Anim->Clips.Contains(Name))return;
    const float Length=Anim->Clips.FindChecked(Name)->GetPlayLength();
    if(Name!=Anim->Current)
    {
        Anim->Previous=Anim->Current;Anim->PreviousTime=Anim->Clock;
        Anim->Clock=MovingClip(Name)&&MovingClip(Anim->Previous)?
            Length*Anim->Clock/Anim->Clips.FindChecked(Anim->Previous)->GetPlayLength():0.f;
        Anim->Amount=0;Anim->Current=Name;
    }
    Anim->Amount=FMath::Min(1.f,Anim->Amount+Dt/(Beat.loop?.12f:.077f));
    const float Step=Anim->Clock+Dt*float(Beat.rate);
    Anim->Clock=Beat.phase>=0.?float(Beat.phase)*Length:
        (Beat.loop?FMath::Fmod(Step,Length):FMath::Min(Length,Step));
    const FQuat Heading(FVector::UpVector,Beat.yaw);
    const FQuat Pose=Heading*FQuat(FVector::RightVector,Beat.somersault);
    const FVector Feet=BTEUnits::Point(Beat.body);
    const double RollScale=1.-.32*Beat.tuck;
    const double Pivot=(73.+12.*Beat.tuck)*RollScale;
    const FVector Root=Feet+FVector::UpVector*Pivot-Pose.RotateVector(FVector::UpVector*Pivot);
    SetActorLocationAndRotation(Root,Pose,false,nullptr,ETeleportType::TeleportPhysics);
    SetActorScale3D(FVector(1.-.141*Beat.tuck,Beat.narrow,RollScale));
    // Never let the chase camera travel through the head on wall collision.
    Coil->SetVisibility(FVector::Dist(Camera,Feet+FVector::UpVector*137.)>39.);
    auto& C=*Anim->Channel;
    C.Tilt=Beat.tilt;C.Nod=Beat.nod;C.Wave=Beat.palm;C.Uncurl=Beat.open;
    auto& In=C.Targets;
    const auto& Component=Coil->GetComponentTransform();
    auto LocalAxis=[&](const FVector& V){return Component.InverseTransformVectorNoScale(V).GetSafeNormal();};
    In.Active=true;In.Hanging=false;
    In.Up=LocalAxis(FVector::UpVector);In.Ahead=LocalAxis(Heading.GetForwardVector());
    In.Side=LocalAxis(Heading.GetRightVector());In.Aim=In.Ahead;
    In.Length=Beat.height;In.Turn=Beat.turn;In.Lean=Beat.lean;In.Trail=Beat.trail;
    In.Stride=FMath::Sin(Anim->Clock*7.43);
    for(int32 S=0;S<2;++S)
    {
        In.Grip[S]=Beat.grip[S];
        In.Wrist[S]=Component.InverseTransformPosition(BTEUnits::Point(Beat.base+Beat.reach[S]));
    }
}
