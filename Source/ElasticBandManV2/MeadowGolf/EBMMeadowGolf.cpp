#include "EBMMeadowRound.h"
#include "../EBMCoilAnim.h"
#include "../CoilStretch/CoilStretchPose.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMMeadow
{
static TArray<TWeakObjectPtr<AEBMMeadowGolf>>& CoursesInPlay()
{
    static TArray<TWeakObjectPtr<AEBMMeadowGolf>> List;
    return List;
}
}

AEBMMeadowGolf::AEBMMeadowGolf()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    PrimaryActorTick.TickGroup=TG_PostUpdateWork;
    Holes.SetNum(3);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Course")));
    Touch=CreateDefaultSubobject<USphereComponent>(TEXT("TapBall"));
    Touch->SetupAttachment(GetRootComponent());
    Touch->InitSphereRadius(26.f);
    Touch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Touch->SetCollisionResponseToAllChannels(ECR_Ignore);
    Touch->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Touch->SetGenerateOverlapEvents(false);
    Touch->SetCanEverAffectNavigation(false);
    Guide=CreateDefaultSubobject<UTextRenderComponent>(TEXT("ClubTip"));
    Guide->SetupAttachment(GetRootComponent());
    Guide->SetHorizontalAlignment(EHTA_Center);
    Guide->SetVerticalAlignment(EVRTA_TextCenter);
    Guide->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Guide->SetGenerateOverlapEvents(false);
    Guide->SetCanEverAffectNavigation(false);
    Guide->SetCastShadow(false);
    Guide->SetVisibility(false);
}
UStaticMeshComponent* AEBMMeadowGolf::AddPart(const TCHAR* Name)
{
    const FString Path=FString::Printf(TEXT("/Game/Generated/MeadowGolf/G01/SM_%s.SM_%s"),Name,Name);
    auto* Model=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
    if(!Model || !Model->GetMaterial(0) || Model->GetPathName()!=Path)return nullptr;
    auto* Part=NewObject<UStaticMeshComponent>(this,NAME_None,RF_Transient);
    AddInstanceComponent(Part);
    Part->SetupAttachment(GetRootComponent());
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetVisibility(false);
    Part->SetStaticMesh(Model);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->RegisterComponent();
    return Part;
}
void AEBMMeadowGolf::BeginPlay()
{
    Super::BeginPlay();
    if(GetNetMode()!=NM_Standalone || !HasAuthority() || !EBMJourney::Enabled() ||
       !AEBMController::UnifiedStretchEnabled() ||
       !FParse::Param(FCommandLine::Get(),TEXT("EBMMeadowGolf")) ||
       FParse::Param(FCommandLine::Get(),TEXT("EBMNoStretchPose")))return;
    Round=MakeShared<EBMMeadow::FRound>();
    if(!Round->Bind(*this,Holes)){Round.Reset();return;}
    Ball=AddPart(TEXT("Pearl"));
    Cup=AddPart(TEXT("Collar"));
    Stick=AddPart(TEXT("Wedge"));
    if(!Ball || !Cup || !Stick){Round.Reset();return;}
    for(int32 I=0;I<EBMMeadow::Dots;++I)
    {
        auto* Part=AddPart(TEXT("Bead"));
        if(!Part){Round.Reset();return;}
        Wake.Add(Part);
    }
    EBMMeadow::CoursesInPlay().Add(this);
    SetActorTickEnabled(true);
}
void AEBMMeadowGolf::Clear()
{
    if(Round)Round->Reset();
    if(Ball)Ball->SetVisibility(false);
    if(Stick)Stick->SetVisibility(false);
    if(Cup)Cup->SetVisibility(false);
    Guide->SetVisibility(false);
    Touch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    for(auto& Piece:Wake)if(Piece)Piece->SetVisibility(false);
}
void AEBMMeadowGolf::EndPlay(const EEndPlayReason::Type Reason)
{
    Clear();
    EBMMeadow::CoursesInPlay().RemoveAll([this](const auto& A){return !A.IsValid() || A.Get()==this;});
    Round.Reset();
    Super::EndPlay(Reason);
}
AEBMMeadowGolf* AEBMMeadowGolf::Find(AEBMCharacter& H)
{
    AEBMMeadowGolf* Only=nullptr;
    for(const auto& Entry:EBMMeadow::CoursesInPlay())
    {
        auto* A=Entry.Get();
        if(!A || A->GetWorld()!=H.GetWorld() || !A->Round || !A->IsActorTickEnabled())continue;
        if(Only)return nullptr;
        Only=A;
    }
    return Only;
}
EBMMeadow::FRound* AEBMMeadowGolf::Card(AEBMCharacter& H) const
{
    return Round && Round->Match(H)?Round.Get():nullptr;
}
AEBMMeadowGolf* AEBMMeadowGolf::Prompt(APlayerController& PC)
{
    using namespace EBMMeadow;
    auto* H=Cast<AEBMCharacter>(PC.GetPawn());
    auto* A=IsValid(H)?Find(*H):nullptr;
    if(!A)return nullptr;
    auto& R=*A->Round;
    return (R.Stage==EPlay::Rest || R.Stage==EPlay::Meter) && R.Address(*H)?A:nullptr;
}
bool AEBMMeadowGolf::Use(APlayerController& PC,AActor* Target)
{
    auto* A=Prompt(PC);
    if(!A || (Target && Target!=A))return false;
    A->Round->Press(*CastChecked<AEBMCharacter>(PC.GetPawn()));
    return true;
}
FVector AEBMMeadowGolf::Anchor() const
{
    return Round?Round->Ball+FVector(0.,0.,91.):GetActorLocation();
}
const TCHAR* AEBMMeadowGolf::Verb() const
{
    if(!Round || Round->Index<0 || Round->Index>=3)return TEXT("Golf");
    if(Round->Stage==EBMMeadow::EPlay::Meter)return TEXT("Strike now");
    if(!Round->Easy)return TEXT("Set power");
    return Round->Putting()?TEXT("Putt"):TEXT("Swing");
}
void AEBMMeadowGolf::Capture(USkeletalMeshComponent* Body,bool Free,EBMCoilReach::FFrame& Frame)
{
    if(!Free || !IsInGameThread() || !IsValid(Body))return;
    auto* H=Cast<AEBMCharacter>(Body->GetOwner());
    if(auto* A=IsValid(H)?Find(*H):nullptr)A->Round->Pose(*H,*Body,Frame);
}
void AEBMMeadowGolf::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Round)return;
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* H=IsValid(PC)?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    auto* Game=IsValid(H)?UEBMJourney::Find(*H):nullptr;
    if(!Game || !Game->Writable() || !H->GetMesh() || !UEBMCoilAnim::Find(*H) ||
       H->Bands<=0 || H->GetAttachParentActor() || H->IsHidden() || H->bWaitingAfterWorldFall ||
       Find(*H)!=this)
    {
        if(Round->Session.IsValid()){Clear();Round->Session.Invalidate();}
        return;
    }
    if(!Round->Match(*H) || !BoundBody.IsValid() || BoundBody.Get()!=H->GetMesh()->GetSkeletalMeshAsset())
    {
        BoundBody.Reset();
        Round->Session.Invalidate();
        EBMCoilReach::FRig Rig;
        auto* Skin=H->GetMesh()->GetSkeletalMeshAsset();
        if(!Skin || !Rig.Bind(Skin) || !Rig.Hands){Clear();return;}
        BoundBody=Skin;
        Clear();
        Round->Hero=H;
        Round->Session=Game->Ticket().Session;
        Round->Easy=true;
    }
    if(!Round->Match(*H) || Dt<=0.f || !FMath::IsFinite(Dt))return;
    if(Round->Stage==EBMMeadow::EPlay::Waiting && !Ball->IsVisible() && Round->Nearest(*H)==INDEX_NONE)return;
    Step(*H,Dt);
}

void AEBMMeadowGolf::Step(AEBMCharacter& H,float Dt)
{
    using namespace EBMMeadow;
    auto& R=*Round;
    const double Now=GetWorld()->GetTimeSeconds();
    const int32 Nearby=R.Nearest(H);
    if(Nearby!=INDEX_NONE && (R.Stage==EPlay::Waiting ||
       (R.Stage==EPlay::Holed && R.bScored && Nearby!=R.Index))) R.Begin(Nearby);
    if(R.Stage==EPlay::Waiting)
    {
        if(Ball->IsVisible())Clear();
        return;
    }
    if(!R.Courses[R.Index].Ready() ||
       FVector::Dist2D(H.GetActorLocation(),R.Courses[R.Index].Tee)>15500.)
    {
        Clear();
        return;
    }
    if((R.Stage==EPlay::Meter && (Now-R.MeterAt>10. || !R.Address(H))) ||
       (R.Stage==EPlay::Swing && (Dt>.17f || !R.Address(H) ||
          FVector::DistSquared(R.Stand,H.GetActorLocation())>64.)))R.Cancel();

    FTransform Tool;
    const bool Connected=R.Contact(*H.GetMesh(),Tool);
    Stick->SetVisibility(Connected);
    if(Connected)Stick->SetWorldTransform(Tool);
    if(R.Stage==EPlay::Swing && Now-R.SwingAt>=Impact)
    {
        const FVector Head=Connected?Tool.TransformPosition(FVector(0.,0.,-Grip)):FVector::ZeroVector;
        if(Connected && FVector::DistSquared(Head,R.Ball)<FMath::Square(8.))R.Strike(H);
        else if(Now-R.SwingAt>Impact+.38)
        {
            R.Cancel();
            H.Notify(TEXT("Face the ball with a little space around you."));
        }
    }
    if(R.Stage==EPlay::Flight || R.Stage==EPlay::Rolling)
    {
        R.Simulate(H,Dt);
        if(R.Stage==EPlay::Holed)R.Score(H);
        if(R.Stage==EPlay::Rest && R.Shots>=Limit)
        {
            Clear();
            H.Notify(TEXT("Practice again at the tee. No fee."));
            return;
        }
    }
    if(R.StruckAt>=0. && Now-R.StruckAt>.43)R.Cancel();
    const bool Ready=(R.Stage==EPlay::Rest || R.Stage==EPlay::Meter) && R.Address(H);
    Display(H,Ready);
}
void AEBMMeadowGolf::Display(AEBMCharacter& H,bool Ready)
{
    using namespace EBMMeadow;
    const auto& R=*Round;
    const auto& Lane=R.Courses[R.Index];
    FHitResult Turf;
    const FVector CupUp=R.Ground(R.Index,Lane.Hole,Turf,20.,30.)?Turf.ImpactNormal:FVector::UpVector;
    Cup->SetWorldLocationAndRotation(Lane.Hole-FVector::UpVector*Radius,FRotationMatrix::MakeFromZ(CupUp).ToQuat());
    Cup->SetVisibility(true);
    Ball->SetWorldLocation(R.Ball);
    Ball->SetVisibility(true);
    for(int32 I=0;I<Wake.Num();++I)
    {
        const bool Visible=R.Path.IsValidIndex(I);
        if(Visible)Wake[I]->SetWorldLocation(R.Path[I]);
        Wake[I]->SetVisibility(Visible);
    }
    const double Dist=FVector::Dist2D(H.GetActorLocation(),R.Ball);
    const bool Tee=R.Stage==EPlay::Rest || R.Stage==EPlay::Meter;
    const auto Mode=Ready?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision;
    if(Ready)Touch->SetWorldLocation(R.Ball+FVector(0.,0.,16.));
    if(Touch->GetCollisionEnabled()!=Mode)Touch->SetCollisionEnabled(Mode);
    FVector Eye;
    FRotator View;
    CastChecked<APlayerController>(H.GetController())->GetPlayerViewPoint(Eye,View);
    const double Size=FMath::Clamp(FVector::Dist(Eye,R.Ball)*.0095,5.,50.);
    const FVector At=R.Ball+FVector::UpVector*(43.+2.*Size);
    Guide->SetWorldLocationAndRotation(At,(Eye-At).Rotation());
    Guide->SetWorldSize(float(Size));
    FString Text;
    FColor Ink(253,246,197);
    if(R.Stage==EPlay::Meter)
    {
        const double Level=R.Strength(GetWorld()->GetTimeSeconds());
        FString Meter(TEXT("----+++----"));
        Meter[FMath::Clamp(FMath::RoundToInt(10.*Level),0,10)]='O';
        if(FMath::Abs(Level-.5)<.095)Ink=FColor(103,255,179);
        Text=FString::Printf(TEXT("%s\nTap in the middle"),*Meter);
    }
    else if(R.Stage==EPlay::Holed)
        Text=R.bScored?FString::Printf(TEXT("Hole %d   %d shots\nNext tee or scorecard"),R.Index+1,R.Shots):
            TEXT("Open Meadow Golf to save this score");
    else if(Tee && Dist>270.)
        Text=FString::Printf(TEXT("Ball   %.0f m"),Dist/100.);
    else if(Tee)
        Text=Ready?FString::Printf(TEXT("Hole %d    %.1f m    %s"),R.Index+1,R.Metres(),
            R.Putting()?TEXT("Putt"):Lane.InSand(R.Ball)?TEXT("Sand"):TEXT("Pitch")):
            TEXT("Stand a step beside the ball");
    else if(R.Stage!=EPlay::Swing)
        Text=FString::Printf(TEXT("%.1f m"),R.Metres());
    Guide->SetTextRenderColor(Ink);
    Guide->SetText(FText::FromString(Text));
    Guide->SetVisibility(!Text.IsEmpty());
}
