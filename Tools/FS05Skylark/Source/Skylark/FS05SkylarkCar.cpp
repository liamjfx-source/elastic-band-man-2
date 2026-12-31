// Adapted from MeridianCar #101 and SkyPilot #170, pinned in MANIFEST.json.
// Keep the empty cabin visible before boarding. Never create a pawn or touch
// the master rig, palette, skeleton, animation graph or the hero's inventory.
#include "FS05SkylarkCar.h"
#include "SkylarkFlight.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/MorphTarget.h"
#include "Animation/Skeleton.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInterface.h"

namespace FS05SkyVisual
{
static UStaticMesh* Model(const TCHAR* Name, bool bGlass = false)
{
    const FString Root = TEXT("/Game/Generated/SkyPilot/P01/");
    const FString Path = Root+FString::Printf(TEXT("SM_%s.SM_%s"),Name,Name);
    auto* Mesh = LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
    if (!IsValid(Mesh) || Mesh->GetPathName()!=Path || !IsValid(Mesh->GetMaterial(0))) return nullptr;
    const FString Style = bGlass ? TEXT("Glass") : TEXT("Metal");
    const FString Material = Root+TEXT("M_Meridian_")+Style+TEXT(".M_Meridian_")+Style;
    return Mesh->GetMaterial(0)->GetPathName()==Material ? Mesh : nullptr;
}

static bool FitPilot(const USkeletalMeshComponent& Source, const UAnimSequence* Clip,
                     FTransform& Fit, double& Size)
{
    const auto* Skin = Source.GetSkeletalMeshAsset();
    if (!IsValid(Skin) || !IsValid(Skin->GetSkeleton()) || !IsValid(Clip) ||
        Clip->GetSkeleton()!=Skin->GetSkeleton() || Clip->HasRootMotion() ||
        !FMath::IsNearlyEqual(Clip->GetPlayLength(),2.f,.002f)) return false;
    const auto& Ref = Skin->GetRefSkeleton();
    const int32 Pelvis = Ref.FindBoneIndex(TEXT("pelvis"));
    if (Ref.GetNum()!=47 || Ref.FindBoneIndex(TEXT("root"))!=0 || Pelvis==INDEX_NONE) return false;
    auto Hip = Ref.GetRefBonePose()[Pelvis];
    for (int32 K=Ref.GetParentIndex(Pelvis); K!=INDEX_NONE; K=Ref.GetParentIndex(K))
        Hip *= Ref.GetRefBonePose()[K];
    Fit = Source.GetRelativeTransform();
    Fit.SetScale3D(Source.GetComponentScale());
    const FVector SeatPoint(-27.,34.,-31.);
    Fit.AddToTranslation(SeatPoint-Fit.TransformPosition(Hip.GetTranslation()));
    Size = Fit.TransformVector(Hip.GetTranslation()).Size()/80.;
    return !Fit.ContainsNaN() && FMath::IsFinite(Size) && Size>=.91 && Size<=1.07;
}
}

AFS05SkylarkCar::AFS05SkylarkCar()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Car origin")));
    RootComponent->SetMobility(EComponentMobility::Movable);
    Hull = CreateDefaultSubobject<UBoxComponent>(TEXT("Safety cell"));
    Hull->SetupAttachment(RootComponent);
    using namespace fs05::skylark;
    Hull->InitBoxExtent(FVector(HalfLength,GroundWidth,(High+Low)*.5));
    Hull->SetRelativeLocation(FVector(0,0,(High-Low)*.5));
    Hull->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Hull->SetCollisionObjectType(ECC_Vehicle);
    Hull->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Hull->SetGenerateOverlapEvents(false);
    Hull->SetCanEverAffectNavigation(false);
    auto Part = [this](FName Name, USceneComponent* Attach)
    {
        auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Mesh->SetupAttachment(Attach);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        return Mesh;
    };
    Body = Part(TEXT("Skylark cabin"),RootComponent);
    Canopy = Part(TEXT("Canopy"),Body);
    Canopy->SetCastShadow(false);
    Yoke = Part(TEXT("Yoke"),Body);
    Gauge = Part(TEXT("Charge"),Body);
    Gauge->SetRelativeLocation(FVector(39,20,16));
    Gauge->SetCastShadow(false);
    Brake = Part(TEXT("Brake bar"),Body);
    Brake->SetVisibility(false);
    Brake->SetCastShadow(false);
    for (int32 I=0; I<4; ++I)
        Duct.Add(Part(FName(*FString::Printf(TEXT("Duct_%d"),I)),RootComponent));
    Rider = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Pilot performance"));
    Rider->SetupAttachment(Body);
    Rider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Rider->SetGenerateOverlapEvents(false);
    Rider->SetCanEverAffectNavigation(false);
    Rider->SetVisibility(false);
    Rider->SetBoundsScale(1.35f);
    Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Chase arm"));
    Arm->SetupAttachment(RootComponent);
    Arm->SetRelativeLocation(FVector(0,0,102));
    Arm->bUsePawnControlRotation = false;
    Arm->bDoCollisionTest = true;
    Arm->ProbeSize = 22.f;
    Arm->bEnableCameraLag = true;
    Arm->CameraLagSpeed = 8.f;
    Arm->CameraLagMaxDistance = 85.f;
    Arm->SetAutoActivate(false);
    Chase = CreateDefaultSubobject<UCameraComponent>(TEXT("Chase camera"));
    Chase->SetupAttachment(Arm,USpringArmComponent::SocketName);
    Chase->SetFieldOfView(81.f);
    Chase->bUsePawnControlRotation = false;
    Chase->SetAutoActivate(false);
    Look(0.,-14.,720.);
}

bool AFS05SkylarkCar::Prepare(USkeletalMeshComponent& Source, UStaticMesh& Rotor)
{
    using namespace FS05SkyVisual;
    const FString Clip = TEXT("/Game/Characters/ClassicCoil/Pilot/AN_Coil_Pilot_Yoke.AN_Coil_Pilot_Yoke");
    Sweep = LoadObject<UAnimSequence>(nullptr,*Clip,nullptr,LOAD_NoWarn);
    FTransform Fit;
    double Size=0;
    if (!IsValid(Sweep.Get()) || Sweep->GetPathName()!=Clip || !FitPilot(Source,Sweep,Fit,Size)) return false;
    auto SetPart = [](UStaticMeshComponent* Piece, UStaticMesh* Asset)
    {
        if (!IsValid(Piece) || !Piece->IsRegistered() || !IsValid(Asset)) return false;
        Piece->SetStaticMesh(Asset);
        return Piece->GetStaticMesh()==Asset;
    };
    const auto Bounds = Rotor.GetBoundingBox();
    const auto RotorSize = Bounds.GetExtent();
    if (Bounds.GetCenter().Size()>.5 || !FMath::IsNearlyEqual(RotorSize.X,34.,1.) ||
        !FMath::IsNearlyEqual(RotorSize.Y,11.2,1.) || !FMath::IsNearlyEqual(RotorSize.Z,34.,1.))
        return false;
    if (!SetPart(Body,Model(TEXT("Skylark"))) || !SetPart(Canopy,Model(TEXT("Canopy"),true)) ||
        !SetPart(Yoke,Model(TEXT("Yoke"))) || !SetPart(Gauge,Model(TEXT("Charge"))) ||
        !SetPart(Brake,Model(TEXT("Brake")))) return false;
    for (const auto& Wheel:Duct) if (!SetPart(Wheel.Get(),&Rotor)) return false;
    Yoke->SetRelativeLocation(FVector(-27.,34.,-31.)+FVector(42.,0.,40.)*Size);
    Yoke->SetRelativeScale3D(FVector(Size));
    Arm->SetComponentTickEnabled(false);
    Rider->SetComponentTickEnabled(false);
    Animate(0.,100.,false,0.,0.,0.,false);
    return true;
}

bool AFS05SkylarkCar::Seat(USkeletalMeshComponent& Source)
{
    FTransform Fit;
    double Size=0;
    if (!FS05SkyVisual::FitPilot(Source,Sweep,Fit,Size)) return false;
    auto* Skin=Source.GetSkeletalMeshAsset();
    Rider->SetSkeletalMesh(Skin);
    Rider->SetRelativeTransform(Fit);
    for (int32 I=0; I<Source.GetNumMaterials(); ++I) Rider->SetMaterial(I,Source.GetMaterial(I));
    Rider->SetComponentTickEnabled(true);
    Rider->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    Rider->PlayAnimation(Sweep.Get(),false);
    auto* Node=Rider->GetSingleNodeInstance();
    if (!Node || Node->GetCurrentAsset()!=Sweep.Get()) { Unseat(); return false; }
    Node->SetPlaying(false);
    Node->SetPosition(1.f,false);
    Rider->ClearMorphTargets();
    for (const auto& Morph:Skin->GetMorphTargets()) if (Morph)
    {
        const auto Key=Morph->GetFName();
        const float Amount=Source.GetMorphTarget(Key);
        if (FMath::IsFinite(Amount) && Amount>0.f) Rider->SetMorphTarget(Key,Amount);
    }
    Yoke->SetRelativeLocation(FVector(-27.,34.,-31.)+FVector(42.,0.,40.)*Size);
    Yoke->SetRelativeScale3D(FVector(Size));
    Rider->SetVisibility(true);
    Rider->RefreshBoneTransforms();
    Look(0.,-14.,720.);
    Arm->Activate(true);
    Arm->SetComponentTickEnabled(true);
    Chase->Activate(true);
    return true;
}

bool AFS05SkylarkCar::DriverReady(const USkeletalMeshComponent& Source) const
{
    if (!IsValid(Rider.Get()) || !Rider->IsRegistered() || !IsValid(Sweep.Get()) ||
        !IsValid(Chase.Get()) || !IsValid(Arm.Get()) || !IsValid(Hull.Get()) ||
        !Hull->IsRegistered() || !Chase->IsActive() || !Arm->IsActive() ||
        !IsValid(Body.Get()) || !IsValid(Canopy.Get()) || !IsValid(Brake.Get()) ||
        !IsValid(Yoke.Get()) || !IsValid(Gauge.Get()) ||
        !GetActorEnableCollision() || IsHidden() ||
        !IsValid(Source.GetSkeletalMeshAsset()) || Rider->GetSkeletalMeshAsset()!=Source.GetSkeletalMeshAsset())
        return false;
    for (const auto& Wheel:Duct) if (!IsValid(Wheel.Get()) || !Wheel->IsRegistered()) return false;
    auto* Node=Rider->GetSingleNodeInstance();
    return Node && Node->GetCurrentAsset()==Sweep.Get();
}

void AFS05SkylarkCar::Unseat()
{
    if (IsValid(Chase.Get())) Chase->Deactivate();
    if (IsValid(Arm.Get())) { Arm->Deactivate(); Arm->SetComponentTickEnabled(false); }
    if (IsValid(Rider.Get()))
    {
        Rider->SetVisibility(false);
        Rider->SetComponentTickEnabled(false);
        Rider->SetSkeletalMesh(nullptr);
    }
}

void AFS05SkylarkCar::Look(double Yaw, double Pitch, double Distance)
{
    Arm->SetRelativeRotation(FRotator(Pitch,Yaw,0));
    Arm->TargetArmLength=float(Distance);
}

void AFS05SkylarkCar::Animate(double Turn, double Charge, bool bBraking, double Spin,
                              double Tilt, double Climb, bool bFlying)
{
    using namespace fs05::skylark;
    const FVector HalfSize(HalfLength,bFlying ? FanWidth : GroundWidth,(High+Low)*.5);
    if (!Hull->GetUnscaledBoxExtent().Equals(HalfSize,.01)) Hull->SetBoxExtent(HalfSize,false);
    for (int32 I=0; I<Duct.Num(); ++I)
    {
        const double Side = I%2 ? 1. : -1.;
        const double Extension = FMath::Sin(FMath::DegreesToRadians(Tilt));
        Duct[I]->SetRelativeLocation(FVector(I<2?145.:-145.,Side*(94.+31.*Extension),-49.+17.*Extension));
        const FQuat Rotation(FVector::RightVector,FMath::DegreesToRadians(Spin));
        Duct[I]->SetRelativeRotation(FRotator(0,I<2&&!bFlying?Turn*22.:0.,Side*Tilt).Quaternion()*Rotation);
    }
    const double Bank = bFlying ? FMath::Clamp(Tilt/90.,0.,1.) : 0.;
    Body->SetRelativeRotation(FRotator(Climb*.002*Bank,0,-Turn*7.*Bank));
    if (Rider->IsVisible()) if (auto* Node=Rider->GetSingleNodeInstance())
        Node->SetPosition(float(1.+Turn),false);
    Yoke->SetRelativeRotation(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-38.*Turn)));
    Gauge->SetRelativeScale3D(FVector(1.,FMath::Clamp(Charge*.01,.001,1.),1.));
    Gauge->SetVisibility(Charge>.1);
    Brake->SetVisibility(bBraking);
}
