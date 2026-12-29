#if __has_include("../Meridian/EBMMeridianCar.h") && __has_include("../MeridianTaxi/EBMSkyTaxi.h")
#include "EBMCityBus.h"
#include "../Meridian/EBMMeridianCar.h"
#include "../MeridianTaxi/EBMSkyTaxi.h"
#include "../EBMWorld.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMCoach
{
TSharedPtr<FLine> FLine::Bind(AActor& Carrier,UStaticMeshComponent& Hull,UStaticMeshComponent& Door,
                   UStaticMesh* SwiftMesh,const TArray<FTransform>& Courts,
                   TSharedPtr<const TArray<FMeridianRoadNode>> Graph,const TArray<FSkyCabPort>& Stops)
{
    auto* Host=Carrier.GetOwner();
    if(!IsValid(Host) || !IsValid(SwiftMesh) || Host->GetNetMode()!=NM_Standalone || !Host->IsActorTickEnabled() ||
       !FParse::Param(FCommandLine::Get(),TEXT("EBMMeridianBus"))) return {};
    TSharedPtr<FLine> Bus=MakeShared<FLine>();
    if(!Bus->Route.Read(Host->GetActorTransform(),Courts,MoveTemp(Graph),Stops)) return {};
    const TCHAR* Names[]={TEXT("Moonbus"),TEXT("Glass"),TEXT("Gate"),TEXT("Wheel"),TEXT("Waymark")};
    UStaticMesh* Shapes[5]{};
    for(int32 I=0;I<5;++I)
    {
        const auto Path=FString::Printf(TEXT("/Game/Generated/CityBus/B01/SM_%s.SM_%s"),Names[I],Names[I]);
        Shapes[I]=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        if(!IsValid(Shapes[I]) || Shapes[I]->GetPathName()!=Path)
        {
            UE_LOG(LogTemp,Warning,TEXT("Meridian bus library missing %s. Air taxis unchanged."),Names[I]);
            return {};
        }
    }
    Bus->Vehicle=&Carrier;
    Bus->Root=&Hull;
    TArray<UInstancedStaticMeshComponent*> Layers;
    Host->GetComponents<UInstancedStaticMeshComponent>(Layers);
    for(auto* Layer:Layers) if(Layer && Layer->GetStaticMesh()==SwiftMesh) Bus->Flow.Add(Layer);
    auto* Signs=NewObject<UInstancedStaticMeshComponent>(&Carrier,NAME_None,RF_Transient);
    Carrier.AddInstanceComponent(Signs);
    Signs->SetupAttachment(Carrier.GetRootComponent());
    Signs->SetMobility(EComponentMobility::Movable);
    Signs->SetStaticMesh(Shapes[4]);
    Signs->SetCanEverAffectNavigation(false);
    Signs->SetGenerateOverlapEvents(false);
    Signs->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Signs->SetCastShadow(false);
    Signs->RegisterComponent();
    if(!Signs->IsRegistered()){Signs->DestroyComponent();return {};}
    for(const auto& Port:Stops)
        if(Signs->AddInstance(Port.Stand,true)==INDEX_NONE){Signs->DestroyComponent();return {};}
    auto Discard=[&]()
    {
        Signs->DestroyComponent();
        for(const auto& C:Bus->Trim) if(C.IsValid()) C->DestroyComponent();
        if(Bus->Cell.IsValid()) Bus->Cell->DestroyComponent();
    };
    for(int32 I=0;I<7;++I)
    {
        auto* P=NewObject<UStaticMeshComponent>(&Carrier,NAME_None,RF_Transient);
        Carrier.AddInstanceComponent(P);
        Bus->Trim.Add(P);
        P->SetupAttachment(I==2?&Door:&Hull);
        P->SetMobility(EComponentMobility::Movable);
        P->SetGenerateOverlapEvents(false);
        P->SetCanEverAffectNavigation(false);
        P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        P->SetVisibility(false);
        if(I==1) P->SetCastShadow(false);
        P->SetStaticMesh(Shapes[FMath::Min(I,3)]);
        if(I>=3)
        {
            P->SetRelativeLocation(FVector(I<5?163.:-163.,I%2?-102.:102.,-116.));
            Bus->Tyres.Add(P);
        }
        P->RegisterComponent();
        if(!P->IsRegistered() || P->GetStaticMesh()!=Shapes[FMath::Min(I,3)]){Discard();return {};}
    }
    // #137's vehicle probes can see the coach, without adding a rigid body,
    // floor, pawn blocker, hook target or passenger collision owner.
    auto* Box=NewObject<UBoxComponent>(&Carrier,NAME_None,RF_Transient);
    Carrier.AddInstanceComponent(Box);
    Bus->Cell=Box;
    Box->SetupAttachment(&Hull);
    Box->SetMobility(EComponentMobility::Movable);
    Box->InitBoxExtent(FVector(270,138,131));
    Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Box->SetCollisionObjectType(ECC_Vehicle);
    Box->SetCollisionResponseToAllChannels(ECR_Ignore);
    Box->SetCollisionResponseToChannel(ECC_Vehicle,ECR_Block);
    Box->SetCanEverAffectNavigation(false);
    Box->SetGenerateOverlapEvents(false);
    Box->RegisterComponent();
    if(!Box->IsRegistered()){Discard();return {};}
    return Bus;
}

void FLine::Show(bool Enabled)
{
    for(auto& P:Trim) if(P.IsValid()) P->SetVisibility(Enabled);
    if(Cell.IsValid()) Cell->SetCollisionEnabled(Enabled?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    if(!Enabled)
    {
        Arc=Checked=Rotation=Speed=0.;
        Route.Path.Reset();
    }
    WheelPose(0.);
}

void FLine::WheelPose(double Steer)
{
    for(int32 I=0;I<Tyres.Num();++I)
        if(auto* P=Tyres[I].Get())
            P->SetRelativeRotation(FRotator(-Rotation,I<2?Steer:-Steer,0.));
}

bool FLine::Gap(const FTransform& Pose) const
{
    const FVector A=Pose.GetUnitAxis(EAxis::X),B=Pose.GetUnitAxis(EAxis::Y);
    for(const auto& Ptr:Flow)
    {
        const auto* Layer=Ptr.Get();
        if(!Layer || !Layer->IsVisible()) continue;
        for(int32 I=0;I<Layer->GetInstanceCount();++I)
        {
            FTransform Other;
            if(!Layer->GetInstanceTransform(I,Other,true) || Other.ContainsNaN() ||
               Other.GetScale3D().GetAbsMax()<.01) continue;
            const FVector D=Other.GetLocation()-Pose.GetLocation();
            if(FMath::Abs(D.Z)>223. || D.SizeSquared2D()>830.*830.) continue;
            const FVector X=Other.GetUnitAxis(EAxis::X),Y=Other.GetUnitAxis(EAxis::Y);
            bool Apart=false;
            for(const FVector& Axis:{A,B,X,Y})
            {
                const double Reach=FMath::Abs(FVector::DotProduct(A,Axis))*291.+
                    FMath::Abs(FVector::DotProduct(B,Axis))*143.+
                    FMath::Abs(FVector::DotProduct(X,Axis))*241.+
                    FMath::Abs(FVector::DotProduct(Y,Axis))*112.;
                if(FMath::Abs(FVector::DotProduct(D,Axis))>Reach){Apart=true;break;}
            }
            if(!Apart) return false;
        }
    }
    return true;
}

bool FLine::Surface(AEBMCharacter& Hero,const FTransform& Pose) const
{
    auto* W=Hero.GetWorld();
    if(!W || !Vehicle.IsValid() || Pose.ContainsNaN()) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMBusGround),false,Vehicle.Get());
    Q.MobilityType=EQueryMobilityType::Static;
    Q.AddIgnoredActor(&Hero);
    // #104 has narrow raised kerbs, protected cycle tracks and lowered
    // paving across the hub entrances. It has no drivable planting beds.
    const FVector Points[]={{0,0,-151},{163,102,-151},{163,-102,-151},{-163,102,-151},{-163,-102,-151}};
    for(const auto& Point:Points)
    {
        const auto P=Pose.TransformPosition(Point);
        FHitResult Floor;
        if(!W->LineTraceSingleByChannel(Floor,P+FVector(0,0,31),P-FVector(0,0,18),ECC_Vehicle,Q) ||
           !Floor.IsValidBlockingHit() || !Floor.GetComponent() || Floor.ImpactNormal.Z<.98 ||
           Floor.GetComponent()->GetMobility()!=EComponentMobility::Static ||
           FMath::Abs(P.Z-Floor.ImpactPoint.Z)>10.) return false;
        const auto* A=Floor.GetActor();
        if(!A || A->IsHidden() || !A->ActorHasTag(TEXT("EBM_MERIDIAN_2526"))) return false;
        if(A->ActorHasTag(TEXT("EBM_MERIDIAN_ROAD"))) continue;
        if(!A->ActorHasTag(TEXT("EBM_MERIDIAN_PAVING")) && !A->ActorHasTag(TEXT("EBM_MERIDIAN_CYCLE"))) return false;
        bool Entrance=false;
        for(const auto& Site:Route.Sites)
        {
            const FVector Local=Site.InverseTransformPosition(P);
            if(Local.X>=-4690. && Local.X<=-3480. && FMath::Abs(Local.Y)<1120.)
                {Entrance=true;break;}
        }
        if(!Entrance) return false;
    }
    return true;
}

bool FLine::Clear(AEBMCharacter& Hero,const FTransform& A,const FTransform& B,bool OnlyStatic) const
{
    if(!Root.IsValid() || !Cell.IsValid() || !Vehicle.IsValid() || !Vehicle->GetOwner() ||
       !Vehicle->GetOwner()->GetActorTransform().Equals(Route.City,.001) || A.ContainsNaN() || B.ContainsNaN() ||
       Hero.GetWorld()!=Vehicle->GetWorld() || !Surface(Hero,B) || (!OnlyStatic && !Gap(B))) return false;
    const FQuat Half=FQuat::Slerp(A.GetRotation(),B.GetRotation(),.5);
    const double Angle=A.GetRotation().AngularDistance(B.GetRotation());
    const double Margin=2.+614.*FMath::Sin(Angle*.25);
    // An expanded mid-angle box encloses the rotation as well as the
    // translation. Verify both channels even when the bus is motionless.
    const auto Shape=FCollisionShape::MakeBox(FVector(273.+Margin,138.+Margin,132.));
    FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMBusSweep),false,Vehicle.Get());
    Query.AddIgnoredActor(&Hero);
    if(OnlyStatic) Query.MobilityType=EQueryMobilityType::Static;
    auto* W=Hero.GetWorld();
    for(const auto Channel:{ECC_Vehicle,ECC_Pawn})
    {
        if(W->OverlapBlockingTestByChannel(B.GetLocation(),Half,Channel,Shape,Query)) return false;
        if(!A.GetLocation().Equals(B.GetLocation(),.01) &&
           W->SweepTestByChannel(A.GetLocation(),B.GetLocation(),Half,Channel,Shape,Query)) return false;
    }
    return true;
}

bool FLine::Dock(AEBMCharacter& Hero,const FTransform& Stand) const
{
    return Clear(Hero,Stand,Stand,false);
}

bool FLine::Plan(AEBMCharacter& Hero,int32 From,int32 To)
{
    Arc=Checked=Rotation=Speed=0.;
    for(const auto& P:Trim) if(!P.IsValid() || !P->IsRegistered() || !P->GetStaticMesh()) return false;
    return Trim.Num()==7 && Route.Plan(From,To) && Dock(Hero,Route.Stands[From]) && Dock(Hero,Route.Stands[To]);
}

EStep FLine::Drive(AEBMCharacter& Hero,double Dt,bool Skip)
{
    for(const auto& C:Trim) if(!C.IsValid() || !C->IsRegistered()) return EStep::Waiting;
    const double End=Route.Length();
    if(!Root.IsValid() || !Vehicle.IsValid() || !Cell.IsValid() ||
       Hero.GetAttachParentActor()!=Vehicle.Get() || !FMath::IsFinite(Dt) ||
       End<=0. || Arc>End || Checked>End) return EStep::Waiting;
    double Cap=0.;
    FTransform A=Route.At(Arc,Cap);
    if(!A.Equals(Root->GetComponentTransform(),.05)) return EStep::Waiting;
    if(Skip)
    {
        // Keep the passenger on the last safe pose. Bound the amount of
        // static route work in any one tick. No visits to intervening cells,
        // no moving through cars and no partial skip if a bridge is missing.
        Checked=FMath::Max(Arc,Checked);
        A=Route.At(Checked,Cap);
        for(int32 K=0;K<26 && Checked<End;++K)
        {
            const double Next=FMath::Min(End,Checked+(Cap<380.?36.:87.));
            const FTransform B=Route.At(Next,Cap);
            if(!Clear(Hero,A,B,true)) return EStep::Waiting;
            Checked=Next;
            A=B;
        }
        if(Checked<End) return EStep::Progress;
        if(!Dock(Hero,Route.Arrival)) return EStep::Waiting;
        Root->SetWorldTransform(Route.Arrival,false,nullptr,ETeleportType::TeleportPhysics);
        Speed=0.;
        Arc=End;
        WheelPose(0.);
        return EStep::Arrived;
    }

    // Anticipate moving cars along the curve. A stopped queue can creep
    // forward again without waiting on the gate at the destination.
    double Traffic=1200.;
    const double Sight=FMath::Min(End-Arc,Speed*Speed/580.+365.);
    for(double Look=105.;Look<Sight;Look+=192.)
    {
        double Unused=0.;
        if(!Gap(Route.At(Arc+Look,Unused)))
        {
            Traffic=FMath::Sqrt(FMath::Max(0.,580.*(Look-96.)));
            break;
        }
    }
    double Left=FMath::Clamp(Dt,0.,.12);
    while(Left>0. && Arc<End)
    {
        const double T=FMath::Min(.025,Left);
        Left-=T;
        Speed+=FMath::Clamp(FMath::Min(Traffic,Cap)-Speed,-340.*T,176.*T);
        const double Next=FMath::Min(End,Arc+FMath::Max(.001,Speed*T));
        const FTransform B=Route.At(Next,Cap);
        if(!Clear(Hero,A,B,false))
        {
            Speed=0.;
            WheelPose(0.);
            return EStep::Waiting;
        }
        const double Angle=FRotator::NormalizeAxis(B.Rotator().Yaw-A.Rotator().Yaw);
        const double Deflection=FMath::RadiansToDegrees(FMath::Atan(
            163.*FMath::DegreesToRadians(Angle)/FMath::Max(.001,Next-Arc)));
        Rotation=FMath::Fmod(Rotation+FMath::RadiansToDegrees((Next-Arc)/35.),360.);
        Root->SetWorldTransform(B);
        WheelPose(Next>=End?0.:FMath::Clamp(Deflection,-44.,44.));
        A=B;
        Arc=Next;
    }
    if(Arc<End) return EStep::Progress;
    Speed=0.;
    return EStep::Arrived;
}
}
#endif

