#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "BTESound.generated.h"
class UAudioComponent;
class USoundWave;
class AActor;
namespace bte {class World;struct Director;struct Play;}
struct FBTESpeaker;

UCLASS(Transient)
class BORNTOESCAPE_API UBTESound final : public UObject
{
    GENERATED_BODY()
public:
    bool Prime(AActor* Owner,FString& Error);
    void Begin(const bte::Play& Play);
    void Update(bte::World& World,const bte::Director& Pad,float Delta);
    void Stop();
    double FilmStep(double Clock,double Delta);
    double Mouth(const bte::Play& Play)const;
    FString Caption(const bte::Play& Play)const;
    UFUNCTION() void Progress(const USoundWave* PlayingSoundWave,const float PlaybackPercent);
private:
    UPROPERTY(Transient) TMap<FName,TObjectPtr<USoundWave>> Waves;
    UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> Beds;
    UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> Pool;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Reporter;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Fisherman;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Receiver;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Spool;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Replay;
    TSharedPtr<FBTESpeaker> Speech;
    bool bTape=false,bReplay=false;
    bool bWasIntro=false,bPaused=false,bOffer=false,bRadio=false;
    double Played=0.,Quiet=0.,RadioClock=0.;
    int32 Next=0;
};
