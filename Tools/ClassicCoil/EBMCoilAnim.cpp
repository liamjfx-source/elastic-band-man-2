#include "EBMCoilAnim.h"
#include "EBMWorld.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/MorphTarget.h"
#include "AnimationRuntime.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
const TCHAR* const CoilStates[] = {
    TEXT("Idle"), TEXT("Walk"), TEXT("Run"), TEXT("Jump"), TEXT("Fall"), TEXT("Land"),
    TEXT("Grab"), TEXT("Hang"), TEXT("Climb"), TEXT("Stretch"), TEXT("Grapple"),
    TEXT("Release"), TEXT("Lift"), TEXT("Coaster"), TEXT("Ski")
};
const FName Channels[] = { TEXT("Smile"), TEXT("Surprise"), TEXT("Purse"),
                           TEXT("Close"), TEXT("Squash"), TEXT("Stretch") };
const FName IdleKey(TEXT("Idle")), WalkKey(TEXT("Walk")), RunKey(TEXT("Run"));
bool Stride(FName State) { return State==WalkKey || State==RunKey; }
}

// Capture references and times on the game thread. Only immutable sequence data
// is sampled during parallel evaluation. Clips owns the GC references.
struct FCoilProxy final : public FAnimInstanceProxy
{
    explicit FCoilProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}
    UAnimSequence* NowClip=nullptr;
    UAnimSequence* LastClip=nullptr;
    float NowTime=0, LastTime=0, Alpha=1;
    virtual void PreUpdate(UAnimInstance* Instance, float Dt) override
    {
        FAnimInstanceProxy::PreUpdate(Instance,Dt);
        const auto* Anim=CastChecked<UEBMCoilAnim>(Instance);
        NowClip=Anim->Clips.FindRef(Anim->Current).Get();
        LastClip=Anim->Clips.FindRef(Anim->Previous).Get();
        NowTime=Anim->Clock;
        LastTime=Anim->PriorClock;
        Alpha=Anim->Blend;
    }
    virtual bool Evaluate(FPoseContext& Output) override
    {
        Output.ResetToRefPose();
        if(!NowClip) return true;
        FAnimationPoseData Target(Output);
        NowClip->GetAnimationPose(Target,FAnimExtractContext(double(NowTime)));
        if(LastClip && Alpha<1.f)
        {
            FPoseContext PreviousPose(Output);
            PreviousPose.ResetToRefPose();
            FAnimationPoseData From(PreviousPose);
            LastClip->GetAnimationPose(From,FAnimExtractContext(double(LastTime)));
            FAnimationRuntime::BlendTwoPosesTogetherInPlace(Target,From,Alpha*Alpha*(3.f-2.f*Alpha));
        }
        return true;
    }
};
FAnimInstanceProxy* UEBMCoilAnim::CreateAnimInstanceProxy(){return new FCoilProxy(this);}
void UEBMCoilAnim::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy){delete InProxy;}
UEBMCoilAnim* UEBMCoilAnim::Find(AEBMCharacter& Hero)
{
    return Cast<UEBMCoilAnim>(Hero.GetMesh()->GetAnimInstance());
}
bool UEBMCoilAnim::Install(AEBMCharacter& Hero)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMClassicCoil"))) return false;
    auto* Asset=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/ClassicCoil/SK_Coil.SK_Coil"));
    if(!Asset || !Asset->GetSkeleton()) return false;
    const auto Bounds=Asset->GetBounds();
    const double Height=Bounds.BoxExtent.Z*2.;
    if(!FMath::IsFinite(Height) || Height<1.e-3) return false;
    FName Resolved[6];
    for(int32 I=0;I<6;++I)
    {
        const FName Morph=Channels[I];
        if(Asset->FindMorphTarget(Morph)) Resolved[I]=Morph;
        else
        {
            // Legacy and Interchange can prefix the FBX blend shape node.
            const FString Suffix=FString(TEXT("_"))+Morph.ToString();
            for(const auto& Target : Asset->GetMorphTargets())
            {
                if(Target && Target->GetName().EndsWith(Suffix))
                {
                    if(!Resolved[I].IsNone()) return false;
                    Resolved[I]=Target->GetFName();
                }
            }
        }
        if(Resolved[I].IsNone())
        {
            UE_LOG(LogTemp,Error,TEXT("COIL missing morph %s"),*Morph.ToString());
            return false;
        }
    }
    TMap<FName,TObjectPtr<UAnimSequence>> Library;
    for(const TCHAR* Key : CoilStates)
    {
        const auto Path=FString::Printf(TEXT("/Game/Characters/ClassicCoil/AN_Coil_%s.AN_Coil_%s"),Key,Key);
        auto* Clip=LoadObject<UAnimSequence>(nullptr,*Path);
        if(!Clip || Clip->GetSkeleton()!=Asset->GetSkeleton() || Clip->GetPlayLength()<=0)
        {
            UE_LOG(LogTemp,Error,TEXT("COIL incompatible sequence %s"),Key);
            return false;
        }
        Library.Add(FName(Key),Clip);
    }
    auto* Mesh=Hero.GetMesh();
    Mesh->SetSkeletalMesh(Asset);
    Mesh->SetAnimInstanceClass(StaticClass());
    auto* Anim=Find(Hero);
    if(!Anim) return false;
    Anim->Clips=MoveTemp(Library);
    for(int32 I=0;I<6;++I) Anim->FaceKeys[I]=Resolved[I];
    Anim->Current=IdleKey;
    const double Scale=170./Height;
    Mesh->SetRelativeScale3D(FVector(Scale));
    Mesh->SetRelativeLocation(FVector(0,0,-Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
                                   -(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale));
    Mesh->SetBoundsScale(1.35f);
    Hero.bOption1Hero=true;
    Hero.WalkClip=Anim->Clips.FindChecked(WalkKey);
    Hero.RunClip=Anim->Clips.FindChecked(RunKey);
    Hero.Proxy->SetVisibility(false);
    Hero.InitializeHeroPalette();
    UE_LOG(LogTemp,Display,TEXT("COIL active bones=%d clips=%d height=%.2f scale=%.4f"),
           Mesh->GetNumBones(),Anim->Clips.Num(),Height,Scale);
    return true;
}

// Preserve the existing mount/disembark lifetime. The temporary seat actor
// component animates independently, so a hidden main mesh need not tick bones.
bool UEBMCoilAnim::Seat(AEBMCharacter& Hero,bool bCoaster,bool& bWasVisible,
                        TWeakObjectPtr<USkinnedMeshComponent>& OutSeat)
{
    auto* Mesh=Hero.GetMesh();
    if(Rider.IsValid()) return false;
    auto* SeatMesh=NewObject<USkeletalMeshComponent>(&Hero,NAME_None,RF_Transient);
    Hero.AddInstanceComponent(SeatMesh);
    SeatMesh->SetupAttachment(Mesh->GetAttachParent());
    SeatMesh->SetSkeletalMesh(Mesh->GetSkeletalMeshAsset());
    SeatMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SeatMesh->SetGenerateOverlapEvents(false);
    FTransform Local=Mesh->GetRelativeTransform();
    const double HipHeight=bCoaster ? 37.-Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : -46.;
    const int32 PelvisIndex=Mesh->GetBoneIndex(TEXT("pelvis"));
    if(PelvisIndex==INDEX_NONE){SeatMesh->DestroyComponent();return false;}
    const auto& Ref=Mesh->GetSkeletalMeshAsset()->GetRefSkeleton();
    FTransform Hip=Ref.GetRefBonePose()[PelvisIndex];
    for(int32 Parent=Ref.GetParentIndex(PelvisIndex);Parent!=INDEX_NONE;Parent=Ref.GetParentIndex(Parent))
        Hip*=Ref.GetRefBonePose()[Parent];
    const FVector HipInMesh=Hip.GetTranslation();
    Local.AddToTranslation(FVector(-8.,0,HipHeight)-Local.TransformPosition(HipInMesh));
    SeatMesh->SetRelativeTransform(Local);
    SeatMesh->SetMaterial(0,Mesh->GetMaterial(0));
    SeatMesh->RegisterComponent();
    SeatMesh->PlayAnimation(Clips.FindChecked(bCoaster?FName(TEXT("Coaster")):FName(TEXT("Lift"))).Get(),true);
    bWasVisible=Mesh->IsVisible();
    OutSeat=SeatMesh;
    Rider=SeatMesh;
    bOnCoaster=bCoaster;
    Mesh->SetVisibility(false,false);
    return true;
}

void UEBMCoilAnim::Drive(AEBMCharacter& Hero,float Dt,bool bSki)
{
    if(Clips.IsEmpty()) return;
    using Phase=AEBMCharacter::ERoofPhase;
    const auto* PC=Cast<AEBMController>(Hero.GetController());
    const auto Velocity=Hero.GetVelocity();
    const float Speed=float(Velocity.Size2D());
    const bool Air=Hero.GetCharacterMovement()->IsFalling();
    const bool Aiming=PC && PC->StretchOwner.Get()==&Hero;
    const bool Launched=PC && PC->StretchFlightOwner.Get()==&Hero;
    const bool Hook=Hero.bGrappling;
    const bool Riding=Rider.IsValid();
    const auto Roof=Hero.RoofPhase;
    Seconds+=Dt;
    LandLeft=FMath::Max(0.f,LandLeft-Dt);
    ReleaseLeft=FMath::Max(0.f,ReleaseLeft-Dt);
    if((Launched && !bLaunched) || (bHook && !Hook && Roof==Phase::None)) ReleaseLeft=.32f;
    if(bAir && Hero.GetCharacterMovement()->IsMovingOnGround())
    {
        LandLeft=.31f;
        ReleaseLeft=0;
    }
    if(Riding || Roof!=Phase::None || bSki){LandLeft=0;ReleaseLeft=0;}
    bLaunched=Launched; bHook=Hook; bAir=Air;
    FName Next=IdleKey;
    bool Loop=true;
    float Rate=1,Seek=-1;
    if(Riding) Next=bOnCoaster?TEXT("Coaster"):TEXT("Lift");
    else if(Roof==Phase::Approach){Next=TEXT("Grab");Loop=false;}
    else if(Roof==Phase::Hang) Next=TEXT("Hang");
    else if(Roof==Phase::Rise || Roof==Phase::Across)
    {
        Next=TEXT("Climb");Loop=false;
        const bool Up=Roof==Phase::Rise;
        const auto Start=Up?Hero.RoofHang:Hero.RoofAbove;
        const auto End=Up?Hero.RoofAbove:Hero.RoofLand;
        const double Progress=FVector::Distance(Start,Hero.GetActorLocation())/FMath::Max(1.,FVector::Distance(Start,End));
        Seek=(Up?0.f:.48f)+(Up?.48f:.52f)*float(FMath::Clamp(Progress,0.,1.));
    }
    else if(bSki) Next=TEXT("Ski");
    else if(Hook) Next=TEXT("Grapple");
    else if(Aiming){Next=TEXT("Stretch");Loop=false;Seek=FMath::Clamp(PC->StretchChargeFraction,0.f,1.f);}
    else if(ReleaseLeft>0){Next=TEXT("Release");Loop=false;}
    else if(Air && Velocity.Z>20){Next=TEXT("Jump");Loop=false;}
    else if(Air) Next=TEXT("Fall");
    else if(LandLeft>0){Next=TEXT("Land");Loop=false;}
    else if(Speed>9)
    {
        Next=Speed>(Current==RunKey?460:500)?RunKey:WalkKey;
        Rate=FMath::Clamp(Speed/(Next==RunKey?720.f:420.f),.35f,1.45f);
    }
    const float Length=Clips.FindChecked(Next)->GetPlayLength();
    if(Current!=Next)
    {
        Previous=Current;
        PriorClock=Clock;
        Clock=Stride(Next)&&Stride(Current)?Length*PriorClock/Clips.FindChecked(Current)->GetPlayLength():0.f;
        Current=Next;Blend=0;
    }
    Blend=FMath::Min(1.f,Blend+Dt/(Loop?.13f:.075f));
    Clock=Seek>=0?Length*Seek:Loop?FMath::Fmod(Clock+Dt*Rate,Length):FMath::Min(Length,Clock+Dt*Rate);
    const float Cycle=Clock/Length;
    const bool Idle=Current==IdleKey;
    const float Breath=.5f+.5f*FMath::Sin(Seconds*2.095f);
    const float ClosePulse=FMath::Clamp((FMath::Cos(Seconds*1.38f+PI)-.89f)/.088f,0.f,1.f);
    const bool Surprise=Air || Hook || Roof==Phase::Approach || (Riding && bOnCoaster);
    const float Impact=Current==TEXT("Land")?FMath::Sin(PI*Cycle):0;
    // The black-hole mouth is the hero's permanent silhouette, not a blink.
    // Full Close collapses the aperture on all three LODs. Keep elastic
    // expression movement without ever sealing it, including on impact.
    constexpr float MaxFace[]={.30f,.91f,.20f,.12f,.28f,.75f};
    float Target[]={
        Idle?.30f*Breath*(1-ClosePulse):Riding&&!bOnCoaster?.30f:Stride(Current)?.24f:0.f,
        Surprise&&!Aiming?.91f:0.f,
        Aiming?.20f*Cycle:Roof==Phase::Hang?.16f:0.f,
        Idle?ClosePulse*.12f:Impact*.12f,
        Aiming?Cycle*.28f:Impact*.28f,
        Air&&!Aiming?FMath::Clamp(float(FMath::Abs(Velocity.Z))/720.f,.18f,.75f):Hook?.48f:0.f
    };
    auto* Mesh=Riding?Rider.Get():Hero.GetMesh();
    for(int32 I=0;I<6;++I)
    {
        Face[I]=FMath::Clamp(FMath::FInterpTo(Face[I],FMath::Clamp(Target[I],0.f,MaxFace[I]),Dt,I==3?32.f:15.f),0.f,MaxFace[I]);
        Mesh->SetMorphTarget(FaceKeys[I],Face[I]);
    }
}
