#include "EBMFerryResident.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Math/RotationMatrix.h"

namespace EBMResidentPose
{
enum EPart : int32
{
    HeadSlot, CoatSlot, ToolSlot, LeftSide, RightSide = LeftSide + 6, SlotCount = RightSide + 6
};
constexpr const TCHAR* Coats[] = {TEXT("NellCoat"),TEXT("TomCoat"),TEXT("RuiCoat")};
constexpr const TCHAR* Heads[] = {TEXT("NellHead"),TEXT("TomHead"),TEXT("RuiHead")};
constexpr const TCHAR* Tools[] = {TEXT("Window"),TEXT("Spanner"),TEXT("Chart")};
constexpr double BodyScales[] = {.949,1.019,.974};

double Ramp(double T)
{
    T=FMath::Clamp(T,0.,1.);
    return T*T*(3.-2.*T);
}
double Beat(double Age,double Length)
{
    return Ramp(Age/.28)*Ramp((Length-Age)/.41);
}

// Solve a single bend towards the hint. Pull the requested tip inside
// the reach sphere before positioning a wrist, prop or shoe.
FVector Joint(FVector Start,FVector& Tip,double Upper,double Lower,FVector Hint)
{
    const FVector Span=Tip-Start;
    const double Reach=FMath::Clamp(Span.Size(),FMath::Abs(Upper-Lower)+.01,Upper+Lower-.01);
    const FVector Axis=Span.GetSafeNormal(UE_DOUBLE_SMALL_NUMBER,FVector::DownVector);
    Tip=Start+Axis*Reach;
    FVector Side=FVector::VectorPlaneProject(Hint,Axis).GetSafeNormal();
    if(Side.IsNearlyZero()) Side=FVector::VectorPlaneProject(FVector::RightVector,Axis).GetSafeNormal();
    const double Run=(Reach*Reach+Upper*Upper-Lower*Lower)/(2.*Reach);
    return Start+Axis*Run+Side*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Run*Run));
}
FQuat Along(const FVector& Axis,const FVector& Across=FVector::ForwardVector)
{
    const FVector Z=Axis.GetSafeNormal();
    const FVector X=FMath::Abs(FVector::DotProduct(Z,Across))>.96?FVector::RightVector:Across;
    return FRotationMatrix::MakeFromZX(Z,X).ToQuat();
}
}

AEBMFerryResident::AEBMFerryResident()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    auto* Feet=CreateDefaultSubobject<USceneComponent>(TEXT("Placement"));
    Feet->SetMobility(EComponentMobility::Movable);
    SetRootComponent(Feet);
    SetActorEnableCollision(false);
}

bool AEBMFerryResident::Dress(int32 Person)
{
    using namespace EBMResidentPose;
    if(Person<0 || Person>=3 || DressParts.Num() || GetNetMode()!=NM_Standalone) return false;
    const TCHAR* const Names[]={
        EBMResidentPose::Heads[Person],EBMResidentPose::Coats[Person],EBMResidentPose::Tools[Person],
        TEXT("Thigh"),TEXT("Shin"),TEXT("Boot"),TEXT("Sleeve"),TEXT("Forearm"),TEXT("Wave"),
        TEXT("Thigh"),TEXT("Shin"),TEXT("Boot"),TEXT("Sleeve"),TEXT("Forearm"),TEXT("Grip")};
    static_assert(UE_ARRAY_COUNT(Names)==SlotCount);
    // Bind as a unit. An absent package falls back to the old attendant.
    UStaticMesh* Pieces[SlotCount]={};
    for(int32 I=0;I<SlotCount;++I)
    {
        const FString Path=FString::Printf(TEXT("/Game/Generated/FerryCrew/C01/SM_%s.SM_%s"),Names[I],Names[I]);
        Pieces[I]=LoadObject<UStaticMesh>(nullptr,*Path);
        if(!Pieces[I] || !Pieces[I]->GetMaterial(0)) return false;
    }
    CrewIndex=Person;
    PoseSeconds=Person*.83;
    SetActorScale3D(FVector(EBMResidentPose::BodyScales[Person]));
    for(UStaticMesh* Asset:Pieces)
    {
        auto* Piece=NewObject<UStaticMeshComponent>(this,NAME_None,RF_Transient);
        AddInstanceComponent(Piece);
        Piece->SetMobility(EComponentMobility::Movable);
        Piece->SetupAttachment(GetRootComponent());
        Piece->SetStaticMesh(Asset);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetGenerateOverlapEvents(false);
        Piece->SetCullDistance(3600.f);
        Piece->RegisterComponent();
        DressParts.Add(Piece);
    }
    Present();
    return true;
}

void AEBMFerryResident::Observe(FVector Facing,double Range,bool bStarted,bool bFinished)
{
    if(CrewIndex==INDEX_NONE) return;
    if(!Facing.IsNearlyZero()) TurnYaw=Facing.Rotation().Yaw;
    const bool bActive=Range<2200.;
    if((!bWorking || !bActive) && FMath::Abs(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw,TurnYaw))>.05)
        SetActorRotation(FRotator(0.,TurnYaw,0.));
    if(!bClose && Range<510.)
    {
        bClose=true;
        if(PoseSeconds-Salute>5.) Salute=PoseSeconds;
    }
    else if(Range>690.) bClose=false;
    // Only react to changes in the committed notebook during this shift.
    // Never play a completion for a reloaded profile or a new station.
    if(bAware && bClose)
    {
        if(!bAsked && bStarted) Answer=PoseSeconds;
        if(!bFriend && bFinished) Thanks=PoseSeconds;
    }
    bAware=true;
    bAsked=bStarted;
    bFriend=bFinished;
    if(bWorking!=bActive)
    {
        bWorking=bActive;
        SetActorTickEnabled(bActive);
        if(!bActive)
        {
            Salute=Answer=Thanks=-10.;
            Present();
        }
    }
}

void AEBMFerryResident::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!bWorking || CrewIndex==INDEX_NONE) return;
    PoseSeconds+=DeltaSeconds;
    const double Turn=FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw,TurnYaw);
    const double Limit=195.*DeltaSeconds;
    if(FMath::Abs(Turn)>.05)
        SetActorRotation(FRotator(0.,GetActorRotation().Yaw+FMath::Clamp(Turn,-Limit,Limit),0.));
    Present();
}

void AEBMFerryResident::Present()
{
    using namespace EBMResidentPose;
    if(CrewIndex<0 || CrewIndex>=3 || DressParts.Num()!=SlotCount) return;
    const double Accept=Beat(PoseSeconds-Answer,1.26);
    const double Deliver=Beat(PoseSeconds-Thanks,2.32);
    const double Welcome=Beat(PoseSeconds-Salute,1.81)*(1.-FMath::Max(Accept,Deliver));
    const double Wave=FMath::Max(Welcome,Deliver);
    const double Rest=1.-FMath::Max(Wave,Accept);
    const double Breathing=FMath::Sin(PoseSeconds*2.34);
    const double Shift=FMath::Sin(PoseSeconds*1.39);
    const double Task=FMath::Sin(PoseSeconds*(CrewIndex==1?3.24:1.65));
    const double Nod=FMath::Sin((PoseSeconds-Answer)*10.9)*8.6*Accept;
    const double Study=Rest*(bClose?.16:.93);
    const FVector Belt(-1.4*Shift,.94*Shift,91.7+.36*Breathing-1.85*Deliver);
    const FTransform Coat(FRotator(-2.3*Study-3.1*Deliver,-3.4*Shift,1.29*Shift),Belt);
    DressParts[CoatSlot]->SetRelativeTransform(Coat);
    const FRotator Look(1.83*Breathing-14.8*Study+Nod+5.31*Deliver,
        4.17*Shift+9.5*Study,1.49*Shift+(bFriend?3.76*Welcome:0.));
    DressParts[HeadSlot]->SetRelativeTransform(FTransform(Look,FVector(.1,0.,52.+.28*Breathing))*Coat);

    auto Segment=[this](int32 Slot,const FVector& A,const FVector& B)
    {
        DressParts[Slot]->SetRelativeTransform(FTransform(EBMResidentPose::Along(A-B),A));
    };
    for(const double S:{-1.,1.})
    {
        const bool bTool=S>0.;
        const int32 Base=bTool?EBMResidentPose::RightSide:EBMResidentPose::LeftSide;
        const FVector Hip=Belt+FVector(0.,8.45*S,0.);
        FVector Ankle(2.55*S,10.1*S,8.);
        const FVector Knee=Joint(Hip,Ankle,43.5,44.5,FVector(1.,.1*S,0.));
        Segment(Base,Hip,Knee);
        Segment(Base+1,Knee,Ankle);
        DressParts[Base+2]->SetRelativeTransform(FTransform(FRotator(0.,6.*S,0.),Ankle));

        const FVector Shoulder=Coat.TransformPosition(FVector(0.,S*(CrewIndex==1?17.53:18.41),41.3));
        FVector Wrist;
        FQuat PropQ=FQuat::Identity;
        FVector Knuckles=FVector::ZeroVector;
        if(bTool)
        {
            // Inspect a circular pane, turn the spanner or tilt the route
            // chart. The whole tool rides the solved grip through every pose.
            FVector Grip(24.,12.,119.);
            FRotator Tilt=FRotator::ZeroRotator;
            if(CrewIndex==0)
            {
                Grip=FVector(26.,11.2+3.3*Task,121.+5.32*Task);
                Tilt=FRotator(4.3*Shift,12.*Shift,24.*Task);
            }
            else if(CrewIndex==1)
            {
                Grip=FVector(22.+2.*Task,16.,111.3+2.66*Task);
                Tilt=FRotator(-4.,11.*Shift,18.1*Task);
            }
            else
            {
                Grip=FVector(27.7,11.6,111.8+2.2*Task);
                Tilt=FRotator(24.+6.*Task,-7.5*Shift,6.*Shift);
            }
            const double Show=FMath::Max(Deliver,.72*Accept);
            Grip=FMath::Lerp(Grip,FVector(29.,11.4,132.3+2.2*Breathing),Show);
            PropQ=FQuat::Slerp(Tilt.Quaternion(),FRotator(1.,-6.,-7.).Quaternion(),Show);
            Knuckles=PropQ.RotateVector(FVector(3.2,-1.5,2.76));
            Wrist=Grip-Knuckles;
        }
        else
        {
            // An open hand acknowledges the approaching player. Between
            // greetings the nurse points at the chart and Nell sights the glass.
            const FVector Idle=CrewIndex==2?FVector(24.,-12.4,111.4+2.1*Task):
                CrewIndex==0?FVector(21.,-11.4,123.+3.8*Task):FVector(14.3,-21.,96.3+1.6*Task);
            Wrist=FMath::Lerp(Idle,FVector(18.,-17.,129.),Accept);
            Wrist=FMath::Lerp(Wrist,FVector(15.4,-28.+4.*FMath::Sin(PoseSeconds*11.),151.),Wave);
        }
        const FVector Elbow=Joint(Shoulder,Wrist,30.,25.,FVector(-.56,S*.57,-1.));
        Segment(Base+3,Shoulder,Elbow);
        Segment(Base+4,Elbow,Wrist);
        if(bTool)
        {
            const FTransform Hand(PropQ,Wrist+Knuckles);
            DressParts[Base+5]->SetRelativeTransform(Hand);
            DressParts[EBMResidentPose::ToolSlot]->SetRelativeTransform(Hand);
        }
        else
        {
            const FQuat Loose=Along(Elbow-Wrist);
            const FVector Up(.07,.5*FMath::Sin(PoseSeconds*12.8),1.);
            const FQuat Hello=Along(-Up,FVector::RightVector);
            DressParts[Base+5]->SetRelativeTransform(FTransform(FQuat::Slerp(Loose,Hello,Wave),Wrist));
        }
    }
}

