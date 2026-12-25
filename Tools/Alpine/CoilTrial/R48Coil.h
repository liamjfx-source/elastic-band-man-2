#pragma once

#include "../EBMWorld.h"
#include "../EBMCoilAnim.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/UObjectGlobals.h"
#include "Components/SkinnedMeshComponent.h"
#if WITH_EDITOR
#include "SkeletalRenderPublic.h"
#include "R48Footing.h"
#endif
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

// Compiled only by the opt-in private candidate. Use the same animation and
// component lifetime as the existing chairlift. Do not alter the source mesh.
struct FR48CoilSeat
{
    static bool Ready(ACharacter& Hero)
    {
        auto* Player=Cast<AEBMCharacter>(&Hero);
        return Player && Player->GetMesh() && Player->GetMesh()->IsVisible() &&
               UEBMCoilAnim::Find(*Player)!=nullptr;
    }

    bool Sit(ACharacter& Hero,USceneComponent* Coach,bool bSecond)
    {
        if(!Coach || !Ready(Hero) || Seat.IsValid())return false;
        auto* Player=Cast<AEBMCharacter>(&Hero);
        UAnimSequence* TrainPose=nullptr;
        const bool bUseFit=FParse::Param(FCommandLine::Get(),TEXT("EBMRailFitted"));
        if(bUseFit)
        {
            TrainPose=LoadObject<UAnimSequence>(nullptr,
                TEXT("/Game/RailTrial/Passenger/AN_Coil_R48Seat.AN_Coil_R48Seat"));
            const auto* Body=Player->GetMesh()->GetSkeletalMeshAsset();
            if(!Body || !TrainPose || TrainPose->GetSkeleton()!=Body->GetSkeleton() ||
               FMath::Abs(static_cast<double>(TrainPose->GetPlayLength())-2.4)>.002)return false;
        }
        auto* Anim=UEBMCoilAnim::Find(*Player);
        if(!Anim->Seat(*Player,false,bVisible,Seat))return false;
        Original=Player->GetMesh();
        auto* Rider=Seat.Get();
        if(!Rider || !Rider->AttachToComponent(Coach,FAttachmentTransformRules::KeepRelativeTransform))
        {
            Stand();
            return false;
        }
        // Only this disposable seat component switches its animation.
        // The native chairlift and coaster clips keep their original roles.
        bFitted=bUseFit;
        if(TrainPose)
        {
            auto* Animated=Cast<USkeletalMeshComponent>(Rider);
            if(!Animated){Stand();return false;}
            Animated->PlayAnimation(TrainPose,true);
        }
        // #66 measured 4.91 to 5.05 cm of air above the cushion. The
        // dedicated sequence accounts for the rest of the leg reach.
        FTransform Pose=Rider->GetRelativeTransform();
        Pose.AddToTranslation(FVector(769.5,54.4,bFitted?136.75:141.7)-FVector(-8.,0.,-46.));
        // Coach B is turned about the local vertical, not reflected.
        // Rotate the whole fitted transform, including the mesh offset.
        bCarB=bSecond;
        if(bCarB)
        {
            const FQuat Turn=FRotator(0.,180.,0.).Quaternion();
            Pose.SetTranslation(Turn.RotateVector(Pose.GetTranslation()));
            Pose.SetRotation(Turn*Pose.GetRotation());
        }
        Rider->SetRelativeTransform(Pose);
        if(!Active(Coach))
        {
            Stand();
            return false;
        }
        UE_LOG(LogTemp,Display,TEXT("EBM_R48_SEAT coil=1 attached=1 fitted=%d"),bFitted?1:0);
        return true;
    }

    bool Fitted()const {return bFitted && Seat.IsValid();}

    bool Active(const USceneComponent* Coach)const
    {
        const auto* Rider=Seat.Get();
        return Rider && Original.IsValid() && !Original->IsVisible() &&
               Rider->IsRegistered() && Rider->IsVisible() && Rider->GetAttachParent()==Coach &&
               Rider->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
    }

    bool Measure(const USceneComponent* Coach,int32 Frame)const
    {
#if WITH_EDITOR
        if(!Active(Coach))return false;
        auto* Rider=Seat.Get();
        TArray<FFinalSkinVertex> Skin;
        // This read can flush the render thread. Never run it in Ride,
        // Profile or the standard view checks. Do not persist the skin.
        Rider->GetCPUSkinnedVertices(Skin,0);
        R48Footing::Reading Reading;
        const FTransform Local=Rider->GetRelativeTransform();
        for(const auto& Vertex:Skin)
        {
            const FVector Point=Local.TransformPosition(FVector(Vertex.Position));
            Reading.sample(bCarB?-Point.X:Point.X,bCarB?-Point.Y:Point.Y,Point.Z);
        }
        if(!Reading.usable())
        {
            UE_LOG(LogTemp,Error,TEXT("EBM_R48_FAIL seat sample frame=%d points=%d low=%d,%d hip=%d top=%.2f"),
                Frame,Skin.Num(),Reading.LeftCount,Reading.RightCount,Reading.HipCount,Reading.Top);
            return false;
        }
        UE_LOG(LogTemp,Display,TEXT("EBM_R48_FOOT id=%d aisle_cm=%.2f window_cm=%.2f cushion_cm=%.2f top_cm=%.2f car=%s"),
            Frame,Reading.Aisle,Reading.Window,Reading.Cushion,Reading.Top,bCarB?TEXT("B"):TEXT("A"));
        return true;
#else
        return false;
#endif
    }

    bool Stand()
    {
        if(auto* Rider=Seat.Get())
        {
            Rider->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
            Rider->DestroyComponent();
        }
        Seat.Reset();
        if(auto* Main=Original.Get())
        {
            Main->SetVisibility(bVisible,false);
            const bool bRestored=Main->IsVisible()==bVisible;
            UE_LOG(LogTemp,Display,TEXT("EBM_R48_UNSEAT restored=%d"),bRestored?1:0);
            Original.Reset();
            return bRestored;
        }
        return false;
    }
private:
    bool bVisible=true,bFitted=false,bCarB=false;
    TWeakObjectPtr<USkeletalMeshComponent> Original;
    TWeakObjectPtr<USkinnedMeshComponent> Seat;
};
