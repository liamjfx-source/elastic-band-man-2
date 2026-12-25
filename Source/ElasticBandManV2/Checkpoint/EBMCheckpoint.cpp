#include "EBMCheckpoint.h"
#include "CheckpointBody.h"
#include "../EBMWorld.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMGate
{
constexpr int32 Segments=24;
constexpr int32 Forms=int32(EForm::Count),Paints=int32(EPaint::Count);
using FBatchMesh=UInstancedStaticMeshComponent;
struct FBatch
{
    TWeakObjectPtr<FBatchMesh> Mesh;
    TArray<FPiece> Pieces;
    TArray<FTransform> Poses;
};
struct FDisplay
{
    ERole Role=ERole::Patrol;
    TWeakObjectPtr<USceneComponent> Pivot;
    TWeakObjectPtr<FBatchMesh> Warning;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Original;
    TArray<FBatch> Batches;
    TWeakObjectPtr<AEBMCharacter> Intended;
    FVector Aim=FVector::ZeroVector;
    FTransform Circle=FTransform::Identity;
    double Size=1.,Facing=0.,Wound=-100.,Start=-1.,Last=-1.,Released=-1.;
    int32 Previous=0;
    bool bLeft=false;
    double Delay() const {return Role==ERole::Warden?1.12:Role==ERole::Runner?.70:.91;}
    double Radius() const {return Role==ERole::Warden?123.:Role==ERole::Runner?69.:91.;}

    void Stop()
    {
        Start=Last=Released=-1.;
        Intended.Reset();
        if(auto* Ring=Warning.Get()) Ring->SetVisibility(false);
    }

    void Clear()
    {
        for(auto& B:Batches) if(auto* Mesh=B.Mesh.Get()) Mesh->DestroyComponent();
        Batches.Reset();
        if(auto* Ring=Warning.Get()) Ring->DestroyComponent();
        if(auto* Body=Pivot.Get()) Body->DestroyComponent();
        for(auto& Old:Original) if(auto* Mesh=Old.Get()) Mesh->SetVisibility(true,false);
        Original.Reset();
    }

    bool Create(AEBMNode& N)
    {
        UStaticMesh* FormsByIndex[]={
            LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),
            LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")),
            LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"))};
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        for(auto* Asset:FormsByIndex) if(!Asset) return false;
        if(!Base || !N.Shape || !N.GetRootComponent()) return false;
        auto* Body=NewObject<USceneComponent>(&N,NAME_None,RF_Transient);
        if(!Body) return false;
        Pivot=Body;
        N.AddInstanceComponent(Body);
        Body->SetMobility(EComponentMobility::Movable);
        Body->SetupAttachment(N.GetRootComponent());
        Body->SetAbsolute(false,true,true);
        Body->RegisterComponent();
        if(!Body->IsRegistered()) return false;
        Size=FMath::Clamp(N.Shape->Bounds.BoxExtent.Z/88.,.55,1.25);
        Facing=N.GetActorRotation().Yaw;
        Previous=N.HP;
        Body->SetWorldScale3D(FVector(Size));
        Body->SetWorldRotation(FRotator(0,Facing,0));
        UMaterialInstanceDynamic* Surface[Paints]{};
        for(int32 P=0;P<Paints;++P)
        {
            auto* Mat=UMaterialInstanceDynamic::Create(Base,&N);
            if(!Mat) return false;
            Mat->SetVectorParameterValue(TEXT("Color"),Pigment(EPaint(P),Role));
            Surface[P]=Mat;
        }
        auto Make=[&](int32 F,int32 P,bool Cue)->FBatchMesh*
        {
            auto* M=NewObject<FBatchMesh>(&N,NAME_None,RF_Transient);
            if(!M) return nullptr;
            N.AddInstanceComponent(M);
            M->SetupAttachment(Body);
            M->SetAbsolute(Cue,Cue,Cue);
            M->SetMobility(EComponentMobility::Movable);
            M->SetStaticMesh(FormsByIndex[F]);
            M->SetMaterial(0,Surface[P]);
            M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetGenerateOverlapEvents(false);
            M->SetCanEverAffectNavigation(false);
            M->SetCastShadow(!Cue && P==int32(EPaint::Shell));
            M->SetVisibility(!Cue,false);
            M->RegisterComponent();
            if(!M->IsRegistered()){M->DestroyComponent();return nullptr;}
            return M;
        };
        TArray<FPiece> Layout;
        Design(Layout,Role);
        for(int32 F=0;F<Forms;++F) for(int32 P=0;P<Paints;++P)
        {
            FBatch B;
            for(const auto& X:Layout) if(int32(X.Shape)==F && int32(X.Paint)==P) B.Pieces.Add(X);
            if(B.Pieces.IsEmpty()) continue;
            auto* M=Make(F,P,false);
            if(!M) return false;
            B.Mesh=M;
            B.Poses.Init(FTransform::Identity,B.Pieces.Num());
            M->AddInstances(B.Poses,false,false,false);
            Batches.Add(MoveTemp(B));
            if(M->GetInstanceCount()!=Batches.Last().Pieces.Num()) return false;
        }
        auto* Ring=Make(int32(EForm::Box),int32(EPaint::Signal),true);
        if(!Ring) return false;
        Warning=Ring;
        for(int32 I=0;I<Segments;++I)
        {
            const FRotator R(0,I*(360./Segments),0);
            Ring->AddInstance(FTransform(R,R.RotateVector(FVector(Radius(),0,0)),
                FVector(I%3==0?.105:.052,Radius()*.0021,.026)));
        }
        if(Ring->GetInstanceCount()!=Segments) return false;
        // Do not touch the shape's query/collision or any other authored art.
        TInlineComponentArray<UStaticMeshComponent*> All(&N);
        for(auto* Mesh:All)
            if(Mesh && Mesh->IsVisible() && (Mesh==N.Shape.Get() || Mesh->ComponentHasTag(TEXT("EBM_FREIGHT_PLACEHOLDER"))))
            {
                Original.Add(Mesh);
                Mesh->SetVisibility(false,false);
            }
        return true;
    }

    bool Prime(AEBMCharacter& H,AEBMNode& N,double Now)
    {
        auto* Ring=Warning.Get();
        if(!Ring || !H.GetCapsuleComponent()) return false;
        FHitResult Floor;
        FCollisionQueryParams Check(SCENE_QUERY_STAT(EBMGuardMark),false,&N);
        Check.AddIgnoredActor(&H);
        const FVector P=H.GetActorLocation(),Z=FVector::UpVector;
        const double HH=H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if(!N.GetWorld()->LineTraceSingleByProfile(Floor,P,P-Z*(HH+105.),TEXT("Pawn"),Check) ||
            Floor.bStartPenetrating || Floor.ImpactNormal.Z<.58) return false;
        const FVector Ground=Floor.ImpactPoint;
        Circle=FTransform(FRotationMatrix::MakeFromZ(Floor.ImpactNormal).ToQuat(),Ground+Floor.ImpactNormal*3.);
        Ring->SetWorldTransform(Circle);
        Ring->SetVisibility(true);
        Aim=Ground+Z*HH;
        Intended=&H;
        Start=Last=Now;
        Released=-1.;
        bLeft=!bLeft;
        return true;
    }

    bool Strike(AEBMCharacter& H,AEBMNode& N,double Now,int32& Damage)
    {
        if(!H.HasAuthority() || !N.HasAuthority() || H.Bands<=0 || N.bDepleted || N.HP<=0 ||
           H.GetWorld()!=N.GetWorld() || !H.Aggro.Contains(&N) || !N.WithinHome(H.GetActorLocation()) ||
           FVector::Dist(H.GetActorLocation(),N.GetActorLocation())>250. || !FMath::IsFinite(Now))
        {Stop();return false;}
        if(Intended.Get()!=&H || Start<0. || Now<Last || Now-Last>.30)
        {
            Stop();
            Prime(H,N,Now);
            return false;
        }
        Last=Now;
        if(Now<Start+Delay()) return false;
        // The existing native branch just repeated its sight/range checks.
        // Use the locked world spot, not the hero's new position as the mark.
        const FVector P=H.GetActorLocation();
        const bool Dodge=FVector::Dist2D(P,Aim)>Radius() || FMath::Abs(P.Z-Aim.Z)>60.;
        if(Dodge) {Damage=0;H.Notify(TEXT("Nice dodge!"));}
        Released=Now;
        Start=-1.;
        Intended.Reset();
        if(auto* Ring=Warning.Get()) Ring->SetVisibility(false);
        return true;
    }

    void Pose(AEBMNode& N,AEBMCharacter* H,double Now,double Dt);
};

void FDisplay::Pose(AEBMNode& N,AEBMCharacter* H,double Now,double Dt)
{
    auto* Body=Pivot.Get();
    if(!Body) return;
    if(N.bDepleted || N.HP<=0 || N.IsHidden()) {Stop();Previous=N.HP;return;}
    if(N.HP<Previous) Wound=Now;
    Previous=N.HP;
    const bool Alert=H && H->Bands>0 && H->Aggro.Contains(&N) && N.WithinHome(H->GetActorLocation());
    if(Start>=0. && (!Alert || H!=Intended.Get() || Now<Last || Now-Last>.30 ||
       FVector::Dist(N.GetActorLocation(),H->GetActorLocation())>250.)) Stop();
    const double Wind=Start<0.?0.:FMath::Clamp((Now-Start)/Delay(),0.,1.);
    const double Age=Released<0.?10.:Now-Released;
    const bool Locked=Start>=0. || (Age>=0. && Age<.32);
    const FVector Centre=N.GetActorLocation();
    const double T=Now+double(N.GetUniqueID()%89)*.09;
    const double Target=Locked?(Aim-Centre).Rotation().Yaw:
        Alert?(H->GetActorLocation()-Centre).Rotation().Yaw:N.GetActorRotation().Yaw+FMath::Sin(T*.85)*28.;
    const double Limit=FMath::Max(0.,Dt)*(Alert?352.:83.);
    Facing+=FMath::Clamp(FMath::UnwindDegrees(Target-Facing),-Limit,Limit);
    Body->SetWorldRotation(FRotator(0,Facing,0));
    const auto Ease=[](double V){V=FMath::Clamp(V,0.,1.);return V*V*(3.-2.*V);};
    const double Pull=Ease(Wind/.65)*(1.-Ease((Wind-.75)/.23));
    const double Hit=Start>=0.?Ease((Wind-.74)/.26):1.-Ease((Age-.045)/.22);
    const double Recoil=FMath::Sin(UE_DOUBLE_PI*FMath::Clamp((Age-.09)/.33,0.,1.));
    const double Flinch=FMath::Sin(UE_DOUBLE_PI*FMath::Clamp((Now-Wound)/.24,0.,1.));
    const double Rise=3.4*FMath::Sin(T*3.4)+3.*Hit-6.*Pull-5.*Flinch;
    const double Lean=-5.*Hit+9.*Pull+12.*Flinch+6.*Recoil;
    const double Rock=FMath::Sin(T*2.7)*(Role==ERole::Runner?5.8:2.1);
    FTransform J[Total];
    J[Hull]=FTransform(FRotator(Lean,0,Rock),FVector(Hit*8.-Pull*6.-Flinch*7.,0,Rise));
    J[Dome]=FTransform(FRotator(-Lean*.54,Alert?0.:19.*FMath::Sin(2.*T),-Rock*.6),
                       FVector(0,0,32.-4.*Pull))*J[Hull];
    J[Turret]=FTransform(FRotator(0,FMath::Fmod(T*180.+Wind*360.,360.),0),FVector(-4,0,29))*J[Dome];
    J[Lid]=FTransform(FVector(47.,0,14.-Wind*5.-Flinch*11.))*J[Dome];
    double Length[2]{};
    const FVector Spot=Body->GetComponentTransform().InverseTransformPosition(Aim);
    for(int32 I=0;I<2;++I)
    {
        const double S=I?1.:-1.;
        J[I?RightFan:LeftFan]=FTransform(FRotator(0,S*FMath::Fmod(T*530.+Wind*400.,360.),0),
                                          FVector(-11,S*46.,-11))*J[Hull];
        const FVector Shoulder=J[Hull].TransformPosition(FVector(15.,S*31.,-4.));
        const bool Extend=Role==ERole::Warden || ((I==0)==bLeft);
        const double Draw=Pull*(Extend?1.:.25);
        const FVector Rest=J[Hull].TransformPosition(FVector(36.-Draw*42.-Recoil*13.,
             S*(43.+Draw*12.),-19.+Draw*21.+3.*FMath::Sin(T*3.+I*UE_DOUBLE_PI)));
        const FVector End=Spot+FVector(-10.,S*(Role==ERole::Warden?21.:5.),-6.);
        const FVector Palm=FMath::Lerp(Rest,End,Extend?Hit:0.);
        const FVector Reach=Palm-Shoulder;
        Length[I]=FMath::Max(1.,Reach.Size());
        J[I?ForeR:ForeL]=FTransform(FRotationMatrix::MakeFromX(Reach.GetSafeNormal()).ToQuat(),Shoulder);
        J[I?PadR:PadL]=FTransform(FRotator(-12.+Hit*12.,S*9.*(1.-Hit),S*Draw*24.),Palm);
    }
    if(auto* Ring=Warning.Get();Ring && Start>=0.)
    {
        // Radius stays fixed. Only the thickness rises as the cuffs wind up.
        Ring->SetWorldScale3D(FVector(1.,1.,1.+3.*Ease(Wind)));
    }
    for(auto& B:Batches) if(auto* M=B.Mesh.Get())
    {
        for(int32 I=0;I<B.Pieces.Num();++I)
        {
            const auto& P=B.Pieces[I];
            FTransform Local=P.Local;
            if(P.Joint==ForeL || P.Joint==ForeR)
            {
                const double Span=Length[P.Joint==ForeL?0:1];
                Local.SetTranslation(Local.GetTranslation()*Span);
                // Span follows the cylinder's own long axis before rotating.
                Local.SetScale3D(Local.GetScale3D()*FVector(1.,1.,Span));
            }
            B.Poses[I]=Local*J[P.Joint];
        }
        M->BatchUpdateInstancesTransforms(0,B.Poses,false,true,true);
    }
}
}

UEBMCheckpoint::UEBMCheckpoint()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bRunOnAnyThread=false;
    PrimaryComponentTick.TickGroup=TG_PostPhysics;
}

bool UEBMCheckpoint::Install(AEBMNode& Node,const FString& Name)
{
    using namespace EBMGate;
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMCheckpointPatrol")) ||
       !Node.GetWorld() || Node.GetNetMode()!=NM_Standalone || !Node.HasAuthority() ||
       Node.Kind!=EEBMKind::Enemy || Node.ActorHasTag(TEXT("EBM_CALDERWICK_COMBAT")) ||
       Node.FindComponentByClass<UEBMCheckpoint>()) return false;
    ERole Role;
    if(Name==TEXT("Checkpoint Guard") || Name.EndsWith(TEXT(" Sentinel"))) Role=ERole::Patrol;
    else if(Name.EndsWith(TEXT(" Pursuer")) || Name==TEXT("Containment Runner")) Role=ERole::Runner;
    else if(Name==TEXT("Research Warden") || Name==TEXT("Containment Overseer")) Role=ERole::Warden;
    else return false;
    auto* Owner=NewObject<UEBMCheckpoint>(&Node,NAME_None,RF_Transient);
    if(!Owner) return false;
    Node.AddInstanceComponent(Owner);
    Owner->Art=MakeShared<FDisplay>();
    Owner->Art->Role=Role;
    if(!Owner->Art->Create(Node))
    {
        Owner->Art->Clear();
        Owner->Art.Reset();
        Owner->DestroyComponent();
        return false;
    }
    Owner->RegisterComponent();
    if(!Owner->IsRegistered())
    {
        Owner->Art->Clear();
        Owner->Art.Reset();
        Owner->DestroyComponent();
        return false;
    }
    Owner->Art->Pose(Node,nullptr,Node.GetWorld()->GetTimeSeconds(),0.);
    return true;
}

bool UEBMCheckpoint::Release(AEBMCharacter& H,AEBMNode& N,double Now,int32& Incoming)
{
    auto* C=N.FindComponentByClass<UEBMCheckpoint>();
    if(!C || !C->Art || !C->Art->Pivot.IsValid() || !C->Art->Warning.IsValid()) return true;
    C->SetComponentTickInterval(0.f);
    return C->Art->Strike(H,N,Now,Incoming);
}

void UEBMCheckpoint::TickComponent(float Delta,ELevelTick Kind,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta,Kind,Tick);
    auto* N=Cast<AEBMNode>(GetOwner());
    if(!Art || !IsValid(N) || !GetWorld()) return;
    if(!Art->Pivot.IsValid() || !Art->Warning.IsValid())
    {
        Art->Clear();
        Art.Reset();
        SetComponentTickEnabled(false);
        return;
    }
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* H=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    const double Range=H?FVector::DistSquared(H->GetActorLocation(),N->GetActorLocation()):1.e12;
    const bool Far=Range>4600.*4600.;
    const float Period=Far ? .40f : (Range>2000.*2000. ? .083f : 0.f);
    if(!FMath::IsNearlyEqual(Period,GetComponentTickInterval())) SetComponentTickInterval(Period);
    if(Far) {Art->Stop();return;}
    Art->Pose(*N,H,GetWorld()->GetTimeSeconds(),Delta);
}

void UEBMCheckpoint::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Art)
    {
        if((Reason==EEndPlayReason::RemovedFromWorld || Reason==EEndPlayReason::Destroyed) &&
           IsValid(GetOwner()) && !GetOwner()->IsActorBeingDestroyed())
            Art->Clear();
        Art.Reset();
    }
    Super::EndPlay(Reason);
}

