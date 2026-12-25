#pragma once
#include "EBMFossils.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace EBMDig
{
inline constexpr const TCHAR* Models[]={
    TEXT("Slate0"),TEXT("Slate1"),TEXT("Slate2"),
    TEXT("Loam0"),TEXT("Loam1"),TEXT("Loam2"),
    TEXT("Track0"),TEXT("Track1"),TEXT("Track2"),
    TEXT("Exhibit"),TEXT("SlatePick"),TEXT("FieldSpade")
};
static_assert(UE_ARRAY_COUNT(Models)==Count*Layers+3);
inline const FVector Z{0.,0.,1.};
using FModels=TArray<TObjectPtr<UStaticMesh>>;

inline AEBMNode* Landmark(AEBMCharacter& H,int32 Index)
{
    if(Index==Count) return EBMBook::Bound(H,EBMBook::EStation::Bench);
    const auto& S=Sites[Index];
    const FName Tag(S.Near);
    AEBMNode* Result=nullptr;
    for(TActorIterator<AEBMNode> It(H.GetWorld());It;++It)
    {
        if(!It->ActorHasTag(Tag)) continue;
        if(Result || It->Kind!=S.Source) return nullptr;
        Result=*It;
    }
    return Result;
}

struct FPatch
{
    TWeakObjectPtr<AEBMNode> Source;
    TWeakObjectPtr<UPrimitiveComponent> Support;
    TWeakObjectPtr<AActor> Display;
    TWeakObjectPtr<UStaticMeshComponent> Art;
    TWeakObjectPtr<UBoxComponent> Pick;
    FVector Foot=FVector::ZeroVector,Base=FVector::ZeroVector;
    double Next=0.;
    int32 Wedge=0;

    AEBMNode* Node() const {return Cast<AEBMNode>(Display.Get());}

    void Clear(AEBMCharacter* H)
    {
        if(auto* A=Display.Get())
        {
            if(H && H->Target.Get()==A) H->Target=nullptr;
            A->SetActorEnableCollision(false);
            A->SetActorHiddenInGame(true);
            if(A->GetWorld() && !A->GetWorld()->bIsTearingDown) A->Destroy();
        }
        *this=FPatch{};
    }

    bool Sound(const AEBMCharacter& H) const
    {
        const auto* A=Display.Get();
        const auto* N=Source.Get();
        const auto* S=Support.Get();
        const auto* M=Art.Get();
        if(!A || !N || !S || !M || A->GetWorld()!=H.GetWorld() || N->GetWorld()!=H.GetWorld() ||
           !N->GetActorLocation().Equals(Base,1.) || !A->GetActorLocation().Equals(Foot,1.) ||
           A->IsHidden() || M->GetOwner()!=A || !M->IsRegistered() || !M->IsVisible() ||
           !IsValid(M->GetStaticMesh()) || !S->IsRegistered() || S->GetMobility()!=EComponentMobility::Static ||
           !S->IsQueryCollisionEnabled() || S->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block) return false;
        FHitResult Hit;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMDigFooting),false,&H);
        Q.AddIgnoredActor(A);
        return H.GetWorld()->LineTraceSingleByChannel(Hit,Foot+Z*28.,Foot-Z*18.,ECC_WorldStatic,Q) &&
            Hit.IsValidBlockingHit() && Hit.GetComponent()==S && Hit.ImpactPoint.Equals(Foot-Z*2.,2.);
    }

    bool Draw(UWorld& W,int32 I,UStaticMesh* Model,int32 Row,const FVector& P,double Yaw)
    {
        const FRotator Facing(0.,Yaw,0.);
        FActorSpawnParameters Params;
        Params.ObjectFlags|=RF_Transient;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if(I==Count)
        {
            auto* Case=W.SpawnActor<AStaticMeshActor>(P,Facing,Params);
            if(!Case) return false;
            Case->SetActorEnableCollision(false);
            Display=Case;
            Art=Case->GetStaticMeshComponent();
        }
        else
        {
            // The model itself is visual. A shallow click volume is the
            // only interactive surface. No generated collision or AI obstacle.
            auto* N=W.SpawnActor<AEBMNode>(P,Facing,Params);
            if(!N) return false;
            Display=N;
            N->SetActorEnableCollision(false);
            N->SetActorTickEnabled(false);
            if(!N->Shape) return false;
            N->Tags.AddUnique(FName(Mark));
            if(I==0) N->Tags.AddUnique(TEXT("EBM_SLATE_PICK"));
            N->Kind=Sites[I].Source==EEBMKind::Scrap?EEBMKind::Scrap:EEBMKind::Rock;
            N->Label=Sites[I].Label;
            N->MaxHP=Layers;
            N->HP=Layers-Row;
            Art=N->Shape.Get();
        }
        auto* Mesh=Art.Get();
        if(!Mesh) return false;
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->EmptyOverrideMaterials();
        Mesh->SetStaticMesh(Model);
        if(Mesh->GetStaticMesh()!=Model) return false;
        if(auto* N=Node())
        {
            auto* Q=NewObject<UBoxComponent>(N,NAME_None,RF_Transient);
            N->AddInstanceComponent(Q);
            Q->SetupAttachment(Mesh);
            Q->SetRelativeLocation(Z*19.);
            Q->InitBoxExtent(FVector(55.,49.,20.));
            Q->SetCollisionObjectType(ECC_WorldDynamic);
            Q->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Q->SetCollisionResponseToAllChannels(ECR_Ignore);
            Q->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Q->SetGenerateOverlapEvents(false);
            Q->SetCanEverAffectNavigation(false);
            Q->RegisterComponent();
            N->SetActorEnableCollision(true);
            if(!Q->IsRegistered() || !Q->IsQueryCollisionEnabled()) return false;
            Pick=Q;
        }
        return true;
    }

    bool Place(AEBMCharacter& H,AEBMNode& N,const FPatch* Other,int32 I,int32 Row,UStaticMesh* Model)
    {
        auto* W=H.GetWorld();
        auto* M=H.GetCharacterMovement();
        auto* Cap=H.GetCapsuleComponent();
        const FVector From=N.GetActorLocation();
        if(!W || !M || !Cap || From.ContainsNaN() || H.bIsCrouched || M->bWantsToCrouch) return false;
        const double Yaw=N.GetActorRotation().Yaw+23.+30.*(Wedge%12)+15.*(Wedge/12);
        const FVector A=FRotator(0.,Yaw,0.).Vector();
        const FVector At=From+A*((I==Count?382.:673.)+202.*(Wedge/12));
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMDigPatch),false,&H);
        FHitResult Hit;
        if(!W->LineTraceSingleByChannel(Hit,At+Z*165.,At-Z*229.,ECC_WorldStatic,Q) ||
           !Hit.IsValidBlockingHit() || !Hit.GetComponent() || !Hit.GetActor() || Hit.GetActor()->IsHidden() ||
           Hit.GetComponent()->GetMobility()!=EComponentMobility::Static ||
           Hit.GetComponent()->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
           Hit.GetComponent()->IsSimulatingPhysics() || !M->IsWalkable(Hit) ||
           Hit.ImpactNormal.Z<.98 || FMath::Abs(Hit.ImpactPoint.Z-From.Z)>153.) return false;
        const FVector P=Hit.ImpactPoint+Z*2.;
        if(FVector::DistSquared2D(P,H.GetActorLocation())<90.*90.) return false;
        for(int32 J=0;J<=Count;++J)
            if(Other[J].Display.IsValid() && FVector::DistSquared2D(P,Other[J].Foot)<330.*330.) return false;
        for(TActorIterator<AEBMNode> It(W);It;++It)
        {
            if(It->Kind==EEBMKind::Scenery || *It==&N) continue;
            const FVector Offset=It->GetActorLocation()-P;
            if(FMath::Abs(Offset.Z)<180. && Offset.SizeSquared2D()<190.*190.) return false;
        }
        // Keep the plot and a standing approach out of station volumes,
        // obstructions and the player's path through solid world geometry.
        const double HH=Cap->GetScaledCapsuleHalfHeight(),R=Cap->GetScaledCapsuleRadius();
        if(R<=0. || HH<R || HH>123. || R>70.) return false;
        if(W->OverlapBlockingTestByChannel(P+Z*128.,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeBox(FVector(94.,94.,121.)),Q)) return false;
        const FVector Approach=P-A*(99.+R);
        if(W->SweepTestByChannel(Approach+Z*(HH+9.),P+Z*(HH+9.),FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(float(R),float(HH)),Q)) return false;
        for(int32 J=0;J<=8;++J)
        {
            const FVector Here=J==8?Approach:P+FRotator(0.,45.*J,0.).Vector()*75.;
            FHitResult Edge;
            if(!W->LineTraceSingleByChannel(Edge,Here+Z*32.,Here-Z*32.,ECC_WorldStatic,Q) ||
               !Edge.IsValidBlockingHit() || Edge.GetComponent()!=Hit.GetComponent() ||
               !M->IsWalkable(Edge) || FMath::Abs(Edge.ImpactPoint.Z-Hit.ImpactPoint.Z)>(J==8?8.:2.)) return false;
        }
        if(W->LineTraceTestByChannel(Approach+Z*128.,P+Z*22.,ECC_Visibility,Q)) return false;
        Q.AddIgnoredActor(&N);
        if(W->LineTraceTestByChannel(From+Z*85.,P+Z*82.,ECC_Visibility,Q)) return false;
        if(!Draw(*W,I,Model,Row,P,Yaw)){Clear(&H);return false;}
        Base=From;
        Foot=P;
        Support=Hit.GetComponent();
        Source=&N;
        return true;
    }
};
}
