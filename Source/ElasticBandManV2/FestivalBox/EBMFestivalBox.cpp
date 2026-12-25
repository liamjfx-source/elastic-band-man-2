#include "EBMFestivalBox.h"
#include "../EBMWorld.h"
#if __has_include("../Storybook/EBMStorybook.h") && __has_include("../Journey/EBMJourney.h")
#define EBM_FESTIVAL_BOOK 1
#include "EBMFestivalRules.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMFeast
{
struct FStand
{
    TWeakObjectPtr<AStaticMeshActor> Decoration;
    TWeakObjectPtr<AEBMNode> Place;
    TWeakObjectPtr<UPrimitiveComponent> Floor;
    FVector Point=FVector::ZeroVector,Base=FVector::ZeroVector;
    double Next=0.;
    bool Told=false;

    void Clear()
    {
        if(auto* A=Decoration.Get()) A->Destroy();
        *this=FStand{};
    }

    bool Supported(const AEBMCharacter& H) const
    {
        const auto* P=Place.Get();
        const auto* A=Decoration.Get();
        const auto* S=Floor.Get();
        if(!A || !P || !S || S->GetMobility()!=EComponentMobility::Static || !S->IsRegistered() ||
           !S->IsQueryCollisionEnabled() || A->IsHidden() || P->bDepleted ||
           !A->GetActorLocation().Equals(Point,1.) || !P->GetActorLocation().Equals(Base,1.) ||
           A->GetWorld()!=H.GetWorld() || P->GetWorld()!=H.GetWorld()) return false;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMFairSupport),false,&H);
        Q.AddIgnoredActor(P);
        FHitResult Hit;
        return H.GetWorld()->LineTraceSingleByChannel(Hit,Point+FVector(0,0,22),Point-FVector(0,0,12),
            ECC_WorldStatic,Q) && Hit.IsValidBlockingHit() && Hit.GetComponent()==S &&
            Hit.ImpactPoint.Equals(Point-FVector(0,0,2.),3.);
    }
};

struct FScene
{
    FStand Slots[Total];
    FGuid Session;
    void Reset()
    {
        for(auto& Item:Slots) Item.Clear();
        Session.Invalidate();
    }

    bool Choose(AEBMCharacter& H,AEBMNode& Node,int32 Model,FStand& S)
    {
        auto* W=H.GetWorld();
        auto* M=H.GetCharacterMovement();
        if(!M || !W) return false;
        const FVector Place=Node.GetActorLocation();
        if(Place.ContainsNaN()) return false;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMFairGround),false,&H);
        Q.AddIgnoredActor(&Node);
        FCollisionQueryParams Space(SCENE_QUERY_STAT(EBMFairRoom),false);
        const bool Large=Model>=LittleFir;
        const double R=Large?61.:39.;
        const double Height=Large?171.:116.;
        const auto Body=FCollisionShape::MakeBox(FVector(R,R,Height*.5));
        // The neighbour shifts and ferry light reserve the innermost ring.
        // Look further out for a real approach with space for a rider on foot.
        for(int32 J=0;J<24;++J)
        {
            const double Angle=Node.GetActorRotation().Yaw+15.+30.*(J%12);
            const FVector Direction=FRotator(0,Angle,0).Vector();
            const FVector Trial=Place+Direction*(J<12?442.:544.);
            FHitResult Hit;
            if(!W->LineTraceSingleByChannel(Hit,Trial+FVector(0,0,160),Trial-FVector(0,0,240),ECC_WorldStatic,Q) ||
               !Hit.IsValidBlockingHit() || !Hit.GetComponent() || !Hit.GetActor() || Hit.GetActor()->IsHidden() ||
               Hit.GetComponent()->GetMobility()!=EComponentMobility::Static ||
               Hit.GetComponent()->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
               Hit.GetComponent()->IsSimulatingPhysics() || !M->IsWalkable(Hit) || Hit.ImpactNormal.Z<.982 ||
               FMath::Abs(Hit.ImpactPoint.Z-Place.Z)>155.) continue;
            const FVector Foot=Hit.ImpactPoint+FVector(0,0,2);
            const FVector Centre=Foot+FVector(0,0,Height*.5+12.);
            if(FVector::Dist2D(H.GetActorLocation(),Foot)<R+56. ||
               W->OverlapBlockingTestByChannel(Centre,FQuat::Identity,ECC_Pawn,Body,Space) ||
               W->LineTraceTestByChannel(Place+FVector(0,0,54),Foot+FVector(0,0,72),ECC_Visibility,Q)) continue;
            bool Clear=true;
            for(const auto& Slot:Slots)
                if(Slot.Decoration.IsValid() && FVector::DistSquared(Slot.Point,Foot)<180.*180.) Clear=false;
            const FVector Approach=Foot-Direction*(R+61.);
            if(W->OverlapBlockingTestByChannel(Approach+FVector(0,0,104),FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeCapsule(43.f,90.f),Space)) continue;
            for(const auto& P:{Foot+FVector(R,0,0),Foot-FVector(R,0,0),Foot+FVector(0,R,0),Foot-FVector(0,R,0),Approach})
            {
                FHitResult Edge;
                if(!W->LineTraceSingleByChannel(Edge,P+FVector(0,0,29),P-FVector(0,0,27),ECC_WorldStatic,Q) ||
                   !Edge.IsValidBlockingHit() || Edge.GetComponent()!=Hit.GetComponent() || !M->IsWalkable(Edge) ||
                   FMath::Abs(Edge.ImpactPoint.Z-Hit.ImpactPoint.Z)>9.) {Clear=false;break;}
            }
            if(!Clear) continue;
            S.Base=Place;
            S.Point=Foot;
            S.Floor=Hit.GetComponent();
            return true;
        }
        return false;
    }

    void Update(AEBMCharacter& H,const UEBMJourney& Run,int32 I,UStaticMesh& Mesh,double Now)
    {
        auto& S=Slots[I];
        if(!Needed(Run,I)) {if(S.Place.IsValid() || S.Decoration.IsValid() || S.Next>0.) S.Clear();return;}
        if(S.Decoration.IsValid() && !S.Supported(H)) S.Clear();
        if(!S.Decoration.IsValid())
        {
            if(Now<S.Next) return;
            S.Next=Now+2.;
            auto* Node=EBMBook::Bound(H,Where[I]);
            if(!Node || FVector::DistSquared(Node->GetActorLocation(),H.GetActorLocation())>9800.*9800.) return;
            S.Place=Node;
            if(!Choose(H,*Node,I,S)) return;
            FActorSpawnParameters Params;
            Params.ObjectFlags|=RF_Transient;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            const FRotator R=(S.Base-S.Point).GetSafeNormal2D().Rotation();
            auto* A=H.GetWorld()->SpawnActor<AStaticMeshActor>(S.Point,R,Params);
            if(!A) return;
            auto* Part=A->GetStaticMeshComponent();
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCanEverAffectNavigation(false);
            A->SetActorEnableCollision(false);
            if(!Part->SetStaticMesh(&Mesh) || !Part->IsRegistered() || Part->GetStaticMesh()!=&Mesh) {A->Destroy();return;}
            A->Tags.AddUnique(TEXT("EBM_FESTIVAL_PROP"));
            S.Decoration=A;
            S.Told=false;
        }
        if(!S.Decoration.IsValid()) return;
        if(FVector::Dist2D(H.GetActorLocation(),S.Point)>415.) S.Told=false;
        if(!S.Told && Read(Run,TEXT("active")) && EBMBook::Beside(H,*S.Decoration.Get(),215.))
        {
            S.Told=true;
            if(I==LittleFir && Read(Run,Keys[3])!=7) return;
            H.Notify(TEXT("Adventure book   /   The festival box"));
        }
    }
};
}
#endif

UEBMFestivalBox::UEBMFestivalBox()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    PrimaryComponentTick.TickInterval=.32f;
}

void UEBMFestivalBox::Install(AEBMCharacter& H)
{
#if defined(EBM_FESTIVAL_BOOK)
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMFestivalBox")) || !EBMJourney::Enabled() ||
       H.GetNetMode()!=NM_Standalone || !H.HasAuthority() || H.FindComponentByClass<UEBMFestivalBox>()) return;
    TArray<TObjectPtr<UStaticMesh>> Loaded;
    for(const auto* Key:EBMFeast::Asset)
    {
        const FString Path=FString::Printf(TEXT("/Game/Generated/FestivalBox/F01/SM_%s.SM_%s"),Key,Key);
        auto* Model=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        if(!IsValid(Model) || Model->GetPathName()!=Path)
        {
            UE_LOG(LogTemp,Warning,TEXT("The festival box is closed. Missing F01 asset %s"),Key);
            return;
        }
        Loaded.Add(Model);
    }
    auto* C=NewObject<UEBMFestivalBox>(&H,NAME_None,RF_Transient);
    C->Models=MoveTemp(Loaded);
    C->Scene=MakeShared<EBMFeast::FScene>();
    H.AddInstanceComponent(C);
    C->RegisterComponent();
#endif
}

AActor* UEBMFestivalBox::Prop(int32 Model) const
{
#if defined(EBM_FESTIVAL_BOOK)
    auto* H=Cast<AEBMCharacter>(GetOwner());
    const auto* Run=H?UEBMJourney::Find(*H):nullptr;
    if(!Scene || !Run || Run->Ticket().Session!=Scene->Session || !EBMFeast::Needed(*Run,Model)) return nullptr;
    const auto& S=Scene->Slots[Model];
    if(!S.Supported(*H) || S.Place.Get()!=EBMBook::Bound(*H,EBMFeast::Where[Model])) return nullptr;
    return S.Decoration.Get();
#else
    return nullptr;
#endif
}

void UEBMFestivalBox::TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* F)
{
    Super::TickComponent(Dt,Group,F);
#if defined(EBM_FESTIVAL_BOOK)
    auto* H=Cast<AEBMCharacter>(GetOwner());
    const auto* Run=H?UEBMJourney::Find(*H):nullptr;
    if(!Scene) return;
    if(!Run || Run->Ticket().Session!=Scene->Session) Scene->Reset();
    if(!Run || Models.Num()!=EBMFeast::Total) return;
    Scene->Session=Run->Ticket().Session;
    const double Now=H->GetWorld()->GetTimeSeconds();
    for(int32 I=0;I<Models.Num();++I)
        if(IsValid(Models[I].Get())) Scene->Update(*H,*Run,I,*Models[I].Get(),Now);
#endif
}

void UEBMFestivalBox::EndPlay(const EEndPlayReason::Type Reason)
{
#if defined(EBM_FESTIVAL_BOOK)
    if(Scene) Scene->Reset();
    Scene.Reset();
#endif
    Models.Reset();
    Super::EndPlay(Reason);
}
#if defined(EBM_FESTIVAL_BOOK)
#undef EBM_FESTIVAL_BOOK
#endif

