#include "EBMFootfall.h"
#include "../Meridian/EBMMeridianCity.h"
#include "../Environment/EBMDayNightCycle.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "EngineUtils.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"

namespace EBMStreetLife
{
struct FWalk
{
    int32 X0,Y0,X1,Y1,ShopSide;
    FVector First() const {return FVector(X0,Y0,8.5);}
    FVector Last() const {return FVector(X1,Y1,8.5);}
    FVector Centre() const {return .5*(First()+Last());}
};
#include "EBMPavements.inl"

static FIntPoint Cell(const FVector& P)
{
    return FIntPoint(FMath::FloorToInt(P.X/6500.),FMath::FloorToInt(P.Y/6500.));
}
static bool Ready(const AEBMMeridianCity* H)
{
    return IsValid(H) && H->bSiteReleased && H->IsActorTickEnabled() && !H->IsHidden() &&
        H->GetNetMode()==NM_Standalone && H->ActorHasTag(TEXT("EBM_MERIDIAN_2526")) &&
        H->GetActorScale3D().Equals(FVector::OneVector,.0001) && FMath::IsFinite(H->AirTrafficScale) &&
        H->AirTrafficScale>0.f && FMath::Abs(H->GetActorRotation().Pitch)<.01 && FMath::Abs(H->GetActorRotation().Roll)<.01;
}

static double Turn(double From,double Target,double Degrees)
{
    return FMath::UnwindDegrees(From+FMath::Clamp(FMath::UnwindDegrees(Target-From),-Degrees,Degrees));
}
}

UEBMFootfall::UEBMFootfall()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

void UEBMFootfall::Open(AEBMMeridianCity& City)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMFootfall")) ||
       !EBMStreetLife::Ready(&City) || City.FindComponentByClass<UEBMFootfall>()) return;
    auto* C=NewObject<UEBMFootfall>(&City,NAME_None,RF_Transient);
    City.AddInstanceComponent(C);
    if(!C->Create(City))
    {
        for(auto& M:C->Pieces) if(IsValid(M.Get())) M->DestroyComponent();
        C->DestroyComponent();
        UE_LOG(LogTemp,Warning,TEXT("Meridian residents withheld. The F01 models are unavailable."));
        return;
    }
    C->RegisterComponent();
}

bool UEBMFootfall::Create(AEBMMeridianCity& City)
{
    using namespace EBMStreetLife;
    bReduced=City.AirTrafficScale<.6f;
#if PLATFORM_ANDROID || PLATFORM_IOS
    bReduced=true;
#endif
    Limit=bReduced?9:24;
    SetComponentTickInterval(bReduced?1.f/24.f:0.f);
    const TCHAR* Names[]={TEXT("Head0"),TEXT("Head1"),TEXT("Head2"),TEXT("Head3"),
        TEXT("Coat0"),TEXT("Coat1"),TEXT("Coat2"),TEXT("Coat3"),TEXT("Thigh"),TEXT("Shin"),
        TEXT("Sleeve"),TEXT("Forearm"),TEXT("Glove"),TEXT("Shoe")};
    for(const TCHAR* Id:Names)
    {
        const FString Path=FString::Printf(TEXT("/Game/Generated/Footfall/F01/SM_%s.SM_%s"),Id,Id);
        auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        if(!IsValid(Asset) || Asset->GetPathName()!=Path) return false;
        auto* Mesh=NewObject<UInstancedStaticMeshComponent>(&City,NAME_None,RF_Transient);
        City.AddInstanceComponent(Mesh);
        Pieces.Add(Mesh);
        Mesh->SetupAttachment(City.GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Asset);
        Mesh->SetCastShadow(!bReduced);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->RegisterComponent();
        if(!Mesh->IsRegistered()) return false;
    }
    Batch.SetNum(Pieces.Num());
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Pavements));++I)
        Cells.FindOrAdd(Cell(Pavements[I].Centre())).Add(I);
    return true;
}

bool UEBMFootfall::ValidFloor(FVector Local) const
{
    FHitResult Hit;
    const FVector P=GetOwner()->GetActorTransform().TransformPosition(Local);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMFootfallGround),true);
    if(!GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,40.),P-FVector(0,0,25.),ECC_Visibility,Query) ||
       !Hit.IsValidBlockingHit() || Hit.ImpactNormal.Z<.99 || FMath::Abs(Hit.ImpactPoint.Z-P.Z)>1.65)
        return false;
    auto* A=Hit.GetActor();
    auto* C=Hit.GetComponent();
    return IsValid(A) && !A->IsHidden() && IsValid(C) && C->IsRegistered() && C->IsVisible() &&
        C->GetMobility()==EComponentMobility::Static && C->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block &&
        A->ActorHasTag(TEXT("EBM_MERIDIAN_2526")) && A->ActorHasTag(TEXT("EBM_MERIDIAN_PAVING"));
}

bool UEBMFootfall::Clear(FWalker& W,bool bWholeRoute) const
{
    const FTransform& Base=GetOwner()->GetActorTransform();
    const FVector P=bWholeRoute?W.A:W.Feet();
    const FVector Q=bWholeRoute?W.A+W.Length*W.Axis:
        W.A+FMath::Clamp(W.Along+W.Sign*117.,0.,W.Length)*W.Axis;
    const double Half=92.*W.Scale;
    const FVector Up(0,0,Half+4.);
    const auto Shape=FCollisionShape::MakeCapsule(float(37.*W.Scale),float(Half));
    FCollisionQueryParams Params(SCENE_QUERY_STAT(EBMFootfallObstacle),false);
    FHitResult Hit;
    if(GetWorld()->SweepSingleByChannel(Hit,Base.TransformPosition(P+Up),Base.TransformPosition(Q+Up),
      FQuat::Identity,ECC_Pawn,Shape,Params))
    {
        W.bOverlap=Hit.bStartPenetrating || Hit.Distance<.2f;
        return false;
    }
    W.bOverlap=false;
    return true;
}

void UEBMFootfall::Populate(const FVector& Eye,double Now)
{
    using namespace EBMStreetLife;
    if(!Sky.IsValid() && Now>=ClockAt)
    {
        ClockAt=Now+4.;
        for(TActorIterator<AEBMDayNightCycle> It(GetWorld());It;++It)
            if(It->IsActorTickEnabled()){Sky=*It;break;}
    }
    if(Sky.IsValid() && !Sky->IsActorTickEnabled()) Sky.Reset();
    const double Hour=Sky.IsValid()?Sky->GetHour():12.;
    if(Hour<5. || Hour>=23.) Density=.16;
    else if(Hour<7. || Hour>=20.) Density=.43;
    else if(Hour<9. || (Hour>=16. && Hour<19.)) Density=.94;
    else Density=.71;
    const double Range=bReduced?5800.:9500.;
    for(auto It=Walkers.CreateIterator();It;++It)
    {
        const auto& W=It.Value();
        const double D=FVector::DistSquared(Eye,W.Feet());
        if(D>FMath::Square(Range+1250.) || (D>FMath::Square(Range*.65) && W.Shelf>Density))
            It.RemoveCurrent();
    }
    for(auto It=Unavailable.CreateIterator();It;++It) if(It.Value()<=Now) It.RemoveCurrent();
    if(Walkers.Num()>=Limit) return;
    TArray<int32,TInlineAllocator<96>> Candidates;
    const FIntPoint ID=Cell(Eye);
    for(int32 X=-2;X<=2;++X)
    for(int32 Y=-2;Y<=2;++Y)
    {
        const auto* List=Cells.Find(ID+FIntPoint(X,Y));
        if(!List) continue;
        for(int32 I:*List)
            if(!Walkers.Contains(I) && !Unavailable.Contains(I) &&
               FVector::DistSquared(Pavements[I].Centre(),Eye)<Range*Range)
                Candidates.Add(I);
    }
    Candidates.Sort([&](int32 A,int32 B)
    {
        return FVector::DistSquared(Eye,Pavements[A].Centre())<FVector::DistSquared(Eye,Pavements[B].Centre());
    });
    // Limit activation work on a sudden camera change or a streamed cell.
    int32 Fresh=bReduced?2:4;
    for(int32 I:Candidates)
    {
        if(Walkers.Num()>=Limit || Fresh<=0) break;
        FRandomStream Rng(8573+I*7157);
        FWalker W;
        W.Shelf=Rng.GetFraction();
        if(W.Shelf>Density) continue;
        const auto& Way=Pavements[I];
        W.A=Way.First();
        W.ShopSide=Way.ShopSide;
        W.Axis=(Way.Last()-W.A).GetSafeNormal();
        W.Length=FVector::Dist(W.A,Way.Last());
        W.Along=W.Length*Rng.FRandRange(.18f,.82f);
        W.Sign=Rng.GetFraction()<.5?-1.:1.;
        W.Heading=(W.Axis*W.Sign).Rotation().Yaw;
        W.Face=Rng.RandRange(0,3);
        W.Coat=Rng.RandRange(0,3);
        W.Scale=Rng.FRandRange(.923f,1.073f);
        W.Cruise=W.Scale*Rng.FRandRange(96.f,143.f);
        W.Phase=Rng.GetFraction();
        --Fresh;
        if(!ValidFloor(W.A) || !ValidFloor(W.Feet()) || !ValidFloor(Way.Last()) || !Clear(W,true))
        {
            Unavailable.Add(I,Now+3.);
            continue;
        }
        Walkers.Add(I,W);
    }
}
void UEBMFootfall::Move(FWalker& W,double Dt,const FVector& Visitor)
{
    using EBMStreetLife::Turn;
    const FVector To=Visitor-W.Feet();
    const double Distance=To.Size();
    if(Distance>540.) W.bGreeted=false;
    W.Wave=FMath::Max(0.,W.Wave-Dt);
    if(!W.bGreeted && Distance<283. && FMath::Abs(To.Z)<215.)
    {
        W.bGreeted=true;
        W.Wave=2.03;
    }
    W.Pause=FMath::Max(0.,W.Pause-Dt);
    W.Yield=W.bStalled?W.Yield+Dt:0.;
    const bool Face=W.Wave>0. || (W.bStalled && Distance<250.);
    double Target=(W.Axis*W.Sign).Rotation().Yaw;
    if(Face) Target=To.Rotation().Yaw;
    else if(W.Pause>.68) Target=W.Axis.Rotation().Yaw+90.*W.ShopSide;
    W.Heading=Turn(W.Heading,Target,Dt*157.);
    const double Watch=Distance<390.?FMath::Clamp(FMath::UnwindDegrees(To.Rotation().Yaw-W.Heading),-57.,57.):0.;
    W.Look=Turn(W.Look,Watch,Dt*162.);
    const double Left=W.Sign>0.?W.Length-W.Along:W.Along;
    const bool Stopped=Face || W.bStalled || W.Pause>0. || FMath::Abs(FMath::UnwindDegrees(Target-W.Heading))>9.;
    const double Desired=Stopped?0.:FMath::Min(W.Cruise,FMath::Sqrt(2.*233.*Left));
    W.Speed+=FMath::Clamp(Desired-W.Speed,-281.*Dt,164.*Dt);
    const double Advance=FMath::Min(Left,W.Speed*Dt);
    W.Along=FMath::Clamp(W.Along+W.Sign*Advance,0.,W.Length);
    W.Phase=FMath::Fmod(W.Phase+Advance/(110.*W.Scale),1.);
    if(!Face && W.Pause<=0. && (Left-Advance<.08 || W.Yield>1.6))
    {
        W.Sign=-W.Sign;
        W.Pause=1.2+.51*W.Coat;
        W.Speed=W.Yield=W.Sense=0.;
    }
}

void UEBMFootfall::Submit()
{
    for(int32 I=0;I<Batch.Num();++I)
    {
        auto* Mesh=Pieces[I].Get();
        auto& Group=Batch[I];
        if(Mesh->IsVisible()==Group.IsEmpty()) Mesh->SetVisibility(!Group.IsEmpty());
        if(Group.IsEmpty()) continue;
        const int32 Old=Mesh->GetInstanceCount();
        if(Old<Group.Num())
        {
            TArray<FTransform> Extra;
            Extra.Append(Group.GetData()+Old,Group.Num()-Old);
            Mesh->AddInstances(Extra,false,false,false);
        }
        const FVector Stage=Group.Last().GetLocation();
        while(Group.Num()<Old) Group.Emplace(FQuat::Identity,Stage,FVector::ZeroVector);
        Mesh->BatchUpdateInstancesTransforms(0,Group,false,true,true);
    }
}

void UEBMFootfall::ResetScene()
{
    for(auto& Mesh:Pieces) if(IsValid(Mesh.Get()) && Mesh->IsVisible()) Mesh->SetVisibility(false);
    Walkers.Reset();
    Unavailable.Reset();
    SearchAt=0.;
}

void UEBMFootfall::TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Group,Tick);
    auto* Host=Cast<AEBMMeridianCity>(GetOwner());
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!EBMStreetLife::Ready(Host) || !PC || !PC->IsLocalController() ||
       !PC->GetPawn() || !FMath::IsFinite(Dt) || Dt<0.f) {ResetScene();return;}
    FVector Where;
    FRotator View;
    PC->GetPlayerViewPoint(Where,View);
    const FTransform& Origin=Host->GetActorTransform();
    const FVector Eye=Origin.InverseTransformPosition(Where);
    if(Eye.ContainsNaN() || FMath::Abs(Eye.Z)>11800. || Eye.X< -6000. || Eye.X>276000. ||
       FMath::Abs(Eye.Y)>116000.) {ResetScene();return;}
    const double Now=GetWorld()->GetTimeSeconds();
    const FVector Guest=Origin.InverseTransformPosition(PC->GetPawn()->GetActorLocation());
    if(Now>=SearchAt)
    {
        SearchAt=Now+(bReduced?.41:.24);
        Populate(Eye,Now);
    }
    for(auto& Array:Batch) Array.Reset();
    for(auto It=Walkers.CreateIterator();It;++It)
    {
        auto& W=It.Value();
        if(Now>=W.Sense)
        {
            W.Sense=Now+(bReduced?.21:.135);
            if(!ValidFloor(W.Feet()))
            {
                Unavailable.Add(It.Key(),Now+2.);
                It.RemoveCurrent();
                continue;
            }
            const double Distance=FMath::Clamp(W.Along+W.Sign*73.,0.,W.Length);
            W.bStalled=!Clear(W,false) || !ValidFloor(W.A+Distance*W.Axis);
        }
        double Remain=FMath::Min(.12,double(Dt));
        while(Remain>0.)
        {
            const double Piece=FMath::Min(Remain,.035);
            Move(W,Piece,Guest);
            Remain-=Piece;
        }
        if(!W.bOverlap && (FMath::Abs(Guest.Z-W.Feet().Z)>204. || FVector::DistSquared2D(Guest,W.Feet())>65.*65.))
            Pose(W,Now);
    }
    Submit();
}

void UEBMFootfall::EndPlay(const EEndPlayReason::Type Reason)
{
    ResetScene();
    Pieces.Reset();
    Batch.Reset();
    Cells.Reset();
    Sky.Reset();
    Super::EndPlay(Reason);
}
