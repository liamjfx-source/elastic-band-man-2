#pragma once
#include "EBMTugGate.h"
#include "../EBMWorld.h"
#include "../Storybook/EBMStorybook.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace EBMTug
{
inline const FVector Up(0.,0.,1.);
inline const FVector Handle(-126.,0.,151.);
inline constexpr const TCHAR* Page=TEXT("tuggate");
inline constexpr const TCHAR* Badge=TEXT("ribbon");
inline constexpr const TCHAR* Shapes[]={TEXT("Arch"),TEXT("Curtain"),TEXT("Grip"),
    TEXT("Spiral"),TEXT("Go"),TEXT("Ribbon")};
inline bool NearTent(AEBMCharacter& H)
{
    const auto* T=EBMBook::Bound(H,EBMBook::EStation::Tent);
    if(!T) return false;
    const auto D=H.GetActorLocation()-T->GetActorLocation();
    return D.SizeSquared2D()<=4500.*4500. && FMath::Abs(D.Z)<750.;
}

struct FStand
{
    TWeakObjectPtr<AEBMCharacter> Player;
    TWeakObjectPtr<UPrimitiveComponent> Ground;
    TWeakObjectPtr<AActor> Frame;
    TWeakObjectPtr<UStaticMeshComponent> Art[UE_ARRAY_COUNT(Shapes)];
    TWeakObjectPtr<UBoxComponent> Barriers[4];
    FTransform Basis=FTransform::Identity;
    FGuid Session;
    double LastPull=-1.,NextCheck=0.,Since=-1.;
    FVector Prev=FVector::ZeroVector;
    int32 Step=0;
    bool Open=false,Won=false,Folded=false;

    bool Owns(AEBMCharacter& H) const
    {
        auto* Run=UEBMJourney::Find(H);
        return Player.Get()==&H && Run && Run->Writable() && Run->Ticket().Session==Session &&
            Frame.IsValid() && Frame->GetWorld()==H.GetWorld() && !Frame->IsHidden();
    }

    void Clear()
    {
        if(auto* FrameActor=Frame.Get())
        {
            FrameActor->SetActorEnableCollision(false);
            FrameActor->SetActorHiddenInGame(true);
            if(auto* W=FrameActor->GetWorld();W && !W->bIsTearingDown) FrameActor->Destroy();
        }
        Frame.Reset();
    }

    FVector At(const FVector& P) const {return Basis.TransformPosition(P);}
    FVector Local(const FVector& P) const {return Basis.InverseTransformPosition(P);}

    bool Corridor(AEBMCharacter& H,double Angle)
    {
        auto& W=*H.GetWorld();
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMTugPlacement),false,&H);
        const auto* C=H.GetCapsuleComponent();
        const FVector Feet=H.GetActorLocation()-Up*C->GetScaledCapsuleHalfHeight();
        const auto Channel=C->GetCollisionObjectType();
        const FCollisionResponseParams R(C->GetCollisionResponseToChannels());
        const FRotator Rot(0.,H.GetActorRotation().Yaw+Angle,0.);
        const auto Middle=Feet+Rot.Vector()*508.;
        auto Floor=[&](const FVector& P,FHitResult& Hit)
        {
            if(!W.LineTraceSingleByChannel(Hit,P+Up*58.,P-Up*58.,Channel,Q,R) ||
               !Hit.IsValidBlockingHit() || Hit.ImpactNormal.Z<.985 ||
               !IsValid(Hit.GetComponent()) || Hit.GetComponent()->GetMobility()!=EComponentMobility::Static ||
               !IsValid(Hit.GetActor()) || Hit.GetActor()->IsA<AEBMNode>() ||
               Hit.GetActor()->ActorHasTag(TEXT("EBM_NO_SQUEEZE")) ||
               Hit.GetComponent()->ComponentHasTag(TEXT("EBM_NO_SQUEEZE"))) return false;
            return true;
        };
        FHitResult Centre;
        if(!Floor(Middle,Centre) || FMath::Abs(Centre.ImpactPoint.Z-Feet.Z)>19.) return false;
        Basis=FTransform(Rot,Centre.ImpactPoint);
        Ground=Centre.GetComponent();
        // Require a clear footprint, both runways and the actual folded sweep.
        // Nothing on the course replaces, moves or cuts into the floor.
        const auto Box=FCollisionShape::MakeBox(FVector(420.,168.,124.));
        const auto Volume=At(FVector(-62.,0.,149.));
        if(W.OverlapBlockingTestByChannel(Volume,Basis.GetRotation(),Channel,Box,Q,R) ||
           W.OverlapBlockingTestByChannel(Volume,Basis.GetRotation(),ECC_Visibility,Box,Q) ||
           W.OverlapAnyTestByObjectType(Volume,Basis.GetRotation(),
               FCollisionObjectQueryParams(ECC_Pawn),Box,Q)) return false;
        for(TActorIterator<AEBMNode> It(&W);It;++It)
        {
            const auto D=Local(It->GetActorLocation());
            if(FMath::Abs(D.X+45.)<520. && FMath::Abs(D.Y)<305. && FMath::Abs(D.Z)<350.) return false;
        }
        for(const double X:{-418.,-260.,-186.,-105.,0.,105.,186.,262.,316.})
        {
            for(const double Y:{-135.,0.,135.})
            {
                const auto P=At(FVector(X,Y,0.));
                FHitResult Hit;
                if(!Floor(P,Hit) || Hit.GetComponent()!=Ground.Get() ||
                   FMath::Abs(Hit.ImpactPoint.Z-P.Z)>(FMath::Abs(X)>200.?14.:4.)) return false;
            }
        }
        const double Rad=C->GetScaledCapsuleRadius();
        const auto Shape=FCollisionShape::MakeCapsule(float(Rad),float(Rad+4.));
        for(const double Y:{-57.,0.,57.})
            if(W.SweepTestByChannel(At(FVector(-198.,Y,Rad+10.)),At(FVector(202.,Y,Rad+10.)),
                FQuat::Identity,Channel,Shape,Q,R)) return false;
        return true;
    }
    bool Make(AEBMCharacter& H,UStaticMesh* const* Meshes);
    bool Intact(AEBMCharacter& H,bool CheckBase);
    void Pose(double Alpha);
    void Observe(AEBMCharacter& H,double Now);
};
}

