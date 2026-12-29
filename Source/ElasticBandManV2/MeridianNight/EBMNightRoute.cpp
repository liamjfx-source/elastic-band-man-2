#include "EBMNightRoute.h"
#include "../EBMWorld.h"
#if __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h") && __has_include("../MeridianTaxi/EBMSkyTaxi.h")
#define EBM_USE_NIGHT 1
#include "EBMNightStops.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMNight
{
struct FSign
{
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<UMaterialInstanceDynamic> Core,Edge;
    FTransform Base;
    int32 Last=-1;
    double Next=0.;
    void Clear()
    {
        if(auto* A=Actor.Get()) A->Destroy();
        *this=FSign{};
    }

    static void Stroke(UInstancedStaticMeshComponent* M,const FVector& A,const FVector& B,double Width)
    {
        const FVector Delta=B-A;
        if(Delta.SizeSquared()<1.) return;
        M->AddInstance(FTransform(FRotationMatrix::MakeFromZ(Delta).ToQuat(),(A+B)*.5,
            FVector(Width,Width,Delta.Size()+Width*.32)*.01));
    }

    static void Glyph(UInstancedStaticMeshComponent* M,int32 Index)
    {
        // The shapes are readable from both sides. Each path stays clear of
        // the waiting area and the centre of the taxi's vertical column.
        auto P=[](double X,double Z){return FVector(X,0,Z);};
        if(Index==3)
        {
            const FVector Path[]={P(-85,110),P(85,110),P(-85,-110),P(85,-110),P(-85,110)};
            for(int I=1;I<5;++I) Stroke(M,Path[I-1],Path[I],12.);
            return;
        }
        if(Index==4)
        {
            const FVector Path[]={P(-96,-59),P(-23,111),P(-23,-59),P(-96,-59),
                P(-12,-59),P(-12,87),P(94,-59),P(-12,-59)};
            for(int I=1;I<8;++I) if(I!=4) Stroke(M,Path[I-1],Path[I],10.);
            Stroke(M,P(-108,-82),P(104,-82),11.);
            Stroke(M,P(-108,-82),P(-72,-108),11.);
            Stroke(M,P(-72,-108),P(68,-108),11.);
            Stroke(M,P(68,-108),P(104,-82),11.);
            return;
        }
        const int32 Steps=Index==5?10:Index==0?32:48;
        auto Point=[&](int32 I)
        {
            const double T=2.*UE_DOUBLE_PI*I/Steps;
            const double X=FMath::Sin(T),Z=FMath::Cos(T);
            if(Index==2)
            {
                const double Y=13.*Z-5.*FMath::Cos(2.*T)-2.*FMath::Cos(3.*T)-FMath::Cos(4.*T);
                return P(105.*X*X*X,6.5*Y+13.);
            }
            const double R=Index==0?((I%4)<2?112.:82.):Index==5?(I%2?48.:118.):86.+28.*FMath::Cos(6.*T);
            return P(X*R,Z*R);
        };
        for(int32 I=0;I<Steps;++I) Stroke(M,Point(I),Point(I+1),11.);
        if(Index==0 || Index==1)
            for(int32 I=0;I<18;++I)
            {
                auto Centre=[&](int32 K){return P(31.*FMath::Sin(K*UE_DOUBLE_PI/9.),31.*FMath::Cos(K*UE_DOUBLE_PI/9.));};
                Stroke(M,Centre(I),Centre(I+1),9.);
            }
    }

    bool Build(AEBMCharacter& H,int32 I,const FTransform& Stand,UStaticMesh* Rod,UMaterialInterface* Glass)
    {
        UWorld* W=H.GetWorld();
        const FVector P=Stand.TransformPosition(FVector(0,524.,435.));
        FCollisionQueryParams Q(SCENE_QUERY_STAT(NightLineRoom),false,&H);
        if(W->OverlapBlockingTestByChannel(P,Stand.GetRotation(),ECC_Pawn,
             FCollisionShape::MakeBox(FVector(167,160,166)),Q)) return false;
        FActorSpawnParameters Options;
        Options.ObjectFlags|=RF_Transient;
        Options.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* A=W->SpawnActor<AActor>(P,Stand.Rotator(),Options);
        if(!A) return false;
        auto* Root=NewObject<USceneComponent>(A,NAME_None,RF_Transient);
        A->AddInstanceComponent(Root);
        A->SetRootComponent(Root);
        Root->RegisterComponent();
        A->SetActorLocationAndRotation(P,Stand.Rotator());
        A->SetActorEnableCollision(false);
        A->Tags.AddUnique(TEXT("EBM_MERIDIAN_SIGNAL"));
        auto Make=[&](TWeakObjectPtr<UMaterialInstanceDynamic>& Colour)
        {
            auto* M=NewObject<UInstancedStaticMeshComponent>(A,NAME_None,RF_Transient);
            A->AddInstanceComponent(M);
            M->SetupAttachment(Root);
            M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetGenerateOverlapEvents(false);
            M->SetCanEverAffectNavigation(false);
            M->SetCastShadow(false);
            M->SetStaticMesh(Rod);
            M->SetCullDistances(68000,76000);
            Colour=M->CreateDynamicMaterialInstance(0,Glass);
            M->RegisterComponent();
            return M;
        };
        auto* Mark=Make(Core);
        auto* Ring=Make(Edge);
        if(!Core.IsValid() || !Edge.IsValid() || !Ring->IsRegistered() || !Mark->IsRegistered())
            {A->Destroy();return false;}
        Glyph(Mark,I);
        for(int32 Layer=0;Layer<2;++Layer)
        {
            const double R=Layer?119.:151.,Z=Layer?142.:-145.;
            auto Point=[&](int32 K)
            {
                const double T=K*2.*UE_DOUBLE_PI/36.;
                return FVector(R*FMath::Sin(T),R*FMath::Cos(T),Z+7.*FMath::Sin(3.*T));
            };
            for(int32 K=0;K<36;++K)
                if(K%12!=11) Stroke(Ring,Point(K),Point(K+1),Layer?4.:7.);
        }
        Actor=A;
        Base=Stand;
        Last=-1;
        return true;
    }
    void Paint(int32 I,int32 Mask,int32 Look)
    {
        const int32 Stage=(Mask&(1<<I))?1+Look:0;
        if(Last==Stage || !Core.IsValid() || !Edge.IsValid()) return;
        const FLinearColor Original=Stops[I].Ink;
        const FLinearColor Gold(1.f,.58f,.12f),Rose(1.f,.17f,.48f),Blue(.04f,.79f,1.f),Violet(.49f,.17f,1.f);
        const FLinearColor A=Look==1?Gold:Look==2?Blue:Original;
        const FLinearColor B=Look==1?Rose:Look==2?Violet:FLinearColor(.61f,.88f,1.f);
        Core->SetVectorParameterValue(TEXT("Tint"),FMath::Lerp(Original,A,.43f)*(Stage?4.4f:1.05f));
        Edge->SetVectorParameterValue(TEXT("Tint"),B*(Stage?2.9f:.19f));
        Last=Stage;
    }
};
struct FSignals
{
    FSign Signs[Count];
    FGuid Session;
    bool bMissing=false;
    void Reset()
    {
        for(auto& S:Signs) S.Clear();
        Session.Invalidate();
    }
    void Tick(AEBMCharacter& H)
    {
        auto* Run=UEBMJourney::Find(H);
        if(!Run || Run->Ticket().Session!=Session) Reset();
        if(!Run || bMissing) return;
        Session=Run->Ticket().Session;
        const double Now=H.GetWorld()->GetTimeSeconds();
        const int32 Mask=Lit(*Run),Look=Finish(*Run);
        for(int32 I=0;I<Count;++I)
        {
            auto& S=Signs[I];
            FPlace Location;
            if(!Read(H,I,Location)){Reset();return;}
            if(S.Actor.IsValid() && !S.Base.Equals(Location.Stand,.01)) S.Clear();
            if(!S.Actor.IsValid() && Now>=S.Next)
            {
                auto* Rod=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
                auto* Glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/MeridianNight/N01/M_NightGlass.M_NightGlass"));
                if(!Rod || !Glass)
                {
                    Reset();
                    bMissing=true;
                    UE_LOG(LogTemp,Warning,TEXT("Night line requires the N01 signal material."));
                    return;
                }
                if(!S.Build(H,I,Location.Stand,Rod,Glass)){S.Next=Now+7.;continue;}
            }
            S.Paint(I,Mask,Look);
        }
    }
};
}
#endif

UEBMNightRoute::UEBMNightRoute()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickInterval=.4f;
}
bool UEBMNightRoute::Visible(int32 Index) const
{
#if defined(EBM_USE_NIGHT)
    const auto* H=Cast<AEBMCharacter>(GetOwner());
    const auto* R=IsValid(H)?UEBMJourney::Find(*H):nullptr;
    return Signals && R && R->Ticket().Session==Signals->Session && Index>=0 && Index<EBMNight::Count &&
           Signals->Signs[Index].Actor.IsValid();
#else
    return false;
#endif
}
void UEBMNightRoute::Install(AEBMCharacter& H)
{
#if defined(EBM_USE_NIGHT)
    if(!EBMJourney::Enabled() || !FParse::Param(FCommandLine::Get(),TEXT("EBMNightRoute")) ||
       !FParse::Param(FCommandLine::Get(),TEXT("EBMMeridianTaxis")) || !H.HasAuthority() ||
       H.GetNetMode()!=NM_Standalone || H.FindComponentByClass<UEBMNightRoute>()) return;
    auto* S=H.GetWorld()->GetSubsystem<UEBMSkyTaxiService>();
    if(!S) return;
    auto* C=NewObject<UEBMNightRoute>(&H,NAME_None,RF_Transient);
    H.AddInstanceComponent(C);
    C->Signals=MakeShared<EBMNight::FSignals>();
    C->Receipt=S->OnArrived.AddUObject(C,&UEBMNightRoute::Arrived);
    C->RegisterComponent();
#endif
}
void UEBMNightRoute::Arrived(AEBMCharacter& H,FName From,FName To,int32 Fare)
{
#if defined(EBM_USE_NIGHT)
    using namespace EBMNight;
    auto* Run=UEBMJourney::Find(H);
    if(GetOwner()!=&H || !Signals || !Run || Run->Ticket().Session!=Signals->Session ||
       !Run->Writable() || !Run->Get(Page,TEXT("start")) || Run->Get(Page,TEXT("ride")) ||
       Index(From)==INDEX_NONE || From==To || Fare<=0 || H.GetAttachParentActor() ||
       !H.GetActorEnableCollision() || H.IsHidden() || H.Bands<=0) return;
    FPlace Stop;
    if(!Read(H,Index(To),Stop) || !Stop.Here) return;
    FChange T(H);
    if(T.Claim(Page,TEXT("ride")) && T.Emit(TEXT("Passenger"),To.ToString()) && T.Commit())
        H.Notify(FString::Printf(TEXT("%s   /   \u00a3%d   /   Air traveller stamp"),*Stop.Name,Fare));
#endif
}
void UEBMNightRoute::TickComponent(float Dt,ELevelTick Phase,FActorComponentTickFunction* F)
{
    Super::TickComponent(Dt,Phase,F);
#if defined(EBM_USE_NIGHT)
    if(Signals) if(auto* H=Cast<AEBMCharacter>(GetOwner())) Signals->Tick(*H);
#endif
}
void UEBMNightRoute::EndPlay(const EEndPlayReason::Type Reason)
{
#if defined(EBM_USE_NIGHT)
    if(auto* W=GetWorld()) if(auto* S=W->GetSubsystem<UEBMSkyTaxiService>()) S->OnArrived.Remove(Receipt);
    if(Signals) Signals->Reset();
    Signals.Reset();
#endif
    Super::EndPlay(Reason);
}
#if defined(EBM_USE_NIGHT)
#undef EBM_USE_NIGHT
#endif

