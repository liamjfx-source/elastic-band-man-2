#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EBMAssetShowroom.generated.h"

class ATextRenderActor;
struct FStreamableHandle;

UCLASS()
class ELASTICBANDMANV2_API UEBMAssetShowroom : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    bool ShouldCreateSubsystem(UObject* Outer) const override;
    void Tick(float DeltaTime) override;
    TStatId GetStatId() const override;
    void Deinitialize() override;
    void DrawOverlay(class AHUD& HUD,class APlayerController& PC,float W,float H,class UFont* Font) const;
private:
    struct FItem { FString Path, Name, Id; bool bSkeletal=false; };
    struct FRoom { FString Name; TArray<FItem> Items; int32 Page=0; };
    struct FExhibit { FString Id,Name,Path,Meta; FVector Spot; };
    TArray<FRoom> Rooms;
    TArray<FExhibit> Exhibits;
    TArray<TWeakObjectPtr<AActor>> Spawned;
    TArray<TWeakObjectPtr<ATextRenderActor>> Labels;
    TSharedPtr<FStreamableHandle> Loading;
    TWeakObjectPtr<ATextRenderActor> Header;
    TWeakObjectPtr<AActor> CeilingHost;
    FVector Origin=FVector::ZeroVector;
    int32 Active=-1, Generation=0, LastPad=0, SmokeStep=0;
    double NextUpdate=0., StartTime=0.;
    bool bInit=false,bFailed=false;
    TSet<FString> Picked;
    bool Init();
    FVector RoomCenter(int32 Index) const;
    FVector Slot(int32 Room,int32 Index) const;
    void Clear();
    void Display(int32 Room,int32 Page);
    void Complete(int32 Token,int32 Room,int32 Page);
    ATextRenderActor* Label(const FString& Text,const FVector& Point,float Size,FColor Color);
    void Pick(const FVector& Player);
};
