#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "EBMSkyTaxi.generated.h"

class AEBMCharacter;
class AEBMSkyTaxi;
class AHUD;
class APlayerController;
class UAnimSequence;
class UCameraComponent;
class UInstancedStaticMeshComponent;
class USkeletalMeshComponent;
class USpringArmComponent;
class UStaticMesh;
class UStaticMeshComponent;

enum class ESkyCabAction : uint8 { Call, Previous, Next, Fly, Skip, Cancel };
DECLARE_MULTICAST_DELEGATE_FourParams(FEBMTaxiArrival,AEBMCharacter&,FName,FName,int32);

// Registered by the admitted Meridian host, never by proximity to a map name.
// Neither the picker nor a passenger is a second pawn, wallet or save slot.
UCLASS()
class ELASTICBANDMANV2_API UEBMSkyTaxiService final : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    static bool Open(AActor& Host,const FString& Plan,UStaticMesh* Rotor,float Density);
    static void Close(AActor& Host);
    static bool Route(APlayerController& PC,bool bCanStart,float Dt);
    static bool Busy(const APlayerController& PC);
    static bool Command(APlayerController& PC,ESkyCabAction Action,bool bCanStart);
    static void Paint(AHUD& HUD,APlayerController& PC);
    FEBMTaxiArrival OnArrived;
    virtual void Deinitialize() override;

private:
    TWeakObjectPtr<AEBMSkyTaxi> Network;
    static AEBMSkyTaxi* Find(const APlayerController& PC);
};

struct FSkyCabPort
{
    FName Key;
    FString Name;
    FTransform Stand;
};

struct FSkyCabLane
{
    TArray<FVector> Points;
    TArray<double> Distances;
    int32 First=0;
    int32 Count=0;
};

UCLASS(NotBlueprintable,NotPlaceable)
class ELASTICBANDMANV2_API AEBMSkyTaxi final : public AActor
{
    GENERATED_BODY()
    friend class UEBMSkyTaxiService;

public:
    AEBMSkyTaxi();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    enum class ETrip : uint8 { Street, Choose, Boarding, Rise, Cross, Lower, Alight, Hold };
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Depot;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Pads;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Fleet;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Hull;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Window;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Door;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USkeletalMeshComponent> Seat;
    UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> Ducts;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> Boom;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> BoardClip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> SitClip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> ExitClip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> LiftClip;

    TArray<FSkyCabPort> Stops;
    TArray<FSkyCabLane> Lanes;
    TWeakObjectPtr<APlayerController> Customer;
    TWeakObjectPtr<AEBMCharacter> Rider;
    TWeakObjectPtr<AActor> OldView;
    FTransform Origin;
    FRotator OldLook=FRotator::ZeroRotator;
    FTransform Start;
    FTransform End;
    FVector StandPoint=FVector::ZeroVector;
    FString ReasonText;
    ETrip Trip=ETrip::Street;
    ETrip Interrupted=ETrip::Street;
    double InterruptedTime=0;
    double InterruptedDuration=0;
    int32 At=INDEX_NONE;
    int32 Goal=INDEX_NONE;
    int32 FlightFrom=INDEX_NONE;
    int32 FlightTo=INDEX_NONE;
    double Altitude=0;
    double Time=0;
    double Duration=0;
    double NextFleet=0;
    double NextAttempt=0;
    double HintUntil=0;
    double Fan=0;
    bool bTravellerTick=false;
    bool bLocked=false;
    bool bReturn=false;
    bool bCabinSet=false;
    bool bAttached=false;
    bool bNeutral=false;
    bool bOffer=false;
    bool bReleaseGuard=false;
    bool bPaid=false;
    bool bFast=false;

    bool Initialise(const FString& Plan,UStaticMesh* Rotor,float Density);
    bool ReadPlan(const FString& Plan);
    void AirTraffic(double Now);
    bool Poll(APlayerController& PC,bool bAllow,float Dt);
    bool Input(APlayerController& PC,ESkyCabAction Action,bool bAllow);
    void Display(AHUD& HUD,APlayerController& PC) const;
    int32 Near(const AEBMCharacter& Hero) const;
    bool Free(const APlayerController& PC,const AEBMCharacter& Hero) const;
    bool Clear(const FVector& A,const FVector& B,const AEBMCharacter& Hero) const;
    bool Corridor(const AEBMCharacter& Hero,int32 From,int32 To) const;
    bool Platform(const AEBMCharacter& Hero,int32 Port,FVector& Feet) const;
    bool Fit(AEBMCharacter& Hero);
    bool Ready(APlayerController& PC,AEBMCharacter& Hero);
    void Choose(int32 Step);
    void SetStage(ETrip Stage);
    bool Board(APlayerController& PC,AEBMCharacter& Hero);
    void Journey(double Dt);
    void Express();
    void Blocked(const FString& Why);
    void Abort();
    void TryAlight();
    void RestoreRider(bool bReturnToEntry);
    void Unlock();
    int32 Price() const;
    void Tell(const FString& Message);
};

