#pragma once
#include "EBMFoldArt.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace EBMFold
{
struct FPad
{
    TWeakObjectPtr<AEBMNode> Node;
    TWeakObjectPtr<UPrimitiveComponent> Floor;
    FVector Base=FVector::ZeroVector;
    FVector Foot=FVector::ZeroVector;
    FArt Art;
    double Next=0.,Hold=0.,Lift=0.;
    int32 Attempts=0;
    bool bRelay=false,bContact=false;
    FVector Previous=FVector::ZeroVector,LastBird=FVector::ZeroVector;

    void Clear()
    {
        Art.Clear();
        *this=FPad{};
    }

    bool Sound(const AEBMCharacter& H) const
    {
        auto* N=Node.Get();
        auto* S=Floor.Get();
        auto* A=Art.Root.Get();
        if(!N || !S || !A || !Art.Ready() || N->GetWorld()!=H.GetWorld() ||
           A->GetWorld()!=H.GetWorld() || !A->GetActorLocation().Equals(Foot,1.) ||
           !N->GetActorLocation().Equals(Base,1.) || S->GetMobility()!=EComponentMobility::Static ||
           !S->IsRegistered() || !S->IsQueryCollisionEnabled() ||
           S->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block) return false;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMFoldSupport),false,&H);
        FHitResult Hit;
        return H.GetWorld()->LineTraceSingleByChannel(Hit,Foot+Up*20.,Foot-Up*19.,ECC_WorldStatic,Q) &&
            Hit.IsValidBlockingHit() && Hit.GetComponent()==S && Hit.ImpactPoint.Equals(Foot-Up*3.,2.);
    }

    // Probe one wedge at a time. The marker, capsule approach and flight
    // column must all exist on real ground, even on the easier route.
    bool Try(AEBMCharacter& H,AEBMNode& N,const FPaperLibrary& Library,int32 I,int32 Wedge,
             const FPad* Other)
    {
        auto* World=H.GetWorld();
        auto* M=H.GetCharacterMovement();
        auto* Cap=H.GetCapsuleComponent();
        if(!World || !M || !Cap) return false;
        const bool Camp=I==Count;
        const FVector Origin=N.GetActorLocation();
        if(Origin.ContainsNaN()) return false;
        const double Yaw=N.GetActorRotation().Yaw+17.+30.*(Wedge%12)+15.*(Wedge/12);
        const FVector Forward=FRotator(0.,Yaw,0.).Vector();
        const FVector Sample=Origin+Forward*((Camp?1030.:307.)+(Wedge/12)*152.);
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMFoldPad),false,&H);
        FHitResult Mid;
        if(!World->LineTraceSingleByChannel(Mid,Sample+Up*180.,Sample-Up*232.,ECC_WorldStatic,Q) ||
           !Mid.IsValidBlockingHit() || !Mid.GetComponent() || !Mid.GetActor() || Mid.GetActor()->IsHidden() ||
           Mid.GetComponent()->GetMobility()!=EComponentMobility::Static ||
           Mid.GetComponent()->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
           Mid.GetComponent()->IsSimulatingPhysics() || !M->IsWalkable(Mid) ||
           Mid.ImpactNormal.Z<.98 || FMath::Abs(Mid.ImpactPoint.Z-Origin.Z)>152.) return false;
        const FVector P=Mid.ImpactPoint+Up*3.;
        for(int32 J=0;J<=Count;++J)
            if(Other[J].Art.Root.IsValid() && FVector::DistSquared2D(P,Other[J].Foot)<276.*276.) return false;
        const double Height=Camp?244.:FMath::Max(265.,Flock[I].Height+62.);
        if(World->OverlapBlockingTestByChannel(P+Up*(Height*.5+5.),FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeBox(FVector(106.,106.,Height*.5)),Q)) return false;
        const double HH=Cap->GetScaledCapsuleHalfHeight();
        const double R=Cap->GetScaledCapsuleRadius();
        if(R<=0. || HH<R || HH*2.>Height || R>75.) return false;
        const FVector Approach=P-Forward*(88.+R);
        if(World->SweepTestByChannel(Approach+Up*(HH+8.),P+Up*(HH+8.),FQuat::Identity,ECC_Pawn,
             FCollisionShape::MakeCapsule(float(R),float(HH)),Q)) return false;
        for(int32 J=0;J<=8;++J)
        {
            const FVector At=J==8?Approach:P+FRotator(0.,45.*J,0.).Vector()*82.;
            FHitResult Edge;
            if(!World->LineTraceSingleByChannel(Edge,At+Up*31.,At-Up*31.,ECC_WorldStatic,Q) ||
               !Edge.IsValidBlockingHit() || Edge.GetComponent()!=Mid.GetComponent() ||
               !M->IsWalkable(Edge) || FMath::Abs(Edge.ImpactPoint.Z-Mid.ImpactPoint.Z)>(J==8?8.:2.5)) return false;
        }
        Q.AddIgnoredActor(&N);
        if(World->LineTraceTestByChannel(Origin+Up*75.,P+Up*94.,ECC_Visibility,Q) ||
           World->LineTraceTestByChannel(P+Up*66.,P+Up*(Height-22.),ECC_Visibility,Q)) return false;
        if(!Art.Build(*World,Library,P,I)) return false;
        Base=Origin;
        Foot=P;
        Floor=Mid.GetComponent();
        Node=&N;
        return true;
    }

    bool Prepare(AEBMCharacter& H,const FPaperLibrary& Library,int32 I,double Now,const FPad* All)
    {
        if(bRelay) return false;
        if(Art.Number && !Art.Root.IsValid()) Clear();
        if(Art.Root.IsValid())
        {
            if(Now<Next) return true;
            Next=Now+1.;
            if(Sound(H)) return true;
            Clear();
        }
        if(Now<Next) return false;
        Next=Now+.2;
        auto* N=Node.Get();
        if(!N || Attempts%12==0)
            N=I==Count?EBMBook::Bound(H,EBMBook::EStation::Tent):Site(H,I);
        if(!N)
        {
            Node.Reset();
            // Wait for streaming before offering the real village route.
            Attempts+=4;
            if(Attempts>=36) {bRelay=I<Count;Next=Now+5.;Attempts=0;}
            return false;
        }
        if(Node.Get()!=N)
        {
            Node=N;
            Attempts=0;
        }
        if(I==Count && FVector::DistSquared(N->GetActorLocation(),H.GetActorLocation())>8000.*8000.)
        {Next=Now+2.;return false;}
        for(int32 K=0;K<3 && Attempts<24;++K)
        {
            const int32 J=Attempts++;
            if(Try(H,*N,Library,I,J,All))
            {
                Next=Now+.8;
                return true;
            }
        }
        // On a crowded or unsuitable map keep a station alternative
        // for this visit. No mission reward or resource is simulated.
        if(Attempts>=24)
        {
            bRelay=I<Count;
            Next=Now+8.;
            Attempts=0;
        }
        return false;
    }
};
}
