#pragma once
#include "CoreMinimal.h"
#include "UObject/SoftObjectPath.h"

class ACameraActor;
class AStaticMeshActor;
class UDirectionalLightComponent;
class USkyLightComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
struct FStreamableHandle;
class AFS01Visitor;

struct FFS01Stop
{
    FString Id, Kind, Caption, Data;
    FVector Point = FVector::ZeroVector;
    FVector Landing = FVector::ZeroVector;
    double Radius = 0, Heading = 0;
};

struct FFS01Room
{
    FString Name, Item, Activity, Hours;
    int32 Price = 0;
    FVector Door = FVector::ZeroVector;
};

struct FFS01Line
{
    FString Name, Mode;
    TArray<FVector> Points;
};

struct FFS01Pin
{
    FString Id, Name;
    FVector Point = FVector::ZeroVector;
};

struct FFS01Motion
{
    FString Type, Key;
    TWeakObjectPtr<AStaticMeshActor> Actor;
    FVector Pivot = FVector::ZeroVector, Center = FVector::ZeroVector;
    TArray<FVector> Points;
    TArray<double> Distances;
    double Period = 1, Offset = 0;
    bool bLoop = false;
    void Play(double Seconds);
};

struct FFS01Detail
{
    FSoftObjectPath Path;
    FBox Bounds = FBox(ForceInit);
    FVector Pivot = FVector::ZeroVector;
    TSharedPtr<FStreamableHandle> Request;
    TWeakObjectPtr<AStaticMeshActor> Display;
    bool bFailed = false;
    void Unload();
};

struct FFS01Mount
{
    FString Target;
    int32 Index = INDEX_NONE;
    FVector Offset = FVector::ZeroVector;
    FQuat Look = FQuat::Identity;
    TWeakObjectPtr<AStaticMeshActor> Body;
};

struct FFS01Trip
{
    TArray<FFS01Stop> Stops;
    TArray<FFS01Pin> Pins;
    TArray<FFS01Line> Lines;
    TMap<FString, FFS01Room> Rooms;
    TArray<FFS01Motion> Rides;
    TArray<FFS01Detail> Details;
    TMap<FName,TWeakObjectPtr<UMaterialInstanceDynamic>> Materials;
    TWeakObjectPtr<UDirectionalLightComponent> Sun;
    TWeakObjectPtr<USkyLightComponent> Fill;
    TArray<TWeakObjectPtr<ACameraActor>> Cameras;
    TArray<FString> CameraLabels;
    TArray<FFS01Mount> Mounts;
    TArray<FString> Book;
    TSet<FString> Purchases, Stamps;
    FVector Refuge = FVector::ZeroVector;
    FVector Home = FVector::ZeroVector;
    FRotator HomeLook = FRotator::ZeroRotator;
    FString Notice, Goal, Cap, Shoes, Below;
    double Seconds = 0, Night = 0, Until = 0, NextDetail = 0, NextCut = 0, LastLook = -1;
    int32 View = INDEX_NONE, Aerial = INDEX_NONE, At = INDEX_NONE, Page = 0;
    // Trial credit belongs only to this disposable session.
    int32 Coins = 24, Logs = 0, Timber = 0;
    bool bMap = false, bEve = false, bBike = false, bStampsDone = false;
    bool bLoaded = false, bQuiet = false;
    bool Open(UWorld& World);
    void RegisterShape(UStaticMeshComponent& Mesh);
    void Update(UWorld& World,const FVector& Observer,const FVector& Velocity,float Dt);
    void Stream(UWorld& World, const FVector& Observer, const FVector& Velocity);
    void Close();
    void Say(const FString& What, double Duration = 4.0);
    int32 Nearby(AFS01Visitor& Visitor) const;
    const FFS01Stop* Stop(const FString& Id) const;
    FString Prompt(int32 Index) const;
    FVector GuidePoint() const;
    FString Destination() const;
    void Advance();
};
