#if __has_include("../Workshop/EBMWorkshop.h") && __has_include("../Journey/EBMJourney.h")
#include "EBMReclaimDisplay.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#if __has_include("../HomeKeys/EBMHomeKeys.h")
#include "../HomeKeys/EBMHomeKeys.h"
#endif

namespace EBMReclaim
{
namespace Fitting
{
static constexpr const TCHAR* Parts[]={TEXT("Tinworks"),TEXT("Drum"),TEXT("Needle"),
                                        TEXT("Tray"),TEXT("Ember"),TEXT("Ready")};
static_assert(UE_ARRAY_COUNT(Parts)==Number);

static bool Sound(AActor* A)
{
    return IsValid(A) && !A->IsHidden() && !A->IsActorBeingDestroyed();
}

static bool Clear(AEBMCharacter& H,const FTransform& Frame)
{
    if(Frame.ContainsNaN() || Frame.GetRotation().GetUpVector().Z<.999 ||
       !Frame.GetScale3D().Equals(FVector::OneVector,.001)) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMReclaimSpace),false,&H);
    const auto P=Frame.GetLocation()+FVector(0,0,21);
    const auto Box=FCollisionShape::MakeBox(FVector(20,24.5,20.5));
    return !H.GetWorld()->OverlapBlockingTestByChannel(P,Frame.GetRotation(),ECC_Pawn,Box,Q) &&
           !H.GetWorld()->OverlapBlockingTestByChannel(P,Frame.GetRotation(),ECC_Visibility,Box,Q);
}

static bool Public(AEBMCharacter& H,AActor& Bench,FTransform& Frame)
{
    const auto Origin=Bench.GetActorLocation();
    if(Origin.ContainsNaN() || FVector::Dist2D(Origin,H.GetActorLocation())>1900.) return false;
    // A native art table can expose its own dry tray socket. A tagged
    // transform is useful when the logical station is a hidden proxy.
    TInlineComponentArray<USceneComponent*> Sockets(&Bench);
    USceneComponent* Socket=nullptr;
    for(auto* Part:Sockets)
    {
        if(!IsValid(Part) || !Part->IsRegistered() || !Part->ComponentHasTag(TEXT("EBM_RECLAIM_TRAY"))) continue;
        if(Socket) return false;
        Socket=Part;
    }
    if(Socket)
    {
        Frame=Socket->GetComponentTransform();
        Frame.SetScale3D(FVector::OneVector);
        return FVector::Dist(Origin,Frame.GetLocation())<205. && Clear(H,Frame);
    }
    if(!Sound(&Bench)) return false;
    const auto Yaw=FRotator(0,Bench.GetActorRotation().Yaw,0).Quaternion();
    UPrimitiveComponent* First=nullptr;
    double Top=0.;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMReclaimBoard),false,&H);
    for(const FVector Offset:{FVector(0,0,0),FVector(19,24,0),FVector(19,-24,0),
                              FVector(-19,24,0),FVector(-19,-24,0)})
    {
        const auto Centre=Origin+Yaw.RotateVector(Offset);
        FHitResult Hit;
        if(!H.GetWorld()->LineTraceSingleByChannel(Hit,Centre+FVector(0,0,175),
            Centre-FVector(0,0,14),ECC_Visibility,Q) || !Hit.IsValidBlockingHit() ||
            Hit.GetActor()!=&Bench || Hit.ImpactNormal.Z<.999) return false;
        if(!First){First=Hit.GetComponent();Top=Hit.ImpactPoint.Z;}
        if(!IsValid(First) || First!=Hit.GetComponent() || !First->IsVisible() ||
            FMath::Abs(Hit.ImpactPoint.Z-Top)>.85) return false;
    }
    Frame=FTransform(Yaw,FVector(Origin.X,Origin.Y,Top+.4));
    return Clear(H,Frame);
}
}

void FDisplay::Close()
{
    if(Board.IsValid()) Board->Destroy();
    Board.Reset();
    Base.Reset();
    for(auto& El:Pieces) El.Reset();
    Hero.Reset();
    Session.Invalidate();
    Playing=false;
    Stamp=-1.;
    AtHome=false;
    Scan=Retry=0.;
}

bool FDisplay::Alive() const
{
    if(!Fitting::Sound(Board.Get()) || !Base.IsValid() || Base->IsActorBeingDestroyed() ||
       !Board->GetActorTransform().Equals(Position,.01)) return false;
    for(const auto& Part:Pieces)
        if(!Part.IsValid() || !Part->IsRegistered() || !IsValid(Part->GetStaticMesh())) return false;
    return true;
}

bool FDisplay::Build(AEBMCharacter& H,AActor& Bench,const FTransform& Frame)
{
    UStaticMesh* Models[Number]{};
    for(int32 I=0;I<Number;++I)
    {
        const auto Asset=FString::Printf(TEXT("/Game/Generated/Reclaim/P01/SM_%s.SM_%s"),
                                        Fitting::Parts[I],Fitting::Parts[I]);
        Models[I]=LoadObject<UStaticMesh>(nullptr,*Asset,nullptr,LOAD_NoWarn);
        if(!IsValid(Models[I]) || Models[I]->GetPathName()!=Asset) return false;
        auto* M=Models[I]->GetMaterial(0);
        if(!IsValid(M) || M->GetPathName()!=TEXT("/Game/Generated/Reclaim/P01/M_Meridian_Metal.M_Meridian_Metal"))
            return false;
    }
    FActorSpawnParameters Args;
    Args.ObjectFlags|=RF_Transient;
    Args.Owner=&H;
    Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* A=H.GetWorld()->SpawnActor<AActor>(Frame.GetLocation(),Frame.Rotator(),Args);
    if(!A) return false;
    Base=&Bench;
    Board=A;
    Position=Frame;
    auto* Pivot=NewObject<USceneComponent>(A,NAME_None,RF_Transient);
    A->AddInstanceComponent(Pivot);
    A->SetRootComponent(Pivot);
    Pivot->SetMobility(EComponentMobility::Movable);
    Pivot->RegisterComponent();
    A->SetActorTransform(Frame);
    A->SetActorEnableCollision(false);
    for(int32 I=0;I<Number;++I)
    {
        auto* Part=NewObject<UStaticMeshComponent>(A,NAME_None,RF_Transient);
        Pieces[I]=Part;
        A->AddInstanceComponent(Part);
        Part->SetupAttachment(Pivot);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCastShadow(I==Casing);
        Part->SetStaticMesh(Models[I]);
        Part->RegisterComponent();
        if(!Part->IsRegistered() || Part->GetStaticMesh()!=Models[I]) return false;
    }
    return Alive();
}

void FDisplay::Step(AEBMCharacter& H,UEBMJourney& Run,double Now)
{
    if(Session!=Run.Ticket().Session || Hero.Get()!=&H)
    {
        Close();
        Hero=&H;
        Session=Run.Ticket().Session;
    }
    if(Now>=Scan && Now>=Retry)
    {
        FTransform Frame=FTransform::Identity;
        AActor* Anchor=nullptr;
        bool House=false;
#if defined(EBM_MACHINE_FRAME_V1)
        if(Run.Get(Page,TEXT("kit"))) Anchor=UEBMHomeKeys::MachineFrame(H,Frame);
        if(Anchor && Fitting::Clear(H,Frame)) House=true;
        else Anchor=nullptr;
#endif
        if(!Anchor)
        {
            auto* Desk=EBMBook::Bound(H,EBMBook::EStation::Bench);
            if(IsValid(Desk) && Fitting::Public(H,*Desk,Frame)) Anchor=Desk;
        }
        if(!Anchor || !Alive() || Base.Get()!=Anchor || !Position.Equals(Frame,.05) || House!=AtHome)
        {
            Close();
            Hero=&H;
            Session=Run.Ticket().Session;
            if(Anchor)
            {
                AtHome=House;
                if(!Build(H,*Anchor,Frame))
                {
                    Close();
                    Hero=&H;
                    Session=Run.Ticket().Session;
                    Retry=Now+90.;
                    UE_LOG(LogTemp,Warning,TEXT("Reclaim P01 unavailable. Book controls remain usable."));
                    return;
                }
                Animate(Now);
            }
        }
        Scan=Now+(Anchor?.35:1.15);
    }
    if(Board.IsValid() && !Base.IsValid()){Close();return;}
    if(Playing && Alive()) Animate(Now);
}

void FDisplay::Animate(double Now)
{
    // One face contains a guarded hot chamber and a cold casing drum.
    // Only the active side moves. No sparks, projectiles or world effects.
    const double T=Playing?FMath::Clamp((Now-Stamp)/(Count==5?3.1:2.2),0.,1.):1.;
    const bool Warm=Playing && Selected==0 && Count>0;
    const bool Spin=Playing && Selected==1 && Count>0;
    auto Ease=[](double D){D=FMath::Clamp(D,0.,1.);return D*D*(3.-2.*D);};
    const double Draw=Ease((T-.58)/.13)*(1.-Ease((T-.85)/.15));
    const double Wave=Ease(T/.28)*(1.-Ease((T-.58)/.28));
    Pieces[Flywheel]->SetRelativeLocationAndRotation(FVector(13.1,10.65,19.5),
        FRotator(0,0,Spin?1080.*Ease(T/.76):0.));
    Pieces[Needle]->SetRelativeLocationAndRotation(FVector(13.25,-10.6,27.25),
        FRotator(0,0,-61.+(Warm?122.*Wave:0.)));
    Pieces[Tray]->SetRelativeLocation(FVector(6.+5.*Draw,0,6.4));
    Pieces[Ember]->SetVisibility(Warm && T<.69);
    Pieces[ReadyLight]->SetVisibility(!Playing || T>=.7);
    if(T>=1.) Playing=false;
}
}
#endif

