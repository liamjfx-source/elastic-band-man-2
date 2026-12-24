#pragma once
#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "EBMStretchTargetRules.h"

// Opt-in integration into the existing native controller and flight owner.
// No new input mappings, actor ticks, map edits, or second flight system.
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
    bool bHasSurface=false;
    int32 Elasticity=1;
    double Charge=0;
    bool Ready() const { return State==Result::Ready && Path.Valid(); }
};

inline FPreview Build(ACharacter& Hero,APlayerController& PC,FVector2D Screen,int32 Skill,double Charge)
{
    FPreview Out; Out.Elasticity=Level(Skill); Out.Charge=Unit(Charge);
    UWorld* World=Hero.GetWorld();
    const auto* Capsule=Hero.GetCapsuleComponent();
    const auto* Movement=Hero.GetCharacterMovement();
    if(!World||PC.GetWorld()!=World||!Capsule||!Movement||!Movement->IsMovingOnGround()) return Out;
    FVector RayStart,RayDirection;
    if(!Finite(Screen.X)||!Finite(Screen.Y)||
       !PC.DeprojectScreenPositionToWorld(Screen.X,Screen.Y,RayStart,RayDirection)) return Out;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(EBMStretchTarget),false,&Hero);
    FHitResult Target;
    if(!World->LineTraceSingleByChannel(Target,RayStart,RayStart+RayDirection*100000.0,
                                        ECC_Visibility,Params)||!Target.IsValidBlockingHit()) return Out;
    Out.bHasSurface=true; Out.LandingSurface=Target.ImpactPoint;
    if(!Movement->IsWalkable(Target)) { Out.State=Result::Blocked; return Out; }

    const double Radius=Capsule->GetScaledCapsuleRadius(),Half=Capsule->GetScaledCapsuleHalfHeight();
    if(!Finite(Radius)||!Finite(Half)||Radius<=0||Half<Radius) return Out;
    const FVector Start=Capsule->GetComponentLocation();
    const FVector End=Target.ImpactPoint+FVector(0,0,Half+4.0);
    const auto Channel=Capsule->GetCollisionObjectType();
    const FCollisionResponseParams Responses(Capsule->GetCollisionResponseToChannels());
    const FCollisionShape Shape=FCollisionShape::MakeCapsule(Radius,Half);
    const auto Sweep=[&](const FVector& A,const FVector& B,FHitResult& Hit){
        return World->SweepSingleByChannel(Hit,A,B,FQuat::Identity,Channel,Shape,Params,Responses);
    };
    const auto ClearLanding=[&](){
        if(World->OverlapBlockingTestByChannel(End,FQuat::Identity,Channel,Shape,Params,Responses)) return false;
        FHitResult Floor;
        if(!Sweep(End,End-FVector(0,0,14.0),Floor)||!Movement->IsWalkable(Floor)) return false;
        // A visible roof edge or decoration is not sufficient support. Require
        // a walkable footprint under the capsule, including both sides.
        const double R=Radius*.65;
        const FVector Offsets[]={FVector::ZeroVector,FVector(R,0,0),FVector(-R,0,0),
                                 FVector(0,R,0),FVector(0,-R,0)};
        for(const FVector& Offset:Offsets)
        {
            const FVector Foot=Target.ImpactPoint+Offset;
            FHitResult Support;
            if(!World->LineTraceSingleByChannel(Support,Foot+FVector(0,0,22),Foot-FVector(0,0,22),
                                                Channel,Params,Responses)||!Movement->IsWalkable(Support)||
               FMath::Abs(Support.ImpactPoint.Z-Target.ImpactPoint.Z)>16.0) return false;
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
    const auto Planned=Choose(ToPoint(Start),ToPoint(End),Out.Elasticity,Out.Charge,
                               -Movement->GetGravityZ(),ClearArc);
    Out.State=Planned.result; Out.Path=Planned.arc;
    return Out;
}

inline FLinearColor Colour(Result R)
{
    if(R==Result::Ready) return FLinearColor(.28f,1.f,.66f,1.f);
    if(R==Result::Charging) return FLinearColor(1.f,.74f,.19f,1.f);
    return FLinearColor(1.f,.25f,.22f,1.f);
}
inline const TCHAR* Label(Result R)
{
    switch(R){
    case Result::Ready:return TEXT("RELEASE TO LAND HERE");
    case Result::Charging:return TEXT("KEEP HOLDING TO REACH");
    case Result::OutOfRange:return TEXT("TOO FAR / TOO HIGH - TRAIN ELASTICITY");
    case Result::Blocked:return TEXT("BLOCKED - CHOOSE A CLEAR LANDING");
    case Result::TooClose:return TEXT("AIM FURTHER AWAY");
    default:return TEXT("AIM AT A WALKABLE ROOF OR GROUND");
    }
}
// Canvas HUD, not editor-only debug drawing. Uses the exact planned route.
inline void Draw(AHUD& HUD,APlayerController& PC,const FPreview& P)
{
    const FLinearColor Color=Colour(P.State);
    const auto Line=[&](FVector A,FVector B,float Width){
        FVector2D SA,SB;
        if(PC.ProjectWorldLocationToScreen(A,SA)&&PC.ProjectWorldLocationToScreen(B,SB))
            HUD.DrawLine(SA.X,SA.Y,SB.X,SB.Y,Color,Width);
    };
    if(P.Path.Valid())
    {
        constexpr int32 Dashes=32;
        for(int32 I=1;I<Dashes;++I)
        {
            const double A=P.Path.seconds*I/Dashes,B=P.Path.seconds*(I+.64)/Dashes;
            Line(ToVector(P.Path.At(A)),ToVector(P.Path.At(B)),3.f);
        }
    }
    if(P.bHasSurface)
    {
        const FVector Centre=P.LandingSurface+FVector(0,0,7);
        for(double R:{46.0,66.0})
        {
            for(int32 I=0;I<32;++I)
            {
                const double A=2.0*PI*I/32.0,B=2.0*PI*(I+1)/32.0;
                Line(Centre+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,0),
                     Centre+FVector(FMath::Cos(B)*R,FMath::Sin(B)*R,0),2.f);
            }
        }
        FVector2D Screen;
        if(PC.ProjectWorldLocationToScreen(Centre,Screen))
        {
            HUD.DrawText(Label(P.State),Color,Screen.X+12,Screen.Y-46,GEngine?GEngine->GetSmallFont():nullptr,1.f,false);
            if(P.Path.Valid())
                HUD.DrawText(FString::Printf(TEXT("%.1fm away | %+.1fm height"),
                    Horizontal(P.Path.start,P.Path.end)/100.0,(P.Path.end.z-P.Path.start.z)/100.0),
                    Color,Screen.X+12,Screen.Y-28,GEngine?GEngine->GetSmallFont():nullptr,1.f,false);
        }
    }
    int32 W=0,H=0; PC.GetViewportSize(W,H);
    if(W<=0||H<=0) return;
    const auto R=MaxReach(P.Elasticity);
    const float X=FMath::Max(8.f,W*.5f-130.f),Y=FMath::Max(8.f,H*.75f);
    HUD.DrawRect(FLinearColor(.025f,.045f,.065f,.94f),X,Y,260.f,48.f);
    HUD.DrawText(FString::Printf(TEXT("ELASTICITY %d  |  %.0f%% CHARGE"),P.Elasticity,P.Charge*100.0),
        FLinearColor::White,X+8,Y+4,GEngine?GEngine->GetSmallFont():nullptr,1.f,false);
    HUD.DrawRect(FLinearColor(.14f,.19f,.21f,1),X+8,Y+22,244,6);
    HUD.DrawRect(Color,X+8,Y+22,244*P.Charge,6);
    HUD.DrawText(FString::Printf(TEXT("Reach %.1fm  |  Rise %.1fm"),R.horizontal*Power(P.Charge)/100.0,R.vertical*Power(P.Charge)/100.0),
        FLinearColor::White,X+8,Y+31,GEngine?GEngine->GetSmallFont():nullptr,.85f,false);
}

struct FRelease
{
    Release Action=Release::None;
    FPreview Plan{};
};
// Owned by existing AEBMController. One press, one input owner, one release.
class FPointerDriver
{
    Pointer Gesture;
    FPreview Current;
    double RefreshIn=0;
public:
    Phase State() const { return Gesture.State(); }
    double Charge() const { return Gesture.Charge(); }
    const FPreview& Preview() const { return Current; }
    void Begin(FVector2D Mouse,bool Allowed)
    {
        Gesture.Press(Mouse.X,Mouse.Y,Allowed); RefreshIn=0; Current={};
    }
    Phase Update(ACharacter& Hero,APlayerController& PC,FVector2D Mouse,double Dt,int32 Skill,bool Allowed)
    {
        const auto Before=Gesture.State();
        const auto Now=Gesture.Tick(Mouse.X,Mouse.Y,Dt,Allowed);
        if(Now!=Phase::Charging){Current={};return Now;}
        // Capsule sweep budget: refresh at 10 Hz while aiming, always recompute on release.
        RefreshIn-=FMath::Max(0.0,Dt);
        if(Before!=Phase::Charging||RefreshIn<=0){Current=Build(Hero,PC,Mouse,Skill,Charge());RefreshIn=.10;}
        return Now;
    }
    FRelease Finish(ACharacter& Hero,APlayerController& PC,FVector2D Mouse,int32 Skill,bool Allowed)
    {
        Gesture.Tick(Mouse.X,Mouse.Y,0,Allowed);
        FPreview Fresh;
        if(Allowed&&Gesture.State()==Phase::Charging) Fresh=Build(Hero,PC,Mouse,Skill,Charge());
        const auto Action=Gesture.Finish(Allowed,Fresh.Ready());
        Current={};RefreshIn=0;
        return {Action,Fresh};
    }
    void Cancel(){Gesture.Tick(0,0,0,false);Current={};RefreshIn=0;}
};
}
