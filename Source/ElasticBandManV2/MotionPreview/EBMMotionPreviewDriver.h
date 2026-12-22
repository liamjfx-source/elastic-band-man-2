#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "EBMMotionPreviewRules.h"

// Explicit native integration, one instance owned by the existing hero.
// Call only from the existing locomotion animation update, never a second tick.
class FEBMMotionPreviewDriver
{
    using Clip = EBMMotionPreview::Clip;
    TArray<TStrongObjectPtr<UAnimSequence>> Clips;
    TWeakObjectPtr<USkeletalMeshComponent> BoundMesh;
    TWeakObjectPtr<USkeletalMesh> BoundSkin;
    EBMMotionPreview::Player Player;
    bool bReady = false;
    bool bTried = false;
    bool bDriving = false;

public:
    // Native host must compare independent compressed/raw receipts and check
    // the actual package hashes before passing bApprovedPrivateAssets=true.
    bool Enable(USkeletalMeshComponent* Mesh, bool bApprovedPrivateAssets)
    {
        if (bReady || bTried) return bReady;
        bTried = true;
        if (!bApprovedPrivateAssets || !FParse::Param(FCommandLine::Get(),TEXT("EBMMotionPreview"))
            || !IsValid(Mesh) || !IsValid(Mesh->GetSkeletalMeshAsset())) return false;
        auto* Skin = Mesh->GetSkeletalMeshAsset();
        auto* Skeleton = Skin->GetSkeleton();
        if (!IsValid(Skeleton)) return false;
        static const TCHAR* Names[] = {TEXT("Idle"),TEXT("Jump"),TEXT("Land"),TEXT("Hang"),
            TEXT("Mantle"),TEXT("BandPing"),TEXT("Stretch")};
        static constexpr int Frames[] = {90,18,12,45,24,15,38};
        TArray<TStrongObjectPtr<UAnimSequence>> Candidate;
        for (int32 I=0;I<UE_ARRAY_COUNT(Names);++I)
        {
            const FString Path = FString::Printf(
                TEXT("/Game/Characters/EBM/Motion_v2/AN_EBM_%s.AN_EBM_%s"),Names[I],Names[I]);
            auto* Seq = LoadObject<UAnimSequence>(nullptr,*Path);
            if (!IsValid(Seq) || Seq->GetPathName()!=Path || Seq->GetSkeleton()!=Skeleton
                || !FMath::IsNearlyEqual(Seq->GetPlayLength(),Frames[I]/30.f,0.002f)
                || Seq->HasRootMotion()) return false;
            Candidate.Emplace(Seq);
        }
        Clips = MoveTemp(Candidate); BoundMesh=Mesh; BoundSkin=Skin;
        bReady=true;
        return true;
    }

    void Reset() { Player.Reset(); bDriving=false; }
    void OnAcceptedStretchLaunch() { if(bReady) Player.StretchReleased(); }
    void OnAcceptedPing() { if(bReady) Player.Ping(); }

    // false = existing locomotion owner must run its original update.
    // Caller must supply suspension for vehicles, skis, rides, death, menus,
    // non-hero animation modes, and any other animation owner.
    bool Drive(USkeletalMeshComponent* Mesh, EBMMotionPreview::Input State, float DeltaSeconds)
    {
        if (!bReady || !IsValid(Mesh) || Mesh!=BoundMesh.Get() ||
            Mesh->GetSkeletalMeshAsset()!=BoundSkin.Get() ||
            Mesh->GetAnimationMode()!=EAnimationMode::AnimationSingleNode)
        {
            Reset(); return false;
        }
        const auto Sample = Player.Step(State,DeltaSeconds);
        const int32 Index = static_cast<int32>(Sample.clip)-1;
        if (!Clips.IsValidIndex(Index))
        {
            bDriving=false; return false;
        }
        UAnimSequence* Seq=Clips[Index].Get();
        auto* Instance=Mesh->GetSingleNodeInstance();
        if (!bDriving || !Instance || Instance->GetCurrentAsset()!=Seq)
        {
            Mesh->PlayAnimation(Seq,false);
            Instance=Mesh->GetSingleNodeInstance();
        }
        if (!Instance) { Reset(); return false; }
        // Sample from gameplay state, not from an independent animation clock.
        // No animation notifies, root motion, collision or input side effects.
        Instance->SetPlaying(false);
        Instance->SetPosition(FMath::Clamp(Sample.seconds,0.f,Seq->GetPlayLength()),false);
        bDriving=true;
        return true;
    }
};
