#include "EBMGoodTurn.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#if __has_include("../Storybook/EBMStorybook.h") && __has_include("../Journey/EBMJourney.h")
#define EBM_CIVIC_ACTIVE 1
#include "EBMCivic.h"
#endif

bool UEBMGoodTurn::ShouldCreateSubsystem(UObject* Outer) const
{
#if defined(EBM_CIVIC_ACTIVE)
    const auto* W=Cast<UWorld>(Outer);
    return W && W->IsGameWorld() && Super::ShouldCreateSubsystem(Outer) &&
           EBMJourney::Enabled() && FParse::Param(FCommandLine::Get(),TEXT("EBMGoodTurn"));
#else
    return false;
#endif
}

void UEBMGoodTurn::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
#if defined(EBM_CIVIC_ACTIVE)
    for(const auto* Name:EBMCivic::Assets)
    {
        const auto Path=FString::Printf(TEXT("/Game/Generated/GoodTurn/G01/SM_%s.SM_%s"),Name,Name);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        if(!IsValid(Mesh) || Mesh->GetPathName()!=Path)
        {
            UE_LOG(LogTemp,Warning,TEXT("Cycle post library incomplete. Missing %s"),Name);
            Models.Reset();
            return;
        }
        Models.Add(Mesh);
    }
    Scene=MakeShared<EBMCivic::FScene>();
#endif
}

void UEBMGoodTurn::Deinitialize()
{
#if defined(EBM_CIVIC_ACTIVE)
    if(Scene) Scene->Forget();
    Scene.Reset();
#endif
    Models.Reset();
    Super::Deinitialize();
}

TStatId UEBMGoodTurn::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UEBMGoodTurn,STATGROUP_Tickables);
}

void UEBMGoodTurn::Tick(float DeltaSeconds)
{
#if defined(EBM_CIVIC_ACTIVE)
    auto* W=GetWorld();
    if(!Scene || !W || W->GetNetMode()!=NM_Standalone || W->IsPaused()) return;
    const double Now=W->GetTimeSeconds();
    if(NextRefresh>Now && NextRefresh-Now<=.25) return;
    NextRefresh=Now+.22;
    const auto* PC=W->GetFirstPlayerController();
    auto* Hero=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    const auto* Book=Hero?UEBMJourney::Find(*Hero):nullptr;
    if(Book) Scene->Refresh(*Hero,*Book,Now,Models);
    else if(Scene->Session.IsValid()) Scene->Forget();
#endif
}

void UEBMGoodTurn::Open(AActor& City,const TArray<FTransform>& Sites,FAdmit Predicate)
{
#if defined(EBM_CIVIC_ACTIVE)
    if(!Predicate || !Predicate(City) || !City.GetWorld() || City.GetNetMode()!=NM_Standalone ||
       !City.IsActorTickEnabled() || Sites.Num()!=EBMCivic::Town) return;
    auto* S=City.GetWorld()->GetSubsystem<UEBMGoodTurn>();
    if(!S || !S->Scene || S->Scene->Host.IsValid()) return;
    for(int32 I=0;I<Sites.Num();++I)
    {
        const auto& T=Sites[I];
        if(T.ContainsNaN() || !T.GetScale3D().Equals(FVector::OneVector,.001) ||
           T.GetUnitAxis(EAxis::Z).Z<.9999) return;
        for(int32 J=0;J<I;++J)
            if(FVector::Dist2D(T.GetLocation(),Sites[J].GetLocation())<5900.) return;
    }
    S->Scene->Host=&City;
    S->Scene->Original=City.GetActorTransform();
    S->Scene->Admit=Predicate;
    S->Scene->Centres=Sites;
#endif
}

void UEBMGoodTurn::Close(AActor& City)
{
#if defined(EBM_CIVIC_ACTIVE)
    auto* W=City.GetWorld();
    auto* S=W?W->GetSubsystem<UEBMGoodTurn>():nullptr;
    if(S && S->Scene && S->Scene->Host.Get()==&City) S->Scene->Withdraw();
#endif
}

const EBMCivic::FScene* UEBMGoodTurn::Board(AEBMCharacter& Hero)
{
#if defined(EBM_CIVIC_ACTIVE)
    auto* W=Hero.GetWorld();
    auto* S=W?W->GetSubsystem<UEBMGoodTurn>():nullptr;
    const auto* Book=UEBMJourney::Find(Hero);
    if(S && S->Scene && Book && Book->Ticket().Session==S->Scene->Session) return S->Scene.Get();
#endif
    return nullptr;
}

// A book action can occur while the world is paused. Keep the existing
// mesh and the ledger in sync without ticking the world or creating props.
void UEBMGoodTurn::Redraw(AEBMCharacter& Hero)
{
#if defined(EBM_CIVIC_ACTIVE)
    if(!Board(Hero)) return;
    auto* S=Hero.GetWorld()->GetSubsystem<UEBMGoodTurn>();
    const EBMCivic::FReport Record(*UEBMJourney::Find(Hero));
    for(int32 I=0;I<EBMCivic::Total;++I)
    {
        auto& P=S->Scene->Posts[I];
        const int32 Model=Record.Model(I);
        if(!P.Cabinet.IsValid() || P.Look==Model) continue;
        if(!S->Models.IsValidIndex(Model) || !IsValid(S->Models[Model].Get()) ||
           !P.Load(Hero,*S->Models[Model].Get(),Model)) P.Clear();
    }
#endif
}

// The call site is the real road branch after the complete ground substep.
// This observes the accepted translation. Never infer a hit from a key, a
// desired velocity, a camera, an intended path or a previous frame.
bool UEBMGoodTurn::Drive(AEBMCharacter& Hero,AActor& Car,const FVector& Start,
                        const FVector& HullHalfSize,double StepSeconds,FString& Message)
{
#if defined(EBM_CIVIC_ACTIVE)
    const FVector End=Car.GetActorLocation();
    if(!FMath::IsFinite(StepSeconds) || StepSeconds<=0. || StepSeconds>.02 ||
       !HullHalfSize.Equals(FVector(231,105,73),.5) || Start.ContainsNaN() || End.ContainsNaN() ||
       Car.IsHidden() || !Car.GetActorEnableCollision() || Hero.GetAttachParentActor()!=&Car ||
       !Car.HasAuthority() || !Car.GetWorld() || Car.GetWorld()!=Hero.GetWorld() ||
       !Car.GetActorScale3D().Equals(FVector::OneVector,.001)) return false;
    const FVector Forward=Car.GetActorForwardVector();
    const FVector Right=Car.GetActorRightVector();
    const FVector Travel=End-Start;
    const double Lateral=FVector::DotProduct(Travel,Right);
    const double Longitudinal=FVector::DotProduct(Travel,Forward);
    const double Speed=FMath::Abs(Longitudinal)/StepSeconds;
    if(!FMath::IsFinite(Speed) || Speed<480. || Speed>3251. || FMath::Abs(Lateral)>.2 ||
       FMath::Abs(Travel.Z)>35.1 || FMath::Abs(Forward.Z)>.001 || FMath::Abs(Right.Z)>.001)
        return false;
    const auto* SceneNow=Board(Hero);
    if(!SceneNow || !SceneNow->Admitted() || Car.GetOwner()!=SceneNow->Host.Get()) return false;
    const FVector Direction=Longitudinal>0.?Forward:-Forward;
    for(int32 I=0;I<EBMCivic::Total;++I)
    {
        const auto& P=SceneNow->Posts[I];
        if(!P.Cabinet.IsValid()) continue;
        // The actual leading face must cross the central upright. Requiring
        // the centreline inside the bumper discounts corner grazes, turning
        // in place and continual contact. The post never blocks the car.
        const double Before=FVector::DotProduct(P.Foot-Start,Direction)-HullHalfSize.X;
        const double After=FVector::DotProduct(P.Foot-End,Direction)-HullHalfSize.X;
        if(Before<=0. || After>0.) continue;
        const auto Where=FMath::Lerp(Start,End,Before/(Before-After));
        if(FMath::Abs(FVector::DotProduct(P.Foot-Where,Right))>HullHalfSize.Y-8. ||
           FMath::Abs(P.Foot.Z+80.-Where.Z)>HullHalfSize.Z-10. || !SceneNow->Current(Hero,I)) continue;
        return EBMCivic::Impact(Hero,I,Message);
    }
#endif
    return false;
}

#if defined(EBM_CIVIC_ACTIVE)
#undef EBM_CIVIC_ACTIVE
#endif

