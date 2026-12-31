#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BTEStudio.generated.h"

class UProceduralMeshComponent;
class UMaterialInterface;
class UPointLightComponent;
class USpotLightComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class ULevelSequencePlayer;
class ACineCameraActor;
namespace bte { class World;struct Director;struct Lens; }
struct FBTEScenery;

UCLASS()
class BORNTOESCAPE_API ABTEStudio final : public AActor
{
    GENERATED_BODY()
public:
    ABTEStudio();
    bool Prepare(FString& Error);
    bool Present(const bte::World& Game,const bte::Director& Pad,double Vocal,float Dt,FString& Error);
    void StopFilm();
    FTransform CameraPose=FTransform::Identity;
    float Angle=75.f;
private:
    TSharedPtr<FBTEScenery> Scenery;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInterface>> Surfaces;
    UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> Fixed;
    UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> Contact;
    UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> LocalLights;
    UPROPERTY(Transient) TArray<TObjectPtr<USpotLightComponent>> Projectors;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Rim;
    UPROPERTY(Transient) TObjectPtr<UDirectionalLightComponent> KeyLight;
    UPROPERTY(Transient) TObjectPtr<UDirectionalLightComponent> SkyFill;
    UPROPERTY(Transient) TObjectPtr<UExponentialHeightFogComponent> Mist;
    UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> Feed;
    UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> Picture;
    UPROPERTY(Transient) TObjectPtr<ULevelSequencePlayer> Film;
    UPROPERTY(Transient) TObjectPtr<ACineCameraActor> Cinema;
    void Illuminate(const bte::World& Game,const bte::Director& Pad,double Vocal);
    bool Shoot(const bte::World& Game,const bte::Director& Pad,FString& Error);
};
