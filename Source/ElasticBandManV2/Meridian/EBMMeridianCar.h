#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EBMMeridianCar.generated.h"

class AEBMCharacter;
class APlayerController;
class UBoxComponent;
class UCameraComponent;
class UPointLightComponent;
class USpringArmComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

struct FMeridianStop
{
    FString Name;
    FVector Street=FVector::ZeroVector;
    FVector Roof=FVector::ZeroVector;
    bool bHasRoof=false;
};

struct FMeridianRoadNode
{
    FVector Point=FVector::ZeroVector;
    int32 Next[6]={-1,-1,-1,-1,-1,-1};
};

// The player keeps one possessed character for the entire trip. Only the
// camera, seat and active input context change while piloting.
UCLASS()
class ELASTICBANDMANV2_API AEBMMeridianCar : public AActor
{
    GENERATED_BODY()
public:
    AEBMMeridianCar();
    virtual void Tick(float DeltaSeconds) override;
    static bool Drives(const APlayerController& PC);
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void SetFleet(bool bCanFly,UStaticMesh* BodyMesh,UStaticMesh* WheelMesh,
                  const TArray<FMeridianStop>& Stations,double CeilingZ,
                  TSharedPtr<const TArray<FMeridianRoadNode>> Network);
    bool Board(AEBMCharacter& Player,APlayerController& PC);
    bool Available() const { return !Driver&&!bFlying; }
    bool CanFly() const { return bFlightKit; }

private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Hull;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> Boom;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Instruments;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> LiftGlow;
    UPROPERTY(Transient) TObjectPtr<AEBMCharacter> Driver;
    UPROPERTY(Transient) TWeakObjectPtr<APlayerController> Pilot;
    FTransform EntryTransform;
    bool bCharacterTick=true;
    bool bInputHeld=false;
    bool bFlightKit=false;
    bool bFlying=false;
    bool bFreshKeys=false;
    double FlightCeiling=0;
    double Speed=0,Climb=0,Charge=100,WheelAngle=0,FanTilt=0;
    double CameraYaw=0,CameraPitch=-14;
    double DisplayIn=0,MessageUntil=0;
    FString Message;
    TArray<FMeridianStop> Stops;
    TArray<int32> Route;
    TSharedPtr<const TArray<FMeridianRoadNode>> Roads;
    int32 Destination=INDEX_NONE;
    double DispatchTime=0;
    double PersonalBest=0;
    int32 Deliveries=0;
    bool bChargingHere=false;

    bool FloorAt(const FVector& Centre,double Above,double Below,FHitResult& Hit) const;
    bool Support(const FVector& Centre,const FRotator& Facing,double Reach,
                 bool bLanding,double& FloorHeight) const;
    bool RoomForTurn(const FRotator& Facing) const;
    bool MoveSwept(const FVector& Delta);
    void Step(double Dt,double Throttle,double Steer,double Lift,bool bBrake);
    bool FindExit(FVector& Spot) const;
    void TryExit(APlayerController& PC);
    void Restore(const FTransform& Transform,APlayerController* PC);
    void UpdateCourier(double Dt,bool bUse);
    void Display();
    void Note(const FString& Text,double ForSeconds=2.4);
    FVector Goal() const;
    FVector StreetAim(double& Metres) const;
};
