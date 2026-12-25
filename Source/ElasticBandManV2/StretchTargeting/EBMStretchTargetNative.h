#pragma once
#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "EBMStretchTargetRules.h"

// The controller owns one selection. Both the HUD and the movement owner
// consume its swept arc in world centimetres.
namespace EBMStretchNative
{
using namespace EBMStretchTarget;
inline Point ToPoint(const FVector& V) { return {V.X,V.Y,V.Z}; }
inline FVector ToVector(Point P) { return FVector(P.x,P.y,P.z); }
struct FPreview
{
    Result State=Result::NoTarget;
    Arc Path{};
    FVector LandingSurface=FVector::ZeroVector;
    FVector Normal=FVector::UpVector;
    TWeakObjectPtr<UPrimitiveComponent> Surface;
    double HalfHeight=0;
    bool bHasSurface=false;
    int32 Elasticity=1;
    double Charge=0;
    bool Ready() const { return State==Result::Ready && Path.Valid(); }
};


// Lock is supplied only on release. Re-probe the displayed ground contact in
// world space, so camera lag or a newly visible lower roof cannot retarget it.
inline FPreview Build(ACharacter& Hero,APlayerController& PC,FVector2D Screen,
                      int32 Skill,double Charge,const FPreview* Lock=nullptr)
{
    FPreview Out; Out.Elasticity=Level(Skill); Out.Charge=Unit(Charge);
    UWorld* World=Hero.GetWorld();
    const auto* Capsule=Hero.GetCapsuleComponent();
    const auto* Movement=Hero.GetCharacterMovement();
    if(!World||PC.GetWorld()!=World||!Capsule||!Movement||!Movement->IsMovingOnGround()) return Out;
    FVector RayStart,RayEnd;
    if(Lock)
    {
        if(!Lock->Ready()||!Lock->Surface.IsValid()) return Out;
        RayStart=Lock->LandingSurface+FVector(0,0,6);
        RayEnd=Lock->LandingSurface-FVector(0,0,6);
    }
    else
    {
        FVector Direction;
        if(!Finite(Screen.X)||!Finite(Screen.Y)||
           !PC.DeprojectScreenPositionToWorld(Screen.X,Screen.Y,RayStart,Direction)) return Out;
        RayEnd=RayStart+Direction*100000.0;
    }
    FCollisionQueryParams Params(SCENE_QUERY_STAT(EBMStretchTarget),false,&Hero);
    FHitResult Target;
    if(!World->LineTraceSingleByChannel(Target,RayStart,RayEnd,ECC_Visibility,Params)||
       !Target.IsValidBlockingHit()||!Target.GetComponent()) return Out;
    if(Lock&&(Target.GetComponent()!=Lock->Surface.Get()||
              !Target.ImpactPoint.Equals(Lock->LandingSurface,0.5))) return Out;
    Out.bHasSurface=true;
    Out.Surface=Target.GetComponent();
    Out.LandingSurface=Lock?Lock->LandingSurface:Target.ImpactPoint;
    Out.Normal=Target.ImpactNormal.GetSafeNormal();
    if(!Movement->IsWalkable(Target)||Out.Normal.Z<=0.1||Cast<APawn>(Target.GetActor())||
       Target.GetComponent()->IsSimulatingPhysics())
    {
        Out.State=Result::Blocked;
        return Out;
    }

    const double Radius=Capsule->GetScaledCapsuleRadius(),Half=Capsule->GetScaledCapsuleHalfHeight();
    if(!Finite(Radius)||!Finite(Half)||Radius<=0||Half<Radius) return Out;
    Out.HalfHeight=Half;
    const FVector Start=Capsule->GetComponentLocation();
    // On a slope the underside of a capsule touches uphill of its axis.
    // Account for this vertically. Never displace the marker in XY.
    const double Extra=Radius*(1.0/Out.Normal.Z-1.0);
    const FVector End=Out.LandingSurface+FVector(0,0,Half+Extra+2.0);
    const auto Channel=Capsule->GetCollisionObjectType();
    const FCollisionResponseParams Responses(Capsule->GetCollisionResponseToChannels());
    const FCollisionShape Shape=FCollisionShape::MakeCapsule(Radius,Half);
    const auto Sweep=[&](const FVector& A,const FVector& B,FHitResult& Hit){
        return World->SweepSingleByChannel(Hit,A,B,FQuat::Identity,Channel,Shape,Params,Responses);
    };
    const auto ClearLanding=[&](){
        if(World->OverlapBlockingTestByChannel(End,FQuat::Identity,Channel,Shape,Params,Responses)) return false;
        FHitResult Floor;
        if(!Sweep(End,End-FVector(0,0,14.0),Floor)||!Movement->IsWalkable(Floor)||
           Floor.GetComponent()!=Out.Surface.Get()) return false;
        // A visible roof edge or decoration is not sufficient support. Require
        // a walkable footprint under the capsule, including both sides.
        const double R=Radius*.65;
        const FVector Offsets[]={FVector::ZeroVector,FVector(R,0,0),FVector(-R,0,0),
                                 FVector(0,R,0),FVector(0,-R,0)};
        for(const FVector& Offset:Offsets)
        {
            const double Slope=FVector::DotProduct(Out.Normal,Offset)/Out.Normal.Z;
            const FVector Foot=Out.LandingSurface+Offset-FVector(0,0,Slope);
            FHitResult Support;
            if(!World->LineTraceSingleByChannel(Support,Foot+FVector(0,0,22),Foot-FVector(0,0,22),
                                                Channel,Params,Responses)||!Movement->IsWalkable(Support)||
               FMath::Abs(Support.ImpactPoint.Z-Foot.Z)>10.0) return false;
        }
        return true;
    };
    bool bFloorChecked=false,bFloorClear=false;
    const auto ClearArc=[&](const Arc& Candidate){
        if(!bFloorChecked){bFloorChecked=true;bFloorClear=ClearLanding();}
        if(!bFloorClear) return false;
        FVector Previous=Start;
        for(int32 I=1;I<=Candidate.segments;++I)
        {
            const FVector Next=ToVector(Candidate.At(Candidate.seconds*I/Candidate.segments));
            FHitResult Hit;
            if(Sweep(Previous,Next,Hit)) return false;
            Previous=Next;
        }
        return true;
    };
    if(Lock)
    {
        // Preserve the shown clearance and endpoint if the pawn took a
        // walking step since the HUD draw. Never search for a different arc.
        Out.State=Range(ToPoint(Start),ToPoint(End),Out.Elasticity,Out.Charge);
        if(Out.State!=Result::Ready) return Out;
        const double Clearance=Lock->Path.apex-FMath::Max(Lock->Path.start.z,Lock->Path.end.z);
        const Arc Pinned=MakeArc(ToPoint(Start),Lock->Path.end,Lock->Path.gravity,Clearance);
        if(!Pinned.Valid()||!End.Equals(ToVector(Lock->Path.end),0.5)||
           FMath::Abs(Lock->Path.gravity+Movement->GetGravityZ())>0.01||
           !ClearArc(Pinned))
        {
            Out.State=Result::Blocked;
            return Out;
        }
        Out.Path=Pinned;
        return Out;
    }
    const auto Planned=Choose(ToPoint(Start),ToPoint(End),Out.Elasticity,Out.Charge,
                               -Movement->GetGravityZ(),ClearArc);
    Out.State=Planned.result; Out.Path=Planned.arc;
    return Out;
}

inline FLinearColor Yellow(){return FLinearColor(1.f,.84f,.012f,1.f);}
inline FLinearColor Colour(Result R)
{
    if(R==Result::Ready) return Yellow();
    if(R==Result::Charging) return FLinearColor(1.f,.46f,.03f);
    return FLinearColor(1.f,.12f,.08f);
}
inline const TCHAR* Label(Result R)
{
    switch(R){
    case Result::Ready:return TEXT("Release to land here");
    case Result::Charging:return TEXT("Hold a little longer");
    case Result::OutOfRange:return TEXT("Beyond your Elasticity");
    case Result::Blocked:return TEXT("Landing blocked");
    case Result::TooClose:return TEXT("Aim a little further");
    default:return TEXT("Aim at the ground or a roof");
    }
}

// Draw in the gameplay HUD, including packaged builds. The dashed line follows
// the feet. The target is the ground point directly beneath the final capsule.
inline void Draw(AHUD& HUD,APlayerController& PC,const FPreview& P,bool bInFlight=false)
{
    int32 W=0,H=0; PC.GetViewportSize(W,H);
    if(W<=0||H<=0) return;
    const FLinearColor Status=Colour(P.State);
    const FLinearColor Edge(.013f,.019f,.036f,.91f);
    const bool bPossible=P.Ready()||P.State==Result::Charging;
    const auto Line=[&](const FVector& A,const FVector& B,float Width,const FLinearColor& Ink){
        FVector2D SA,SB;
        if(!PC.ProjectWorldLocationToScreen(A,SA,true)||
           !PC.ProjectWorldLocationToScreen(B,SB,true)) return;
        HUD.DrawLine(SA.X,SA.Y,SB.X,SB.Y,Edge,Width+2.5f);
        HUD.DrawLine(SA.X,SA.Y,SB.X,SB.Y,Ink,Width);
    };
    if(!bInFlight&&P.Path.Valid())
    {
        constexpr int32 Dashes=36;
        const FVector FootOffset(0,0,P.HalfHeight);
        for(int32 I=0;I<Dashes;++I)
        {
            const double A=P.Path.seconds*I/Dashes;
            const double B=P.Path.seconds*(I+(I==Dashes-1?1.0:0.67))/Dashes;
            Line(ToVector(P.Path.At(A))-FootOffset,ToVector(P.Path.At(B))-FootOffset,
                 bPossible?3.5f:2.f,bPossible?Yellow():Status);
        }
    }
    if(P.bHasSurface)
    {
        const FVector Centre=P.LandingSurface+P.Normal*2.0;
        FVector U,V; P.Normal.FindBestAxisVectors(U,V);
        for(double Radius:{42.0,56.0})
        {
            constexpr int32 Sides=32;
            const auto Spot=[&](int32 Index){
                const double A=2.0*PI*Index/Sides;
                return Centre+(U*FMath::Cos(A)+V*FMath::Sin(A))*Radius;
            };
            for(int32 I=0;I<Sides;++I)
                if(P.Ready()||I%2==0) Line(Spot(I),Spot(I+1),2.5f,Status);
        }
        // A cross on invalid ground and a downward chevron on a valid mark
        // keep the two states distinguishable without relying on colour.
        if(!bPossible)
        {
            Line(Centre-(U+V)*20,Centre+(U+V)*20,3,Status);
            Line(Centre-(U-V)*20,Centre+(U-V)*20,3,Status);
        }
        else
        {
            FVector2D S;
            if(PC.ProjectWorldLocationToScreen(Centre,S,true))
            {
                for(float Dx:{-8.f,8.f})
                {
                    HUD.DrawLine(S.X+Dx,S.Y-12,S.X,S.Y-3,Edge,6);
                    HUD.DrawLine(S.X+Dx,S.Y-12,S.X,S.Y-3,Status,3);
                }
            }
        }
    }
    if(bInFlight) return;
    const auto R=MaxReach(P.Elasticity);
    const float Width=FMath::Min(322.f,FMath::Max(1.f,W-16.f));
    const float X=(W-Width)*.5f,Y=FMath::Max(8.f,H-174.f);
    UFont* Font=GEngine?GEngine->GetSmallFont():nullptr;
    HUD.DrawRect(Edge,X,Y,Width,86);
    HUD.DrawText(Label(P.State),Status,X+10,Y+6,Font,1.12f);
    if(P.Path.Valid())
    {
        const FString RangeText=FString::Printf(TEXT("%.1f m away    %+.1f m height"),
            Horizontal(P.Path.start,P.Path.end)/100.0,(P.Path.end.z-P.Path.start.z)/100.0);
        HUD.DrawText(RangeText,FLinearColor::White,X+10,Y+25,Font,.93f);
    }
    HUD.DrawText(FString::Printf(TEXT("Elasticity %d     %.0f%%     Range %.1f m    Rise %.1f m"),
        P.Elasticity,P.Charge*100.0,R.horizontal*Power(P.Charge)/100.0,
        R.vertical*Power(P.Charge)/100.0),FLinearColor::White,X+10,Y+46,Font,.9f);
    const float Bar=FMath::Max(1.f,Width-20);
    HUD.DrawRect(FLinearColor(.11f,.15f,.21f),X+10,Y+67,Bar,7);
    HUD.DrawRect(Yellow(),X+10,Y+67,Bar*P.Charge,7);
    if(P.Path.Valid()&&bPossible)
    {
        const double Required=ChargeNeeded(ReachCost(P.Path.start,P.Path.end,P.Elasticity));
        HUD.DrawRect(FLinearColor::White,X+9+Required*Bar,Y+64,2,13);
    }
}

struct FRelease
{
    Release Action=Release::None;
    FPreview Plan{};
};

class FPointerDriver
{
    Pointer Gesture;
    FPreview Current;
    double RefreshIn=0;
    FVector2D LastScreen=FVector2D::ZeroVector;
    FVector LastEye=FVector::ZeroVector,LastStart=FVector::ZeroVector;
    FRotator LastView=FRotator::ZeroRotator;
public:
    Phase State() const { return Gesture.State(); }
    double Charge() const { return Gesture.Charge(); }
    const FPreview& Preview() const { return Current; }
    void Begin(FVector2D Mouse,bool Allowed,bool bDedicated=false)
    {
        if(bDedicated) Gesture.PressAim(Allowed);
        else Gesture.Press(Mouse.X,Mouse.Y,Allowed);
        RefreshIn=0; Current={};
    }
    Phase Update(ACharacter& Hero,APlayerController& PC,FVector2D Mouse,double Dt,int32 Skill,bool Allowed)
    {
        const auto Now=Gesture.Tick(Mouse.X,Mouse.Y,Dt,Allowed);
        if(Now!=Phase::Charging){Current={};return Now;}
        FVector Eye; FRotator View; PC.GetPlayerViewPoint(Eye,View);
        const FVector Start=Hero.GetActorLocation();
        RefreshIn-=FMath::Max(0.0,Dt);
        // Do not spend a tenth of a second showing a stale mark after a
        // pointer/camera change or when charge crosses the reach threshold.
        const bool bThreshold=Current.State==Result::Charging&&Current.Path.Valid()&&
            Range(Current.Path.start,Current.Path.end,Skill,Charge())==Result::Ready;
        if(RefreshIn<=0||bThreshold||Skill!=Current.Elasticity||
           !Mouse.Equals(LastScreen,.25)||!Eye.Equals(LastEye,.5)||
           !View.Equals(LastView,.01)||!Start.Equals(LastStart,.5))
        {
            Current=Build(Hero,PC,Mouse,Skill,Charge());
            LastScreen=Mouse; LastEye=Eye; LastView=View; LastStart=Start; RefreshIn=.10;
        }
        Current.Charge=Charge();
        return Now;
    }
    FRelease Finish(ACharacter& Hero,APlayerController& PC,FVector2D Mouse,int32 Skill,bool Allowed)
    {
        Gesture.Tick(Mouse.X,Mouse.Y,0,Allowed);
        FPreview Fresh=Current;
        if(Allowed&&Gesture.State()==Phase::Charging&&Current.Ready())
            Fresh=Build(Hero,PC,Mouse,Skill,Charge(),&Current);
        const auto Action=Gesture.Finish(Allowed,Fresh.Ready());
        Current={};RefreshIn=0;
        return {Action,Fresh};
    }
    void Cancel(){Gesture.Tick(0,0,0,false);Current={};RefreshIn=0;}
    void Reset(){Gesture.Reset();Current={};RefreshIn=0;}
};
}

