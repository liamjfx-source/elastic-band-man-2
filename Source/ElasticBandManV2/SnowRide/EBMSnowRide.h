// Private Classic Coil include. Requires the #96 implementation of #92.
#pragma once
#include "../SkiMotion/CoilSkiSignals.h"
#include "../EBMSkiEquipment.h"
#include "EBMSnowBoard.h"

class AEBMCharacter;
class UAnimInstance;
namespace EBMSnow
{
using FParts=TWeakObjectPtr<UStaticMeshComponent>[2][6];
EBMSkiEquipment::Kit Kit(const AEBMCharacter& Hero);
void Hide(const FParts& Bits);
void Stow(AEBMCharacter& Hero);
void Seat(AEBMCharacter& Hero,USkinnedMeshComponent* Rider,AActor* Carrier,CoilSki::Ride Kind,
          double Elapsed,double BoardSeconds=0.,double Rising=-1.,bool Cleared=false);

// One per existing UEBMCoilAnim. One additional instance on the actual
// temporary seat, with no standing Drive, kit, facial or gameplay ownership.
class FHost
{
    CoilSki::FDriver Driver;
    TWeakObjectPtr<USkeletalMeshComponent> Mesh;
    TWeakObjectPtr<UEBMSnowBoard> Board;
    FVector LastPosition=FVector::ZeroVector;
    FGuid LastSession;
    uint64 Observed=MAX_uint64, Presented=MAX_uint64;
    bool bRider=false,bLive=false,bMovingKit=false,bFresh=true;

public:
    bool Start(USkeletalMeshComponent* Body,bool bSeat=false);
    bool Passenger() const {return bRider;}
    bool Active() const {return bLive;}
    bool Follow(UAnimInstance& Owner,AEBMCharacter& Hero,const FParts& Parts,bool Mounted,
                float Forward,float Right,bool Brake,bool ExternalHold,float Lip,float Dt);
    void Capture(CoilSki::FOverlay& Layer,bool bBodyBusy);
    void ObserveSeat(const CoilSki::Seat& State);
    void Present();
    void Stow();
    void Release();
};
}

