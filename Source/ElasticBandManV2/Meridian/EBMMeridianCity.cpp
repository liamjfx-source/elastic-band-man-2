#include "EBMMeridianCity.h"
#include "../EBMWorld.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace MeridianServices
{
bool Point(const TSharedPtr<FJsonValue>& Value,FVector& Out,double Height)
{
    const TArray<TSharedPtr<FJsonValue>>* Pair=nullptr;
    if(!Value||!Value->TryGetArray(Pair)||Pair->Num()!=2) return false;
    double X=0,Y=0;
    if(!(*Pair)[0]->TryGetNumber(X)||!(*Pair)[1]->TryGetNumber(Y)||
       !FMath::IsFinite(X)||!FMath::IsFinite(Y)||X<0||X>2640||FMath::Abs(Y)>1040) return false;
    Out=FVector(X,Y,Height)*100.;
    return true;
}

FTransform Sample(const FMeridianAirRoute& Route,double Offset)
{
    const double Arc=FMath::Fmod(Offset,Route.Distance.Last());
    int32 Start=0,End=Route.Distance.Num()-1;
    while(End-Start>1)
    {
        const int32 Mid=(Start+End)/2;
        if(Route.Distance[Mid]>Arc) End=Mid;
        else Start=Mid;
    }
    const double Alpha=(Arc-Route.Distance[Start])/(Route.Distance[End]-Route.Distance[Start]);
    const FVector A=Route.Path[Start],B=Route.Path[End];
    const FVector Before=Route.Path[Start==0?Route.Path.Num()-2:Start-1];
    const FVector After=Route.Path[End==Route.Path.Num()-1?1:End+1];
    const FVector Dir=FMath::Lerp((B-Before).GetSafeNormal(),(After-A).GetSafeNormal(),Alpha);
    return FTransform(Dir.Rotation(),FMath::Lerp(A,B,Alpha));
}
}

AEBMMeridianCity::AEBMMeridianCity()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    auto* Origin=CreateDefaultSubobject<USceneComponent>(TEXT("Survey origin"));
    SetRootComponent(Origin);
    Traffic=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Commuter services"));
    Traffic->SetupAttachment(Origin);
    Traffic->SetMobility(EComponentMobility::Movable);
    Traffic->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Traffic->SetCastShadow(false);
    Traffic->SetCanEverAffectNavigation(false);
}

bool AEBMMeridianCity::ReadServicePlan()
{
    using MeridianServices::Point;
    TSharedPtr<FJsonObject> Plan;
    const auto Reader=TJsonReaderFactory<>::Create(ServicePlan);
    if(!FJsonSerializer::Deserialize(Reader,Plan)||!Plan) return false;
    const TArray<TSharedPtr<FJsonValue>> *Ground=nullptr,*Air=nullptr;
    double Version=0;
    if(!Plan->TryGetNumberField(TEXT("schema"),Version)||Version!=1||
       !Plan->TryGetArrayField(TEXT("hubs"),Ground)||Ground->Num()!=6||
       !Plan->TryGetArrayField(TEXT("air"),Air)||Air->Num()!=4) return false;
    const TCHAR* Order[]={TEXT("works"),TEXT("market"),TEXT("clinic"),
                          TEXT("exchange"),TEXT("harbour"),TEXT("crown")};
    for(const auto& Data:*Ground)
    {
        const TSharedPtr<FJsonObject>* Obj=nullptr;
        if(!Data||!Data->TryGetObject(Obj)||!Obj||!Obj->IsValid()) return false;
        const auto& Hub=**Obj;
        FMeridianStop Stop;
        FString ID;
        double Z=0,Yaw=0;
        FVector Street,Berth,Centre;
        if(!Hub.TryGetStringField(TEXT("id"),ID)||ID!=Order[Stops.Num()]||
           !Hub.TryGetStringField(TEXT("name"),Stop.Name)||Stop.Name.IsEmpty()||
           !Hub.TryGetNumberField(TEXT("roof"),Z)||!FMath::IsFinite(Z)||Z<0||Z>300||
           !Hub.TryGetNumberField(TEXT("yaw"),Yaw)||!FMath::IsFinite(Yaw)||
           !Point(Hub.TryGetField(TEXT("stop")),Street,0)||
           !Point(Hub.TryGetField(TEXT("berth")),Berth,Z)||
           !Point(Hub.TryGetField(TEXT("centre")),Centre,0)) return false;
        Stop.Street=GetActorTransform().TransformPosition(Street);
        Stop.Roof=GetActorTransform().TransformPosition(Berth);
        Stop.bHasRoof=Z>0;
        if(Stop.bHasRoof!=(Stops.Num()>=2)) return false;
        Stops.Add(Stop);
        Sites.Emplace(FRotator(0,Yaw+GetActorRotation().Yaw,0),GetActorTransform().TransformPosition(Centre));
    }

    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    if(!Plan->TryGetArrayField(TEXT("navigation"),Rows)||Rows->IsEmpty()||Rows->Num()>25000)
        return false;
    StreetNetwork=MakeShared<TArray<FMeridianRoadNode>>();
    StreetNetwork->Reserve(Rows->Num());
    for(const auto& Value:*Rows)
    {
        const TArray<TSharedPtr<FJsonValue>>* Values=nullptr;
        if(!Value||!Value->TryGetArray(Values)||Values->Num()!=8) return false;
        double X=0,Y=0;
        if(!(*Values)[0]->TryGetNumber(X)||!(*Values)[1]->TryGetNumber(Y)||
           !FMath::IsFinite(X)||!FMath::IsFinite(Y)||X<0||X>2640||FMath::Abs(Y)>1040) return false;
        FMeridianRoadNode Node;
        Node.Point=GetActorTransform().TransformPosition(FVector(X*100.,Y*100.,0));
        for(int32 K=0;K<6;++K)
        {
            double Next=-1;
            if(!(*Values)[K+2]->TryGetNumber(Next)||!FMath::IsFinite(Next)||
               Next<-1||Next>=Rows->Num()||FMath::FloorToDouble(Next)!=Next) return false;
            Node.Next[K]=int32(Next);
        }
        StreetNetwork->Add(Node);
    }

    for(const auto& Data:*Air)
    {
        const TSharedPtr<FJsonObject>* Obj=nullptr;
        if(!Data||!Data->TryGetObject(Obj)||!Obj||!Obj->IsValid()) return false;
        const TArray<TSharedPtr<FJsonValue>>* Points=nullptr;
        double Height=0;
        if(!(*Obj)->TryGetNumberField(TEXT("height"),Height)||!FMath::IsFinite(Height)||Height<70||Height>400||
           !(*Obj)->TryGetArrayField(TEXT("path"),Points)||Points->Num()<4||Points->Num()>2048)
            return false;
        FMeridianAirRoute Lane;
        for(const auto& V:*Points)
        {
            FVector Here;
            if(!Point(V,Here,Height)) return false;
            const double Step=Lane.Path.IsEmpty()?0:FVector::Dist(Here,Lane.Path.Last());
            if(!Lane.Path.IsEmpty()&&Step<1) return false;
            Lane.Distance.Add(Lane.Distance.IsEmpty()?0:Lane.Distance.Last()+Step);
            Lane.Path.Add(Here);
        }
        if(!Lane.Path[0].Equals(Lane.Path.Last(),1.)) return false;
        Lane.MetresPerSecond=21.+Routes.Num()*5.;
        Lane.Count=FMath::Clamp(FMath::RoundToInt(FMath::Clamp(AirTrafficScale,0.f,1.f)*
            Lane.Distance.Last()/23500.),0,30);
        Routes.Add(MoveTemp(Lane));
    }
    return true;
}

void AEBMMeridianCity::BeginPlay()
{
    Super::BeginPlay();
    if(!bSiteReleased||GetNetMode()!=NM_Standalone) return;
    if(!SwiftMesh||!SkylarkMesh||!RotorMesh||!ShuttleMesh||!LiftMesh||
       !GetActorScale3D().Equals(FVector::OneVector,.0001)||
       FMath::Abs(GetActorRotation().Roll)>.01||FMath::Abs(GetActorRotation().Pitch)>.01||!ReadServicePlan())
    {
        UE_LOG(LogTemp,Error,TEXT("Meridian service plan, orientation or vehicle meshes unavailable."));
        return;
    }
    Traffic->SetStaticMesh(ShuttleMesh);
    for(auto& Lane:Routes)
    {
        Lane.First=Traffic->GetInstanceCount();
        for(int32 I=0;I<Lane.Count;++I)
            Traffic->AddInstance(MeridianServices::Sample(Lane,Lane.Distance.Last()*I/Lane.Count));
    }
    OpenLifts();
    OpenGarage();
    SetActorTickEnabled(true);
}

void AEBMMeridianCity::OpenGarage()
{
    // The forecourt is clear of the street and its protected cycle tracks.
    // Do not spawn around an obstruction or silently move to a different lot.
    const FTransform& Site=Sites[0];
    for(int32 I=0;I<2;++I)
    {
        const FVector Place=Site.TransformPosition(FVector(-2800,I==0?-480:480,83));
        FActorSpawnParameters Params;
        Params.Owner=this;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
        const FRotator Yaw(0,Site.Rotator().Yaw+180,0);
        auto* Car=GetWorld()->SpawnActor<AEBMMeridianCar>(Place,Yaw,Params);
        if(!Car)
        {
            UE_LOG(LogTemp,Warning,TEXT("Meridian garage bay %d obstructed."),I);
            continue;
        }
        Car->SetFleet(I==1,I==1?SkylarkMesh.Get():SwiftMesh.Get(),RotorMesh,Stops,GetActorLocation().Z+46000,StreetNetwork);
        Cars.Add(Car);
    }
}

void AEBMMeridianCity::OpenLifts()
{
    for(int32 Index=0;Index<Stops.Num();++Index)
    {
        if(!Stops[Index].bHasRoof) continue;
        const auto& Site=Sites[Index];
        FMeridianLift Lift;
        Lift.Bottom=Site.TransformPosition(FVector(-900,-2010,12));
        Lift.Top=FVector(Lift.Bottom.X,Lift.Bottom.Y,Stops[Index].Roof.Z+3);
        Lift.Duration=FMath::Max(6.,(Lift.Top.Z-Lift.Bottom.Z)/800.);
        auto* Deck=NewObject<UBoxComponent>(this);
        Deck->SetMobility(EComponentMobility::Movable);
        Deck->InitBoxExtent(FVector(245,310,5));
        Deck->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        Deck->SetCanEverAffectNavigation(false);
        Deck->SetWorldLocationAndRotation(Lift.Bottom-FVector(0,0,5),Site.GetRotation());
        Deck->RegisterComponent();
        Lift.Deck=Deck;
        LiftDecks.Add(Deck);

        auto* Shell=NewObject<UStaticMeshComponent>(this);
        Shell->SetupAttachment(Deck);
        Shell->SetMobility(EComponentMobility::Movable);
        Shell->SetStaticMesh(LiftMesh);
        Shell->SetRelativeLocation(FVector(0,0,5));
        Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Shell->RegisterComponent();
        Lifts.Add(Lift);
    }
}

void AEBMMeridianCity::MoveTraffic(double Now)
{
    if(Now<NextTraffic||Traffic->GetInstanceCount()==0) return;
    NextTraffic=Now+(AirTrafficScale<.6f?.1:1./30.);
    const int32 Last=Traffic->GetInstanceCount()-1;
    for(const auto& Lane:Routes)
    {
        for(int32 I=0;I<Lane.Count;++I)
        {
            const double At=Lane.Distance.Last()*I/Lane.Count+Now*Lane.MetresPerSecond*100.;
            const int32 Index=Lane.First+I;
            Traffic->UpdateInstanceTransform(Index,MeridianServices::Sample(Lane,At),false,Index==Last,true);
        }
    }
}

void AEBMMeridianCity::MoveLifts(double Dt)
{
    for(auto& Lift:Lifts)
    {
        if(!Lift.bRunning||!IsValid(Lift.Deck)) continue;
        const double Time=FMath::Min(Lift.Duration,Lift.Time+FMath::Min(Dt,.067));
        const double T=Time/Lift.Duration;
        const double S=T*T*(3.-2.*T);
        const FVector Wanted=FMath::Lerp(Lift.Bottom,Lift.Top,Lift.bUp?S:1.-S)-FVector(0,0,5);
        FHitResult Hit;
        Lift.Deck->SetWorldLocation(Wanted,true,&Hit);
        // Stop short of an obstruction and retry the same step after it clears.
        if(Hit.bBlockingHit) continue;
        Lift.Time=Time;
        if(Time>=Lift.Duration)
        {
            Lift.bRunning=false;
            Lift.Deck->ClearMoveIgnoreActors();
        }
    }
}

void AEBMMeridianCity::OnFoot(AEBMCharacter& Hero,APlayerController& PC)
{
    if(Hero.GetAttachParentActor()||Hero.bCharging||Hero.bGrappling||Hero.Bands<=0||
       PC.IsMoveInputIgnored()||PC.IsLookInputIgnored()||!Hero.GetCharacterMovement()->IsMovingOnGround())
       return;

    const FVector Feet=Hero.GetActorLocation()-FVector(0,0,Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const bool Use=PC.WasInputKeyJustPressed(EKeys::F)||PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right);
    const double Now=GetWorld()->GetTimeSeconds();
    const auto Hint=[&](const FString& Text)
    {
        if(LastPrompt!=Text||Now>PromptUntil)
        {
            Hero.Notify(Text);
            LastPrompt=Text;
            PromptUntil=Now+5.;
        }
    };
    // Only the nearest usable vehicle gets a boarding request.
    AEBMMeridianCar* Nearby=nullptr;
    double Best=395.;
    for(const auto& Car:Cars)
    {
        if(!IsValid(Car)||!Car->Available()) continue;
        const double Dist=FVector::Dist(Car->GetActorLocation(),Hero.GetActorLocation());
        if(Dist<Best) { Nearby=Car.Get(); Best=Dist; }
    }
    if(Nearby)
    {
        Hint(Nearby->CanFly()?TEXT("F   |   Drive or fly the Skylark"):TEXT("F   |   Drive the Swift"));
        if(Use&&!Nearby->Board(Hero,PC))
            Hero.Notify(TEXT("Stand clear of the door and finish your current action."));
        return;
    }
    for(auto& Lift:Lifts)
    {
        if(!IsValid(Lift.Deck)||Lift.bRunning) continue;
        const bool Roof=FMath::Abs(Feet.Z-Lift.Top.Z)<60.;
        const bool Street=FMath::Abs(Feet.Z-Lift.Bottom.Z)<60.;
        if((!Roof&&!Street)||FVector::Dist2D(Feet,Lift.Bottom)>535.) continue;
        const FVector Local=Lift.Deck->GetComponentTransform().InverseTransformPosition(Feet);
        const bool bRiding=FMath::Abs(Local.X)<193&&FMath::Abs(Local.Y)<250&&FMath::Abs(Local.Z)<38;
        const bool bHere=Roof==Lift.bUp;
        if(bHere&&!bRiding)
        {
            Hint(TEXT("Stand at the centre of the lift"));
            return;
        }
        Hint(!bHere?TEXT("F   |   Call lift"):(Roof?TEXT("F   |   Street level"):TEXT("F   |   Roof terrace")));
        if(Use)
        {
            if(bRiding)
            {
                Hero.SetBase(Lift.Deck);
                Lift.Deck->IgnoreActorWhenMoving(&Hero,true);
            }
            Lift.bUp=!Lift.bUp;
            Lift.bRunning=true;
            Lift.Time=0;
            Hero.Notify(bRiding?TEXT("Lift moving   |   Stand clear of the edge"):TEXT("Lift called"));
        }
        return;
    }
    LastPrompt.Reset();
}

void AEBMMeridianCity::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    MoveTraffic(GetWorld()->GetTimeSeconds());
    MoveLifts(DeltaSeconds);
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!PC||!PC->IsLocalController()||GetWorld()->IsPaused()) return;
    if(auto* Hero=Cast<AEBMCharacter>(PC->GetPawn())) OnFoot(*Hero,*PC);
}

void AEBMMeridianCity::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Reason==EEndPlayReason::Destroyed||Reason==EEndPlayReason::RemovedFromWorld)
        for(const auto& Car:Cars) if(IsValid(Car)) Car->Destroy();
    Super::EndPlay(Reason);
}
