#include "EBMQuietChamber.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMQuiet
{
bool FRoom::Build(AEBMCharacter& H,bool bOpened)
{
    if(!Site.Current() || !H.GetWorld() || Actor.IsValid()) return false;
    constexpr const TCHAR* Names[]={TEXT("Vault"),TEXT("Shutter"),TEXT("Wheel"),TEXT("Heart"),TEXT("Bell"),
                                  TEXT("Deck"),TEXT("Spindle"),TEXT("Fold")};
    UStaticMesh* Assets[UE_ARRAY_COUNT(Names)]={};
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Names));++I)
    {
        const FString P=FString::Printf(TEXT("/Game/Generated/QuietRoom/Q01/SM_%s.SM_%s"),Names[I],Names[I]);
        Assets[I]=LoadObject<UStaticMesh>(nullptr,*P,nullptr,LOAD_NoWarn);
        if(!Assets[I] || !Assets[I]->GetMaterial(0))
        {
            bMissing=true;
            UE_LOG(LogTemp,Warning,TEXT("Platform Zero is unavailable. Missing Q01 asset %s"),*P);
            return false;
        }
    }
    FActorSpawnParameters P;
    P.ObjectFlags|=RF_Transient;
    P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* W=H.GetWorld();
    auto* A=W->SpawnActor<AActor>(Site.Frame.GetLocation(),Site.Frame.Rotator(),P);
    if(!A) return false;
    Actor=A;
    auto* Root=NewObject<USceneComponent>(A,NAME_None,RF_Transient);
    A->AddInstanceComponent(Root);
    A->SetRootComponent(Root);
    Root->SetMobility(EComponentMobility::Movable);
    Root->RegisterComponent();
    A->SetActorTransform(Site.Frame);
    A->Tags.AddUnique(TEXT("EBM_QUIET_ROOM_Q01"));
    auto Part=[&](int32 I,FVector Centre)
    {
        auto* Body=NewObject<UStaticMeshComponent>(A,NAME_None,RF_Transient);
        A->AddInstanceComponent(Body);
        Body->SetupAttachment(Root);
        Body->SetMobility(EComponentMobility::Movable);
        Body->SetStaticMesh(Assets[I]);
        Body->SetCanEverAffectNavigation(false);
        Body->SetGenerateOverlapEvents(false);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetRelativeLocation(Centre);
        Body->RegisterComponent();
        return Body;
    };
    auto Wall=[&](FVector At,FVector Size)
    {
        auto* Box=NewObject<UBoxComponent>(A,NAME_None,RF_Transient);
        A->AddInstanceComponent(Box);
        Box->SetupAttachment(Root);
        Box->SetMobility(EComponentMobility::Movable);
        Box->SetCanEverAffectNavigation(false);
        Box->SetGenerateOverlapEvents(false);
        Box->SetRelativeLocation(At);
        Box->InitBoxExtent(Size*.5);
        Box->SetCollisionObjectType(ECC_WorldDynamic);
        Box->SetCollisionResponseToAllChannels(ECR_Block);
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->RegisterComponent();
        return Box;
    };
    Part(0,FVector::ZeroVector);
    for(double S:{-1.,1.})
    {
        Wall({212.,S*106.,229.},{424.,12.,458.});
        Wall({8.,S*91.,115.},{16.,18.,230.});
    }
    Wall({419.,0.,229.},{10.,200.,458.});
    Wall({212.,0.,453.},{424.,200.,10.});
    Wall({8.,0.,339.},{16.,200.,218.});
    Wall({383.,0.,53.},{62.,190.,106.});
    Lift=bOpened?1.:0.;
    Lock=Wall({5.,0.,113.+231.*Lift},{12.,164.,226.});
    Screen=Part(1,{0.,0.,231.*Lift});
    for(int32 I=0;I<3;++I)
    {
        Dials[I]=Part(2+I,{-4.,(I-1.)*49.,119.+231.*Lift});
        Count[I]=bOpened?Answer[I]:1;
    }
    Part(5,{382.,0.,0.});
    for(int32 I=0;I<2;++I) Reels[I]=Part(6,{366.,I?26.:-26.,139.});
    Bird=Part(7,{355.,0.,171.});
    auto* Light=NewObject<UPointLightComponent>(A,NAME_None,RF_Transient);
    A->AddInstanceComponent(Light);
    Light->SetupAttachment(Root);
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetRelativeLocation({236.,0.,203.});
    Light->SetLightColor(FLinearColor(1.f,.61f,.32f));
    Light->SetIntensity(1350.f);
    Light->SetAttenuationRadius(225.f);
    Light->SetCastShadows(false);
    Light->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("EBM_Q01 fitted a room at local offset %s, shutter open %d"),
        *Site.Mark.InverseTransformPosition(Site.Frame.GetLocation()).ToCompactString(),bOpened?1:0);
    return true;
}

void FRoom::Paint(double Now,bool bTaken)
{
    const double Height=231.*Lift*Lift*(3.-2.*Lift);
    Lock->SetRelativeLocation(FVector(5.,0.,113.+Height));
    Screen->SetRelativeLocation(FVector(0.,0.,Height));
    for(int32 I=0;I<3;++I)
        Dials[I]->SetRelativeLocationAndRotation(FVector(-4.,(I-1.)*49.,119.+Height),
            FRotator(0.,0.,120.*(Count[I]-1)));
    if(bTaken && !bCarried) Flight=Now;
    bCarried=bTaken;
    const double T=FMath::Clamp((Now-Flight)/1.9,0.,1.);
    const bool Show=!bTaken || T<1.;
    if(Bird->IsVisible()!=Show) Bird->SetVisibility(Show);
    if(bTaken && Show)
    {
        // A little paper glider lifts over the player's head, banks through
        // the opening under its lintel, then folds down to a point.
        const double A=T*T*(3.-2.*T);
        const double Size=FMath::Clamp((1.-T)*5.,.01,1.);
        const FVector At(353.-467.*A,34.*FMath::Sin(UE_DOUBLE_PI*A),
                         174.+22.*FMath::Min(1.,5.*T)+2.*FMath::Sin(UE_DOUBLE_PI*3.*T));
        Bird->SetRelativeTransform(FTransform(FRotator(-8.*(1.-A),-10.*FMath::Cos(UE_DOUBLE_PI*A),
            12.*FMath::Sin(UE_DOUBLE_PI*2.*A)),At,FVector(Size)));
    }
    for(int32 I=0;I<2;++I)
        Reels[I]->SetRelativeRotation(FRotator(0.,0.,(bTaken?0.:FMath::Fmod(Now*(I?145.:113.),360.))));
    if(!bTaken)
        Bird->SetRelativeLocationAndRotation(FVector(353.,3.8*FMath::Sin(2.*Now),174.+4.4*FMath::Sin(3.7*Now)),
            FRotator(4.7*FMath::Cos(3.7*Now),7.*FMath::Sin(2.2*Now),7.4*FMath::Sin(3.*Now)));
}

void FRoom::Clear()
{
    if(auto* A=Actor.Get()) A->Destroy();
    const bool Missing=bMissing;
    *this=FRoom{};
    bMissing=Missing;
}
bool FRoom::Present(AEBMCharacter& H) const
{
    const auto* A=Actor.Get();
    auto* Run=UEBMJourney::Find(H);
    if(Owner.Get()!=&H || !Run || Session!=Run->Ticket().Session || !A || A->IsHidden() ||
       !A->GetActorEnableCollision() || !A->GetActorTransform().Equals(Site.Frame,.01) ||
       !Site.Current() || !Lock.IsValid() || !Lock->IsRegistered() || !Screen.IsValid() ||
       !Screen->IsVisible() || !Reels[0].IsValid() || !Reels[1].IsValid() || !Bird.IsValid()) return false;
    for(auto& Dial:Dials) if(!Dial.IsValid() || !Dial->IsVisible()) return false;
    return true;
}
bool FRoom::Front(AEBMCharacter& H) const
{
    return Present(H) && Lift==0. && Site.Reached(H,false,*Actor.Get());
}
bool FRoom::Inside(AEBMCharacter& H) const
{
    return Present(H) && Lift==1. && Lock->GetRelativeLocation().Z>343. &&
        Bird->IsVisible() && Site.Reached(H,true,*Actor.Get());
}

void FRoom::Step(AEBMCharacter& H,UEBMJourney& Run,double Now,double Dt)
{
    if(Owner.Get()!=&H || Session!=Run.Ticket().Session || (Actor.IsValid() && !Present(H))) Clear();
    Owner=&H;
    Session=Run.Ticket().Session;
    const bool Open=Run.Get(Page,TEXT("open"))!=0;
    const bool Taken=Run.Get(Page,TEXT("record"))!=0;
    if(!Actor.IsValid())
    {
        if(bMissing || Now<Retry) return;
        Retry=Now+8.;
        if(!Site.Search(H) || !Build(H,Open)) return;
        bCarried=Taken;
        Paint(Now,Taken);
    }
    // This shutter can only rise. No timer or failed action can close it
    // around somebody. A changed profile first removes the entire booth.
    if(Open && Lift<1.)
    {
        Lift=FMath::Min(1.,Lift+FMath::Min(.09,Dt)/1.36);
        Paint(Now,Taken);
    }
    const double Distance=FVector::DistSquared(Site.Frame.GetLocation(),H.GetActorLocation());
    if(Distance>1750.*1750.) return;
    if(!Open || Lift>=1.) Paint(Now,Taken);
    if(!Taken && Now>=Prompt && Distance<380.*380. && EBMBook::Ready(H))
    {
        if(Front(H)) H.Notify(TEXT("Adventure Book / Out and about / Platform Zero. Try the three dials."));
        else if(Inside(H)) H.Notify(TEXT("The reels are turning. Read Platform Zero to play the tape."));
        else return;
        Prompt=Now+19.;
    }
}
}

bool UEBMQuietRoom::ShouldCreateSubsystem(UObject* Outer) const
{
    const auto* W=Cast<UWorld>(Outer);
    return W && W->IsGameWorld() && Super::ShouldCreateSubsystem(Outer) && EBMJourney::Enabled() &&
        FParse::Param(FCommandLine::Get(),TEXT("EBMQuietRoom"));
}
void UEBMQuietRoom::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    State=MakeShared<EBMQuiet::FRoom>();
}
void UEBMQuietRoom::Deinitialize()
{
    if(State) State->Clear();
    State.Reset();
    Super::Deinitialize();
}
TStatId UEBMQuietRoom::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UEBMQuietRoom,STATGROUP_Tickables);
}
void UEBMQuietRoom::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* W=GetWorld();
    if(!State || !W || W->IsPaused() || !FMath::IsFinite(Dt) || Dt<=0.f || W->GetNetMode()!=NM_Standalone) return;
    auto* PC=W->GetFirstPlayerController();
    auto* H=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    auto* Run=IsValid(H)?UEBMJourney::Find(*H):nullptr;
    if(!Run || !Run->Ticket().Session.IsValid() || !H->HasAuthority())
    {
        if(State->Actor.IsValid() || State->Session.IsValid()) State->Clear();
        return;
    }
    State->Step(*H,*Run,W->GetTimeSeconds(),Dt);
}
EBMQuiet::FRoom* UEBMQuietRoom::For(AEBMCharacter& Hero)
{
    auto* Service=Hero.GetWorld()?Hero.GetWorld()->GetSubsystem<UEBMQuietRoom>():nullptr;
    return Service && Service->State && Service->State->Present(Hero)?Service->State.Get():nullptr;
}
bool UEBMQuietRoom::Listed(AEBMCharacter& Hero)
{
    auto* W=Hero.GetWorld();
    auto* Run=UEBMJourney::Find(Hero);
    return W && W->GetSubsystem<UEBMQuietRoom>() && Run &&
        (Run->Get(EBMQuiet::Page,TEXT("open")) || UEBMQuietRoom::For(Hero));
}

