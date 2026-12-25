#include "EBMNeighbours.h"
#include "../EBMWorld.h"
#include "Engine/World.h"

#if __has_include("../Storybook/EBMStorybook.h") && __has_include("../Journey/EBMJourney.h") && __has_include("../Workshop/EBMOpeningHours.h")
#define EBM_FERRY_LIGHT_ENABLED 1
#include "EBMShiftTable.h"
#include "Animation/AnimSequence.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMNeighbours
{
struct FSpot
{
    TWeakObjectPtr<AEBMNode> Site;
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<UTextRenderComponent> Caption;
    TWeakObjectPtr<UPointLightComponent> Beam;
    EStation Stop=EStation::None;
    FVector Anchor=FVector::ZeroVector;
    double Retry=0.;
    void Reset()
    {
        if(auto* A=Actor.Get()) A->Destroy();
        *this=FSpot{};
    }
};
struct FStreet
{
    FGuid Session;
    FSpot Residents[Count],Lamp;
    int32 Colour=0;
    bool bMissingBody=false;
    void Reset()
    {
        for(auto& S:Residents) S.Reset();
        Lamp.Reset();
        Colour=0;
        Session.Invalidate();
    }

    // Search around the existing entrance, never the interior or an
    // absolute map coordinate. A vacant capsule and supporting floor are
    // required even for the non-blocking presentation.
    bool Place(AEBMCharacter& H,AEBMNode& Site,bool bLamp,FVector& Out)
    {
        auto* W=H.GetWorld();
        auto* M=H.GetCharacterMovement();
        if(!W || !M) return false;
        const FVector P=Site.GetActorLocation();
        const double Radius=bLamp?31.:42.;
        FCollisionQueryParams Floor(SCENE_QUERY_STAT(EBMMeetingFloor),false,&H);
        Floor.AddIgnoredActor(&Site);
        FCollisionQueryParams Space(SCENE_QUERY_STAT(EBMMeetingSpace),false);
        const auto Body=FCollisionShape::MakeCapsule(float(Radius),94.f);
        for(int32 I=0;I<24;++I)
        {
            const double Yaw=Site.GetActorRotation().Yaw+45.*(I%8)+(bLamp?22.5:0.);
            const FVector Seed=P+FRotator(0,Yaw,0).Vector()*(170.+(I/8)*60.);
            FHitResult Hit;
            if(!W->LineTraceSingleByChannel(Hit,Seed+FVector(0,0,140),Seed-FVector(0,0,225),ECC_WorldStatic,Floor) ||
               Hit.bStartPenetrating || !Hit.GetComponent() || Hit.GetComponent()->GetMobility()==EComponentMobility::Movable ||
               !M->IsWalkable(Hit) || Hit.ImpactNormal.Z<.94 || FMath::Abs(Hit.ImpactPoint.Z-P.Z)>150.) continue;
            const FVector Feet=Hit.ImpactPoint+FVector(0,0,2);
            const FVector Mid=Feet+FVector(0,0,98);
            if(W->OverlapBlockingTestByChannel(Mid,FQuat::Identity,ECC_Pawn,Body,Space) ||
               W->LineTraceTestByChannel(P+FVector(0,0,58),Mid,ECC_Visibility,Floor) ||
               FVector::Dist2D(H.GetActorLocation(),Feet)<95.) continue;
            bool Clear=true;
            auto Test=[&](const FSpot& S)
            {
                if(auto* A=S.Actor.Get()) if(FVector::Dist2D(Feet,A->GetActorLocation())<105.) Clear=false;
            };
            for(const auto& S:Residents) Test(S);
            Test(Lamp);
            // Also require footing under both sides of the prospective actor.
            for(const double Side:{-1.,1.})
            {
                const FVector Edge=Feet+FRotator(0,Yaw+90.,0).Vector()*(Side*20.);
                FHitResult EdgeHit;
                if(!W->LineTraceSingleByChannel(EdgeHit,Edge+FVector(0,0,16),Edge-FVector(0,0,16),ECC_WorldStatic,Floor) ||
                   EdgeHit.bStartPenetrating || !M->IsWalkable(EdgeHit)) Clear=false;
            }
            if(Clear){Out=Feet;return true;}
        }
        return false;
    }

    static FActorSpawnParameters Params(AEBMCharacter& H)
    {
        FActorSpawnParameters P;
        P.ObjectFlags|=RF_Transient;
        P.Owner=&H;
        P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        return P;
    }

    void Meet(AEBMCharacter& H,FSpot& S,int32 I,const FVector& Point)
    {
        auto* Body=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
        auto* Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
        if(!Body || !Idle || !Body->GetSkeleton() || Idle->GetSkeleton()!=Body->GetSkeleton())
        {
            bMissingBody=true;
            UE_LOG(LogTemp,Warning,TEXT("Woodland neighbours need the existing attendant mesh and compatible idle."));
            return;
        }
        auto* A=H.GetWorld()->SpawnActor<ASkeletalMeshActor>(Point,FRotator::ZeroRotator,Params(H));
        if(!A) return;
        A->SetActorEnableCollision(false);
        A->Tags.AddUnique(FName(*FString::Printf(TEXT("EBM_NEIGHBOUR=%s"),People[I].Id)));
        auto* Mesh=A->GetSkeletalMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetSkeletalMesh(Body);
        Mesh->PlayAnimation(Idle,true);
        Mesh->SetPlayRate(.91f+.08f*I);
        A->SetActorScale3D(FVector(.95+.04*I));
        // A shoulder bag, tool case or first-aid pouch identifies each
        // role even when the name label is behind the camera.
        auto* Block=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        const FName Spine(TEXT("spine_02"));
        if(Block && Base && Mesh->GetBoneIndex(Spine)!=INDEX_NONE)
        {
            const double Side=I==1?-1.:1.;
            const FLinearColor Cloth=FLinearColor::FromSRGBColor(People[I].Colour);
            auto Piece=[&](FVector Centre,FVector Cm,FLinearColor Dye,double Slant=0.)
            {
                auto* Part=NewObject<UStaticMeshComponent>(A,NAME_None,RF_Transient);
                A->AddInstanceComponent(Part);
                Part->SetStaticMesh(Block);
                Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Part->SetCanEverAffectNavigation(false);
                Part->SetCastShadow(false);
                Part->SetupAttachment(Mesh,Spine);
                const FTransform Model(FRotator(Slant,0,0),Centre,Cm*.01);
                const auto Bone=Mesh->GetSocketTransform(Spine,RTS_Component);
                Part->SetRelativeTransform(Model.GetRelativeTransform(Bone));
                if(auto* Mat=Part->CreateDynamicMaterialInstance(0,Base)) Mat->SetVectorParameterValue(TEXT("Color"),Dye);
                Part->RegisterComponent();
            };
            const FLinearColor Trim(.035f,.059f,.082f);
            // Mannequin model space faces +Y, feet at Z=0.
            Piece({0,15,128},{4,2,62},Trim,Side*28.);
            Piece({Side*14,14,100},{I==1?30.:23.,11,I==0?26.:17.},Cloth);
            Piece({Side*14,20,104},{22,2,4},Trim);
            if(I==2) Piece({Side*14,20,102},{4,2,12},Trim);
        }
        auto* Name=NewObject<UTextRenderComponent>(A,NAME_None,RF_Transient);
        A->AddInstanceComponent(Name);
        Name->SetupAttachment(A->GetRootComponent());
        Name->SetAbsolute(false,true,true);
        Name->SetHorizontalAlignment(EHTA_Center);
        Name->SetWorldSize(18.f);
        Name->SetText(FText::FromString(People[I].Name));
        Name->SetTextRenderColor(People[I].Colour);
        Name->SetRelativeLocation(FVector(0,0,202.));
        Name->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Name->SetCastShadow(false);
        Name->RegisterComponent();
        S.Caption=Name;
        S.Actor=A;
    }

    void RestoreLamp(AEBMCharacter& H,const FVector& Point)
    {
        auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        auto* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        if(!Cylinder || !Ball || !Base) return;
        auto* A=H.GetWorld()->SpawnActor<AActor>(Point,FRotator::ZeroRotator,Params(H));
        if(!A) return;
        auto* Root=NewObject<USceneComponent>(A,NAME_None,RF_Transient);
        A->AddInstanceComponent(Root);
        A->SetRootComponent(Root);
        Root->RegisterComponent();
        A->SetActorLocation(Point);
        A->SetActorEnableCollision(false);
        A->Tags.AddUnique(TEXT("EBM_FERRY_LIGHT"));
        const FLinearColor Frame(.036f,.074f,.095f),Rim(.73f,.37f,.09f);
        const FLinearColor Glass=Colour==1?FLinearColor(1.f,.52f,.10f):FLinearColor(.10f,.59f,1.f);
        auto Part=[&](UStaticMesh* Asset,FVector At,FVector Scale,FLinearColor Tint)
        {
            auto* M=NewObject<UStaticMeshComponent>(A,NAME_None,RF_Transient);
            A->AddInstanceComponent(M);
            M->SetupAttachment(Root);
            M->SetCanEverAffectNavigation(false);
            M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetStaticMesh(Asset);
            M->SetRelativeLocation(At);
            M->SetRelativeScale3D(Scale);
            M->SetCastShadow(false);
            if(auto* Material=M->CreateDynamicMaterialInstance(0,Base))
                Material->SetVectorParameterValue(TEXT("Color"),Tint);
            M->RegisterComponent();
        };
        Part(Cylinder,{0,0,4},{.42,.42,.08},Frame);
        Part(Cylinder,{0,0,60},{.064,.064,1.15},Frame);
        Part(Cylinder,{0,0,116},{.34,.34,.052},Rim);
        Part(Ball,{0,0,138},{.31,.31,.43},Glass*2.f);
        Part(Cylinder,{0,0,159},{.36,.36,.04},Frame);
        Part(Ball,{0,0,161},{.31,.31,.13},Rim);
        Part(Ball,{0,0,169},{.085,.085,.085},Frame);
        for(int32 I=0;I<4;++I)
            Part(Cylinder,FRotator(0,45.+I*90.,0).Vector()*15.+FVector(0,0,138),{.019,.019,.42},Frame);
        auto* Glow=NewObject<UPointLightComponent>(A,NAME_None,RF_Transient);
        A->AddInstanceComponent(Glow);
        Glow->SetupAttachment(Root);
        Glow->SetMobility(EComponentMobility::Movable);
        Glow->SetRelativeLocation(FVector(0,0,138));
        Glow->SetLightColor(Glass);
        Glow->SetIntensity(620.f);
        Glow->SetAttenuationRadius(520.f);
        Glow->SetCastShadows(false);
        Glow->SetVisibility(false);
        Glow->RegisterComponent();
        Lamp.Actor=A;
        Lamp.Beam=Glow;
    }

bool SiteReady(AEBMCharacter& H,FSpot& S,EStation Stop,FVector& Feet)
    {
        auto* Site=S.Site.Get();
        if(S.Stop!=Stop || (Site && (Site->bDepleted || FVector::DistSquared(Site->GetActorLocation(),S.Anchor)>25.)) ||
           (S.Actor.IsValid() && !Site)) S.Reset();
        if(Stop==EStation::None || S.Actor.IsValid()) return false;
        const double Now=H.GetWorld()->GetTimeSeconds();
        if(Now<S.Retry) return false;
        S.Stop=Stop;
        S.Retry=Now+4.;
        Site=Bound(H,Stop);
        if(!Site) return false;
        S.Site=Site;
        S.Anchor=Site->GetActorLocation();
        return Place(H,*Site,&S==&Lamp,Feet);
    }

    void Tick(AEBMCharacter& H)
    {
        const auto* Run=UEBMJourney::Find(H);
        if(!Run || Run->Ticket().Session!=Session) Reset();
        if(!Run) return;
        Session=Run->Ticket().Session;
        const auto Time=EBMLocalTime::Read(H.GetWorld());
        FVector Feet,Eye=H.GetActorLocation();
        FRotator Look;
        if(auto* C=Cast<APlayerController>(H.GetController())) C->GetPlayerViewPoint(Eye,Look);
        const int32 Choice=int32(Run->Get(Page,TEXT("lantern")));
        if(Colour!=Choice){Lamp.Reset();Colour=Choice;}
        if(Choice && SiteReady(H,Lamp,EStation::Tent,Feet)) RestoreLamp(H,Feet);
        if(auto* Light=Lamp.Beam.Get())
        {
            const bool Night=Time.Open(1080,360);
            if(Light->IsVisible()!=Night) Light->SetVisibility(Night);
        }
        if(bMissingBody) return;
        for(int32 I=0;I<Count;++I)
        {
            auto& S=Residents[I];
            const EStation Stop=Station(I,Time);
            if(SiteReady(H,S,Stop,Feet)) Meet(H,S,I,Feet);
            auto* A=S.Actor.Get();
            if(!A || !S.Site.IsValid()) continue;
            const FVector P=A->GetActorLocation();
            const bool Near=FVector::DistSquared(H.GetActorLocation(),P)<850.*850.;
            const FVector Face=Near?H.GetActorLocation()-P:P-S.Anchor;
            if(!Face.IsNearlyZero()) A->SetActorRotation(FRotator(0,Face.Rotation().Yaw-90.,0));
            if(auto* Name=S.Caption.Get())
            {
                Name->SetVisibility(Near);
                if(Near) Name->SetWorldRotation((Eye-Name->GetComponentLocation()).Rotation());
            }
        }
    }
};
}
#endif

UEBMNeighbours::UEBMNeighbours()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickInterval=.3f;
}
void UEBMNeighbours::Install(AEBMCharacter& H)
{
#if defined(EBM_FERRY_LIGHT_ENABLED)
    if(!EBMJourney::Enabled() || !FParse::Param(FCommandLine::Get(),TEXT("EBMNeighbours")) ||
       !H.HasAuthority() || H.GetNetMode()!=NM_Standalone || H.FindComponentByClass<UEBMNeighbours>()) return;
    auto* C=NewObject<UEBMNeighbours>(&H,NAME_None,RF_Transient);
    H.AddInstanceComponent(C);
    C->Street=MakeShared<EBMNeighbours::FStreet>();
    C->RegisterComponent();
#endif
}
AActor* UEBMNeighbours::Person(int32 I) const
{
#if defined(EBM_FERRY_LIGHT_ENABLED)
    using namespace EBMNeighbours;
    auto* H=Cast<AEBMCharacter>(GetOwner());
    if(!Street || !IsValid(H) || I<0 || I>=Count) return nullptr;
    auto* Run=UEBMJourney::Find(*H);
    const auto& S=Street->Residents[I];
    if(!Run || Run->Ticket().Session!=Street->Session || !S.Actor.IsValid() || !S.Site.IsValid() ||
       Station(I,EBMLocalTime::Read(H->GetWorld()))!=S.Stop || Bound(*H,S.Stop)!=S.Site.Get() ||
       FVector::DistSquared(S.Anchor,S.Site->GetActorLocation())>25. ||
       FVector::Dist2D(S.Anchor,S.Actor->GetActorLocation())>310.) return nullptr;
    return S.Actor.Get();
#else
    return nullptr;
#endif
}
void UEBMNeighbours::TickComponent(float Dt,ELevelTick How,FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt,How,Fn);
#if defined(EBM_FERRY_LIGHT_ENABLED)
    if(Street) if(auto* H=Cast<AEBMCharacter>(GetOwner())) Street->Tick(*H);
#endif
}
void UEBMNeighbours::EndPlay(const EEndPlayReason::Type Why)
{
#if defined(EBM_FERRY_LIGHT_ENABLED)
    if(Street) Street->Reset();
    Street.Reset();
#endif
    Super::EndPlay(Why);
}
#if defined(EBM_FERRY_LIGHT_ENABLED)
#undef EBM_FERRY_LIGHT_ENABLED
#endif

