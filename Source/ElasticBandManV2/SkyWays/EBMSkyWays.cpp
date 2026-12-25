#include "EBMSkyWays.h"
#include "../MeridianTaxi/EBMSkyTaxi.h"
#include "../Environment/EBMDayNightCycle.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/UnrealType.h"

namespace EBMAirSigns
{
static bool Released(AActor& Taxi)
{
    const auto* Host=Taxi.GetOwner();
    if(!IsValid(Host) || !Host->IsActorTickEnabled() || !Taxi.IsActorTickEnabled() ||
       Taxi.GetNetMode()!=NM_Standalone || Taxi.GetWorld()!=Host->GetWorld() ||
       !Taxi.GetActorScale3D().Equals(FVector::OneVector,.001) ||
       !Taxi.GetActorTransform().Equals(Host->GetActorTransform(),.01)) return false;
    const auto* Flag=FindFProperty<FBoolProperty>(Host->GetClass(),TEXT("bSiteReleased"));
    return Flag && Flag->GetPropertyValue_InContainer(Host);
}

static bool AirSpace(AActor& Taxi,const FTransform& Centre,const FVector& Size)
{
    if(Centre.ContainsNaN()) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMTransitLight),false,&Taxi);
    Q.MobilityType=EQueryMobilityType::Static;
    const auto Box=FCollisionShape::MakeBox(Size*.5);
    auto* W=Taxi.GetWorld();
    for(const auto Channel:{ECC_Pawn,ECC_Vehicle,ECC_Visibility})
        if(W->OverlapBlockingTestByChannel(Centre.GetLocation(),Centre.GetRotation(),Channel,Box,Q)) return false;
    return true;
}

// The same cumulative centimetres as the passing cab. Derive a short
// tangent from a chord and leave out tight corners instead of cutting them.
static FVector At(const FSkyCabLane& Lane,double Distance)
{
    const double Length=Lane.Distances.Last();
    const double Arc=FMath::Fmod(Distance+Length,Length);
    int32 A=0,B=Lane.Points.Num()-1;
    while(B-A>1)
    {
        const int32 K=(A+B)/2;
        if(Lane.Distances[K]>Arc) B=K;
        else A=K;
    }
    return FMath::Lerp(Lane.Points[A],Lane.Points[B],
        (Arc-Lane.Distances[A])/(Lane.Distances[B]-Lane.Distances[A]));
}

static void MarkLane(AEBMSkyTaxi& Taxi,UInstancedStaticMeshComponent& Marks,
                     const FSkyCabLane& Lane,bool bReduced)
{
    const double Length=Lane.Distances.Last();
    const int32 N=FMath::Min<int32>(bReduced?34:88,FMath::FloorToInt(Length/(bReduced?12300.:4890.)));
    for(int32 I=0;I<N;++I)
    {
        const double Arc=Length*(I+.5)/N;
        const FVector P=At(Lane,Arc);
        const FVector A=At(Lane,Arc-1110.);
        const FVector B=At(Lane,Arc+1110.);
        if(FVector::DistSquared(P,(A+B)*.5)>65.*65. || FVector::DistSquared(A,B)<2200.*2200.) continue;
        const FTransform Local((B-A).Rotation(),P-FVector(0.,0.,324.));
        if(AirSpace(Taxi,Local*Taxi.GetActorTransform(),{2220.,820.,98.})) Marks.AddInstance(Local);
    }
}

static float Dusk(UWorld* W)
{
    const AEBMDayNightCycle* Clock=nullptr;
    for(TActorIterator<AEBMDayNightCycle> It(W);It;++It)
    {
        if(!It->IsActorTickEnabled()) continue;
        if(Clock) return 0.f;
        Clock=*It;
    }
    if(!Clock || !FMath::IsFinite(Clock->GetHour())) return 0.f;
    return float(FMath::SmoothStep(5.1,7.6,FMath::Abs(12.-Clock->GetHour())));
}

static void Mount(UStaticMeshComponent& Part,AEBMSkyTaxi& Taxi,UStaticMesh* Asset,
                  UMaterialInstanceDynamic* Material)
{
    Taxi.AddInstanceComponent(&Part);
    Part.SetupAttachment(Taxi.GetRootComponent());
    Part.SetMobility(EComponentMobility::Movable);
    Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part.SetCanEverAffectNavigation(false);
    Part.SetGenerateOverlapEvents(false);
    Part.SetCastShadow(false);
    Part.SetStaticMesh(Asset);
    Part.SetMaterial(0,Material);
    Part.SetCullDistance(105000.f);
    Part.RegisterComponent();
}
}

UEBMSkyWays::UEBMSkyWays()
{
    PrimaryComponentTick.bCanEverTick=false;
}

void UEBMSkyWays::Join(AEBMSkyTaxi& Taxi,const TArray<FSkyCabLane>& Lanes,
                        const TArray<FSkyCabPort>& Ports,float Density)
{
    using namespace EBMAirSigns;
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMSkyWays")) || !Released(Taxi) ||
       Taxi.FindComponentByClass<UEBMSkyWays>() || !FMath::IsFinite(Density) ||
       Lanes.Num()!=4 || Ports.Num()!=6) return;
    const double Height[]={8200.,16100.,26600.,34200.};
    const TCHAR* const Keys[]={TEXT("works"),TEXT("market"),TEXT("clinic"),TEXT("exchange"),TEXT("harbour"),TEXT("crown")};
    const TCHAR* const Labels[]={TEXT("Relay Works"),TEXT("Rain Market"),TEXT("Lumen Clinic"),
        TEXT("Pearl Exchange"),TEXT("Kite Harbour"),TEXT("Helios Observatory")};
    for(int32 I=0;I<4;++I)
    {
        const auto& L=Lanes[I];
        if(L.Points.Num()<4 || L.Points.Num()>2048 || L.Distances.Num()!=L.Points.Num() ||
           L.Distances[0]!=0. || !L.Points[0].Equals(L.Points.Last(),1.)) return;
        for(int32 K=0;K<L.Points.Num();++K)
        {
            if(L.Points[K].ContainsNaN() || !FMath::IsFinite(L.Distances[K]) ||
               FMath::Abs(L.Points[K].Z-Height[I])>1.) return;
            if(K>0 && (L.Distances[K]<=L.Distances[K-1] ||
               FMath::Abs(L.Distances[K]-L.Distances[K-1]-FVector::Dist(L.Points[K],L.Points[K-1]))>.01)) return;
        }
    }
    for(int32 I=0;I<6;++I)
        if(Ports[I].Key!=FName(Keys[I]) || !Ports[I].Name.Equals(Labels[I],ESearchCase::CaseSensitive) ||
           Ports[I].Stand.ContainsNaN()) return;
    const TCHAR* const Models[]={TEXT("Line1"),TEXT("Line2"),TEXT("Line3"),TEXT("Line4"),
        TEXT("Address1"),TEXT("Address2"),TEXT("Address3"),TEXT("Address4"),TEXT("Address5"),TEXT("Address6"),
        TEXT("Bay"),TEXT("Down"),TEXT("Back"),TEXT("Wait")};
    UStaticMesh* Parts[UE_ARRAY_COUNT(Models)]={};
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/SkyWays/A01/M_SkyWay.M_SkyWay"),nullptr,LOAD_NoWarn);
    if(!Mat) return;
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Models));++I)
    {
        const FString Path=FString::Printf(TEXT("/Game/Generated/SkyWays/A01/SM_%s.SM_%s"),Models[I],Models[I]);
        Parts[I]=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        if(!Parts[I] || Parts[I]->GetMaterial(0)!=Mat) return;
    }
    auto* Dynamic=UMaterialInstanceDynamic::Create(Mat,&Taxi);
    if(!Dynamic) return;
    auto* C=NewObject<UEBMSkyWays>(&Taxi,NAME_None,RF_Transient);
    Taxi.AddInstanceComponent(C);
    C->Light=Dynamic;
    const bool Reduced=Density<.6f || PLATFORM_ANDROID || PLATFORM_IOS;
    C->bStill=Reduced || FParse::Param(FCommandLine::Get(),TEXT("EBMSkyWaysStill"));
    Dynamic->SetScalarParameterValue(TEXT("SkyMotion"),C->bStill?0.f:1.f);
    Dynamic->SetScalarParameterValue(TEXT("SkyNight"),Dusk(Taxi.GetWorld()));
    C->RegisterComponent();
    for(int32 I=0;I<4;++I)
    {
        if(Density<=0.f || Lanes[I].Count<=0) continue;
        auto* Layer=NewObject<UInstancedStaticMeshComponent>(&Taxi,NAME_None,RF_Transient);
        Mount(*Layer,Taxi,Parts[I],Dynamic);
        Layer->SetCullDistances(Reduced?39000:79000,Reduced?52000:102000);
        MarkLane(Taxi,*Layer,Lanes[I],Reduced);
    }
    for(int32 I=0;I<6;++I)
    {
        const auto& Bay=Ports[I].Stand;
        C->Bays.Add(Bay);
        const FTransform Mounting=FTransform(FRotator(0.,-90.,0.),FVector(-287.,417.,397.))*Bay;
        if(!AirSpace(Taxi,FTransform(FVector(0.,0.,-39.))*Mounting,{48.,600.,265.})) continue;
        auto* Blade=NewObject<UStaticMeshComponent>(&Taxi,NAME_None,RF_Transient);
        Mount(*Blade,Taxi,Parts[4+I],Dynamic);
        Blade->SetWorldTransform(Mounting);
        Blade->SetCullDistance(Reduced?16000.f:37000.f);
    }
    for(int32 I=10;I<14;++I)
    {
        auto* Signal=NewObject<UStaticMeshComponent>(&Taxi,NAME_None,RF_Transient);
        Signal->SetVisibility(false);
        Mount(*Signal,Taxi,Parts[I],Dynamic);
        C->Signals.Add(Signal);
    }
}

void UEBMSkyWays::Display(int32 From,int32 To,const FVector& Cabin,bool bChoosing,bool bBack,bool bWaiting)
{
    if(Signals.Num()!=4 || !Light || !GetWorld() || !IsValid(GetOwner())) return;
    const double Now=GetWorld()->GetTimeSeconds();
    if(Now>=NextSky)
    {
        NextSky=Now+2.;
        Light->SetScalarParameterValue(TEXT("SkyNight"),EBMAirSigns::Dusk(GetWorld()));
    }
    const int32 Mode=bWaiting?3:bBack?2:1;
    const bool Changed=From!=PriorSource || To!=PriorGoal || Mode!=PriorMode;
    if(!Changed && Now<NextSignal) return;
    PriorSource=From;
    PriorGoal=To;
    PriorMode=Mode;
    NextSignal=Now+(bStill?.12:.05);
    const bool Valid=Bays.IsValidIndex(From) && Bays.IsValidIndex(To) && !Cabin.ContainsNaN();
    for(int32 I=0;I<Signals.Num();++I)
    {
        auto* Part=Signals[I].Get();
        if(!IsValid(Part)) continue;
        // The selector gets its own ring at the originating stand. The other
        // marker follows only the live destination or actual return request.
        const bool Show=Valid && (I==0?bChoosing:I==Mode);
        if(!Show)
        {
            if(Part->IsVisible()) Part->SetVisibility(false);
            continue;
        }
        const FTransform& Place=Bays[I==0?From:To];
        const double Gap=FMath::Max(0.,Cabin.Z-Place.GetLocation().Z);
        const double Altitude=I==0?-143.:bChoosing?113.:
            FMath::Clamp(-138.+.42*Gap,-138.,1540.);
        const double Spin=bStill || bWaiting || I==0?0.:FMath::Fmod(Now*(bBack?-19.:23.),360.);
        const FTransform Draw=FTransform(FRotator(0.,Spin,0.),FVector(0.,0.,Altitude))*Place;
        if(!EBMAirSigns::AirSpace(*GetOwner(),Draw,{764.,764.,9.}))
        {
            Part->SetVisibility(false);
            continue;
        }
        Part->SetWorldTransform(Draw);
        if(!Part->IsVisible()) Part->SetVisibility(true);
    }
}

