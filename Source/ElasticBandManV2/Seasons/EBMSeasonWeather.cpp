#include "EBMSeasonWeather.h"
#include "EBMSeasonTable.h"
#include "../Environment/EBMDayNightCycle.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/StrongObjectPtr.h"

namespace EBMSeasons
{
enum ELayer : int32 { Drop, Ripple, Flake, Drift, Maple, Rowan, Blossom, Count };
constexpr double Pitch=284.;
constexpr double Height=582.;
constexpr double SkyHeight=85000.;
constexpr double Radius=91.;

static double Noise(uint32 Seed,int32 Lane)
{
    return (Mix(Seed+uint32(Lane)*7919u)&65535u)/65536.;
}
static double Wrap(double Value) {return Value-FMath::FloorToDouble(Value);}
static bool Covered(UWorld& W,const FVector& Where,const FCollisionQueryParams& Q)
{
    const auto End=Where+FVector(0.,0.,SkyHeight);
    return W.LineTraceTestByChannel(Where,End,ECC_Visibility,Q) ||
           W.LineTraceTestByChannel(Where,End,ECC_Pawn,Q);
}

struct FSpot
{
    TWeakObjectPtr<UPrimitiveComponent> Support;
    FVector Foot=FVector::ZeroVector,Normal=FVector::UpVector;
    double ReadAt=-100.;
    uint32 Seed=0;
    bool Deposit=false;
    bool Foliage=false;
    bool Live(double Now) const
    {
        const auto* Surface=Support.Get();
        return Now-ReadAt<1.75 && Surface && Surface->IsRegistered() &&
            Surface->GetMobility()==EComponentMobility::Static && Surface->IsQueryCollisionEnabled() &&
            Surface->GetOwner() && !Surface->GetOwner()->IsHidden();
    }

    void Sample(UWorld& W,FIntPoint Cell,double Z,double Now,bool NeedSurface,const FCollisionQueryParams& Q)
    {
        ReadAt=Now;
        Support.Reset();
        Seed=Mix(uint32(Cell.X)*73856093u ^ uint32(Cell.Y)*19349663u);
        const FVector P(Pitch*Cell.X+132.*(Noise(Seed,1)-.5),
                        Pitch*Cell.Y+132.*(Noise(Seed,2)-.5),Z);
        FHitResult Hit;
        if(!W.LineTraceSingleByChannel(Hit,P+FVector(0,0,99),P-FVector(0,0,1600),ECC_Visibility,Q) ||
           !Hit.IsValidBlockingHit() || !Hit.GetComponent() || !Hit.GetActor() ||
           Hit.GetComponent()->GetMobility()!=EComponentMobility::Static ||
           Hit.GetComponent()->IsSimulatingPhysics() || Hit.GetActor()->IsHidden() ||
           Hit.GetActor()->IsA<APawn>() || Hit.ImpactNormal.Z<.77 ||
           Hit.GetActor()->ActorHasTag(TEXT("EBM_NO_WEATHER")) ||
           Hit.GetComponent()->ComponentHasTag(TEXT("EBM_NO_WEATHER"))) return;
        const auto Start=Hit.ImpactPoint+FVector(0.,0.,12.);
        if(Covered(W,Start,Q)) return;
        // Reserve an actual column around the drift and falling particles.
        // A successful centre ray alone can clip leaves through a shop wall.
        const auto Body=FCollisionShape::MakeSphere(float(Radius));
        const auto Bottom=Start+FVector(0,0,Radius/Hit.ImpactNormal.Z+2.);
        if(W.SweepTestByChannel(Bottom,Start+FVector(0,0,Height+40.),FQuat::Identity,
                             ECC_Visibility,Body,Q)) return;
        Foot=Hit.ImpactPoint;
        Normal=Hit.ImpactNormal;
        Support=Hit.GetComponent();
        Foliage=!Hit.GetActor()->ActorHasTag(TEXT("EBM_NO_LEAVES")) &&
                !Hit.GetComponent()->ComponentHasTag(TEXT("EBM_NO_LEAVES"));
        Deposit=NeedSurface && Normal.Z>.955 && Hit.GetComponent()->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block &&
                !Hit.GetActor()->ActorHasTag(TEXT("EBM_NO_DRIFTS")) &&
                !Hit.GetComponent()->ComponentHasTag(TEXT("EBM_NO_DRIFTS"));
        if(!Deposit) return;
        // Mounds need continuous support, not just one intersection with a rail.
        for(const FVector& Delta:{FVector(52,0,0),FVector(-52,0,0),FVector(0,52,0),FVector(0,-52,0)})
        {
            FHitResult Edge;
            const FVector Point=Foot+Delta;
            if(!W.LineTraceSingleByChannel(Edge,Point+FVector(0,0,35),Point-FVector(0,0,35),ECC_Visibility,Q) ||
               !Edge.IsValidBlockingHit() || Edge.GetComponent()!=Hit.GetComponent() ||
               Edge.ImpactNormal.Z<.94 || FMath::Abs(FVector::DotProduct(Edge.ImpactPoint-Foot,Normal))>2.4)
            {
                Deposit=false;
                break;
            }
        }
    }
};

struct FField
{
    TMap<FIntPoint,FSpot> Grid;
    TArray<FTransform> Batch[Count];
    bool Low=false;
    double NextForecast=-1.;
    FSky Sky;
    FVector Eye=FVector::ZeroVector;
    FVector Focus=FVector::ZeroVector;
    double Reach=0.;

    void Survey(UWorld& W,const FVector& At,double Now,const FCollisionQueryParams& Q)
    {
        Focus=At;
        const int32 Half=Low?2:4;
        Reach=(Half+.6)*Pitch;
        const FIntPoint Centre(FMath::RoundToInt(At.X/Pitch),FMath::RoundToInt(At.Y/Pitch));
        for(auto It=Grid.CreateIterator();It;++It)
            if(FMath::Abs(It.Key().X-Centre.X)>Half || FMath::Abs(It.Key().Y-Centre.Y)>Half ||
               (It.Value().Support.IsValid() && FMath::Abs(It.Value().Foot.Z-At.Z)>1850.))
                It.RemoveCurrent();
        for(int32 I=-Half;I<=Half;++I)
        for(int32 J=-Half;J<=Half;++J) Grid.FindOrAdd(Centre+FIntPoint(I,J));

        // Cap work even after a warp. New and near cells get priority.
        for(int32 I=0;I<(Low?2:5);++I)
        {
            double Best=TNumericLimits<double>::Max();
            FIntPoint Pick=Centre;
            FSpot* Target=nullptr;
            for(auto& Pair:Grid)
            {
                if(Now-Pair.Value.ReadAt<.62) continue;
                const auto D=Pair.Key-Centre;
                const double Score=Pair.Value.ReadAt+.008*(D.X*D.X+D.Y*D.Y);
                if(Score<Best) {Best=Score;Pick=Pair.Key;Target=&Pair.Value;}
            }
            if(!Target) break;
            const bool NeedSurface=Sky.Season==ETime::Winter ||
                (!Low && (Sky.Season==ETime::Autumn || Sky.Rain>.015));
            Target->Sample(W,Pick,At.Z,Now,NeedSurface,Q);
        }
    }

    void Add(int32 Layer,const FVector& P,const FQuat& Q,const FVector& Size)
    {
        if(FVector::DistSquared(P,Eye)<140.*140. || P.ContainsNaN() || Size.GetMin()<.01) return;
        Batch[Layer].Emplace(Q,P,Size);
    }

    void Paint(const FSpot& S,double Now);
};

void FField::Paint(const FSpot& S,double Now)
{
    const uint32 Seed=S.Seed;
    const double Weight=FMath::Clamp((Reach-FVector::Dist2D(Focus,S.Foot))/Pitch,0.,1.);
    if(Weight<.02) return;
    const FVector Up(0,0,1);
    const FVector Breeze(FMath::Cos(Sky.Bearing),FMath::Sin(Sky.Bearing),0.);
    const FVector Cross(-Breeze.Y,Breeze.X,0.);
    const FQuat Flat=FRotationMatrix::MakeFromZ(S.Normal).ToQuat();
    const auto Rim=[&](double X,double Y)
    {
        return S.Foot+FVector(X,Y,-(X*S.Normal.X+Y*S.Normal.Y)/S.Normal.Z);
    };
    const auto Yaw=[&](int32 I){return Flat*FQuat(Up,Noise(Seed,I)*UE_DOUBLE_PI);};
    const auto Fade=[](double T){return FMath::Min(1.,FMath::Min(T*10.,(1.-T)*14.));};
    const double Air=FMath::Clamp(Sky.Wind*.01,.2,1.1);
    if(Sky.Rain>.015)
    {
        const int32 Max=Low?4:8;
        for(int32 J=0;J<Max;++J)
        {
            const int32 I=100+J*6;
            const double Strength=FMath::Clamp(Sky.Rain*Max-J,0.,1.)*Weight;
            if(Strength<.03) break;
            const double Period=.58+.18*Noise(Seed,I);
            const double Phase=Wrap(Now/Period+Noise(Seed,I+1));
            const double Angle=UE_DOUBLE_PI*Noise(Seed,I+2);
            const double R=42.*Noise(Seed,I+3);
            const FVector End=Rim(R*FMath::Cos(Angle),R*FMath::Sin(Angle));
            const FVector Fall=Breeze*Air*34.-Height*Up;
            if(Phase<.82)
            {
                const double T=Phase/.82;
                const FVector P=End+Up*8.-Fall*(1.-T);
                const double K=Strength*Fade(T);
                Add(Drop,P,FRotationMatrix::MakeFromZ(Fall).ToQuat(),
                    FVector(K*1.23,K*1.23,K*(.74+.60*Noise(Seed,I+4))));
            }
            else if(!Low && S.Deposit && J<3)
            {
                const double T=(Phase-.82)/.18;
                const double K=Strength*(.2+T*1.1)*(1.-FMath::Max(0.,(T-.8)*5.));
                Add(Ripple,End+S.Normal*.32,Yaw(I+5),FVector(K,K,.9*(1.-T)));
            }
        }
    }
    if(Sky.Snow>.015)
    {
        const int32 Max=Low?3:7;
        for(int32 J=0;J<Max;++J)
        {
            const int32 I=200+J*4;
            const double Strength=FMath::Clamp(Sky.Snow*Max-J,0.,1.)*Weight;
            if(Strength<.03) break;
            const double T=Wrap(Now/(4.3+Noise(Seed,I)*3.4)+Noise(Seed,I+1));
            const double W=Now*(1.1+Noise(Seed,I+2))+J*13.;
            const double A=33.*Air*(2.*T-1.)+19.*FMath::Cos(W);
            const double B=31.*FMath::Sin(W*.7);
            const FVector Off=Breeze*A+Cross*B;
            const double Size=Strength*Fade(T)*(.65+.86*Noise(Seed,I+3));
            Add(Flake,Rim(Off.X,Off.Y)+Up*(1.2+Height*(1.-T)),
                FRotator(41.*FMath::Sin(W),W*37.,64.*FMath::Cos(W)).Quaternion(),FVector(Size));
        }
    }
    if(Sky.Season==ETime::Winter && S.Deposit && Noise(Seed,20)<.68)
    {
        const double Size=Weight*(.33+.57*Noise(Seed,21))*(1.-Sky.Rain*.57);
        Add(Drift,S.Foot+S.Normal*.42,Yaw(22),FVector(Size,Size,Weight*(.46+Sky.Snow*.5)));
    }
    if(!S.Foliage || (Sky.Season!=ETime::Autumn && Sky.Season!=ETime::Spring)) return;
    const bool Pink=Sky.Season==ETime::Spring;
    const int32 Kind=Pink?Blossom:(Noise(Seed,31)<.54?Maple:Rowan);
    const double K=Weight*(.68+.55*Noise(Seed,32));
    const double T=Wrap(Now/(Pink?9.1:6.35)+Noise(Seed,33));
    const double Phase=Now*2.54+Noise(Seed,34)*UE_DOUBLE_PI;
    if(Noise(Seed,35)<(Pink?.41:.6))
    {
        const double Sway=42.*FMath::Sin(Phase*.76);
        const FVector Offset=Cross*Sway+Breeze*(40.*Air*(2.*T-1.)+14.*FMath::Cos(Phase));
        const double Z=12.+(Height-62.)*(1.-T)+5.*FMath::Sin(Phase*1.3);
        const FRotator Spin(24.*FMath::Sin(Phase*.64),Phase*35.,82.*FMath::Sin(Phase));
        Add(Kind,Rim(Offset.X,Offset.Y)+Z*Up,Spin.Quaternion(),FVector(K*Fade(T)));
    }
    if(!Pink && S.Deposit && !Low)
    {
        for(int32 I=0;I<3;++I)
        {
            const double X=76.*(Noise(Seed,41+3*I)-.5),Y=76.*(Noise(Seed,42+3*I)-.5);
            Add(I==1?Rowan:Maple,Rim(X,Y)+S.Normal*1.26,Yaw(43+3*I),FVector(K));
        }
    }
}
}

UEBMSeasonWeather::UEBMSeasonWeather()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

bool UEBMSeasonWeather::Enabled()
{
    return FParse::Param(FCommandLine::Get(),TEXT("EBMSeasons"));
}

bool UEBMSeasonWeather::Running() const
{
    const auto* Cycle=Cast<AEBMDayNightCycle>(GetOwner());
    return Field && IsRegistered() && IsComponentTickEnabled() && IsValid(Cycle) &&
        Cycle->IsActorTickEnabled() && Cycle->GetNetMode()==NM_Standalone;
}

void UEBMSeasonWeather::Begin(AEBMDayNightCycle& Sun)
{
    using namespace EBMSeasons;
    if(!Enabled() || !Sun.GetWorld() || !Sun.IsActorTickEnabled() ||
       Sun.GetNetMode()!=NM_Standalone || !Sun.GetWorld()->IsGameWorld() ||
       Sun.FindComponentByClass<UEBMSeasonWeather>()) return;
    const TCHAR* const Names[]={TEXT("Drop"),TEXT("Ripple"),TEXT("Flake"),TEXT("Drift"),
                                TEXT("Maple"),TEXT("Rowan"),TEXT("Blossom")};
    static_assert(UE_ARRAY_COUNT(Names)==Count);
    TStrongObjectPtr<UStaticMesh> Shapes[Count];
    for(int32 I=0;I<Count;++I)
    {
        const FString Path=FString::Printf(TEXT("/Game/Generated/Seasons/S01/SM_%s.SM_%s"),Names[I],Names[I]);
        Shapes[I].Reset(LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn));
        if(!Shapes[I].IsValid() || Shapes[I]->GetPathName()!=Path)
        {
            UE_LOG(LogTemp,Warning,TEXT("Weather off. Missing original S01 model %s"),Names[I]);
            return;
        }
    }
    auto* Part=NewObject<UEBMSeasonWeather>(&Sun,NAME_None,RF_Transient);
    Part->Field=MakeShared<FField>();
    Part->Field->Low=Sun.bLowCost || FParse::Param(FCommandLine::Get(),TEXT("EBMLightWeather"));
#if PLATFORM_ANDROID || PLATFORM_IOS
    Part->Field->Low=true;
#endif
    Sun.AddInstanceComponent(Part);
    for(int32 I=0;I<Count;++I)
    {
        auto* M=NewObject<UInstancedStaticMeshComponent>(&Sun,NAME_None,RF_Transient);
        Sun.AddInstanceComponent(M);
        Part->Layers.Add(M);
        M->SetupAttachment(Sun.GetRootComponent());
        M->SetMobility(EComponentMobility::Movable);
        M->SetAbsolute(true,true,true);
        M->SetStaticMesh(Shapes[I].Get());
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetCanEverAffectNavigation(false);
        M->SetCastShadow(false);
        M->SetVisibility(false);
        M->RegisterComponent();
        if(!M->IsRegistered()){Part->Release();Part->DestroyComponent();return;}
    }
    Part->SetComponentTickInterval(Part->Field->Low?1.f/16.f:1.f/30.f);
    Part->RegisterComponent();
    if(!Part->IsRegistered()){Part->Release();Part->DestroyComponent();}
}

void UEBMSeasonWeather::Hide()
{
    for(auto& Layer:Layers)
        if(IsValid(Layer.Get()) && Layer->IsVisible()) Layer->SetVisibility(false);
    if(Field) Field->Grid.Reset();
}

void UEBMSeasonWeather::Release()
{
    Hide();
    for(auto& Layer:Layers)
        if(IsValid(Layer.Get())) Layer->DestroyComponent();
    Layers.Reset();
    Field.Reset();
}

void UEBMSeasonWeather::Stop(AEBMDayNightCycle& Sun)
{
    if(auto* Part=Sun.FindComponentByClass<UEBMSeasonWeather>())
    {
        Part->Release();
        Part->DestroyComponent();
    }
}

void UEBMSeasonWeather::EndPlay(const EEndPlayReason::Type Reason)
{
    Hide();
    Layers.Reset();
    Field.Reset();
    Super::EndPlay(Reason);
}

void UEBMSeasonWeather::TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Group,Tick);
    using namespace EBMSeasons;
    auto* W=GetWorld();
    if(!W || !Running() || Layers.Num()!=Count){Hide();return;}
    if(W->IsPaused()) return;
    auto* PC=W->GetFirstPlayerController();
    auto* Hero=PC?PC->GetPawn():nullptr;
    if(!IsValid(Hero) || !PC->IsLocalController() || W->GetNumPlayerControllers()!=1)
        {Hide();return;}
    const auto* Cycle=Cast<AEBMDayNightCycle>(GetOwner());
    FVector Eye;
    FRotator Facing;
    PC->GetPlayerViewPoint(Eye,Facing);
    const FVector At=Hero->GetActorLocation();
    if(Eye.ContainsNaN() || At.ContainsNaN() || Facing.ContainsNaN() ||
       FVector::DistSquared(At,Eye)>4000.*4000.) {Hide();return;}

    const double Now=W->GetTimeSeconds();
    auto& F=*Field;
    if(Now>=F.NextForecast)
    {
        F.Sky=Read(FDateTime::UtcNow(),Cycle->GetHour());
        F.NextForecast=Now+.4;
    }
    if(F.Sky.Season==ETime::Summer && F.Sky.Rain<.015){Hide();return;}
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMSeasonSky),false,Hero);
    Q.AddIgnoredActor(Cycle);
    if(auto* Ride=Hero->GetAttachParentActor()) Q.AddIgnoredActor(Ride);
    if(Covered(*W,Eye,Q) || Covered(*W,At+FVector(0,0,23.),Q))
        {Hide();return;}

    F.Eye=Eye;
    const FVector Facing2D=Facing.Vector().GetSafeNormal2D();
    const FVector Centre=At+Facing2D*(F.Low?190.:330.);
    if(FVector::DistSquared(F.Focus,Centre)>1450.*1450.) F.Grid.Reset();
    F.Survey(*W,Centre,Now,Q);
    for(auto& Row:F.Batch) Row.Reset();
    for(const auto& Row:F.Grid)
        if(Row.Value.Live(Now)) F.Paint(Row.Value,Now);

    for(int32 I=0;I<Count;++I)
    {
        auto* Mesh=Layers[I].Get();
        if(!IsValid(Mesh) || !Mesh->IsRegistered()) {Hide();return;}
        auto& Data=F.Batch[I];
        if(Data.IsEmpty())
        {
            if(Mesh->IsVisible()) Mesh->SetVisibility(false);
            continue;
        }
        // Keep the per-instance float offsets local even far from the world
        // origin. The batch below always receives absolute world poses.
        if(FVector::DistSquared(Mesh->GetComponentLocation(),Centre)>2200.*2200.)
            Mesh->SetWorldLocation(Centre,false,nullptr,ETeleportType::TeleportPhysics);
        const int32 Existing=Mesh->GetInstanceCount();
        if(Existing<Data.Num())
        {
            TArray<FTransform> Additions;
            Additions.Append(Data.GetData()+Existing,Data.Num()-Existing);
            Mesh->AddInstances(Additions,false,true,false);
        }
        while(Data.Num()<Existing) Data.Emplace(FQuat::Identity,Eye,FVector::ZeroVector);
        if(!Mesh->BatchUpdateInstancesTransforms(0,Data,true,true,true))
        {
            Mesh->SetVisibility(false);
            continue;
        }
        if(!Mesh->IsVisible()) Mesh->SetVisibility(true);
    }
}

