#include "EBMTrail.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMTrail
{
constexpr const TCHAR* Models[]={
    TEXT("PipBody"),TEXT("PipHead"),TEXT("PipFront"),TEXT("PipBack"),TEXT("PipTail"),
    TEXT("MicaBody"),TEXT("MicaHead"),TEXT("MicaFront"),TEXT("MicaBack"),TEXT("MicaTail"),
    TEXT("Sola"),TEXT("SolaFan"),TEXT("SolaLens"),TEXT("Star")
};
constexpr int32 Parts=8;
const FVector Z=FVector::UpVector;

struct FGuide
{
    TWeakObjectPtr<AActor> Visual;
    TWeakObjectPtr<UStaticMeshComponent> Pieces[Parts];
    TWeakObjectPtr<AEBMNode> Scent;
    FGuid Session;
    int32 Pet=INDEX_NONE;
    double Yaw=0.,Stride=0.,Until=0.,Retry=0.,Stuck=0.,OffGround=0.;
    bool bPin=false;

    void Dismiss()
    {
        if(auto* A=Visual.Get()) A->Destroy();
        Visual.Reset();
        Scent.Reset();
        for(auto& Part:Pieces) Part.Reset();
        Stuck=OffGround=Stride=0.;
        Retry=Until=0.;
    }

    bool Visible(const AEBMCharacter& H,const FVector& From,AEBMNode* Node) const
    {
        if(!IsValid(Node) || Node->GetWorld()!=H.GetWorld() || Node->IsHidden() ||
           Node->bDepleted || Node->HP<=0 || Node->Kind!=Friends[Pet].Kind) return false;
        FHitResult Hit;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMTrailGuide),false,&H);
        return !H.GetWorld()->LineTraceSingleByChannel(Hit,From,Node->GetActorLocation(),ECC_Visibility,Q) ||
               (!Hit.bStartPenetrating && Hit.GetActor()==Node);
    }

    void Search(AEBMCharacter& H,double Now)
    {
        if(Now<Until) return;
        Until=Now+1.35;
        const FVector Eye=H.GetActorLocation()+Z*36.;
        double Best=FMath::Square(Pet==2?1550.:1120.);
        AEBMNode* Found=nullptr;
        for(TActorIterator<AEBMNode> It(H.GetWorld());It;++It)
        {
            if(It->Kind!=Friends[Pet].Kind || It->bDepleted || It->HP<=0) continue;
            const FVector Loc=It->GetActorLocation();
            double Score=FVector::DistSquared(H.GetActorLocation(),Loc);
            if(*It==Scent.Get()) Score*=.75;
            if(Score>=Best || FMath::Abs(Eye.Z-Loc.Z)>310. || !Visible(H,Eye,*It)) continue;
            Best=Score;
            Found=*It;
        }
        Scent=Found;
    }

    static bool Spot(AEBMCharacter& H,const FVector& Point,FVector& Foot,bool Drone)
    {
        if(Point.ContainsNaN()) return false;
        UWorld* W=H.GetWorld();
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMTrailSite),false,&H);
        FHitResult Hit;
        if(!W->LineTraceSingleByChannel(Hit,Point+Z*42.,Point-Z*51.,ECC_WorldStatic,Q) ||
           !Hit.IsValidBlockingHit() || Hit.ImpactNormal.Z<.82 ||
           FMath::Abs(Hit.ImpactPoint.Z-Point.Z)>34. || !IsValid(Hit.GetComponent()) ||
           Hit.GetComponent()->GetMobility()!=EComponentMobility::Static) return false;
        Foot=Hit.ImpactPoint+Z*2.;
        const FVector Mid=Foot+Z*(Drone?86.:33.);
        return !W->OverlapBlockingTestByChannel(Mid,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(Drone?32.f:26.f,Drone?34.f:32.f),Q);
    }

    bool Clear(AEBMCharacter& H,const FVector& A,const FVector& B) const
    {
        if(A.ContainsNaN() || B.ContainsNaN()) return false;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMTrailPath),false,&H);
        const FVector Mid=Z*(Pet==2?86.:34.);
        const auto Size=FCollisionShape::MakeCapsule(Pet==2?32.f:26.f,32.f);
        return !H.GetWorld()->SweepTestByChannel(A+Mid,B+Mid,FQuat::Identity,ECC_Pawn,Size,Q) &&
               !H.GetWorld()->LineTraceTestByChannel(A+Mid,B+Mid,ECC_Visibility,Q);
    }

    bool Start(AEBMCharacter& H,const FVector& Feet,const TArray<TObjectPtr<UStaticMesh>>& Library)
    {
        FVector Foot;
        bool OK=false;
        for(double Offset:{128.,-128.,92.,-92.,155.,-155.,35.,-35.})
        {
            const FVector Around=FRotator(0.,H.GetActorRotation().Yaw+Offset,0.).Vector();
            if(Spot(H,Feet+Around*139.,Foot,Pet==2) && Clear(H,Feet,Foot)){OK=true;break;}
        }
        if(!OK) return false;
        FActorSpawnParameters Info;
        Info.Owner=&H;
        Info.ObjectFlags|=RF_Transient;
        Info.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* A=H.GetWorld()->SpawnActor<AActor>(Foot,FRotator::ZeroRotator,Info);
        if(!A) return false;
        Visual=A;
        auto* Pivot=NewObject<USceneComponent>(A,NAME_None,RF_Transient);
        A->AddInstanceComponent(Pivot);
        A->SetRootComponent(Pivot);
        Pivot->SetMobility(EComponentMobility::Movable);
        Pivot->RegisterComponent();
        A->SetActorEnableCollision(false);
        Yaw=H.GetActorRotation().Yaw;
        A->SetActorLocationAndRotation(Foot,FRotator(0,Yaw,0));
        const int32 Critter[]={0,1,2,2,3,3,4,13};
        const int32 Scout[]={10,12,11,11,-1,-1,-1,13};
        for(int32 I=0;I<Parts;++I)
        {
            const int32 Slot=Pet==2?Scout[I]:I==7?13:Pet*5+Critter[I];
            if(Slot<0 || (I==7 && !bPin)) continue;
            if(!Library.IsValidIndex(Slot) || !Library[Slot]) {Dismiss();return false;}
            auto* Part=NewObject<UStaticMeshComponent>(A,NAME_None,RF_Transient);
            A->AddInstanceComponent(Part);
            Part->SetupAttachment(Pivot);
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetStaticMesh(Library[Slot]);
            Part->RegisterComponent();
            Pieces[I]=Part;
        }
        return true;
    }

    void Pose(double Time,double Travel,double Dt)
    {
        const auto Place=[&](int32 I,FVector P,FRotator R=FRotator::ZeroRotator)
        {
            if(auto* Part=Pieces[I].Get()) Part->SetRelativeLocationAndRotation(P,R);
        };
        const double Speed=FMath::Clamp(Travel/FMath::Max(.01,Dt)/280.,0.,1.);
        const bool Interested=Scent.IsValid();
        const double Bob=FMath::Sin(3.7*Time);
        if(Pet==2)
        {
            const FVector Float(0,0,86.+4.3*Bob+Speed*4.);
            const FRotator Dip(-6.*Speed,0,0);
            Place(0,Float,Dip);
            Place(1,Float+Dip.RotateVector(FVector(11.,0,1.)),FRotator(Interested?-9.:1.,0,0));
            for(int32 I=0;I<2;++I)
            {
                const double S=I?1.:-1.;
                Place(I+2,Float+Dip.RotateVector(FVector(-1.,S*21.,2.7)),
                      FRotator(-6.*Speed,FMath::Fmod(Time*S*994.,360.),0.));
            }
            Place(7,Float+FVector(11.,0,-6.));
            return;
        }
        Stride=FMath::Fmod(Stride+Travel*(Pet==0?.135:.153),2.*UE_DOUBLE_PI);
        const double Hop=.44*Bob+1.57*Speed*FMath::Square(FMath::Sin(Stride));
        Place(0,Z*Hop,FRotator(.65*Bob,0.,1.4*Speed*FMath::Cos(Stride)));
        Place(1,FVector(15,0,32+Hop),FRotator(Interested?-12.+3.*Bob:1.4*Bob,
              Interested?0.:5.*FMath::Sin(1.85*Time),Interested?7.:0.));
        // Opposite fore and rear paws plant together. The raised pair
        // returns forward while the other pair moves back on the ground.
        for(int32 I=0;I<4;++I)
        {
            const double Phase=Stride+((I==1 || I==2)?UE_DOUBLE_PI:0.);
            const double Swing=Speed*FMath::Cos(Phase);
            const double Lift=FMath::Max(0.,-FMath::Sin(Phase))*Speed;
            const double Pitch=Swing*28.;
            const double Turn=FMath::DegreesToRadians(Pitch);
            const double Foot=22.*(1.-FMath::Cos(Turn));
            Place(2+I,FVector(I<2?13.:-13.,I%2?7.:-7.,22.+5.*Lift-Foot),
                  FRotator(Pitch,0,0));
        }
        Place(6,FVector(-19.,0,25.+Hop),FRotator(4.*Bob,
            (Interested?31.:19.)*FMath::Sin(Time*(Pet==0?8.:3.3)),0));
        Place(7,FVector(25.2,0,28.2+Hop));
    }

void Step(AEBMCharacter& H,UEBMJourney& Run,double Dt,const TArray<TObjectPtr<UStaticMesh>>& Library)
    {
        const int32 Want=int32(Run.Get(Page,TEXT("with")))-1;
        const bool Pin=Run.Get(Page,TEXT("medal"))!=0;
        if(Session!=Run.Ticket().Session || Want!=Pet || Pin!=bPin)
        {
            Dismiss();
            Pet=Want;
            bPin=Pin;
            Session=Run.Ticket().Session;
        }
        if(Pet<0 || Pet>2) return;
        const double Now=H.GetWorld()->GetTimeSeconds();
        if(Now<Retry) return;
        const FVector Feet=H.GetActorLocation()-Z*H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        auto* Move=H.GetCharacterMovement();
        if(!Move || !Move->IsMovingOnGround())
        {
            OffGround+=Dt;
            if(OffGround>1.4) Dismiss();
            return;
        }
        OffGround=0.;
        if(!Visual.IsValid() && !Start(H,Feet,Library)){Retry=Now+1.4;return;}
        auto* A=Visual.Get();
        const FVector Here=A->GetActorLocation();
        if(FVector::DistSquared(Here,Feet)>1100.*1100. || FMath::Abs(Feet.Z-Here.Z)>148.)
        {
            Dismiss();
            Retry=Now+.72;
            return;
        }
        Search(H,Now);
        if(Scent.IsValid() && !Visible(H,H.GetActorLocation()+Z*36.,Scent.Get())) Scent.Reset();
        const FVector Forward=H.GetActorForwardVector().GetSafeNormal2D();
        const FVector Side=FVector::CrossProduct(Z,Forward);
        FVector Goal=Feet-Forward*118.+Side*73.;
        if(Scent.IsValid() && H.GetVelocity().Size2D()<215.)
        {
            const FVector Towards=Scent->GetActorLocation()-Feet;
            const FVector Ahead=Towards.GetSafeNormal2D();
            Goal=Feet+Ahead*FMath::Clamp(Towards.Size2D()-115.,0.,194.)
                 +FVector::CrossProduct(Z,Ahead)*90.;
        }
        FVector Next=Here;
        const double Range=FVector::Dist2D(Here,Goal);
        const double StepSize=Dt*FMath::Clamp(168.+Range*2.45,168.,1020.);
        if(Range>32.)
        {
            const FVector Dir=(Goal-Here).GetSafeNormal2D();
            // Short ground-supported steps. A missing floor or a fence is
            // never a reason to slide the companion through the obstruction.
            for(double YawOffset:{0.,37.,-37.,71.,-71.})
            {
                const FVector D=Dir.RotateAngleAxis(YawOffset,Z);
                const FVector Wanted=Here+D*FMath::Min(Range,StepSize);
                FVector Foot;
                if(!Spot(H,Wanted,Foot,Pet==2) || FMath::Abs(Foot.Z-Here.Z)>16. ||
                   !Clear(H,Here,Foot)) continue;
                Next=Foot;
                break;
            }
        }
        const double Travel=FVector::Dist2D(Here,Next);
        if(Travel<.2 && Range>205.) Stuck+=Dt;
        else Stuck=0.;
        if(Stuck>1.15){Dismiss();Retry=Now+1.;return;}
        const FVector Look=Travel>.2?Next-Here:Scent.IsValid()?Scent->GetActorLocation()-Next:
                           H.GetActorLocation()-Next;
        const double Desired=Look.Rotation().Yaw;
        Yaw=FMath::UnwindDegrees(Yaw+FMath::Clamp(FMath::UnwindDegrees(Desired-Yaw),-400.*Dt,400.*Dt));
        A->SetActorLocationAndRotation(Next,FRotator(0,Yaw,0));
        Pose(Now,Travel,Dt);
    }
};
}

UEBMTrailFriends::UEBMTrailFriends()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickInterval=1.f/30.f;
    PrimaryComponentTick.TickGroup=TG_PostPhysics;
}

void UEBMTrailFriends::Install(AEBMCharacter& H,FOnFoot Check)
{
    if(!Check || !EBMJourney::Enabled() || !FParse::Param(FCommandLine::Get(),TEXT("EBMTrailFriends")) ||
       !H.HasAuthority() || H.GetNetMode()!=NM_Standalone || H.FindComponentByClass<UEBMTrailFriends>()) return;
    auto* C=NewObject<UEBMTrailFriends>(&H,NAME_None,RF_Transient);
    H.AddInstanceComponent(C);
    C->OnFoot=Check;
    C->Guide=MakeShared<EBMTrail::FGuide>();
    for(const auto* Name:EBMTrail::Models)
    {
        const FString Path=FString::Printf(TEXT("/Game/Generated/TrailFriends/P01/SM_%s.SM_%s"),Name,Name);
        C->Shapes.Add(LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn));
    }
    C->RegisterComponent();
}

bool UEBMTrailFriends::Ready(int32 Pet) const
{
    if(Pet<0 || Pet>2 || Shapes.Num()!=14 || !Shapes[13]) return false;
    for(int32 I=Pet*5;I<(Pet==2?13:Pet*5+5);++I) if(!Shapes[I]) return false;
    return true;
}

bool UEBMTrailFriends::PointsAt(int32 Pet,const AEBMNode* Node) const
{
    auto* H=Cast<AEBMCharacter>(GetOwner());
    auto* Run=IsValid(H)?UEBMJourney::Find(*H):nullptr;
    return Run && Pet>=0 && Pet<3 && Guide && Guide->Pet==Pet && Guide->Session==Run->Ticket().Session &&
        Guide->Visual.IsValid() && IsValid(Node) && Guide->Scent.Get()==Node &&
        FVector::DistSquared(H->GetActorLocation(),Guide->Visual->GetActorLocation())<540.*540. &&
        Guide->Visible(*H,H->GetActorLocation()+EBMTrail::Z*36.,Guide->Scent.Get());
}

FString UEBMTrailFriends::Clue() const
{
    auto* H=Cast<AEBMCharacter>(GetOwner());
    auto* Run=IsValid(H)?UEBMJourney::Find(*H):nullptr;
    if(!Guide || !Run || Guide->Session!=Run->Ticket().Session || !Guide->Visual.IsValid() ||
       Guide->Pet<0 || Guide->Pet>=3) return TEXT("Take a few steps in the open to call your friend.");
    const auto& Friend=EBMTrail::Friends[Guide->Pet];
    if(!Guide->Scent.IsValid())
        return FString::Printf(TEXT("%s is looking for %s. Explore a little further."),Friend.Name,Friend.Finds);
    const FVector Offset=Guide->Scent->GetActorLocation()-H->GetActorLocation();
    const TCHAR* Way=FVector::DotProduct(H->GetActorForwardVector(),Offset.GetSafeNormal2D())<-.45?TEXT("behind you"):
        FVector::DotProduct(H->GetActorRightVector(),Offset.GetSafeNormal2D())>.4?TEXT("to your right"):
        FVector::DotProduct(H->GetActorRightVector(),Offset.GetSafeNormal2D())<-.4?TEXT("to your left"):TEXT("ahead");
    return FString::Printf(TEXT("%s spotted %s, %.0f m %s. Gather there."),Friend.Name,Friend.Finds,
                           FMath::Max(1.,Offset.Size2D()*.01),Way);
}

void UEBMTrailFriends::TickComponent(float Dt,ELevelTick How,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,How,Tick);
    if(!Guide) return;
    auto* H=Cast<AEBMCharacter>(GetOwner());
    auto* Run=IsValid(H)?UEBMJourney::Find(*H):nullptr;
    if(!Run || !Run->Writable() || H->Bands<=0 || H->IsHidden() || H->GetAttachParentActor() ||
       !H->GetActorEnableCollision() || !OnFoot || !OnFoot(*H) ||
       !Ready(int32(Run->Get(EBMTrail::Page,TEXT("with")))-1))
    {
        if(Guide->Visual.IsValid() || Guide->Scent.IsValid()) Guide->Dismiss();
        return;
    }
    if(FMath::IsFinite(Dt) && Dt>0.) Guide->Step(*H,*Run,FMath::Min(.08,double(Dt)),Shapes);
}

void UEBMTrailFriends::EndPlay(const EEndPlayReason::Type End)
{
    if(Guide) Guide->Dismiss();
    Guide.Reset();
    Super::EndPlay(End);
}

