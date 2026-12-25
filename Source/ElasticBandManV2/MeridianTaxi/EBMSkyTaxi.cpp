#include "EBMSkyTaxi.h"

#include "../EBMWorld.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/UnrealType.h"

namespace SkyCab
{
    static bool Released(const AActor* Host)
    {
        if(!IsValid(Host) || !Host->IsActorTickEnabled() || Host->GetNetMode()!=NM_Standalone)
            return false;
        // The #101 host owns this gate and can withdraw it at runtime.
        const auto* Flag=FindFProperty<FBoolProperty>(Host->GetClass(),TEXT("bSiteReleased"));
        return Flag && Flag->GetPropertyValue_InContainer(Host);
    }

    static UStaticMesh* Model(const TCHAR* Id)
    {
        return LoadObject<UStaticMesh>(nullptr,
            *FString::Printf(TEXT("/Game/Generated/MeridianTaxi/T01/SM_%s.SM_%s"),Id,Id));
    }

    static UAnimSequence* Animation(const TCHAR* Id,bool bSki)
    {
        const FString Folder=bSki ? TEXT("/Game/Characters/ClassicCoil/Ski/") :
                                    TEXT("/Game/Characters/ClassicCoil/");
        const FString Path=Folder+Id+TEXT(".")+Id;
        auto* Clip=LoadObject<UAnimSequence>(nullptr,*Path,nullptr,LOAD_NoWarn);
        return IsValid(Clip) && Clip->GetPathName()==Path ? Clip : nullptr;
    }

    static bool ReadXY(const TSharedPtr<FJsonValue>& Value,double Z,FVector& Out)
    {
        const TArray<TSharedPtr<FJsonValue>>* Point=nullptr;
        double X=0,Y=0;
        if(!Value || !Value->TryGetArray(Point) || Point->Num()!=2 ||
           !(*Point)[0]->TryGetNumber(X) || !(*Point)[1]->TryGetNumber(Y) ||
           !FMath::IsFinite(X) || !FMath::IsFinite(Y) || X<0 || X>2640 || FMath::Abs(Y)>1040)
            return false;
        Out=FVector(X*100.,Y*100.,Z);
        return true;
    }

    static FTransform Sample(const FSkyCabLane& L,double Along)
    {
        const double U=FMath::Fmod(Along,L.Distances.Last());
        int32 A=0,B=L.Points.Num()-1;
        while(B-A>1)
        {
            const int32 M=(A+B)/2;
            if(L.Distances[M]>U) B=M;
            else A=M;
        }
        const double T=(U-L.Distances[A])/(L.Distances[B]-L.Distances[A]);
        const FVector Left=L.Points[(A==0)?L.Points.Num()-2:A-1];
        const FVector Right=L.Points[(B==L.Points.Num()-1)?1:B+1];
        const FVector Forward=FMath::Lerp((L.Points[B]-Left).GetSafeNormal(),
                                           (Right-L.Points[A]).GetSafeNormal(),T);
        return FTransform(Forward.Rotation(),FMath::Lerp(L.Points[A],L.Points[B],T));
    }
}

bool UEBMSkyTaxiService::Open(AActor& Host,const FString& Plan,UStaticMesh* Rotor,float Density)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMMeridianTaxis")) ||
       !SkyCab::Released(&Host) || !IsValid(Rotor) || !Host.GetWorld()) return false;
    auto* Service=Host.GetWorld()->GetSubsystem<UEBMSkyTaxiService>();
    if(!Service || Service->Network.IsValid()) return false;
    FActorSpawnParameters Params;
    Params.ObjectFlags|=RF_Transient;
    Params.Owner=&Host;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Taxi=Host.GetWorld()->SpawnActor<AEBMSkyTaxi>(Host.GetActorLocation(),Host.GetActorRotation(),Params);
    if(!Taxi) return false;
    if(!Taxi->Initialise(Plan,Rotor,Density))
    {
        Taxi->Destroy();
        UE_LOG(LogTemp,Warning,TEXT("Meridian taxi assets, stops or air routes unavailable"));
        return false;
    }
    Service->Network=Taxi;
    return true;
}

void UEBMSkyTaxiService::Close(AActor& Host)
{
    if(auto* Service=Host.GetWorld()->GetSubsystem<UEBMSkyTaxiService>())
        if(auto* Taxi=Service->Network.Get();Taxi && Taxi->GetOwner()==&Host)
        {
            Service->Network.Reset();
            Taxi->Destroy();
        }
}

void UEBMSkyTaxiService::Deinitialize()
{
    Network.Reset();
    OnArrived.Clear();
    Super::Deinitialize();
}

AEBMSkyTaxi* UEBMSkyTaxiService::Find(const APlayerController& PC)
{
    auto* W=PC.GetWorld();
    auto* Service=W?W->GetSubsystem<UEBMSkyTaxiService>():nullptr;
    return Service?Service->Network.Get():nullptr;
}

bool UEBMSkyTaxiService::Route(APlayerController& PC,bool bCanStart,float Dt)
{
    auto* T=Find(PC);
    return T && PC.IsLocalController() && T->Poll(PC,bCanStart,Dt);
}

bool UEBMSkyTaxiService::Command(APlayerController& PC,ESkyCabAction Action,bool bCanStart)
{
    auto* T=Find(PC);
    return T && PC.IsLocalController() && T->Input(PC,Action,bCanStart);
}

bool UEBMSkyTaxiService::Busy(const APlayerController& PC)
{
    const auto* T=Find(PC);
    return T && T->Customer.Get()==&PC && T->Trip!=AEBMSkyTaxi::ETrip::Street;
}

void UEBMSkyTaxiService::Paint(AHUD& HUD,APlayerController& PC)
{
    if(auto* T=Find(PC)) T->Display(HUD,PC);
}

AEBMSkyTaxi::AEBMSkyTaxi()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    Depot=CreateDefaultSubobject<USceneComponent>(TEXT("City reference"));
    SetRootComponent(Depot);
    auto Visual=[](UStaticMeshComponent* C,USceneComponent* Parent)
    {
        C->SetupAttachment(Parent);
        C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
    };
    Pads=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Taxi stands"));
    Fleet=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Passing cabs"));
    Visual(Pads,Depot); Visual(Fleet,Depot);
    Fleet->SetCastShadow(false);
    Fleet->SetCullDistances(240000,340000);
    Pads->SetCastShadow(false);
    Hull=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Passenger cabin"));
    Window=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Panoramic windows"));
    Door=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Boarding door"));
    Visual(Hull,Depot); Visual(Window,Hull); Visual(Door,Hull);
    Window->SetCastShadow(false);
    for(int32 I=0;I<4;++I)
    {
        auto* D=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Fan%d"),I));
        Visual(D,Hull);
        D->SetRelativeLocation(FVector(I<2?173:-173,I%2?151:-151,-39));
        D->SetRelativeScale3D(FVector(1.61));
        D->SetRelativeRotation(FRotator(0,0,90));
        Ducts.Add(D);
    }
    Seat=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Classic Coil passenger"));
    Seat->SetupAttachment(Hull);
    Seat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Seat->SetCanEverAffectNavigation(false);
    Boom=CreateDefaultSubobject<USpringArmComponent>(TEXT("Passenger orbit"));
    Boom->SetupAttachment(Hull);
    Boom->SetRelativeLocation(FVector(0,0,122));
    Boom->TargetArmLength=1020.f;
    Boom->SetRelativeRotation(FRotator(-16,139,0));
    Boom->bDoCollisionTest=true;
    Boom->ProbeSize=19.f;
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("City view"));
    Camera->SetupAttachment(Boom,USpringArmComponent::SocketName);
    Camera->SetFieldOfView(78.f);
    Hull->SetVisibility(false,true);
}

bool AEBMSkyTaxi::ReadPlan(const FString& Plan)
{
    if(Plan.IsEmpty() || Plan.Len()>6000000) return false;
    TSharedPtr<FJsonObject> Root;
    const auto Reader=TJsonReaderFactory<>::Create(Plan);
    const TArray<TSharedPtr<FJsonValue>> *Hubs=nullptr,*Air=nullptr;
    double Version=0;
    if(!FJsonSerializer::Deserialize(Reader,Root) || !Root ||
       !Root->TryGetNumberField(TEXT("schema"),Version) || Version!=1 ||
       !Root->TryGetArrayField(TEXT("hubs"),Hubs) || Hubs->Num()!=6 ||
       !Root->TryGetArrayField(TEXT("air"),Air) || Air->Num()!=4) return false;
    const double Heights[]={92.,171.,276.,352.};
    for(const auto& Value:*Air)
    {
        const TSharedPtr<FJsonObject>* Line=nullptr;
        const TArray<TSharedPtr<FJsonValue>>* Path=nullptr;
        double Height=0;
        if(!Value->TryGetObject(Line) || !Line->IsValid() ||
           !(*Line)->TryGetNumberField(TEXT("height"),Height) || Height!=Heights[Lanes.Num()] ||
           !(*Line)->TryGetArrayField(TEXT("path"),Path) || Path->Num()<4 || Path->Num()>2048)
            return false;
        auto& L=Lanes.AddDefaulted_GetRef();
        for(const auto& Coord:*Path)
        {
            FVector P;
            // A distinct channel 10 m below each #101 traffic centreline.
            if(!SkyCab::ReadXY(Coord,100.*(Height-10.),P)) return false;
            const double Step=L.Points.IsEmpty()?0.:FVector::Dist(P,L.Points.Last());
            if(!L.Points.IsEmpty() && Step<.5) return false;
            L.Distances.Add((L.Distances.IsEmpty()?0.:L.Distances.Last())+Step);
            L.Points.Add(P);
        }
        if(FVector::Dist(L.Points[0],L.Points.Last())>1.) return false;
    }
    static const TCHAR* Keys[]={TEXT("works"),TEXT("market"),TEXT("clinic"),
                               TEXT("exchange"),TEXT("harbour"),TEXT("crown")};
    for(const auto& V:*Hubs)
    {
        const TSharedPtr<FJsonObject>* Hub=nullptr;
        double Yaw=0;
        FString Id,Label;
        FVector Centre;
        if(!V->TryGetObject(Hub) || !Hub->IsValid() ||
           !(*Hub)->TryGetStringField(TEXT("id"),Id) || Id!=Keys[Stops.Num()] ||
           !(*Hub)->TryGetStringField(TEXT("name"),Label) || Label.IsEmpty() || Label.Len()>48 ||
           !(*Hub)->TryGetNumberField(TEXT("yaw"),Yaw) || !FMath::IsFinite(Yaw) ||
           !SkyCab::ReadXY((*Hub)->TryGetField(TEXT("centre")),0,Centre)) return false;
        const FTransform Site(FRotator(0,Yaw,0),Centre);
        FSkyCabPort Stop;
        Stop.Key=FName(*Id);
        Stop.Name=Label;
        // Away from the reserved delivery/charge circles, lift shaft, live
        // traffic and both Skylark/Swift demonstration bays. Check either side.
        bool bFound=false;
        for(double Side:{1.,-1.})
        {
            const FVector Bay=Site.TransformPosition(FVector(-2700,Side*1660.,151));
            bool bClear=true;
            for(const auto& L:Lanes)
            {
                for(int32 I=1;I<L.Points.Num();++I)
                {
                    FVector A=L.Points[I-1],B=L.Points[I];
                    A.Z=B.Z=Bay.Z;
                    if(FMath::PointDistToSegment(Bay,A,B)<920.){bClear=false;break;}
                }
                if(!bClear) break;
            }
            if(!bClear) continue;
            const FRotator Facing(0,Yaw+(Side<0.?180.:0.),0);
            Stop.Stand=FTransform(Facing,Bay)*GetActorTransform();
            bFound=true;
            break;
        }
        if(!bFound) return false;
        Stops.Add(Stop);
    }
    Altitude=GetActorLocation().Z+43800.;
    return true;
}

bool AEBMSkyTaxi::Initialise(const FString& Plan,UStaticMesh* Rotor,float Density)
{
    if(!FMath::IsFinite(Density) || Density<0 || Density>1 || !ReadPlan(Plan)) return false;
    UStaticMesh* Body=SkyCab::Model(TEXT("Aurora"));
    UStaticMesh* Pane=SkyCab::Model(TEXT("Glass"));
    UStaticMesh* Gate=SkyCab::Model(TEXT("Door"));
    UStaticMesh* Stand=SkyCab::Model(TEXT("Stand"));
    UStaticMesh* Small=SkyCab::Model(TEXT("Passing"));
    if(!Body || !Pane || !Gate || !Stand || !Small) return false;
    Hull->SetStaticMesh(Body);
    Window->SetStaticMesh(Pane);
    Door->SetStaticMesh(Gate);
    for(auto& D:Ducts) D->SetStaticMesh(Rotor);
    Pads->SetStaticMesh(Stand);
    Fleet->SetStaticMesh(Small);
    BoardClip=SkyCab::Animation(TEXT("AN_Coil_Ski_CabinBoard"),true);
    SitClip=SkyCab::Animation(TEXT("AN_Coil_Ski_CabinRide"),true);
    ExitClip=SkyCab::Animation(TEXT("AN_Coil_Ski_CabinExit"),true);
    LiftClip=SkyCab::Animation(TEXT("AN_Coil_Lift"),false);
    for(const auto& Place:Stops)
        Pads->AddInstance(Place.Stand,true);
    for(auto& L:Lanes)
    {
        L.First=Fleet->GetInstanceCount();
        L.Count=Density>0 ? FMath::Clamp(FMath::RoundToInt(L.Distances.Last()*Density/39000.),1,18) : 0;
        for(int32 I=0;I<L.Count;++I)
            Fleet->AddInstance(SkyCab::Sample(L,L.Distances.Last()*(I+.4)/L.Count));
    }
    SetActorTickEnabled(true);
    return true;
}

void AEBMSkyTaxi::AirTraffic(double Now)
{
    if(Now<NextFleet) return;
    NextFleet=Now+1./24.;
    const int32 Last=Fleet->GetInstanceCount()-1;
    for(int32 J=0;J<Lanes.Num();++J)
    {
        const FSkyCabLane& L=Lanes[J];
        for(int32 I=0;I<L.Count;++I)
        {
            const double At=Now*(2830.+215.*J)+L.Distances.Last()*(I+.4)/L.Count;
            const int32 Slot=I+L.First;
            Fleet->UpdateInstanceTransform(Slot,SkyCab::Sample(L,At),false,Slot==Last,true);
        }
    }
}

void AEBMSkyTaxi::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!SkyCab::Released(GetOwner()))
    {
        Destroy();
        return;
    }
    AirTraffic(GetWorld()->GetTimeSeconds());
    if(Trip!=ETrip::Street && Trip!=ETrip::Choose) Journey(Dt);
    else if(Trip==ETrip::Choose && (!Customer.IsValid() || !Rider.IsValid() ||
            Customer->GetPawn()!=Rider.Get() || Near(*Rider.Get())!=At)) RestoreRider(false);
}

void AEBMSkyTaxi::EndPlay(const EEndPlayReason::Type Why)
{
    RestoreRider(true);
    Super::EndPlay(Why);
}

