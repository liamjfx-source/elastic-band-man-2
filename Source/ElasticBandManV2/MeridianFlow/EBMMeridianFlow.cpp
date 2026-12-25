#include "EBMMeridianFlow.h"
#include "../Meridian/EBMMeridianCity.h"
#include "../Environment/EBMDayNightCycle.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"

namespace EBMFlowVisual
{
enum ELayer : int32 { Body,Wheel,White,Tail,Stop,Port,Starboard,Thrust,Total };
const FLinearColor Hues[]={
    {.60f,.88f,1.f},{.61f,.008f,.038f},{4.f,.045f,.022f},
    {1.f,.025f,.17f},{.05f,1.f,.32f},{.06f,.66f,1.f}
};

static bool Ready(AEBMMeridianCity* City)
{
    return IsValid(City) && City->bSiteReleased && City->GetNetMode()==NM_Standalone &&
        City->IsActorTickEnabled() && City->GetActorScale3D().Equals(FVector::OneVector,.0001) &&
        FMath::Abs(City->GetActorRotation().Pitch)<.01 && FMath::Abs(City->GetActorRotation().Roll)<.01;
}
}

UEBMMeridianFlow::UEBMMeridianFlow()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

void UEBMMeridianFlow::Open(AEBMMeridianCity& Host,UInstancedStaticMeshComponent* Sky,
                            const TArray<FMeridianStop>& Stops,const TArray<FMeridianRoadNode>& Network)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMMeridianFlow")) ||
       !EBMFlowVisual::Ready(&Host) || Host.FindComponentByClass<UEBMMeridianFlow>() ||
       !IsValid(Sky) || !Sky->IsRegistered() || Sky->GetOwner()!=&Host ||
       !FMath::IsFinite(Host.AirTrafficScale) || Host.AirTrafficScale<=0.f) return;
    if(!MatchSurvey(Host.GetActorTransform(),Stops,Network))
    {
        UE_LOG(LogTemp,Warning,TEXT("Meridian street traffic withheld. Streets or courts changed."));
        return;
    }
    auto* C=NewObject<UEBMMeridianFlow>(&Host,NAME_None,RF_Transient);
    Host.AddInstanceComponent(C);
    if(!C->Build(Host,Sky))
    {
        for(auto& Layer:C->Layers) if(IsValid(Layer.Get())) Layer->DestroyComponent();
        C->DestroyComponent();
        UE_LOG(LogTemp,Warning,TEXT("Meridian street traffic withheld. Check fleet, courts and N01 material."));
        return;
    }
    C->RegisterComponent();
    C->AddTickPrerequisiteActor(&Host);
}

bool UEBMMeridianFlow::Build(AEBMMeridianCity& Host,UInstancedStaticMeshComponent* Sky)
{
    using namespace EBMFlowVisual;
    auto* Tube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Glass=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Generated/MeridianNight/N01/M_NightGlass.M_NightGlass"),nullptr,LOAD_NoWarn);
    if(!Tube || !Glass || !Host.SwiftMesh || !Host.RotorMesh ||
       !Host.ShuttleMesh || Sky->GetStaticMesh()!=Host.ShuttleMesh.Get())
        return false;
    bReduced=Host.AirTrafficScale<.6f;
#if PLATFORM_ANDROID || PLATFORM_IOS
    bReduced=true;
#endif
    const double Density=FMath::Min(double(Host.AirTrafficScale),bReduced?.42:1.);
    if(!MakeLanes(Density)) return false;
    Limit=bReduced?10:32;
    Aircraft=Sky;
    SetComponentTickInterval(bReduced?1.f/20.f:0.f);
    Parts.SetNum(Total);
    for(int32 I=0;I<Total;++I)
    {
        auto* Mesh=NewObject<UInstancedStaticMeshComponent>(&Host,NAME_None,RF_Transient);
        Host.AddInstanceComponent(Mesh);
        Layers.Add(Mesh);
        Mesh->SetupAttachment(Host.GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(!bReduced && I==Body);
        Mesh->SetStaticMesh(I==Body?Host.SwiftMesh.Get():(I==Wheel?Host.RotorMesh.Get():Tube));
        if(I>=White)
        {
            auto* Mid=Mesh->CreateDynamicMaterialInstance(0,Glass);
            if(!Mid) return false;
            Colours.Add(Mid);
        }
        Mesh->RegisterComponent();
        if(!Mesh->IsRegistered()) return false;
    }
    return true;
}

void UEBMMeridianFlow::Shade(double Now)
{
    if(Now<NextTint) return;
    NextTint=Now+.35;
    if(!Clock.IsValid() && Now>=SeekClock)
    {
        SeekClock=Now+4.;
        for(TActorIterator<AEBMDayNightCycle> It(GetWorld());It;++It)
            if(It->IsActorTickEnabled()){Clock=*It;break;}
    }
    if(Clock.IsValid() && !Clock->IsActorTickEnabled()) Clock.Reset();
    const double Hour=Clock.IsValid()?Clock->GetHour():12.;
    const double Twilight=FMath::Clamp((FMath::Abs(Hour-12.)-4.7)/2.75,0.,1.);
    const float Gain=float(.48+2.38*Twilight*Twilight*(3.-2.*Twilight));
    for(int32 I=0;I<Colours.Num();++I)
        Colours[I]->SetVectorParameterValue(TEXT("Tint"),EBMFlowVisual::Hues[I]*Gain);
}

void UEBMMeridianFlow::Lights(const FTransform& Car,bool bAir,bool bBrake)
{
    using namespace EBMFlowVisual;
    auto Stripe=[&](int32 Group,FVector P,FVector Q,double Radius)
    {
        const FVector D=Q-P;
        const FVector Scale(Radius*.02,Radius*.02,D.Size()*.01);
        Parts[Group].Add(FTransform(FRotationMatrix::MakeFromZ(D).ToQuat(),(P+Q)*.5,Scale)*Car);
    };
    // The same nose and tail sweeps in #104 fleet.py, just proud of the
    // fairing. Port is -Y. The four duct rims belong to the airframe only.
    for(const double S:{-1.,1.})
    {
        Stripe(White,{217.,S*56.,-6.},{224.,S*29.,-8.},bAir?5.:3.8);
        Stripe(bBrake?Stop:Tail,{-224.,S*50.,4.},{-226.,S*11.,3.},bAir?5.2:4.);
        if(bAir)
        {
            Stripe(S<0?Port:Starboard,{-155.,S*87.,20.},{-214.,S*92.,43.},5.);
            for(const double X:{-145.,145.})
                Stripe(Thrust,{X,S*106.,-39.},{X,S*106.,-43.},23.);
        }
        else if(!bReduced)
            Stripe(Thrust,{-81.,S*95.,-45.},{73.,S*95.,-45.},1.6);
    }
}

void UEBMMeridianFlow::Paint(const FVector& Eye)
{
    using namespace EBMFlowVisual;
    for(auto& Array:Parts) Array.Reset();
    TArray<int32,TInlineAllocator<48>> Near;
    const double Range=bReduced?12600.:21400.;
    for(int32 I=0;I<Cars.Num();++I)
        if(Cars[I].bGround && FVector::DistSquared(Cars[I].Pose.GetLocation(),Eye)<Range*Range)
            Near.Add(I);
    Near.Sort([&](int32 A,int32 B){
        return FVector::DistSquared(Cars[A].Pose.GetLocation(),Eye) <
               FVector::DistSquared(Cars[B].Pose.GetLocation(),Eye);
    });
    const int32 Count=FMath::Min(Limit,Near.Num());
    for(int32 I=0;I<Count;++I)
    {
        const auto& Car=Cars[Near[I]];
        Parts[Body].Add(Car.Pose);
        const FLane& Lane=Lanes[Car.Path];
        const auto Ahead=Lane.Sample(FMath::Fmod(Car.Arc+294.,Lane.Run.Last()));
        const double Turn=FMath::Clamp(FRotator::NormalizeAxis(Ahead.Rotator().Yaw-Car.Pose.Rotator().Yaw),-26.,26.);
        for(const double X:{145.,-145.})
        for(const double Y:{94.,-94.})
        {
            const auto Q=FRotator(0.,X>0.?Turn:0.,0.).Quaternion()*FQuat(FVector::RightVector,Car.Spin);
            Parts[Wheel].Add(FTransform(Q,FVector(X,Y,-49.))*Car.Pose);
        }
        Lights(Car.Pose,false,Car.bBrake);
    }
    if(auto* Sky=Aircraft.Get(); Sky && Sky->IsVisible() && Sky->IsRegistered())
    {
        const double SkyRange=bReduced?30300.:60500.;
        for(int32 I=0;I<Sky->GetInstanceCount();++I)
        {
            FTransform Pose;
            if(Sky->GetInstanceTransform(I,Pose,false) &&
               FVector::DistSquared(Pose.GetLocation(),Eye)<SkyRange*SkyRange)
                Lights(Pose,true,false);
        }
    }
    // Reuse the largest visible batch and park spare slots at zero scale.
    // One render-state notification per layer, independent of car count.
    for(int32 I=0;I<Total;++I)
    {
        auto* Mesh=Layers[I].Get();
        auto& Array=Parts[I];
        Mesh->SetVisibility(!Array.IsEmpty());
        if(Array.IsEmpty()) continue;
        const int32 Previous=Mesh->GetInstanceCount();
        if(Previous<Array.Num())
        {
            TArray<FTransform> Extra;
            Extra.Append(Array.GetData()+Previous,Array.Num()-Previous);
            Mesh->AddInstances(Extra,false,false,false);
        }
        while(Array.Num()<Previous)
            Array.Emplace(FQuat::Identity,Eye,FVector::ZeroVector);
        Mesh->BatchUpdateInstancesTransforms(0,Array,false,true,true);
    }
}

void UEBMMeridianFlow::Hide()
{
    for(auto& Layer:Layers)
        if(IsValid(Layer.Get()) && Layer->IsVisible()) Layer->SetVisibility(false);
}

void UEBMMeridianFlow::TickComponent(float Dt,ELevelTick Kind,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Kind,Tick);
    auto* Host=Cast<AEBMMeridianCity>(GetOwner());
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!EBMFlowVisual::Ready(Host) || !FMath::IsFinite(Host->AirTrafficScale) || Host->AirTrafficScale<=0.f || !PC || !PC->IsLocalController() ||
       !FMath::IsFinite(Dt) || Dt<0.f) {Hide();return;}
    FVector WorldEye;
    FRotator View;
    PC->GetPlayerViewPoint(WorldEye,View);
    const FVector Eye=Host->GetActorTransform().InverseTransformPosition(WorldEye);
    if(Eye.ContainsNaN() || Eye.X< -63000. || Eye.X>327000. || FMath::Abs(Eye.Y)>170000. ||
       FMath::Abs(Eye.Z)>104000.) {Hide();return;}
    if(FMath::Abs(Eye.Z)>30000.)
    {
        // No street layers are visible from high flight. Leave the road
        // simulation asleep until descent and still follow real aircraft.
        for(auto& Car:Cars) {Car.bGround=false;Car.ProbeIn=0.;}
        Shade(GetWorld()->GetTimeSeconds());
        Paint(Eye);
        return;
    }
    Shade(GetWorld()->GetTimeSeconds());
    double Remain=FMath::Min(double(Dt),.20);
    while(Remain>0.)
    {
        const double Piece=FMath::Min(.05,Remain);
        Step(Piece,Eye);
        Remain-=Piece;
    }
    Paint(Eye);
}

void UEBMMeridianFlow::EndPlay(const EEndPlayReason::Type Reason)
{
    Hide();
    Aircraft.Reset();
    Clock.Reset();
    Layers.Reset();
    Colours.Reset();
    Super::EndPlay(Reason);
}
