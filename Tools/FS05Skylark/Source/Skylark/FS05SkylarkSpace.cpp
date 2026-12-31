#include "FS05SkylarkSpace.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include <cmath>

namespace FS05SkyRuntime
{
static bool StaticHere(UPrimitiveComponent* Part, const UWorld& World)
{
    return IsValid(Part) && Part->IsRegistered() && Part->GetWorld()==&World &&
        Part->Mobility==EComponentMobility::Static && !Part->IsSimulatingPhysics() &&
        Part->IsQueryCollisionEnabled() && Part->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block;
}

static bool ValidLink(const FFS05SkySurface& Link, const UWorld& World)
{
    auto* Part=Link.Component.Get();
    if (!StaticHere(Part,World)) return false;
    if (auto* Group=Cast<UInstancedStaticMeshComponent>(Part))
        return Link.Instance>=0 && Link.Instance<Group->GetInstanceCount();
    return Link.Instance==INDEX_NONE;
}

static bool Matches(const TArray<FFS05SkySurface>& Links, const FHitResult& Hit)
{
    const auto* Part=Hit.GetComponent();
    for (const auto& Link:Links)
        if (Link.Component.Get()==Part && (Link.Instance==INDEX_NONE || Link.Instance==Hit.Item))
            return true;
    return false;
}

bool FSurvey::Intact(UWorld& World) const
{
    for (const auto& Entry:Pads)
        for (const auto& Link:Entry.Surfaces) if (!ValidLink(Link,World)) return false;
    for (const auto& Link:Roads) if (!ValidLink(Link,World)) return false;
    return true;
}

bool FSurvey::Load(const FFS05SkySite& Site, UWorld& World, FFS05SkyHooks Delegates)
{
    if (!Site.bDisposableProfile || !Site.Bounds.IsValid || Site.Pads.Num()<3 || Site.Pads.Num()>32 ||
        !Delegates.BeginSeat || !Delegates.EndSeat || !Delegates.FindSafeGround ||
        !Delegates.CorridorClear) return false;
    Region={Position(Site.Bounds.Min),Position(Site.Bounds.Max)};
    TSet<FName> Names;
    TSet<FName> Labels;
    for (const auto& Entry:Site.Pads)
    {
        const FName Label(*Entry.Name.TrimStartAndEnd());
        if (Entry.Id.IsNone() || Names.Contains(Entry.Id) || Entry.Name.TrimStartAndEnd().IsEmpty() ||
            Label.IsNone() || Labels.Contains(Label) ||
            Entry.Surfaces.IsEmpty() || Entry.Name.Contains(TEXT("\n")) || Entry.Name.Contains(TEXT("\r")))
            return false;
        Names.Add(Entry.Id);
        Labels.Add(Label);
        Bays.Add(Bay{Position(Entry.Floor),Entry.Heading,Entry.HalfSize.X,
                     Entry.HalfSize.Y,Entry.bStartWithCar});
    }
    const std::span<const Bay> All(Bays.GetData(),static_cast<std::size_t>(Bays.Num()));
    if (validate(Region,All)!=SiteFault::Ok) return false;
    Pads=Site.Pads;
    Roads=Site.Roads;
    Hooks=MoveTemp(Delegates);
    return Intact(World);
}

static FCollisionQueryParams Query(const FSpace& Scene, bool bSkipHero)
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(FS05Skylark),false);
    if (Scene.Vehicle) Q.AddIgnoredActor(Scene.Vehicle);
    if (bSkipHero) Q.AddIgnoredActor(&Scene.Hero);
    Q.bFindInitialOverlaps=true;
    return Q;
}

static bool Free(UWorld& World, const FVector& A, const FVector& B, const FQuat& Q,
                 const FCollisionShape& Shape, const FCollisionQueryParams& Options,
                 ECollisionChannel Channel)
{
    if (World.OverlapBlockingTestByChannel(A,Q,Channel,Shape,Options)) return false;
    if (A.Equals(B,.00001)) return true;
    return !World.SweepTestByChannel(A,B,Q,Channel,Shape,Options) &&
           !World.OverlapBlockingTestByChannel(B,Q,Channel,Shape,Options);
}

bool FSpace::clear(Pose From, Point To, double Width, double Margin) const
{
    if (!From.valid() || !To.valid() || !FMath::IsFinite(Margin) || Margin<0 ||
        !FMath::IsFinite(Width) || Width<GroundWidth || Width>FanWidth) return false;
    const FVector A=Vector(From.centre), B=Vector(To);
    const double Radius=std::hypot(HalfLength+Margin,Width+Margin,High);
    if (!Map.Hooks.CorridorClear(A,B,Radius)) return false;
    const FVector Offset(0.,0.,(High-Low)*.5);
    const auto Shape=FCollisionShape::MakeBox(FVector(HalfLength+Margin,Width+Margin,(High+Low)*.5));
    const auto Rotation=FRotator(0.,From.yaw,0.).Quaternion();
    const auto Q=Query(*this,bIgnoreDriver);
    return Free(World,A+Offset,B+Offset,Rotation,Shape,Q,ECC_Vehicle) &&
           Free(World,A+Offset,B+Offset,Rotation,Shape,Q,ECC_Pawn);
}

bool FSpace::floor(Point From, double Depth, Surface& Result) const
{
    Result={};
    if (!From.valid() || !FMath::IsFinite(Depth) || Depth<=0.) return false;
    const FVector A=Vector(From);
    FHitResult Hit;
    if (!World.LineTraceSingleByChannel(Hit,A,A-FVector(0.,0.,Depth),ECC_Pawn,Query(*this,true)) ||
        Hit.bStartPenetrating || !Hit.IsValidBlockingHit() || Hit.ImpactNormal.Z<.93 ||
        !StaticHere(Hit.GetComponent(),World)) return false;
    const auto P=Position(Hit.ImpactPoint);
    if (!P.valid()) return false;
    Result.floorZ=P.z;
    auto* Move=Hero.GetCharacterMovement();
    Result.walk=IsValid(Move) && Move->IsWalkable(Hit);
    for (int32 I=0; I<Map.Bays.Num(); ++I)
    {
        if (Map.Bays[I].contains(P) && Matches(Map.Pads[I].Surfaces,Hit))
        {
            Result.pad=Key(I);
            break;
        }
    }
    Result.road=Matches(Map.Roads,Hit);
    return true;
}

bool FSpace::line(Point From, Point To) const
{
    if (!From.valid() || !To.valid()) return false;
    const FVector A=Vector(From), B=Vector(To);
    const auto Q=Query(*this,true);
    return Map.Hooks.CorridorClear(A,B,1.) &&
        !World.LineTraceTestByChannel(A,B,ECC_Pawn,Q) &&
        !World.LineTraceTestByChannel(A,B,ECC_Visibility,Q);
}

bool FSpace::door(Point From, Point To, double Radius, double HalfHeight) const
{
    if (!Person{From,Radius,HalfHeight}.valid() || !To.valid()) return false;
    const FVector A=Vector(From), B=Vector(To);
    const auto Shape=FCollisionShape::MakeCapsule(float(Radius),float(HalfHeight));
    return Map.Hooks.CorridorClear(A,B,HalfHeight) &&
        Free(World,A,B,FQuat::Identity,Shape,Query(*this,true),ECC_Pawn);
}

bool FSpace::SafePoint(const FTransform& Where) const
{
    // For a fallback construct an FSpace without an ignored car. A newly
    // parked car must block recovery exactly as it does for the walking pawn.
    const auto* Capsule=Hero.GetCapsuleComponent();
    if (Where.ContainsNaN() || !Where.IsRotationNormalized() || !IsValid(Capsule)) return false;
    const double R=Capsule->GetScaledCapsuleRadius(), H=Capsule->GetScaledCapsuleHalfHeight();
    const auto P=Position(Where.GetTranslation());
    if (!door(P,P,R,H)) return false;
    for (int32 K=-1; K<8; ++K)
    {
        Surface Ground;
        const auto D=K<0 ? Point{} : Pose{{},45.*K}.nose()*R;
        if (!floor(P+D,H+26.,Ground) || !Ground.walk || FMath::Abs(Ground.floorZ+H-P.z)>20.)
            return false;
    }
    return true;
}
} // namespace FS05SkyRuntime
