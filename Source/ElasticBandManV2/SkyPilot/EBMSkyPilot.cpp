#include "EBMSkyPilot.h"
#if __has_include("../Meridian/EBMMeridianCity.h") && __has_include("../Meridian/EBMMeridianCar.h")
#define EBM_PILOT_HOST 1
#include "../Meridian/EBMMeridianCity.h"
#include "../EBMWorld.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/MorphTarget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMPilot
{
static bool Active()
{
    static const bool Use=FParse::Param(FCommandLine::Get(),TEXT("EBMSkyPilot"));
    return Use;
}

static bool Trip(AEBMMeridianCar& Car,AEBMCharacter& H)
{
    const auto* Host=Cast<AEBMMeridianCity>(Car.GetOwner());
    const auto* PC=Cast<APlayerController>(H.GetController());
    return IsValid(Host) && Host->bSiteReleased && Host->IsActorTickEnabled() &&
        H.IsHidden() && !H.GetActorEnableCollision() && H.HasAuthority() &&
        H.GetNetMode()==NM_Standalone && PC && PC->IsLocalController() && PC->GetPawn()==&H &&
        H.GetAttachParentActor()==&Car && H.GetWorld()==Car.GetWorld() && AEBMMeridianCar::Drives(*PC);
}

static UStaticMesh* Asset(const TCHAR* Id,bool Pane=false)
{
    const FString Root=TEXT("/Game/Generated/SkyPilot/P01/");
    const FString Path=Root+FString::Printf(TEXT("SM_%s.SM_%s"),Id,Id);
    auto* M=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
    if(!IsValid(M) || M->GetPathName()!=Path || !IsValid(M->GetMaterial(0))) return nullptr;
    const FString Type=Pane?TEXT("Glass"):TEXT("Metal");
    return M->GetMaterial(0)->GetPathName()==Root+TEXT("M_Meridian_")+Type+TEXT(".M_Meridian_")+Type?M:nullptr;
}

template<class T> static T* Part(AEBMMeridianCar& Car,USceneComponent& Parent)
{
    auto* M=NewObject<T>(&Car,NAME_None,RF_Transient);
    Car.AddInstanceComponent(M);
    M->SetupAttachment(&Parent);
    M->SetMobility(EComponentMobility::Movable);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetGenerateOverlapEvents(false);
    M->SetCanEverAffectNavigation(false);
    M->SetVisibility(false);
    return M;
}

static UStaticMeshComponent* Place(AEBMMeridianCar& Car,USceneComponent& Parent,UStaticMesh* Model)
{
    auto* P=Part<UStaticMeshComponent>(Car,Parent);
    P->SetStaticMesh(Model);
    P->RegisterComponent();
    if(!P->IsRegistered() || P->GetStaticMesh()!=Model){P->DestroyComponent();return nullptr;}
    return P;
}
}

bool UEBMSkyPilot::Build(AEBMMeridianCar& Car,AEBMCharacter& Hero,UStaticMeshComponent& Original)
{
    using namespace EBMPilot;
    auto* Source=Hero.GetMesh();
    auto* Skin=Source?Source->GetSkeletalMeshAsset():nullptr;
    if(!Car.GetRootComponent() || Original.GetOwner()!=&Car || !Original.IsRegistered() ||
       Original.GetAttachParent()!=Car.GetRootComponent() || !Original.IsVisible() ||
       !IsValid(Original.GetStaticMesh()) || !IsValid(Skin) || !IsValid(Skin->GetSkeleton()) ||
       Skin->GetRefSkeleton().GetNum()!=47 || Skin->GetRefSkeleton().FindBoneIndex(TEXT("root"))!=0) return false;
    const auto& Ref=Skin->GetRefSkeleton();
    const int32 Pelvis=Ref.FindBoneIndex(TEXT("pelvis"));
    if(Pelvis==INDEX_NONE) return false;
    auto Hip=Ref.GetRefBonePose()[Pelvis];
    for(int32 K=Ref.GetParentIndex(Pelvis);K!=INDEX_NONE;K=Ref.GetParentIndex(K))
        Hip*=Ref.GetRefBonePose()[K];
    FTransform Fit=Source->GetRelativeTransform();
    Fit.SetScale3D(Source->GetComponentScale());
    const FVector SeatPoint(-27.,34.,-31.);
    Fit.AddToTranslation(SeatPoint-Fit.TransformPosition(Hip.GetTranslation()));
    const double Size=Fit.TransformVector(Hip.GetTranslation()).Size()/80.;
    if(Fit.ContainsNaN() || !FMath::IsFinite(Size) || Size<.91 || Size>1.07) return false;
    const FString Path=TEXT("/Game/Characters/ClassicCoil/Pilot/AN_Coil_Pilot_Yoke.AN_Coil_Pilot_Yoke");
    Sweep=LoadObject<UAnimSequence>(nullptr,*Path,nullptr,LOAD_NoWarn);
    if(!IsValid(Sweep.Get()) || Sweep->GetPathName()!=Path || Sweep->GetSkeleton()!=Skin->GetSkeleton() ||
       Sweep->HasRootMotion() || !FMath::IsNearlyEqual(Sweep->GetPlayLength(),2.f,.002f)) return false;
    auto* Shell=Asset(Car.CanFly()?TEXT("Skylark"):TEXT("Swift"));
    auto* Panel=Asset(TEXT("Canopy"),true);
    auto* Stick=Asset(TEXT("Yoke"));
    auto* Gauge=Asset(TEXT("Charge"));
    auto* Stop=Asset(TEXT("Brake"));
    if(!Shell || !Panel || !Stick || !Gauge || !Stop) return false;
    Tub=Place(Car,*Car.GetRootComponent(),Shell);
    if(!Tub) return false;
    Tub->SetRelativeTransform(Original.GetRelativeTransform());
    Glass=Place(Car,*Tub.Get(),Panel);
    Meter=Place(Car,*Tub.Get(),Gauge);
    Brake=Place(Car,*Tub.Get(),Stop);
    Yoke=Place(Car,*Tub.Get(),Stick);
    if(!Glass || !Meter || !Brake || !Yoke) return false;
    Glass->SetCastShadow(false);
    Yoke->SetRelativeLocation(SeatPoint+FVector(42.,0.,40.)*Size);
    Yoke->SetRelativeScale3D(FVector(Size));
    Meter->SetRelativeLocation(FVector(39,20,16));
    Meter->SetCastShadow(false);
    Brake->SetCastShadow(false);
    Rider=Part<USkeletalMeshComponent>(Car,*Tub.Get());
    Rider->SetSkeletalMesh(Skin);
    for(int32 I=0;I<Source->GetNumMaterials();++I) Rider->SetMaterial(I,Source->GetMaterial(I));
    Rider->SetRelativeTransform(Fit);
    Rider->SetBoundsScale(1.35f);
    Rider->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    Rider->RegisterComponent();
    if(!Rider->IsRegistered() || Rider->GetSkeletalMeshAsset()!=Skin) return false;
    Rider->AddTickPrerequisiteActor(&Car);
    Rider->PlayAnimation(Sweep.Get(),false);
    auto* Node=Rider->GetSingleNodeInstance();
    if(!Node || Node->GetCurrentAsset()!=Sweep.Get()) return false;
    Node->SetPlaying(false);
    Node->SetPosition(1.f,false);
    for(const auto& Morph:Skin->GetMorphTargets())
        if(Morph)
        {
            const FName Key=Morph->GetFName();
            const float Value=Source->GetMorphTarget(Key);
            if(FMath::IsFinite(Value) && Value>0.f) Rider->SetMorphTarget(Key,Value);
        }
    Rider->RefreshBoneTransforms();
    // Only cover the opaque original after the complete cabin is usable.
    // Wheels, ducts, hull, lift glow, chase camera and text stay original.
    Driver=&Hero;
    Covered=&Original;
    Turn=0.;
    bOwned=true;
    Original.SetVisibility(false,false);
    for(auto* M:{Tub.Get(),Glass.Get(),Yoke.Get()}) M->SetVisibility(true);
    Rider->SetVisibility(true);
    return true;
}

void UEBMSkyPilot::Seat(AEBMMeridianCar& Car,AEBMCharacter& Hero,UStaticMeshComponent& Original)
{
    if(!EBMPilot::Active() || !EBMPilot::Trip(Car,Hero) || Car.FindComponentByClass<UEBMSkyPilot>()) return;
    auto* C=NewObject<UEBMSkyPilot>(&Car,NAME_None,RF_Transient);
    Car.AddInstanceComponent(C);
    C->RegisterComponent();
    if(!C->IsRegistered() || !C->Build(Car,Hero,Original))
    {
        C->Clear();
        C->DestroyComponent();
        UE_LOG(LogTemp,Warning,TEXT("SkyPilot missing P01, driver pose or compatible cabin. Preserved fleet model."));
    }
}

void UEBMSkyPilot::Instruments(AEBMMeridianCar& Car,double Dt,double Steer,double Charge,bool Braking)
{
    if(!EBMPilot::Active()) return;
    auto* C=Car.FindComponentByClass<UEBMSkyPilot>();
    if(!C) return;
    auto* H=C->Driver.Get();
    auto* M=C->Covered.Get();
    auto* Node=IsValid(C->Rider.Get())?C->Rider->GetSingleNodeInstance():nullptr;
    if(!C->bOwned || !H || !M || !Node || !IsValid(H->GetMesh()) || !IsValid(C->Sweep.Get()) || !EBMPilot::Trip(Car,*H) ||
       Node->GetCurrentAsset()!=C->Sweep.Get() || C->Rider->GetSkeletalMeshAsset()!=H->GetMesh()->GetSkeletalMeshAsset() ||
       !IsValid(C->Tub.Get()) || !IsValid(C->Glass.Get()) || !IsValid(C->Yoke.Get()) ||
       !IsValid(C->Meter.Get()) || !IsValid(C->Brake.Get()) ||
       !FMath::IsFinite(Dt) || !FMath::IsFinite(Steer) || !FMath::IsFinite(Charge))
    {
        Leave(Car);
        return;
    }
    C->Tub->SetRelativeTransform(M->GetRelativeTransform());
    // The body banks as one. The animation sweep and the hardware use
    // the same interpolated steering angle, including a held partial turn.
    const double Wanted=FMath::Clamp(Steer,-1.,1.);
    C->Turn+=FMath::Clamp(Wanted-C->Turn,-7.*Dt,7.*Dt);
    Node->SetPosition(float(1.+C->Turn),false);
    C->Yoke->SetRelativeRotation(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-38.*C->Turn)));
    C->Meter->SetRelativeScale3D(FVector(1.,FMath::Clamp(Charge*.01,.001,1.),1.));
    C->Meter->SetVisibility(Charge>.1);
    C->Brake->SetVisibility(Braking);
}

void UEBMSkyPilot::Leave(AEBMMeridianCar& Car)
{
    if(auto* C=Car.FindComponentByClass<UEBMSkyPilot>())
    {
        C->Clear();
        C->DestroyComponent();
    }
}
#endif

void UEBMSkyPilot::Clear()
{
#if defined(EBM_PILOT_HOST)
    if(bOwned)
        if(auto* Old=Covered.Get()) Old->SetVisibility(true,false);
    bOwned=false;
    if(IsValid(Rider.Get())) Rider->DestroyComponent();
    for(auto* M:{Brake.Get(),Meter.Get(),Yoke.Get(),Glass.Get(),Tub.Get()})
        if(IsValid(M)) M->DestroyComponent();
    Driver.Reset();
    Covered.Reset();
    Rider=nullptr;
    Brake=nullptr;
    Meter=nullptr;
    Yoke=nullptr;
    Glass=nullptr;
    Tub=nullptr;
    Sweep=nullptr;
#endif
}

void UEBMSkyPilot::EndPlay(const EEndPlayReason::Type Reason)
{
    Clear();
    Super::EndPlay(Reason);
}
#if defined(EBM_PILOT_HOST)
#undef EBM_PILOT_HOST
#endif
