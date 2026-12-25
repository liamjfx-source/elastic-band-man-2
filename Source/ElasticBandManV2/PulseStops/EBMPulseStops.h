#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EBMPulseStops.generated.h"

class AEBMCharacter;
class AEBMMeridianCity;
class UStaticMesh;
class UStaticMeshComponent;

// The directory belongs to the child geometry. Positions are the actual
// star-chart columns admitted into that bake, in city-local centimetres.
UCLASS()
class ELASTICBANDMANV2_API AEBMPulseStops final : public AActor
{
    GENERATED_BODY()
public:
    AEBMPulseStops();
    UPROPERTY(EditInstanceOnly, Category="Pulse") TArray<FVector> Columns;
    UPROPERTY(EditInstanceOnly, Category="Pulse") TArray<float> Angles;
    UPROPERTY(EditInstanceOnly, Category="Pulse") TArray<FString> Streets;
    UPROPERTY(EditInstanceOnly, Category="Pulse") TArray<FString> Cells;
    UPROPERTY(EditInstanceOnly, Category="Pulse") TObjectPtr<UStaticMesh> PointerArt;
    UPROPERTY(EditInstanceOnly, Category="Pulse") TObjectPtr<UStaticMesh> ParcelArt;

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    static AEBMPulseStops* Directory(AEBMCharacter& H);
    int32 Closest(AEBMCharacter& H,double Limit) const;
    bool Counter(AEBMCharacter& H,int32 I) const;
    int32 Destination(AEBMCharacter& H,int32 I,FVector& Door) const;
    FTransform Frame(int32 I) const;
    FString Buy(AEBMCharacter& H,int32 I,const FString& Pick);
    bool Pending() const {return Vend>=0.;}

private:
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Pointer;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Parcel;
    TWeakObjectPtr<AEBMMeridianCity> City;
    TWeakObjectPtr<AEBMCharacter> Customer;
    FGuid Ticket;
    double Vend=-1.,Scan=0.;
    int32 Active=INDEX_NONE;
    bool Valid=false;
    bool Live(const AEBMCharacter& H) const;
    bool Built(AEBMCharacter& H,int32 I) const;
};

