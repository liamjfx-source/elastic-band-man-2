#include "EBMMeridianCar.h"
#include "../EBMWorld.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"

namespace MeridianDrive
{
constexpr double Ride=83;
constexpr double FlightHalfWidth=161;
constexpr double Slow=30;
constexpr double ServiceRadius=850;
constexpr double MaxLift=1700;
constexpr double MaxAir=6250;
constexpr double MaxRoad=3250;
constexpr double Reverse=820;

double Approach(double A,double B,double Change)
{
    return A+FMath::Clamp(B-A,-Change,Change);
}
double Axis(APlayerController& PC,FKey Plus,FKey Minus,FKey Analog)
{
    double Stick=PC.GetInputAnalogKeyState(Analog);
    if(FMath::Abs(Stick)<.14) Stick=0;
    return FMath::Clamp(Stick+double(PC.IsInputKeyDown(Plus))-double(PC.IsInputKeyDown(Minus)),-1.,1.);
}
}

AEBMMeridianCar::AEBMMeridianCar()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    Hull=CreateDefaultSubobject<UBoxComponent>(TEXT("Safety cell"));
    SetRootComponent(Hull);
    Hull->InitBoxExtent(FVector(231,105,73));
    Hull->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Hull->SetCollisionObjectType(ECC_Vehicle);
    Hull->SetCanEverAffectNavigation(false);
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Monocoque"));
    Body->SetupAttachment(Hull);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    for(int32 I=0;I<4;++I)
    {
        auto* Wheel=CreateDefaultSubobject<UStaticMeshComponent>(
            *FString::Printf(TEXT("Rotor_%d"),I));
        Wheel->SetupAttachment(Hull);
        Wheel->SetRelativeLocation(FVector(I<2?145:-145,I%2?94:-94,-49));
        Wheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Wheels.Add(Wheel);
    }
    Boom=CreateDefaultSubobject<USpringArmComponent>(TEXT("Chase arm"));
    Boom->SetupAttachment(Hull);
    Boom->SetRelativeLocation(FVector(0,0,102));
    Boom->SetRelativeRotation(FRotator(-14,0,0));
    Boom->TargetArmLength=720;
    Boom->ProbeSize=22;
    Boom->bDoCollisionTest=true;
    Boom->bEnableCameraLag=true;
    Boom->CameraLagSpeed=8;
    Boom->CameraLagMaxDistance=85;
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Chase camera"));
    Camera->SetupAttachment(Boom,USpringArmComponent::SocketName);
    Camera->SetFieldOfView(81);
    Instruments=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Windscreen display"));
    Instruments->SetupAttachment(Camera);
    Instruments->SetRelativeLocation(FVector(115,0,-27));
    Instruments->SetRelativeRotation(FRotator(0,180,0));
    Instruments->SetHorizontalAlignment(EHTA_Center);
    Instruments->SetVerticalAlignment(EVRTA_TextCenter);
    Instruments->SetWorldSize(2.9f);
    Instruments->SetTextRenderColor(FColor(251,231,133));
    Instruments->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Instruments->SetCastShadow(false);
    Instruments->SetVisibility(false);
    LiftGlow=CreateDefaultSubobject<UPointLightComponent>(TEXT("Levitation wash"));
    LiftGlow->SetupAttachment(Hull);
    LiftGlow->SetRelativeLocation(FVector(-110,0,-67));
    LiftGlow->SetLightColor(FLinearColor(.03f,.69f,1.f));
    LiftGlow->SetIntensity(1400.f);
    LiftGlow->SetAttenuationRadius(340);
    LiftGlow->SetCastShadows(false);
    LiftGlow->SetVisibility(false);
}

void AEBMMeridianCar::SetFleet(bool bCanFly,UStaticMesh* BodyMesh,UStaticMesh* WheelMesh,
                               const TArray<FMeridianStop>& Stations,double CeilingZ,
                               TSharedPtr<const TArray<FMeridianRoadNode>> Network)
{
    Roads=MoveTemp(Network);
    bFlightKit=bCanFly;
    Body->SetStaticMesh(BodyMesh);
    for(const auto& Wheel:Wheels) Wheel->SetStaticMesh(WheelMesh);
    FlightCeiling=CeilingZ;
    Stops=Stations;
    Route.Reset();
    for(int32 I=1;I<Stops.Num();++I)
        if(!bCanFly||Stops[I].bHasRoof) Route.Add(I);
    if(!Route.IsEmpty()) Route.Add(0);
}

bool AEBMMeridianCar::Board(AEBMCharacter& Player,APlayerController& PC)
{
    if(!Available()||!HasAuthority()||!PC.IsLocalController()||PC.GetPawn()!=&Player||
       Player.GetAttachParentActor()||Player.Bands<=0||!Player.Aggro.IsEmpty()||
       Player.bCharging||Player.bGrappling||!Player.GetCharacterMovement()->IsMovingOnGround()||
       !Player.GetActorEnableCollision()||Player.IsHidden()||PC.IsMoveInputIgnored()||
       PC.IsLookInputIgnored()||FVector::Dist(Player.GetActorLocation(),GetActorLocation())>395)
        return false;

    FCollisionQueryParams Q(SCENE_QUERY_STAT(MeridianBoard),false,this);
    Q.AddIgnoredActor(&Player);
    FHitResult Wall;
    if(GetWorld()->LineTraceSingleByChannel(Wall,Player.GetActorLocation(),GetActorLocation(),
                                            ECC_Pawn,Q)) return false;
    EntryTransform=Player.GetActorTransform();
    bCharacterTick=Player.IsActorTickEnabled();
    Player.GetCharacterMovement()->StopMovementImmediately();
    Player.GetCharacterMovement()->ClearAccumulatedForces();
    Player.GetCharacterMovement()->DisableMovement();
    Player.SetActorEnableCollision(false);
    Player.SetActorHiddenInGame(true);
    Player.SetActorTickEnabled(false);
    Driver=&Player;
    Pilot=&PC;
    if(!Player.AttachToComponent(Hull,FAttachmentTransformRules::SnapToTargetNotIncludingScale))
    {
        Restore(EntryTransform,&PC);
        return false;
    }
    Player.Target=nullptr;
    Player.PendingSpecial.Reset();
    PC.SetIgnoreMoveInput(true);
    PC.SetIgnoreLookInput(true);
    bInputHeld=true;
    PC.SetViewTarget(this);
    Instruments->SetVisibility(true);
    bFreshKeys=false;
    SetActorTickEnabled(true);
    Note(bFlightKit?TEXT("Skylark   |   Space to rise   Ctrl to descend"):TEXT("Swift   |   W/S drive   A/D steer   Shift brake"));
    return true;
}

void AEBMMeridianCar::Restore(const FTransform& Transform,APlayerController* PC)
{
    AEBMCharacter* Rider=Driver;
    Driver=nullptr;
    Pilot.Reset();
    Instruments->SetVisibility(false);
    SetActorTickEnabled(false);
    Speed=Climb=0;
    Destination=INDEX_NONE;
    if(bInputHeld&&IsValid(PC))
    {
        PC->SetIgnoreMoveInput(false);
        PC->SetIgnoreLookInput(false);
    }
    bInputHeld=false;
    if(!IsValid(Rider)) return;
    Rider->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    Rider->SetActorTransform(Transform,false,nullptr,ETeleportType::TeleportPhysics);
    Rider->SetActorHiddenInGame(false);
    Rider->SetActorEnableCollision(true);
    Rider->SetActorTickEnabled(bCharacterTick);
    Rider->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    if(IsValid(PC)&&PC->GetPawn()==Rider)
    {
        PC->SetControlRotation(FRotator(-18,Transform.Rotator().Yaw,0));
        PC->SetViewTarget(Rider);
    }
}

bool AEBMMeridianCar::Drives(const APlayerController& PC)
{
    const APawn* Rider=PC.GetPawn();
    const auto* Car=Rider?Cast<AEBMMeridianCar>(Rider->GetAttachParentActor()):nullptr;
    return Car&&Car->Driver.Get()==Rider&&Car->Pilot.Get()==&PC;
}

void AEBMMeridianCar::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Driver&&(Reason==EEndPlayReason::Destroyed||Reason==EEndPlayReason::RemovedFromWorld))
        Restore(EntryTransform,Pilot.Get());
    Super::EndPlay(Reason);
}

bool AEBMMeridianCar::FloorAt(const FVector& Centre,double Above,double Below,FHitResult& Hit) const
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(MeridianRoadBed),false,this);
    if(Driver) Q.AddIgnoredActor(Driver);
    return GetWorld()->LineTraceSingleByChannel(Hit,Centre+FVector(0,0,Above),
            Centre-FVector(0,0,Below),ECC_Vehicle,Q)&&Hit.IsValidBlockingHit()&&
            Hit.ImpactNormal.Z>=.93&&Hit.GetActor()&&!Hit.GetActor()->IsA<APawn>()&&
            Hit.GetComponent()&&!Hit.GetComponent()->IsSimulatingPhysics();
}

bool AEBMMeridianCar::Support(const FVector& Centre,const FRotator& Facing,double Reach,
                              bool bLanding,double& FloorHeight) const
{
    double Low=TNumericLimits<double>::Max(),High=-TNumericLimits<double>::Max();
    // A wall top, kerb lip or unsupported corner cannot masquerade as a pad.
    const FVector Feet[]={{157,90,0},{157,-90,0},{-157,90,0},{-157,-90,0},{0,0,0}};
    for(const auto& Foot:Feet)
    {
        FHitResult Hit;
        if(!FloorAt(Centre+Facing.RotateVector(Foot),0,Reach,Hit)) return false;
        if(bLanding&&!Hit.GetActor()->ActorHasTag(TEXT("Meridian_Landable"))) return false;
        Low=FMath::Min(Low,Hit.ImpactPoint.Z);
        High=FMath::Max(High,Hit.ImpactPoint.Z);
    }
    FloorHeight=High;
    return High-Low<=(bLanding?18.:48.);
}

bool AEBMMeridianCar::RoomForTurn(const FRotator& Facing) const
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(MeridianTurn),false,this);
    if(Driver) Q.AddIgnoredActor(Driver);
    return !GetWorld()->OverlapBlockingTestByChannel(GetActorLocation(),Facing.Quaternion(),
        ECC_Vehicle,FCollisionShape::MakeBox(Hull->GetScaledBoxExtent()),Q,
        FCollisionResponseParams(Hull->GetCollisionResponseToChannels()));
}

bool AEBMMeridianCar::MoveSwept(const FVector& Delta)
{
    if(Delta.IsNearlyZero()) return true;
    FHitResult Hit;
    AddActorWorldOffset(Delta,true,&Hit);
    return !Hit.bBlockingHit;
}

void AEBMMeridianCar::Step(double Dt,double Throttle,double Steer,double Lift,bool bBrake)
{
    using namespace MeridianDrive;
    const double Cap=Charge<=0?(bFlying?1050.:700.):(bFlying?MaxAir:MaxRoad);
    const bool bReverse=Throttle<0;
    const double Wanted=bBrake?0:Throttle*(bReverse?Reverse:Cap);
    const double Rate=bBrake?2600.:(Throttle*Speed<0?2000.:(FMath::Abs(Throttle)<.01?540.:1040.));
    Speed=Approach(Speed,Wanted,Rate*Dt);

    const double GroundYaw=FMath::Clamp(Speed/470.,-1.,1.)*
        FMath::Lerp(87.,34.,FMath::Clamp(FMath::Abs(Speed)/MaxRoad,0.,1.));
    FRotator Yaw(0,GetActorRotation().Yaw+Steer*(bFlying?68.:GroundYaw)*Dt,0);
    if(!RoomForTurn(Yaw)) Yaw=GetActorRotation();
    else SetActorRotation(Yaw);
    FVector Position=GetActorLocation();
    const FVector Travel=Yaw.Vector()*Speed*Dt;

    if(!bFlying&&bFlightKit&&Lift>.1)
    {
        FHitResult Up;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(MeridianTakeoff),false,this);
        Q.AddIgnoredActor(Driver);
        const bool bCeiling=GetWorld()->SweepSingleByChannel(Up,Position,Position+FVector(0,0,350),
            Yaw.Quaternion(),ECC_Vehicle,
            FCollisionShape::MakeBox(FVector(231,FlightHalfWidth,73)),Q);
        if(bCeiling||Position.Z+350>FlightCeiling)
        {
            Note(TEXT("Move clear of the overhead obstruction"),.8);
        }
        else
        {
            // Include the swept envelope of the four extending fan ducts.
            Hull->SetBoxExtent(FVector(231,FlightHalfWidth,73));
            bFlying=true;
            LiftGlow->SetVisibility(true);
            Climb=300;
        }
    }

    if(bFlying)
    {
        const double TargetLift=Lift*(Charge>0?MaxLift:700.);
        Climb=Approach(Climb,TargetLift,Dt*(Lift==0?3600.:2400.));
        // Reserve the descent and steering controls even at minimum range.
        double Rise=FMath::Min(Climb*Dt,FMath::Max(0.,FlightCeiling-Position.Z));
        if(Rise<Climb*Dt) Climb=0;
        if(Rise<0)
        {
            double Floor=0;
            const bool bPad=Support(Position,Yaw,Ride-Rise+36,true,Floor);
            if(bPad&&Position.Z+Rise<=Floor+Ride+1&&FMath::Abs(Speed)<270&&FanTilt<=1.)
            {
                if(MoveSwept(FVector(0,0,Floor+Ride-Position.Z)))
                {
                    Hull->SetBoxExtent(FVector(231,105,73));
                    bFlying=false;
                    Speed=Climb=0;
                    LiftGlow->SetVisibility(false);
                    Note(TEXT("Landed   |   F to step out"),1.8);
                }
                return;
            }
            // Never settle on an unsupported edge. Brake to land.
            FHitResult Below;
            if(FloorAt(Position,0,Ride-Rise+3,Below)&&Position.Z+Rise<=Below.ImpactPoint.Z+Ride)
            {
                Rise=0;
                Climb=0;
                Note(bPad?TEXT("Slow down to land"):TEXT("Find a clear road or landing pad"),.7);
            }
        }
        if(!MoveSwept(FVector(0,0,Rise))) Climb=0;
        if(!MoveSwept(Travel)) Speed=0;
    }
    else if(!Travel.IsNearlyZero())
    {
        double Ground=0;
        const FVector Next=Position+Travel;
        if(!Support(Next,Yaw,Ride+48,false,Ground)||FMath::Abs(Ground+Ride-Position.Z)>35)
        {
            Speed=0;
            Note(TEXT("Road edge   |   Reverse or turn"),.65);
            return;
        }
        // Raise before crossing a kerb and come down after the rear wheels.
        const double DZ=Ground+Ride-Position.Z;
        if((DZ>0&&!MoveSwept(FVector(0,0,DZ)))||!MoveSwept(Travel)||
           (DZ<0&&!MoveSwept(FVector(0,0,DZ)))) Speed=0;
    }
    const double Used=(FMath::Abs(Speed)*(bFlying?.00018:.000095)+
                       (bFlying?.16:0)+FMath::Max(0.,Climb)*.00025)*Dt;
    Charge=FMath::Max(0.,Charge-Used);
}

bool AEBMMeridianCar::FindExit(FVector& Spot) const
{
    if(!Driver||bFlying||FMath::Abs(Speed)>MeridianDrive::Slow) return false;
    const auto* Capsule=Driver->GetCapsuleComponent();
    const double R=Capsule->GetScaledCapsuleRadius(),H=Capsule->GetScaledCapsuleHalfHeight();
    const auto Shape=FCollisionShape::MakeCapsule(R,H);
    FCollisionQueryParams Q(SCENE_QUERY_STAT(MeridianExit),false,this);
    Q.AddIgnoredActor(Driver);
    for(double Side:{1.,-1.})
    {
        const FVector Across=GetActorRightVector()*Side;
        const FVector Centre=GetActorLocation()+Across*(Hull->GetScaledBoxExtent().Y+R+56);
        FHitResult Ground;
        if(!FloorAt(Centre,35,155,Ground)||!Driver->GetCharacterMovement()->IsWalkable(Ground)) continue;
        const FVector Candidate=Ground.ImpactPoint+FVector(0,0,H+5);
        if(GetWorld()->OverlapBlockingTestByChannel(Candidate,FQuat::Identity,ECC_Pawn,Shape,Q)) continue;
        FHitResult Door;
        const FVector Inside(GetActorLocation().X,GetActorLocation().Y,Candidate.Z);
        if(GetWorld()->SweepSingleByChannel(Door,Inside,Candidate,FQuat::Identity,ECC_Pawn,Shape,Q))
            continue;
        bool bSafe=true;
        for(FVector Axis:{Across,-Across,GetActorForwardVector(),-GetActorForwardVector()})
        {
            FHitResult SupportHit;
            if(!FloorAt(Candidate+Axis*R,0,H+22,SupportHit)||
               FMath::Abs(SupportHit.ImpactPoint.Z-Ground.ImpactPoint.Z)>16)
                { bSafe=false; break; }
        }
        if(bSafe) { Spot=Candidate; return true; }
    }
    return false;
}

void AEBMMeridianCar::TryExit(APlayerController& PC)
{
    FVector Point;
    if(bFlying||FMath::Abs(Speed)>MeridianDrive::Slow)
    {
        Note(bFlying?TEXT("Land before stepping out"):TEXT("Brake to a stop first"));
        return;
    }
    if(!FindExit(Point)) { Note(TEXT("Both doors blocked   |   Park somewhere clear")); return; }
    Restore(FTransform(GetActorRotation(),Point,EntryTransform.GetScale3D()),&PC);
}

FVector AEBMMeridianCar::Goal() const
{
    if(!Route.IsValidIndex(Destination)) return Stops.IsEmpty()?GetActorLocation():Stops[0].Street;
    const auto& Stop=Stops[Route[Destination]];
    return bFlightKit&&Stop.bHasRoof?Stop.Roof:Stop.Street;
}

FVector AEBMMeridianCar::StreetAim(double& Metres) const
{
    const FVector From=GetActorLocation(),End=Goal();
    Metres=FVector::Dist2D(From,End)*.01;
    // The flight course goes straight to the labelled roof. The road route
    // follows the carriageways and can recover after a missed turn.
    if(bFlightKit||!Roads.IsValid()||Roads->IsEmpty()||Metres<=20.) return End;
    const int32 Stop=Route.IsValidIndex(Destination)?Route[Destination]:0;
    if(Stop<0||Stop>=6) return End;
    const auto& Nodes=*Roads;
    int32 Index=INDEX_NONE;
    double Best=TNumericLimits<double>::Max();
    for(int32 I=0;I<Nodes.Num();++I)
    {
        if(Nodes[I].Next[Stop]<0) continue;
        const double D=FVector::DistSquared2D(From,Nodes[I].Point);
        if(D<Best) { Index=I; Best=D; }
    }
    if(Index==INDEX_NONE) return End;
    double Distance=FMath::Sqrt(Best);
    // Show the left-hand lane. This is a visual direction, never steering.
    const double LookAhead=FMath::Clamp(1040.+FMath::Abs(Speed)*.62,1040.,3000.);
    FVector Aim=End;
    bool bPinned=false;
    for(int32 Hop=0;Hop<Nodes.Num();++Hop)
    {
        const int32 Next=Nodes[Index].Next[Stop];
        if(!Nodes.IsValidIndex(Next)) return End;
        const FVector P=Nodes[Index].Point;
        if(Next==Index)
        {
            Metres=(Distance+FVector::Dist2D(P,End))*.01;
            return Aim;
        }
        const FVector Q=Nodes[Next].Point;
        const double Length=FVector::Dist2D(Q,P);
        if(!bPinned&&Distance+Length>=LookAhead)
        {
            const FVector Dir=(Q-P).GetSafeNormal2D();
            const FVector Left(Dir.Y,-Dir.X,0.);
            Aim=P+Dir*FMath::Clamp(LookAhead-Distance,0.,Length)+Left*165.;
            bPinned=true;
        }
        Distance+=Length;
        Index=Next;
    }
    // A malformed cycle cannot keep the player tick in the loop.
    return End;
}

void AEBMMeridianCar::UpdateCourier(double Dt,bool bUse)
{
    using namespace MeridianDrive;
    if(Stops.IsEmpty()||Route.IsEmpty()) return;
    const FVector Feet=GetActorLocation()-FVector(0,0,Ride);
    auto At=[&](const FVector& Pad)
    {
        return !bFlying&&FMath::Abs(Speed)<Slow&&FVector::Dist2D(Feet,Pad)<ServiceRadius&&
               FMath::Abs(Feet.Z-Pad.Z)<75;
    };
    bChargingHere=false;
    for(const auto& Stop:Stops)
    {
        if(At(Stop.Street)||(Stop.bHasRoof&&At(Stop.Roof)))
        {
            bChargingHere=true;
            Charge=FMath::Min(100.,Charge+Dt*14.);
            break;
        }
    }
    if(!bUse) return;
    if(!At(Goal()))
    {
        Note(TEXT("Stop inside the marked bay to transfer"));
        return;
    }
    const double Now=GetWorld()->GetTimeSeconds();
    if(Destination==INDEX_NONE)
    {
        Destination=0;
        DispatchTime=Now;
        Note(bFlightKit?TEXT("Medical relay   |   Land at the four marked roofs"):
                        TEXT("Local delivery   |   Follow the street stops"));
        return;
    }
    ++Destination;
    if(Route.IsValidIndex(Destination))
    {
        Note(FString::Printf(TEXT("Delivered   |   Next stop %s"),*Stops[Route[Destination]].Name));
        return;
    }
    const double Seconds=Now-DispatchTime;
    if(PersonalBest<=0||Seconds<PersonalBest) PersonalBest=Seconds;
    ++Deliveries;
    Charge=100;
    Destination=INDEX_NONE;
    Note(FString::Printf(TEXT("Run %d delivered   %.1f s   |   Best %.1f s"),Deliveries,Seconds,PersonalBest),6);
}

void AEBMMeridianCar::Note(const FString& Text,double ForSeconds)
{
    Message=Text;
    MessageUntil=GetWorld()->GetTimeSeconds()+ForSeconds;
    DisplayIn=0;
}

void AEBMMeridianCar::Display()
{
    if(Stops.IsEmpty()) return;
    const FVector From=GetActorLocation();
    const FVector Delta=Goal()+FVector(0,0,MeridianDrive::Ride)-From;
    double Metres=0;
    const FVector Aim=StreetAim(Metres);
    const double Turn=FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw,(Aim-From).Rotation().Yaw);
    const TCHAR* Direction=FMath::Abs(Turn)>135?TEXT("turn back"):
        (FMath::Abs(Turn)<12?TEXT("ahead"):(Turn>0?TEXT("right"):TEXT("left")));
    FString Prompt;
    const bool bActive=Route.IsValidIndex(Destination);
    if(GetWorld()->GetTimeSeconds()<MessageUntil) Prompt=Message;
    else if(Delta.Size2D()<MeridianDrive::ServiceRadius&&FMath::Abs(Delta.Z)<75&&!bFlying)
        Prompt=bActive?TEXT("Brake then E   |   Transfer cargo"):TEXT("E   |   Start a delivery   F   |   Exit");
    else if(!bActive)
        Prompt=FString::Printf(TEXT("F exit   |   Relay Works %.0f m %s"),Metres,Direction);
    else
    {
        const auto& Stop=Stops[Route[Destination]];
        if(bFlightKit)
            Prompt=FString::Printf(TEXT("%s%s   %.0f m %s   %+.0f m height"),
                *Stop.Name,Stop.bHasRoof?TEXT(" roof"):TEXT(""),Metres,Direction,Delta.Z*.01);
        else
            Prompt=FString::Printf(TEXT("%s   |   %s   %.0f m by road"),Direction,*Stop.Name,Metres);
    }
    const TCHAR* Mode=bFlying?TEXT("AIR"):(bFlightKit?TEXT("SKYLARK"):TEXT("SWIFT"));
    const FString Panel=FString::Printf(TEXT("%s    %.0f km/h    %.0f%% %s\n%s"),Mode,
        FMath::Abs(Speed)*.036,Charge,bChargingHere?TEXT("charging"):TEXT(""),*Prompt);
    Instruments->SetText(FText::FromString(Panel));
}

void AEBMMeridianCar::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=Pilot.Get();
    if(!HasAuthority()||DeltaSeconds<=0) return;
    if(!IsValid(Driver)||!PC||PC->GetPawn()!=Driver.Get()||Driver->GetAttachParentActor()!=this)
    {
        // Never possess another pawn or leave the original driver hidden.
        Restore(EntryTransform,PC);
        return;
    }
    const bool bExit=PC->WasInputKeyJustPressed(EKeys::F)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right);
    const bool bUse=PC->WasInputKeyJustPressed(EKeys::E)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left);
    if(!bFreshKeys)
        bFreshKeys=!PC->IsInputKeyDown(EKeys::F)&&!PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Right);
    else if(bExit) { TryExit(*PC); return; }

    const double Dt=FMath::Min(double(DeltaSeconds),.125);
    const double Throttle=MeridianDrive::Axis(*PC,EKeys::W,EKeys::S,EKeys::Gamepad_LeftY);
    const double Steer=MeridianDrive::Axis(*PC,EKeys::D,EKeys::A,EKeys::Gamepad_LeftX);
    const double Lift=double(PC->IsInputKeyDown(EKeys::SpaceBar)||PC->IsInputKeyDown(EKeys::Gamepad_RightShoulder))-
                      double(PC->IsInputKeyDown(EKeys::LeftControl)||PC->IsInputKeyDown(EKeys::Gamepad_LeftShoulder));
    const bool bBrake=PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom);
    const int32 Steps=FMath::Max(1,FMath::CeilToInt(Dt*90.));
    for(int32 I=0;I<Steps;++I) Step(Dt/Steps,Throttle,Steer,Lift,bBrake);
    UpdateCourier(Dt,bUse);

    // A single set of wheel assemblies rotates into lift fans in the air.
    WheelAngle=FMath::Fmod(WheelAngle+(bFlying?980.:Speed*180./(PI*34.))*Dt,360.);
    const bool bFold=!bFlying||(Lift<0&&FMath::Abs(Speed)<270&&[&]()
    {
        FHitResult Surface;
        return FloorAt(GetActorLocation(),0,360,Surface)&&
            Surface.GetActor()->ActorHasTag(TEXT("Meridian_Landable"));
    }());
    FanTilt=MeridianDrive::Approach(FanTilt,bFold?0.:90.,Dt*220.);
    for(int32 I=0;I<Wheels.Num();++I)
    {
        auto* Wheel=Wheels[I].Get();
        const double Side=I%2?1.:-1.;
        const double Tilt=Side*FanTilt;
        const double Extension=FMath::Sin(FMath::DegreesToRadians(FanTilt));
        Wheel->SetRelativeLocation(FVector(I<2?145:-145,Side*(94.+31.*Extension),-49.+17.*Extension));
        const FQuat Spin(FVector::RightVector,FMath::DegreesToRadians(WheelAngle));
        Wheel->SetRelativeRotation(FRotator(0,I<2&&!bFlying?Steer*22.:0.,Tilt).Quaternion()*Spin);
    }
    Body->SetRelativeRotation(FRotator(bFlying?Climb*.002:0,0,bFlying?-Steer*7.:0));
    float DX=0,DY=0;
    if(PC->IsInputKeyDown(EKeys::RightMouseButton)) PC->GetInputMouseDelta(DX,DY);
    const double ViewX=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX);
    const double ViewY=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
    const bool bLook=PC->IsInputKeyDown(EKeys::RightMouseButton)||FMath::Abs(ViewX)+FMath::Abs(ViewY)>.15;
    if(bLook)
    {
        CameraYaw=FMath::UnwindDegrees(CameraYaw+DX*.25+ViewX*Dt*122.);
        CameraPitch=FMath::Clamp(CameraPitch-DY*.2-ViewY*Dt*72.,-78.,16.);
    }
    else
    {
        CameraYaw=MeridianDrive::Approach(CameraYaw,0.,Dt*150.);
        CameraPitch=MeridianDrive::Approach(CameraPitch,bFlying?-23.:-14.,Dt*38.);
    }
    Boom->SetRelativeRotation(FRotator(CameraPitch,CameraYaw,0));
    if(PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)) Boom->TargetArmLength-=65;
    if(PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)) Boom->TargetArmLength+=65;
    Boom->TargetArmLength=FMath::Clamp(Boom->TargetArmLength,420.f,1400.f);
    DisplayIn-=Dt;
    if(DisplayIn<=0) { Display(); DisplayIn=.10; }
}
