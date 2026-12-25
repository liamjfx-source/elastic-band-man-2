#include "EBMSkyTaxi.h"
#include "../EBMWorld.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"

namespace SkyCabTrip
{
    static double Ease(double T)
    {
        T=FMath::Clamp(T,0.,1.);
        return T*T*(3.-2.*T);
    }
    static FVector Up(const FTransform& Port,double Z)
    {
        const FVector P=Port.GetLocation();
        return FVector(P.X,P.Y,Z);
    }
    static bool Fits(const UAnimSequence* Seq,const USkeletalMesh* Mesh,float Length)
    {
        return IsValid(Seq) && IsValid(Mesh) && IsValid(Mesh->GetSkeleton()) &&
            Seq->GetSkeleton()==Mesh->GetSkeleton() && !Seq->HasRootMotion() &&
            (Length<=0.f || FMath::IsNearlyEqual(Seq->GetPlayLength(),Length,.002f));
    }
}

int32 AEBMSkyTaxi::Price() const
{
    return 2; // Provisional pounds for this city, no charge on refusal or return.
}

int32 AEBMSkyTaxi::Near(const AEBMCharacter& Hero) const
{
    const FVector Feet=Hero.GetActorLocation()-FVector(0,0,Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    for(int32 I=0;I<Stops.Num();++I)
    {
        const FVector Q=Stops[I].Stand.InverseTransformPosition(Feet);
        if(FMath::Abs(Q.Z+151.)<38. && FMath::Abs(Q.X)<217. && Q.Y>=212. && Q.Y<506.) return I;
    }
    return INDEX_NONE;
}

bool AEBMSkyTaxi::Free(const APlayerController& PC,const AEBMCharacter& Hero) const
{
    return PC.GetPawn()==&Hero && PC.IsLocalController() && !PC.IsMoveInputIgnored() &&
        !PC.IsLookInputIgnored() && !Hero.GetAttachParentActor() && Hero.Bands>0 &&
        !Hero.Target && !Hero.PendingSpecial.IsValid() && Hero.Aggro.IsEmpty() &&
        !Hero.bCharging && !Hero.bGrappling && Hero.GetActorEnableCollision() &&
        !Hero.IsHidden() && Hero.GetCharacterMovement()->IsMovingOnGround() &&
        Hero.GetVelocity().Size2D()<85. && GetNetMode()==NM_Standalone &&
        GetWorld() && !GetWorld()->IsPaused();
}

bool AEBMSkyTaxi::Clear(const FVector& A,const FVector& B,const AEBMCharacter& Hero) const
{
    if(A.ContainsNaN() || B.ContainsNaN()) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SkyCabClear),false,this);
    Q.AddIgnoredActor(&Hero);
    // A conservative square covers the rotor diagonal even during yaw.
    // At the pad, its underside remains 10 cm above the actual road surface.
    const auto Box=FCollisionShape::MakeBox(FVector(341,341,141));
    for(const auto Channel:{ECC_Vehicle,ECC_Pawn})
    {
        if(GetWorld()->OverlapBlockingTestByChannel(B,FQuat::Identity,Channel,Box,Q)) return false;
        if(!A.Equals(B,.01) && GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,Channel,Box,Q))
            return false;
    }
    return true;
}

bool AEBMSkyTaxi::Platform(const AEBMCharacter& Hero,int32 Port,FVector& Spot) const
{
    if(!Stops.IsValidIndex(Port)) return false;
    const FTransform& Site=Stops[Port].Stand;
    const auto* Capsule=Hero.GetCapsuleComponent();
    const double R=Capsule->GetScaledCapsuleRadius();
    const double H=Capsule->GetScaledCapsuleHalfHeight();
    const auto Shape=FCollisionShape::MakeCapsule(static_cast<float>(R),static_cast<float>(H));
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SkyCabExit),false,this);
    Q.AddIgnoredActor(&Hero);
    const auto Floor=[&](const FVector& P,FVector& G)
    {
        FHitResult Hit;
        if(!GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,35),P-FVector(0,0,52),ECC_Pawn,Q) ||
           !Hit.IsValidBlockingHit() || !Hit.GetActor() || !Hit.GetComponent() ||
           Hit.GetActor()->IsA<APawn>() || Hit.GetComponent()->IsSimulatingPhysics() ||
           !Hero.GetCharacterMovement()->IsWalkable(Hit) || Hit.ImpactNormal.Z<.97 ||
           FMath::Abs(Hit.ImpactPoint.Z-P.Z)>9.) return false;
        G=Hit.ImpactPoint;
        return true;
    };
    for(const double DX:{-192.,192.})
    for(const double DY:{-109.,109.})
    {
        FVector Ground;
        if(!Floor(Site.TransformPosition(FVector(DX,DY,-151)),Ground)) return false;
    }
    for(const double DX:{0.,115.,-115.,173.,-173.})
    {
        FVector Foot;
        if(!Floor(Site.TransformPosition(FVector(DX,383,-151)),Foot)) continue;
        const FVector Place=Foot+FVector(0,0,H+4);
        if(GetWorld()->OverlapBlockingTestByChannel(Place,FQuat::Identity,ECC_Pawn,Shape,Q)) continue;
        const FVector Inside=Site.TransformPosition(FVector(0,96,-151+H+4));
        if(GetWorld()->SweepTestByChannel(Inside,Place,FQuat::Identity,ECC_Pawn,Shape,Q)) continue;
        bool bSafe=true;
        for(const FVector& Delta:{FVector(R,0,0),FVector(-R,0,0),FVector(0,R,0),FVector(0,-R,0)})
        {
            FVector Edge;
            if(!Floor(Foot+Delta,Edge)){bSafe=false;break;}
        }
        if(bSafe){Spot=Place;return true;}
    }
    return false;
}

bool AEBMSkyTaxi::Corridor(const AEBMCharacter& Hero,int32 From,int32 To) const
{
    if(!Stops.IsValidIndex(From) || !Stops.IsValidIndex(To) || From==To) return false;
    const FTransform& A=Stops[From].Stand;
    const FTransform& B=Stops[To].Stand;
    const FVector TopA=SkyCabTrip::Up(A,Altitude);
    const FVector TopB=SkyCabTrip::Up(B,Altitude);
    FVector Checked;
    return Platform(Hero,From,Checked) && Platform(Hero,To,Checked) &&
        Clear(A.GetLocation(),TopA,Hero) && Clear(TopA,TopB,Hero) && Clear(TopB,B.GetLocation(),Hero);
}

bool AEBMSkyTaxi::Fit(AEBMCharacter& Hero)
{
    // A temporary passenger, never the driver of the on-foot animator.
    // Keep every palette and mouth material actually bound to the hero.
    USkeletalMeshComponent* Source=Hero.GetMesh();
    USkeletalMesh* Mesh=Source?Source->GetSkeletalMeshAsset():nullptr;
    if(!IsValid(Mesh) || Mesh->GetRefSkeleton().GetNum()!=47 ||
       Mesh->GetRefSkeleton().FindBoneIndex(TEXT("root"))!=0) return false;
    bCabinSet=SkyCabTrip::Fits(BoardClip.Get(),Mesh,1.1f) &&
              SkyCabTrip::Fits(SitClip.Get(),Mesh,3.6f) &&
              SkyCabTrip::Fits(ExitClip.Get(),Mesh,1.2f);
    if(!bCabinSet && !SkyCabTrip::Fits(LiftClip.Get(),Mesh,0.f)) return false;
    Seat->SetSkeletalMesh(Mesh);
    for(int32 I=0;I<Source->GetNumMaterials();++I) Seat->SetMaterial(I,Source->GetMaterial(I));
    Seat->SetRelativeScale3D(Source->GetComponentScale());
    Seat->SetRelativeRotation(Source->GetRelativeRotation());
    // Model cushion at x=-.40 m, z=-.25 m. Authored seated hip is .80 m
    // above the animation root. Private visual fit stays a model parameter.
    Seat->SetRelativeLocation(FVector(-40,0,-96));
    return true;
}

bool AEBMSkyTaxi::Ready(APlayerController& PC,AEBMCharacter& Hero)
{
    if(!Free(PC,Hero) || !Stops.IsValidIndex(At) || Near(Hero)!=At ||
       !Stops.IsValidIndex(Goal) || Goal==At || Customer.Get()!=&PC || Rider.Get()!=&Hero)
        {Tell(TEXT("Stand still beside the taxi sign to board."));return false;}
    if(Hero.Money<Price())
        {Tell(TEXT("Earn two pounds first. You can still walk there."));return false;}
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SkyCabBoard),false,this);
    Q.AddIgnoredActor(&Hero);
    if(GetWorld()->LineTraceTestByChannel(Hero.GetActorLocation(),Stops[At].Stand.GetLocation(),ECC_Pawn,Q) ||
       !Corridor(Hero,At,Goal))
        {Tell(TEXT("This route is blocked. Pick another stop."));return false;}
    if(!Fit(Hero))
        {Tell(TEXT("The passenger seat is unavailable."));return false;}
    return true;
}

bool AEBMSkyTaxi::Board(APlayerController& PC,AEBMCharacter& Hero)
{
    if(Trip!=ETrip::Choose || !Ready(PC,Hero)) return false;
    FlightFrom=At;
    FlightTo=Goal;
    Start=Stops[At].Stand;
    End=Stops[Goal].Stand;
    Origin=Hero.GetActorTransform();
    OldLook=PC.GetControlRotation();
    OldView=PC.GetViewTarget();
    bTravellerTick=Hero.IsActorTickEnabled();
    Hull->SetWorldTransform(Start);
    Hull->SetVisibility(true,true);
    Door->SetRelativeLocation(FVector(-128,0,0));
    auto* Movement=Hero.GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->ClearAccumulatedForces();
    Hero.SetBase(static_cast<UPrimitiveComponent*>(nullptr));
    Movement->DisableMovement();
    Hero.SetActorEnableCollision(false);
    Hero.SetActorHiddenInGame(true);
    Hero.SetActorTickEnabled(false);
    bAttached=true;
    if(!Hero.AttachToComponent(Hull,FAttachmentTransformRules::SnapToTargetNotIncludingScale))
    {
        RestoreRider(true);
        Hero.Notify(TEXT("The taxi could not take you. No fare charged."));
        return false;
    }
    PC.SetIgnoreMoveInput(true);
    PC.SetIgnoreLookInput(true);
    bLocked=true;
    bPaid=false;
    bReturn=false;
    bNeutral=false;
    PC.SetViewTarget(this);
    Boom->SetRelativeRotation(FRotator(-14,110,0));
    Boom->TargetArmLength=685.f;
    SetStage(ETrip::Boarding);
    return true;
}

void AEBMSkyTaxi::SetStage(ETrip Stage)
{
    using namespace SkyCabTrip;
    Trip=Stage;
    Time=0.;
    switch(Trip)
    {
    case ETrip::Boarding:
        Duration=bCabinSet?1.1:.8;
        Seat->PlayAnimation(bCabinSet?BoardClip.Get():LiftClip.Get(),!bCabinSet);
        break;
    case ETrip::Rise:
        Duration=21.;
        Seat->PlayAnimation(bCabinSet?SitClip.Get():LiftClip.Get(),true);
        break;
    case ETrip::Cross:
        Duration=FMath::Max(6.,FVector::Dist2D(Start.GetLocation(),End.GetLocation())/5730.);
        break;
    case ETrip::Lower:
        Duration=21.;
        break;
    case ETrip::Alight:
        Duration=bCabinSet?1.2:.8;
        if(bCabinSet) Seat->PlayAnimation(ExitClip.Get(),false);
        break;
    case ETrip::Hold:
        Duration=0.;
        Door->SetRelativeLocation(FVector::ZeroVector);
        Seat->PlayAnimation(bCabinSet?SitClip.Get():LiftClip.Get(),true);
        break;
    default:
        Duration=0.;
        break;
    }
}

void AEBMSkyTaxi::Tell(const FString& Message)
{
    ReasonText=Message;
    HintUntil=GetWorld()->GetTimeSeconds()+3.6;
}

void AEBMSkyTaxi::Journey(double Dt)
{
    auto* Hero=Rider.Get();
    auto* PC=Customer.Get();
    if(!Hero || !PC || PC->GetPawn()!=Hero || Hero->GetAttachParentActor()!=this ||
       Hero->Bands<=0 || !Hero->Aggro.IsEmpty())
    {
        RestoreRider(true);
        return;
    }
    if(!bReturn && Hero->Money<Price()){Abort();return;}
    if(Trip==ETrip::Hold)
    {
        if(GetWorld()->GetTimeSeconds()>=NextAttempt)
        {
            NextAttempt=GetWorld()->GetTimeSeconds()+1.;
            if(bReturn) Abort();
            else if(bFast) Express();
            else
            {
                // Resume the interrupted journey at its last swept point.
                // A temporarily occupied lane never implies consent to skip.
                Trip=Interrupted;
                Time=InterruptedTime;
                Duration=InterruptedDuration;
                if(Trip==ETrip::Alight) TryAlight();
            }
        }
        return;
    }
    Time+=FMath::Clamp(Dt,0.,.12);
    const double T=FMath::Clamp(Time/Duration,0.,1.);
    const double U=SkyCabTrip::Ease(T);
    const FVector A=Start.GetLocation(),B=End.GetLocation();
    const FVector H1=SkyCabTrip::Up(Start,Altitude),H2=SkyCabTrip::Up(End,Altitude);
    const FQuat Facing=(B-A).GetSafeNormal2D().Rotation().Quaternion();
    Fan=FMath::Fmod(Fan+Dt*(Trip==ETrip::Boarding || Trip==ETrip::Alight?132.:855.),360.);
    for(int32 I=0;I<Ducts.Num();++I)
        Ducts[I]->SetRelativeRotation(FRotator(0.,I%2?Fan:-Fan,90.));
    if(Trip==ETrip::Boarding)
    {
        Door->SetRelativeLocation(FVector(-128.*(1.-SkyCabTrip::Ease((T-.57)/.43)),0,0));
        if(T>=1.)
        {
            ReasonText.Reset();
            SetStage(ETrip::Rise);
            if(bFast) Express();
        }
        return;
    }
    if(Trip==ETrip::Alight)
    {
        Door->SetRelativeLocation(FVector(-128.*SkyCabTrip::Ease(T*3.),0,0));
        if(T>=1.) TryAlight();
        return;
    }
    FVector Next;
    FQuat Rotation;
    if(Trip==ETrip::Rise)
    {
        Next=FMath::Lerp(A,H1,U);
        Rotation=FQuat::Slerp(Start.GetRotation(),Facing,SkyCabTrip::Ease((T-.65)/.35));
        Boom->TargetArmLength=static_cast<float>(685.+558.*U);
    }
    else if(Trip==ETrip::Cross)
    {
        Next=FMath::Lerp(H1,H2,U);
        Rotation=Facing;
    }
    else
    {
        Next=FMath::Lerp(H2,B,U);
        Rotation=FQuat::Slerp(Facing,End.GetRotation(),SkyCabTrip::Ease(T/.35));
        Boom->TargetArmLength=static_cast<float>(1243.-558.*U);
    }
    if(!Clear(Hull->GetComponentLocation(),Next,*Hero))
    {
        Blocked(TEXT("Flight paused. Choose return for a free ride back."));
        return;
    }
    Hull->SetWorldLocationAndRotation(Next,Rotation);
    if(T<1.) return;
    if(Trip==ETrip::Rise) SetStage(ETrip::Cross);
    else if(Trip==ETrip::Cross) SetStage(ETrip::Lower);
    else TryAlight();
}

void AEBMSkyTaxi::Blocked(const FString& Why)
{
    if(Trip!=ETrip::Hold)
    {
        Interrupted=Trip;
        InterruptedTime=Time;
        InterruptedDuration=Duration;
    }
    SetStage(ETrip::Hold);
    Tell(Why);
    NextAttempt=GetWorld()->GetTimeSeconds()+1.;
}

void AEBMSkyTaxi::Express()
{
    auto* Hero=Rider.Get();
    if(!Hero || !bAttached || bReturn || Trip==ETrip::Alight) return;
    bFast=true;
    if(Trip==ETrip::Boarding){bFast=true;return;}
    const FVector P=Hull->GetComponentLocation();
    const FVector Top(P.X,P.Y,Altitude), Arrival=SkyCabTrip::Up(End,Altitude);
    FVector Out;
    if(!Clear(P,Top,*Hero) || !Clear(Top,Arrival,*Hero) ||
       !Clear(Arrival,End.GetLocation(),*Hero) || !Platform(*Hero,FlightTo,Out))
    {
        Blocked(TEXT("The landing is busy. Wait or return free."));
        return;
    }
    Hull->SetWorldTransform(End);
    TryAlight();
}

void AEBMSkyTaxi::Abort()
{
    if(!bAttached || !Rider.IsValid()) {RestoreRider(false);return;}
    bReturn=true;
    const FVector P=Hull->GetComponentLocation();
    const FVector Top(P.X,P.Y,Altitude), Back=SkyCabTrip::Up(Start,Altitude);
    FVector Out;
    const bool bSame=FVector::Dist2D(P,Start.GetLocation())<2.;
    if(!Platform(*Rider.Get(),FlightFrom,Out) ||
       (bSame ? !Clear(P,Start.GetLocation(),*Rider.Get()) :
         (!Clear(P,Top,*Rider.Get()) || !Clear(Top,Back,*Rider.Get()) ||
          !Clear(Back,Start.GetLocation(),*Rider.Get()))))
    {
        Blocked(TEXT("Waiting for a safe place at the first stop."));
        return;
    }
    Hull->SetWorldTransform(Start);
    TryAlight();
}

void AEBMSkyTaxi::TryAlight()
{
    auto* Hero=Rider.Get();
    const int32 Port=bReturn?FlightFrom:FlightTo;
    if(!Hero || !Stops.IsValidIndex(Port)){RestoreRider(true);return;}
    if(!Clear(Hull->GetComponentLocation(),Stops[Port].Stand.GetLocation(),*Hero) ||
       !Platform(*Hero,Port,StandPoint))
    {
        Blocked(TEXT("Please wait for the door to clear."));
        return;
    }
    if(Trip!=ETrip::Alight) {SetStage(ETrip::Alight);return;}
    // Recheck at the last animation frame. A stale quote cannot spend money.
    if(!bReturn && (Hero->Money<Price() || bPaid)) {Abort();return;}
    const bool Pay=!bReturn;
    const FName From=Stops[FlightFrom].Key,To=Stops[FlightTo].Key;
    const FString Label=Stops[Port].Name;
    const int32 Fare=Price();
    RestoreRider(false);
    if(!Pay)
    {
        Hero->Notify(TEXT("Back at the taxi stand. No fare charged."));
        return;
    }
    if(!Hero->GetActorLocation().Equals(StandPoint,1.) || Hero->GetAttachParentActor() ||
       !Hero->GetActorEnableCollision() || Hero->Money<Fare)
    {
        Hero->Notify(TEXT("The landing changed. No fare charged."));
        return;
    }
    Hero->Money-=Fare;
    bPaid=true;
    Hero->Notify(FString::Printf(TEXT("%s   |   Air taxi   \u00a3%d"),*Label,Fare));
    if(auto* S=GetWorld()->GetSubsystem<UEBMSkyTaxiService>()) S->OnArrived.Broadcast(*Hero,From,To,Fare);
}

void AEBMSkyTaxi::Unlock()
{
    if(auto* PC=Customer.Get();PC && bLocked)
    {
        PC->SetIgnoreMoveInput(false);
        PC->SetIgnoreLookInput(false);
    }
    bLocked=false;
}

void AEBMSkyTaxi::RestoreRider(bool bReturnToEntry)
{
    auto* PC=Customer.Get();
    auto* Hero=Rider.Get();
    Unlock();
    if(bAttached && Hero)
    {
        FTransform Point=Origin;
        if(!bReturnToEntry)
        {
            Point.SetLocation(StandPoint);
            Point.SetRotation(Stops[bReturn?FlightFrom:FlightTo].Stand.GetRotation());
        }
        else
        {
            FVector Safe;
            if(Platform(*Hero,FlightFrom,Safe)) Point.SetLocation(Safe);
        }
        if(Hero->GetAttachParentActor()==this)
            Hero->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
        Hero->SetActorTransform(Point,false,nullptr,ETeleportType::TeleportPhysics);
        Hero->SetActorEnableCollision(true);
        Hero->SetActorHiddenInGame(false);
        Hero->SetActorTickEnabled(bTravellerTick);
        Hero->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        if(PC && PC->GetPawn()==Hero)
        {
            PC->SetControlRotation(bReturnToEntry?OldLook:FRotator(-14.,Point.Rotator().Yaw,0.));
            PC->SetViewTarget(OldView.IsValid()?OldView.Get():static_cast<AActor*>(Hero));
        }
    }
    if(Seat->GetSkeletalMeshAsset()) Seat->Stop();
    Seat->SetVisibility(false);
    Seat->SetSkeletalMesh(nullptr);
    Hull->SetVisibility(false,true);
    Door->SetRelativeLocation(FVector::ZeroVector);
    Trip=ETrip::Street;
    Rider.Reset();
    Customer.Reset();
    OldView.Reset();
    Goal=FlightFrom=FlightTo=At=INDEX_NONE;
    bReturn=bAttached=bFast=bNeutral=false;
    bReleaseGuard=true;
    ReasonText.Reset();
}

