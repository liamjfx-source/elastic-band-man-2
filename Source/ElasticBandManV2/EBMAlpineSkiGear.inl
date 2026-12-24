// Include once in EBMWorld.cpp. Presentation/locomotion only; trade and lift own their state.
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/TargetPoint.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"

void EBMDriveLongPisteSmoke(AEBMCharacter& Hero,float& Forward,float& Right,bool& Brake);
bool EBMHasSkiSnow(const AEBMCharacter& Hero);

namespace EBMAlpineSkiGear
{
namespace
{
constexpr int32 PartsPerSide=6;
enum Part { Ski=0, Binding=1, Shell=2, Cuff=3, Buckle=4, Pole=5 };
struct FSkiState
{
    TWeakObjectPtr<AEBMCharacter> Hero;
    TWeakObjectPtr<UStaticMeshComponent> Bits[2][PartsPerSide];
    TWeakObjectPtr<UAnimSingleNodeInstance> FrozenAnim;
    float PreviousRunRate=1.f;
    float MaxSpeed=420.f, Friction=8.f, BrakeDecel=2048.f, BrakeFactor=2.f;
    bool bOrient=true,bMounted=false,bVisuals=false;
    double Heading=0.,NextJump=0.;
};
TArray<FSkiState> States;
bool InAlpine(const AEBMCharacter& Hero)
{
    return Hero.GetWorld()&&Hero.GetWorld()->GetOutermost()->GetName().Contains(TEXT("AlpineSkiTrade"));
}
bool HasGear(const AEBMCharacter& Hero)
{
    return Hero.Inventory.FindRef(TEXT("Rental ski kit"))>0||Hero.Inventory.FindRef(TEXT("Owned ski kit"))>0;
}
FSkiState* Find(AEBMCharacter& Hero,bool bCreate=false)
{
    States.RemoveAllSwap([](const FSkiState& State){return !State.Hero.IsValid();});
    for(auto& S:States)if(S.Hero.Get()==&Hero)return &S;
    if(!bCreate)return nullptr;
    auto& S=States.AddDefaulted_GetRef();S.Hero=&Hero;return &S;
}
bool OnPiste(const FVector& P)
{
    static const FVector2D Blue[]={{-4900,69100},{-3920,67200},{-3070,65100},{-2390,62900},{-1300,61450},{-300,60350}};
    static const FVector2D Red[]={{-30000,70400},{-27300,72700},{-23700,73700},{-19900,73800},{-16400,72800},{-12900,71300},{-10000,69600}};
    static const FVector2D Link[]={{-10000,69600},{-8800,69200},{-7300,68700},{-4900,69100}};
    // The outdoor base approach lets guests fit their gear just outside the hire shop.
    if(P.X>=-2100.&&P.X<=6100.&&P.Y>=57900.&&P.Y<=61400.)return true;
    if(P.X < -39000.|| P.X>1600.|| P.Y<59000.||P.Y>82000.)return false;
    const FVector2D Pos(P.X,P.Y);
    auto Near=[&](const FVector2D* Run,int32 N,double Radius)
    {
        for(int32 I=1;I<N;++I){
            const FVector2D Segment=Run[I]-Run[I-1];
            const double T=FMath::Clamp(FVector2D::DotProduct(Pos-Run[I-1],Segment)/Segment.SizeSquared(),0.,1.);
            if(FVector2D::DistSquared(Pos,Run[I-1]+T*Segment)<FMath::Square(Radius))return true;
        }
        return false;
    };
    return Near(Blue,UE_ARRAY_COUNT(Blue),850.)||Near(Red,UE_ARRAY_COUNT(Red),930.)||Near(Link,UE_ARRAY_COUNT(Link),570.);
}
void TryPisteJump(AEBMCharacter& Hero,FSkiState& S,UCharacterMovementComponent& Move)
{
    static TWeakObjectPtr<UWorld> LastWorld;
    static TArray<TWeakObjectPtr<ATargetPoint>> Lips;
    auto* W=Hero.GetWorld();
    const double Now=W->GetTimeSeconds();
    if(Now<S.NextJump||Move.Velocity.SizeSquared2D()<FMath::Square(520.))return;
    if(LastWorld.Get()!=W)
    {
        LastWorld=W;Lips.Reset();
        for(TActorIterator<ATargetPoint> I(W);I;++I)
            if(I->ActorHasTag(TEXT("EBM_ALPINE_SKI_JUMP_LIP")))Lips.Add(*I);
    }
    const auto Where=Hero.GetActorLocation();
    for(const auto& Lip:Lips)
    {
        if(!Lip.IsValid())continue;
        const auto Direction=Lip->GetActorForwardVector().GetSafeNormal2D();
        const auto Delta=Where-Lip->GetActorLocation();
        const double Along=FVector::DotProduct(Delta,Direction);
        const FVector Side(-Direction.Y,Direction.X,0.);
        if(Along< -58.||Along>92.||FMath::Abs(FVector::DotProduct(Delta,Side))>105.||
           FMath::Abs(Delta.Z-Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight())>75.||
           FVector::DotProduct(Move.Velocity.GetSafeNormal2D(),Direction)<.77)continue;
        S.NextJump=Now+1.75;
        const FVector Horizontal=Move.Velocity;
        Move.SetMovementMode(MOVE_Falling);
        Move.Velocity=FVector(Horizontal.X,Horizontal.Y,FMath::Clamp(Horizontal.Size2D()*.24,160.,252.));
        return;
    }
}
bool OpenSlope(AEBMCharacter& Hero)
{
    const FVector P=Hero.GetActorLocation();
    if(!OnPiste(P)){
        FHitResult Snow;
        const FCollisionQueryParams FloorQuery(SCENE_QUERY_STAT(EBMLongPiste),true,&Hero);
        if(!Hero.GetWorld()->LineTraceSingleByProfile(Snow,P,P-FVector(0,0,190),TEXT("Pawn"),FloorQuery)||
           !Snow.GetActor()||!Snow.GetActor()->ActorHasTag(TEXT("EBM_ALPINE_LONG_PISTE")))return false;
    }
    // Reject hire lodge and alpine interiors using the actual ceiling/collision,
    // not a render mesh or a weather/powder overlay.
    FHitResult Ceiling;
    const FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMSkiOutdoor),false,&Hero);
    return !Hero.GetWorld()->LineTraceSingleByProfile(Ceiling,P+FVector(0,0,78),P+FVector(0,0,275),
        Hero.GetCapsuleComponent()->GetCollisionProfileName(),Q);
}
void DestroyVisuals(FSkiState& S)
{
    for(auto& Side:S.Bits)for(auto& Bit:Side){
        if(auto* C=Bit.Get())C->DestroyComponent();
        Bit.Reset();
    }
    S.bVisuals=false;
}
bool CreateVisuals(AEBMCharacter& Hero,FSkiState& S)
{
    if(S.bVisuals)return true;
    static const TCHAR* SkiAsset=TEXT("/Game/Generated/BlackwaterSports/SkiHire/SM_CamberedRentalSki.SM_CamberedRentalSki");
    UStaticMesh* Board=LoadObject<UStaticMesh>(nullptr,SkiAsset);
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if(!Board||!Cube||!Cylinder)return false;
    UMaterialInterface* Blue=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/NeighborhoodMarketRealistic/Materials/MI_Supermarket_NeonBlue.MI_Supermarket_NeonBlue"));
    UMaterialInterface* Red=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/WoodlandPlayable/Play_c6ea9c766b67e3a7b6ed_Materials/M_red.M_red"));
    UMaterialInterface* Slate=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/WoodlandPlayable/Play_c6ea9c766b67e3a7b6ed_Materials/M_slate.M_slate"));
    UMaterialInterface* Steel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/NeighborhoodMarketRealistic/Materials/MI_Supermarket_BoxPanel.MI_Supermarket_BoxPanel"));
    for(int32 Side=0;Side<2;++Side)for(int32 I=0;I<PartsPerSide;++I){
        auto* C=NewObject<UStaticMeshComponent>(&Hero,NAME_None,RF_Transient);
        if(!C){DestroyVisuals(S);return false;}
        Hero.AddInstanceComponent(C);
        C->ComponentTags.Add(TEXT("EBM_SKI_KIT_VISUAL"));
        C->SetupAttachment(Hero.GetRootComponent());
        C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        C->SetStaticMesh(I==Ski?Board:I==Cuff||I==Pole?Cylinder:Cube);
        UMaterialInterface* Material=(I==Ski||I==Buckle)?(Side?Red:Blue):(I==Pole||I==Binding)?Steel:Slate;
        if(Material)C->SetMaterial(0,Material);
        C->RegisterComponent();
        S.Bits[Side][I]=C;
    }
    S.bVisuals=true;
    return true;
}
FVector FloorNormal(const AEBMCharacter& Hero)
{
    const auto& Floor=Hero.GetCharacterMovement()->CurrentFloor;
    return Floor.IsWalkableFloor()&&!Floor.HitResult.ImpactNormal.IsNearlyZero()?Floor.HitResult.ImpactNormal.GetSafeNormal():FVector::UpVector;
}
void Place(FSkiState& S,int32 Side,int32 I,FVector P,FQuat Q,FVector Size)
{
    if(auto* C=S.Bits[Side][I].Get()){
        C->SetWorldTransform(FTransform(Q,P,Size),false,nullptr,ETeleportType::None);
        C->SetVisibility(true);
    }
}
void UpdateVisuals(AEBMCharacter& Hero,FSkiState& S)
{
    const FRotator Facing(0.,S.bMounted?FMath::RadiansToDegrees(S.Heading):Hero.GetActorRotation().Yaw,0.);
    const FVector Up=S.bMounted?FloorNormal(Hero):FVector::UpVector;
    const FVector Ahead=FVector::VectorPlaneProject(Facing.Vector(),Up).GetSafeNormal();
    const FVector Right=FVector::CrossProduct(Up,Ahead).GetSafeNormal();
    const auto BodyRotation=FRotationMatrix::MakeFromXY(Ahead,Right).ToQuat();
    const FVector P=Hero.GetActorLocation();
    const double Half=Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    for(int32 I=0;I<2;++I){
        const double Sign=I?1.:-1.;
        if(S.bMounted){
            const FVector Sole=P-FVector(0,0,Half)+Right*(Sign*15.)+Up*2.;
            const auto BoardRotation=FRotationMatrix::MakeFromZX(Ahead,Right).ToQuat();
            // Cambered authored mesh is Z-long and Y-thick, with its tip at +165 Z.
            Place(S,I,Ski,Sole-Ahead*77.,BoardRotation,FVector(1.,1.,.95));
            Place(S,I,Binding,Sole+Up*4.,BodyRotation,FVector(.24,.125,.05));
            FVector Boot=Sole+Up*7.;
            if(const auto* Mesh=Hero.GetMesh()){
                const FName Foot(I?TEXT("foot_r"):TEXT("foot_l"));
                if(Mesh->GetBoneIndex(Foot)!=INDEX_NONE){
                    const FVector Bone=Mesh->GetSocketLocation(Foot);
                    const FVector Delta=Bone-Sole;
                    // Follow the actual foot without stranding a boot up the shin
                    // if a source pose/bone scale differs on the alternate mesh.
                    if(Delta.SizeSquared2D()<FMath::Square(44.)&&FMath::Abs(Delta.Z)<35.){
                        Boot+=Ahead*FMath::Clamp(FVector::DotProduct(Delta,Ahead),-12.,12.);
                        Boot+=Right*FMath::Clamp(FVector::DotProduct(Delta,Right),-7.,7.);
                    }
                }
            }
            Place(S,I,Shell,Boot+Ahead*4.,BodyRotation,FVector(.39,.24,.13));
            Place(S,I,Cuff,Boot-Ahead*6.+Up*10.,BodyRotation,FVector(.23,.23,.28));
            Place(S,I,Buckle,Boot+Ahead*3.+Up*16.,BodyRotation,FVector(.045,.255,.025));
            const auto PoleRotation=FRotationMatrix::MakeFromZX((Up-Ahead*.31).GetSafeNormal(),Right).ToQuat();
            Place(S,I,Pole,P+Right*(Sign*37.)-Ahead*25.-Up*11.,PoleRotation,FVector(.022,.022,.86));
        }else{
            const FVector Pack=P-Ahead*28.+Right*(Sign*12.);
            const FVector Long=(Up+Right*.28).GetSafeNormal();
            const auto CarryRotation=FRotationMatrix::MakeFromZX(Long,Right).ToQuat();
            Place(S,I,Ski,Pack-Up*62.-Right*17.,CarryRotation,FVector(.86,.92,.89));
            if(auto* B=S.Bits[I][Binding].Get())B->SetVisibility(false);
            const FVector Boot=P-Ahead*35.+Right*(Sign*25.)-Up*37.;
            Place(S,I,Shell,Boot,BodyRotation,FVector(.34,.21,.12));
            Place(S,I,Cuff,Boot-Ahead*6.+Up*12.,BodyRotation,FVector(.22,.22,.26));
            Place(S,I,Buckle,Boot+Up*16.,BodyRotation,FVector(.055,.23,.025));
            Place(S,I,Pole,Pack+Right*(Sign*9.)+Up*7.,CarryRotation,FVector(.023,.023,1.1));
        }
    }
}
}

bool Mounted(AEBMCharacter& Hero)
{
    if(auto* S=Find(Hero))return S->bMounted;
    return false;
}
void HoldSkiPose(AEBMCharacter& Hero)
{
    auto* S=Find(Hero);
    auto* A=Hero.GetMesh()?Hero.GetMesh()->GetSingleNodeInstance():nullptr;
    if(!S||!S->bMounted||!A||!A->GetCurrentAsset())return;
    if(S->FrozenAnim.Get()!=A){
        S->FrozenAnim=A;S->PreviousRunRate=A->GetPlayRate();
        A->SetPosition(0.07f,false);
    }
    A->SetPlayRate(0.f);
}
void Unmount(AEBMCharacter& Hero)
{
    auto* S=Find(Hero);
    if(!S||!S->bMounted)return;
    auto* M=Hero.GetCharacterMovement();
    if(M){
        M->MaxWalkSpeed=S->MaxSpeed;M->GroundFriction=S->Friction;
        M->BrakingDecelerationWalking=S->BrakeDecel;M->BrakingFrictionFactor=S->BrakeFactor;
        M->bOrientRotationToMovement=S->bOrient;
        const FVector Slow=M->Velocity.GetClampedToMaxSize2D(M->MaxWalkSpeed);
        M->Velocity.X=Slow.X;M->Velocity.Y=Slow.Y;
    }
    if(auto* A=S->FrozenAnim.Get())A->SetPlayRate(S->PreviousRunRate);
    S->FrozenAnim.Reset();
    S->bMounted=false;
    if(S->bVisuals)UpdateVisuals(Hero,*S);
}
bool Toggle(AEBMCharacter& Hero,AEBMController& PC)
{
    if(!InAlpine(Hero))return false;
    if(Mounted(Hero)){
        if(!Hero.GetCharacterMovement()->IsMovingOnGround()){
            Hero.Notify(TEXT("Land before taking your skis off"));return true;
        }
        Unmount(Hero);Hero.Notify(TEXT("Skis packed"));return true;
    }
    if(!HasGear(Hero)){Hero.Notify(TEXT("Hire or buy a ski kit first"));return true;}
    auto* M=Hero.GetCharacterMovement();
    if(!M||!M->IsMovingOnGround()||Hero.bGrappling||Hero.bCharging||
       Hero.RoofPhase!=AEBMCharacter::ERoofPhase::None||!OpenSlope(Hero)){
        Hero.Notify(TEXT("Fit skis outside on the marked run"));return true;
    }
    FSkiState* S=Find(Hero,true);
    if(!CreateVisuals(Hero,*S)){Hero.Notify(TEXT("Could not fit the ski gear"));return true;}
    S->MaxSpeed=M->MaxWalkSpeed;S->Friction=M->GroundFriction;
    S->BrakeDecel=M->BrakingDecelerationWalking;S->BrakeFactor=M->BrakingFrictionFactor;
    S->bOrient=M->bOrientRotationToMovement;S->Heading=FMath::DegreesToRadians(PC.GetControlRotation().Yaw);S->bMounted=true;
    M->MaxWalkSpeed=2100.f;M->GroundFriction=.36f;M->BrakingDecelerationWalking=0.f;
    M->BrakingFrictionFactor=0.f; // Ski tick owns coasting/braking, so avoid CMC snapping each startup impulse to zero.
M->bOrientRotationToMovement=false;
    Hero.Target=nullptr;HoldSkiPose(Hero);
    Hero.Notify(TEXT("Skis fitted | steer, brake or push off"));
    UE_LOG(LogTemp,Display,TEXT("EBM_SKI_GEAR equipped at %s"),*Hero.GetActorLocation().ToCompactString());
    return true;
}
bool Tick(AEBMCharacter& Hero,AEBMController& PC,float Dt,float Forward,float Right,bool bBrake,bool bExternalHold=false)
{
    (void)PC;
    if(!InAlpine(Hero)||!HasGear(Hero)){
        if(auto* S=Find(Hero)){Unmount(Hero);DestroyVisuals(*S);}
        return false;
    }
    auto* S=Find(Hero,true);
    if(!CreateVisuals(Hero,*S))return false;
    auto* M=Hero.GetCharacterMovement();
    if(!S->bMounted){UpdateVisuals(Hero,*S);return false;}
    if(bExternalHold){UpdateVisuals(Hero,*S);return true;}
    if(FParse::Param(FCommandLine::Get(),TEXT("EBMLongPisteDescentSmoke")))EBMDriveLongPisteSmoke(Hero,Forward,Right,bBrake);
    if(M->IsMovingOnGround()&&(Hero.bGrappling||Hero.RoofPhase!=AEBMCharacter::ERoofPhase::None)){
        Unmount(Hero);Hero.Notify(TEXT("Skis packed for climbing"));return false;
    }
    if(M->IsMovingOnGround()){
        const double Step=FMath::Clamp(double(Dt),0.,.055);
        const auto Normal=FloorNormal(Hero);
        FVector2D Vel(M->Velocity.X,M->Velocity.Y);
        const double Speed=Vel.Size();
        S->Heading+=FMath::Clamp(double(Right),-1.,1.)*Step*FMath::Lerp(1.68,.72,FMath::Clamp(Speed/1700.,0.,1.));
        const FVector2D F(FMath::Cos(S->Heading),FMath::Sin(S->Heading));
        const auto* FloorActor=M->CurrentFloor.HitResult.GetActor();
        const bool bLongRun=FloorActor&&FloorActor->ActorHasTag(TEXT("EBM_ALPINE_LONG_PISTE"));
        const bool bSnow=EBMHasSkiSnow(Hero);
        const FVector Downhill=bSnow?FVector::VectorPlaneProject(FVector(0.,0.,M->GetGravityZ()),Normal):FVector::ZeroVector;
        Vel+=FVector2D(Downhill.X,Downhill.Y)*(.91*Step);
        const FVector2D Grade(Downhill.X,Downhill.Y);
        const double Against=Grade.IsNearlyZero()?0.:FMath::Max(0.,-FVector2D::DotProduct(F,Grade.GetSafeNormal()));
        const double Push=340.*(1.-.82*Against*FMath::Clamp(Grade.Size()/205.,0.,1.));
        const double Paddle=FMath::Max(0.,double(Forward))*Push*
            (1.-Against*FMath::Clamp((Speed-230.)/280.,0.,1.));
        Vel+=F*(Paddle*Step);
        if(!Vel.IsNearlyZero()&&Speed>30.){
            const FVector2D Along=F*FVector2D::DotProduct(Vel,F);
            Vel=FMath::Lerp(Vel,Along,FMath::Clamp(Step*(2.9+FMath::Abs(Right)*2.7),0.,1.));
        }
        const double Large=Vel.Size();
        const double Decel=bBrake||Forward<-.18?1010.:22.;
        const double Limit=bSnow?(bLongRun?1090.:1650.):320.;
        const double Control=FMath::Clamp(Large-Decel*Step,0.,Limit);
        Vel=Large>UE_SMALL_NUMBER?Vel*(Control/Large):FVector2D::ZeroVector;
        M->Velocity.X=Vel.X;M->Velocity.Y=Vel.Y;
        Hero.SetActorRotation(FRotator(0,FMath::RadiansToDegrees(S->Heading),0));
        if(!bBrake)TryPisteJump(Hero,*S,*M);
    }
    UpdateVisuals(Hero,*S);
    return true;
}
}


bool EBMSkiGearIsWorn(AEBMCharacter& Hero){return EBMAlpineSkiGear::Mounted(Hero);}
