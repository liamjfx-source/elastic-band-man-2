#include "EBMThreadShop.h"
#include "EBMThreadStock.h"
#include "../EBMCoilAnim.h"
#include "../CoilStretch/CoilStretchPose.h"
#include "Animation/MorphTarget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMThread
{
static FName Match(USkeletalMesh& Skin,const FName& Name)
{
    if(Skin.FindMorphTarget(Name)) return Name;
    const FString Suffix=FString(TEXT("_"))+Name.ToString();
    FName Key=NAME_None;
    for(const auto& Morph:Skin.GetMorphTargets())
    {
        if(!Morph || !Morph->GetName().EndsWith(Suffix)) continue;
        if(!Key.IsNone()) return NAME_None;
        Key=Morph->GetFName();
    }
    return Key;
}

struct FDresser
{
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TWeakObjectPtr<USkeletalMesh> Skin;
    FQuat Neutral[2];
    FName Squash,Stretch;
    double Cm=1.;
    int32 Preview=INDEX_NONE;
    FGuid Session;
    double Until=0.;
    double Tilt=0.,Speed=0.;
    FVector Before=FVector::ZeroVector;
    bool Active=false;

    bool Bind(AEBMCharacter& H)
    {
        auto* Mesh=H.GetMesh();
        auto* Asset=Mesh?Mesh->GetSkeletalMeshAsset():nullptr;
        if(!IsValid(Asset) || !UEBMCoilAnim::Find(H)) return false;
        if(Mesh==Body.Get() && Skin.Get()==Asset) return true;
        EBMCoilReach::FRig Rig;
        if(!Rig.Bind(Asset)) return false;
        const auto& Bones=Asset->GetRefSkeleton();
        FTransform Reference[2];
        for(int32 K=0;K<2;++K)
        {
            const int32 I=Rig.Index[K==0?EBMCoilReach::Head:EBMCoilReach::Low];
            Reference[K]=Bones.GetRefBonePose()[I];
            for(int32 P=Bones.GetParentIndex(I);P!=INDEX_NONE;P=Bones.GetParentIndex(P))
                Reference[K]*=Bones.GetRefBonePose()[P];
            if(Reference[K].ContainsNaN()) return false;
            Neutral[K]=(Mesh->GetRelativeTransform().GetRotation()*
                        Reference[K].GetRotation()).GetNormalized().Inverse();
        }
        // Centre lines in Tools/ClassicCoil/skin.py. The exported head and
        // spine_01 start at 135 and 89 cm, independent of mesh bounds padding.
        const auto Scale=Mesh->GetComponentTransform().GetScale3D();
        if(!Scale.Equals(FVector(Scale.X),.001) || Scale.X<=0.) return false;
        Cm=FVector::Dist(Reference[0].GetLocation(),Reference[1].GetLocation())*Scale.X/46.;
        if(!FMath::IsFinite(Cm) || Cm<.75 || Cm>1.25) return false;
        Squash=Match(*Asset,TEXT("Squash"));
        Stretch=Match(*Asset,TEXT("Stretch"));
        if(Squash.IsNone() || Stretch.IsNone()) return false;
        Body=Mesh;
        Skin=Asset;
        Active=false;
        return true;
    }

    bool Sample(AEBMCharacter& H,double Dt,FTransform (&World)[3])
    {
        auto* Mesh=H.GetMesh();
        if(!Mesh || !Mesh->IsVisible() || !Mesh->ShouldRender() || H.IsHidden() || H.bIsCrouched ||
           H.Bands<=0 || H.GetAttachParentActor() || !H.GetActorEnableCollision() ||
           !H.IsLocallyControlled() || !Bind(H)) return false;
        const auto* M=H.GetCharacterMovement();
        if(!M || M->bWantsToCrouch) return false;
        const FTransform Head=Mesh->GetSocketTransform(TEXT("head"),RTS_World);
        const FTransform Waist=Mesh->GetSocketTransform(TEXT("spine_01"),RTS_World);
        if(Head.ContainsNaN() || Waist.ContainsNaN() ||
           FVector::DistSquared(Head.GetLocation(),Waist.GetLocation())<15.*15.) return false;
        const auto Up=(Head.GetRotation()*Neutral[0]).GetNormalized();
        const auto Mid=(Waist.GetRotation()*Neutral[1]).GetNormalized();
        // Evaluate the same two measured coefficients as expressions() in
        // weave.py at the head centre. No writes to the body or its mouth.
        const double D=-.18*Mesh->GetMorphTarget(Squash)+.145*Mesh->GetMorphTarget(Stretch);
        if(!FMath::IsFinite(D) || D<-.19 || D>.155) return false;
        const FVector Shift(4.4,0.,13.+16.*D);
        const double Across=1.-.54*D;
        World[0]=FTransform(Up,Head.GetLocation()+Up.RotateVector(Shift*Cm),
                            FVector(Across,Across,1.+D)*Cm);
        World[1]=FTransform(Mid,Waist.GetLocation(),FVector(Cm));
        // Swing the enamel tag around its pin on sudden starts and turns.
        // Camera motion, paused time and discontinuities supply no impulse.
        const FVector V=H.GetVelocity();
        if(V.ContainsNaN()) return false;
        if(!Active || Dt<=0. || Dt>.11 || FVector::DistSquared(V,Before)>850.*850.) Tilt=Speed=0.;
        else
        {
            const double Side=Mid.UnrotateVector((V-Before)/Dt).Y;
            const double Force=FMath::Clamp(-Side*.013,-50.,50.);
            const int32 Steps=FMath::Max(1,int32(FMath::CeilToInt(Dt*120.)));
            const double Step=Dt/Steps;
            for(int32 I=0;I<Steps;++I)
            {
                Speed+=Step*(Force-156.*Tilt-9.*Speed);
                Tilt=FMath::Clamp(Tilt+Speed*Step,-.46,.46);
            }
        }
        Before=V;
        Active=true;
        const FVector Pin=World[1].TransformPosition(FVector(-15.4,5.4,1.7));
        World[2]=FTransform(Mid*FQuat(FVector::ForwardVector,Tilt),Pin,FVector(Cm));
        return !World[0].ContainsNaN() && !World[1].ContainsNaN() && !World[2].ContainsNaN();
    }
};
}

UEBMThreadShop::UEBMThreadShop()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
    PrimaryComponentTick.bRunOnAnyThread=false;
}

void UEBMThreadShop::Install(AEBMCharacter& H)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMThreadShop")) || !H.HasAuthority() ||
       H.GetNetMode()!=NM_Standalone || !EBMJourney::Enabled() || !H.GetMesh() ||
       H.FindComponentByClass<UEBMThreadShop>()) return;
    auto* C=NewObject<UEBMThreadShop>(&H,NAME_None,RF_Transient);
    C->State=MakeShared<EBMThread::FDresser>();
    for(int32 I=0;I<=EBMThread::Count;++I)
    {
        const auto* Model=I==EBMThread::Count?TEXT("Charm"):EBMThread::Goods[I].Mesh;
        const FString Path=FString::Printf(TEXT("/Game/Generated/ThreadShop/W01/SM_%s.SM_%s"),Model,Model);
        auto* Piece=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        if(!IsValid(Piece) || Piece->GetPathName()!=Path || !Piece->GetMaterial(0) ||
           Piece->GetBounds().BoxExtent.GetMin()<=0.) {C->DestroyComponent();return;}
        C->Models.Add(Piece);
    }
    H.AddInstanceComponent(C);
    C->RegisterComponent();
    if(!C->IsRegistered()){C->DestroyComponent();return;}
    C->AddTickPrerequisiteComponent(H.GetMesh());
    for(int32 K=0;K<3;++K)
    {
        auto* Part=NewObject<UStaticMeshComponent>(&H,NAME_None,RF_Transient);
        H.AddInstanceComponent(Part);
        Part->SetupAttachment(H.GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCastShadow(false);
        Part->SetVisibility(false);
        Part->RegisterComponent();
        C->Pieces.Add(Part);
        if(!Part->IsRegistered())
        {
            for(auto& P:C->Pieces) if(IsValid(P.Get())) P->DestroyComponent();
            C->Pieces.Reset();
            C->DestroyComponent();
            return;
        }
    }
}

UEBMThreadShop* UEBMThreadShop::Find(AEBMCharacter& H)
{
    auto* C=H.FindComponentByClass<UEBMThreadShop>();
    if(!C || !C->IsRegistered() || !C->IsComponentTickEnabled() || !C->State ||
       C->Pieces.Num()!=3 || C->Models.Num()!=EBMThread::Count+1) return nullptr;
    for(const auto& Part:C->Pieces)
        if(!IsValid(Part.Get()) || !Part->IsRegistered()) return nullptr;
    for(const auto& Shape:C->Models) if(!IsValid(Shape.Get())) return nullptr;
    return C->State->Bind(H)?C:nullptr;
}

bool UEBMThreadShop::TryOn(AEBMCharacter& H,int32 I)
{
    auto* Run=UEBMJourney::Find(H);
    if(!Run || !Run->Writable() || Find(H)!=this || I<0 || I>=EBMThread::Count ||
       Run->Get(EBMThread::Page,EBMThread::Goods[I].Id) || !EBMBook::Ready(H)) return false;
    State->Preview=I;
    State->Session=Run->Ticket().Session;
    State->Until=GetWorld()->GetTimeSeconds()+12.;
    return true;
}

void UEBMThreadShop::CancelPreview()
{
    if(State) State->Preview=INDEX_NONE;
}

void UEBMThreadShop::Hide()
{
    if(State) State->Active=false;
    for(auto& Part:Pieces) if(IsValid(Part.Get()) && Part->IsVisible()) Part->SetVisibility(false);
}

void UEBMThreadShop::TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Group,Tick);
    auto* H=Cast<AEBMCharacter>(GetOwner());
    auto* Run=H?UEBMJourney::Find(*H):nullptr;
    if(!Run || Find(*H)!=this) {Hide();CancelPreview();return;}
    if(State->Session!=Run->Ticket().Session || GetWorld()->GetTimeSeconds()>=State->Until ||
       H->Bands<=0 || H->GetAttachParentActor()) CancelPreview();
    int32 Show[]={EBMThread::Wearing(*H,*Run,0),EBMThread::Wearing(*H,*Run,1),EBMThread::Count};
    if(State->Preview!=INDEX_NONE) Show[State->Preview/EBMThread::PerSlot]=State->Preview;
    if(Show[1]==INDEX_NONE) Show[2]=INDEX_NONE;
    if(Show[0]==INDEX_NONE && Show[1]==INDEX_NONE) {Hide();return;}
    FTransform World[3];
    if(!State->Sample(*H,Dt,World)) {Hide();return;}
    for(int32 K=0;K<3;++K)
    {
        auto* Part=Pieces[K].Get();
        if(Show[K]==INDEX_NONE){if(Part->IsVisible()) Part->SetVisibility(false);continue;}
        auto* Model=Models[Show[K]].Get();
        if(Part->GetStaticMesh()!=Model) Part->SetStaticMesh(Model);
        if(Part->GetStaticMesh()!=Model){Hide();return;}
        Part->SetWorldTransform(World[K]);
        if(!Part->IsVisible()) Part->SetVisibility(true);
    }
}

void UEBMThreadShop::EndPlay(const EEndPlayReason::Type Reason)
{
    Hide();
    for(auto& Part:Pieces)
        if(IsValid(Part.Get()) && IsValid(GetOwner()) && !GetOwner()->IsActorBeingDestroyed()) Part->DestroyComponent();
    Pieces.Reset();
    Models.Reset();
    State.Reset();
    Super::EndPlay(Reason);
}

