// Include in the private Four Shores game module only. No service in this
// folder registers itself at startup, loads a map or accesses any save file.
#pragma once
#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "Templates/UniquePtr.h"

class ACharacter;
class UCanvas;
class APlayerController;
class UPrimitiveComponent;
class USkeletalMeshComponent;
class UStaticMesh;

// Resolve from the current FS05 survey. When the surface is an instance,
// record the exact item as well as the component. A component can contain a
// complete city block, so the horizontal and height limits remain mandatory.
struct FFS05SkySurface
{
    TWeakObjectPtr<UPrimitiveComponent> Component;
    int32 Instance = INDEX_NONE;
};

struct FFS05SkyPad
{
    FName Id;
    FString Name;
    FVector Floor = FVector::ZeroVector;
    double Heading = 0.;
    FVector2D HalfSize = FVector2D::ZeroVector;
    TArray<FFS05SkySurface> Surfaces;
    bool bStartWithCar = false;
};

struct FFS05SkySite
{
    // The current private host must positively identify an isolated QA save
    // root. Supplying a command-line flag alone never unlocks a player slot.
    bool bDisposableProfile = false;
    FBox Bounds = FBox(ForceInit);
    TArray<FFS05SkyPad> Pads;
    TArray<FFS05SkySurface> Roads;
    UStaticMesh* Rotor = nullptr;               // existing #101 rotor in cm
    USkeletalMeshComponent* Classic = nullptr;  // current player's visible Coil
};

enum class EFS05SkyReturn : uint8
{
    Dismounted, // validated new physical foot point, host may refresh the anchor
    Cancelled,  // never entered or restored to a verified fallback, keep anchor
    Recover     // pawn missing or no safe return, host must recover before input
};

// Bind these to the same seat/safe-ground owner that protects the FS05 rides.
// Keep the hooks and their captured state alive through Shutdown. All four
// are required. Update runs synchronously on the game thread.
struct FFS05SkyHooks
{
    // Reserve the exclusive seat and freeze the existing safe ground anchor.
    // Check combat, rides, grapple, busy UIs, map and traveller state here.
    TFunction<bool()> BeginSeat;
    // Close the reservation synchronously, including teardown. On Recover,
    // take ownership of the disabled pawn or respawn from the frozen anchor.
    // Never commit an aerial pose or release input to a missing pawn.
    TFunction<void(EFS05SkyReturn)> EndSeat;
    // Resolve the host's current verified fallback in capsule-centre units.
    TFunction<bool(FTransform&)> FindSafeGround;
    // Check district residency, non-colliding details, streamed boundaries,
    // plane and traffic reservations including predicted carrier movement.
    // The radius encloses the car in every orientation.
    TFunction<bool(const FVector&, const FVector&, double)> CorridorClear;
};

struct FFS05SkyFrame
{
    // Pixel coords in the same viewport as the HUD and touch points.
    FVector2D SafeOffset = FVector2D::ZeroVector;
    FVector2D SafeSize = FVector2D::ZeroVector;
    bool bCanBoard = false;    // normal free movement and interaction priority
    bool bSuspended = false;   // modal screen, pause, focus loss or input lock
    bool bUsePressed = false;  // a consumed one-shot from the existing Use lane
    bool bTouchUI = false;     // true before first touch on handheld devices
    bool bGuideOnFoot = false; // only when the city and base HUD allow guidance
    bool bPointerTest = false; // mouse as a single finger in explicit UI tests
    bool bGamepad = false;     // last on-foot device, before an input event here
};

class FFS05SkyFleet final
{
public:
    FFS05SkyFleet();
    ~FFS05SkyFleet();
    FFS05SkyFleet(const FFS05SkyFleet&) = delete;
    FFS05SkyFleet& operator=(const FFS05SkyFleet&) = delete;

    // Opt-in, standalone, disposable FS05 only. Requires -FS05SkylarkQA.
    bool Install(ACharacter& Hero, APlayerController& PC, const FFS05SkySite& Site,
                 FFS05SkyHooks Hooks);
    // Once per processed input frame, before walking, jumping and transport.
    // True consumes the gameplay lane including the final release latch.
    // Run menu, streaming, clocks and normal safe-anchor saves independently.
    bool Update(double Seconds, const FFS05SkyFrame& Frame);
    void Draw(UCanvas& Canvas) const;
    bool Installed() const;
    bool Occupied() const;
    // Supply this to FS05Atlas and the streamer instead of a stale foot point.
    // It is a display position only. Never use it as the save location.
    bool PilotLocation(FVector& Position, double& Heading) const;
    void Suspend();
    void Shutdown();

private:
    struct FImpl;
    TUniquePtr<FImpl> Impl;
    bool bUpdating = false;
    bool bShutdownRequested = false;
};
