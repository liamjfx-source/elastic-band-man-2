#include "EBMSwing.h"
#include "../EBMWorld.h"
#if __has_include("../EBMElasticRules.h")
#include "../EBMElasticRules.h"
#else
#include "EBMElasticRules.h"
#endif
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMSwing
{
namespace Detail
{
int32 Level(const AEBMCharacter& H) {return EBMProgression::ClampLevel(H.Level(EEBMSkill::Elasticity));}
double Range(const AEBMCharacter& H) {return EBMProgression::GrappleRangeCm(Level(H));}
FVector Chest(const AEBMCharacter& H) {return H.GetActorLocation()+FVector(0,0,32);}
bool Free(const AEBMCharacter& H)
{
    auto* W=H.GetWorld();
    auto* M=H.GetCharacterMovement();
    auto* C=Cast<APlayerController>(H.GetController());
    return W && W->GetNetMode()==NM_Standalone && !W->IsPaused() && H.HasAuthority() &&
        C && C->IsLocalController() && C->GetPawn()==&H && !C->IsMoveInputIgnored() &&
        !C->IsLookInputIgnored() && !H.IsHidden() && H.Bands>0 && !H.bCharging &&
        !H.GetAttachParentActor() && H.GetActorEnableCollision() && H.GetCapsuleComponent() &&
        M && (M->IsFalling() || M->IsMovingOnGround()) &&
        !H.GetActorLocation().ContainsNaN() && !H.GetVelocity().ContainsNaN();
}

bool Passage(const AEBMCharacter& H,const FVector& A,const FVector& B)
{
    auto* Cap=H.GetCapsuleComponent();
    if(!Cap || A.ContainsNaN() || B.ContainsNaN()) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMSwingClear),false,&H);
    const auto Body=FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),Cap->GetScaledCapsuleHalfHeight());
    return !H.GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,Cap->GetCollisionObjectType(),Body,Q,
                                             FCollisionResponseParams(Cap->GetCollisionResponseToChannels()));
}

bool Fixed(const UPrimitiveComponent* S)
{
    if(!IsValid(S) || !S->IsRegistered() || S->GetMobility()!=EComponentMobility::Static ||
       S->IsSimulatingPhysics() || !S->IsQueryCollisionEnabled() ||
       S->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block ||
       S->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block) return false;
    const AActor* Actor=S->GetOwner();
    if(!IsValid(Actor) || Actor->IsHidden() || Actor->IsA<APawn>() ||
       Actor->ActorHasTag(TEXT("EBM_NO_GRIP")) || S->ComponentHasTag(TEXT("EBM_NO_GRIP"))) return false;
    const auto* N=Cast<AEBMNode>(Actor);
    return !N || N->Kind==EEBMKind::Scenery;
}
}

bool FPin::Check(const AEBMCharacter& H,double Slack) const
{
    auto* S=Support.Get();
    if(!Detail::Fixed(S) || S->GetWorld()!=H.GetWorld() || World.ContainsNaN() || Local.ContainsNaN() ||
       !S->GetComponentTransform().TransformPosition(Local).Equals(World,1.)) return false;
    const FVector O=Detail::Chest(H),D=World-O;
    if(D.Size()<52. || D.Size()>Detail::Range(H)*Slack) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMSwingLine),false,&H);
    FHitResult First;
    return H.GetWorld()->LineTraceSingleByChannel(First,O,World+D.GetSafeNormal()*7.,ECC_Visibility,Q) &&
           First.GetComponent()==S && !First.bStartPenetrating && First.ImpactPoint.Equals(World,7.);
}

bool FPin::Set(const AEBMCharacter& H,const FHitResult& Hit)
{
    auto* S=Hit.GetComponent();
    if(!Hit.IsValidBlockingHit() || !Detail::Fixed(S) || Hit.ImpactPoint.ContainsNaN()) return false;
    Support=S;
    World=Hit.ImpactPoint;
    Local=S->GetComponentTransform().InverseTransformPosition(World);
    Length=FVector::Dist(Detail::Chest(H),World);
    return Length>=EBMElastic::MinRope && Check(H);
}

bool FWeb::Enabled()
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("EBMFreeSwing"));
    return On;
}

bool FWeb::Gap(AEBMCharacter& H,const FVector& Ray)
{
    // Aim into the open air between two facing, solid walls. Each side
    // needs a separate contact visible from the chest. A single continuous
    // static mesh can legitimately form both sides of an arch.
    if(Ray.ContainsNaN() || Ray.Z<-.24 || Ray.Z>.76) return false;
    Forward=Ray.GetSafeNormal2D();
    if(Forward.IsNearlyZero()) return false;
    const FVector Side=FVector::CrossProduct(FVector::UpVector,Forward);
    const FVector O=Detail::Chest(H);
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMSwingArch),false,&H);
    const double Bonus=FMath::Min(1.,(Detail::Level(H)-1.)/450.);
    for(const double Depth:{430.,690.,950.,1350.,1850.})
    {
        if(Depth+100.>Detail::Range(H)) break;
        const double Height=FMath::Clamp(210.+Depth*Ray.Z,130.,560.);
        const FVector Gate=O+Forward*Depth+FVector(0,0,Height);
        FHitResult A,B;
        const FVector Wing=Side*(680.+Bonus*550.);
        if(!H.GetWorld()->LineTraceSingleByChannel(A,Gate,Gate+Wing,ECC_Visibility,Q) ||
           !H.GetWorld()->LineTraceSingleByChannel(B,Gate,Gate-Wing,ECC_Visibility,Q) ||
           A.Distance<140. || B.Distance<140. || FMath::Abs(A.Distance-B.Distance)>220. ||
           FVector::DotProduct(A.ImpactNormal,Side)>-.62 ||
           FVector::DotProduct(B.ImpactNormal,Side)<.62) continue;
        FPin Right,Left;
        if(!Right.Set(H,A) || !Left.Set(H,B)) continue;
        const FVector Through=(A.ImpactPoint+B.ImpactPoint)*.5+Forward*145.-FVector(0,0,52);
        if(!Detail::Passage(H,H.GetActorLocation(),Through)) continue;
        Pin[0]=Right;
        Pin[1]=Left;
        Count=2;
        return true;
    }
    return false;
}

bool FWeb::Bind(AEBMCharacter& H,int32 I)
{
    if(auto* Existing=Cord[I].Get()) return Existing->IsRegistered() && Existing->GetOwner()==&H;
    auto* Unit=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(!Unit || !Base) return false;
    auto* Part=NewObject<UStaticMeshComponent>(&H,NAME_None,RF_Transient);
    H.AddInstanceComponent(Part);
    Part->SetupAttachment(H.GetRootComponent());
    Part->SetAbsolute(true,true,true);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCastShadow(false);
    Part->SetStaticMesh(Unit);
    Part->SetVisibility(false);
    auto* Tint=Part->CreateDynamicMaterialInstance(0,Base);
    if(!Tint){Part->DestroyComponent();return false;}
    Tint->SetVectorParameterValue(TEXT("Color"),I?FLinearColor(.08f,.59f,1.f):FLinearColor(1.f,.64f,.025f));
    Part->RegisterComponent();
    if(!Part->IsRegistered()){Part->DestroyComponent();return false;}
    Cord[I]=Part;
    return true;
}

void FWeb::Draw(AEBMCharacter& H,int32 I)
{
    auto* Part=Cord[I].Get();
    if(!Part) return;
    auto* Skin=H.GetMesh();
    const FName Socket(I?TEXT("hand_l"):TEXT("hand_r"));
    const FVector Hand=Skin && Skin->DoesSocketExist(Socket)?Skin->GetSocketLocation(Socket):Detail::Chest(H);
    const FVector Span=Pin[I].World-Hand;
    if(Span.ContainsNaN() || Span.Size()<6.) {Part->SetVisibility(false);return;}
    const double Width=FMath::Clamp(3.6*Rest(I)/FMath::Max(1.,Span.Size()),1.9,4.2);
    Part->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(Span).ToQuat(),
                             Hand+Span*.5,FVector(Width,Width,Span.Size())*.01));
    Part->SetVisibility(true);
}

bool FWeb::Press(AEBMCharacter& H,const FHitResult* Pick,const FVector& Ray,bool Allowed)
{
    if(!Enabled()) return false;
    if(!Allowed || Active() || H.bGrappling || !Detail::Free(H)) return true;
    const bool Reachable=Pick && Pick->IsValidBlockingHit() &&
        (Pick->ImpactPoint-Detail::Chest(H)).Size()<=Detail::Range(H);
    if(Reachable)
    {
        if(!Pin[0].Set(H,*Pick)){H.Notify(TEXT("Aim for a clear, solid surface."));return true;}
        Count=1;
    }
    else if(!Gap(H,Ray))
    {
        H.Notify(TEXT("Aim at a wall or between two facing walls."));
        return true;
    }
    for(int32 I=0;I<Count;++I) if(!Bind(H,I))
    {
        Cancel(H);
        H.Notify(TEXT("The grip could not form."));
        return true;
    }
    Start=Last=H.GetActorLocation();
    Seconds=0.;
    H.Target=nullptr;
    H.PendingSpecial.Reset();
    H.Anchor=Pin[0].World;
    H.bGrappling=true;
    for(int32 I=0;I<Count;++I) Draw(H,I);
    H.Notify(Count==2?TEXT("Two grips! Hold to stretch. Release to fly."):
                       TEXT("Swing with movement. Release to spring away."));
    return true;
}

double FWeb::Rest(int32 I) const
{
    const double L=Pin[I].Length;
    if(Count==1) return EBMElastic::RestLength(L);
    const double Drawn=DrawFraction();
    const double Bottom=FMath::Max(EBMElastic::MinRope,EBMElastic::RestLength(L)*.62);
    return FMath::Lerp(L,Bottom,Drawn*Drawn*(3.-2.*Drawn));
}

bool FWeb::Live(const AEBMCharacter& H,bool Allowed) const
{
    if(!Allowed || !Detail::Free(H) || !H.bGrappling || !H.Anchor.Equals(Pin[0].World,1.) ||
       (H.GetActorLocation()-Last).Size()>800.) return false;
    for(int32 I=0;I<Count;++I)
        if(!Cord[I].IsValid() || !Pin[I].Check(H,1.15)) return false;
    if(Count==2 && FVector::DotProduct((Pin[0].World+Pin[1].World)*.5-Detail::Chest(H),Forward)<90.)
        return false;
    return true;
}

bool FWeb::Update(AEBMCharacter& H,float Dt,bool Allowed)
{
    if(!Active()) return false;
    if(!Live(H,Allowed) || !FMath::IsFinite(Dt) || Dt<0.f || Dt>.25f){Cancel(H);return true;}
    Last=H.GetActorLocation();
    Seconds=FMath::Min(60.,Seconds+double(Dt));
    auto* Move=H.GetCharacterMovement();
    const FVector V=H.GetVelocity(),Input=Move->GetLastInputVector().GetClampedToMaxSize(1.);
    FVector Accel=FVector::ZeroVector;
    for(int32 I=0;I<Count;++I)
    {
        Draw(H,I);
        const FVector D=Pin[I].World-Detail::Chest(H);
        const FVector Unit=D.GetSafeNormal();
        const double In=FVector::DotProduct(V,Unit);
        const double Force=EBMElastic::Pull(D.Size(),Rest(I),In,Detail::Level(H));
        Accel+=Unit*Force;
        if(Count==1)
        {
            // Pump along the tangent. Gravity and collisions remain the
            // stock movement component's responsibility. A slack line
            // never pushes the player away from the anchor.
            // Take up the last slack over a short high grip where ordinary
            // spring tension alone would never overcome floor gravity.
            if(Move->IsMovingOnGround() && Seconds<.24 && Unit.Z>.55 && Force>0.)
                Accel+=Unit*FMath::Max(0.,(.86*Move->JumpZVelocity-Move->GetGravityZ())/Unit.Z-Force);
            const FVector Tangent=FVector::VectorPlaneProject(Input,Unit);
            if(Move->IsFalling() && Force>0. && FVector::DotProduct(V,Tangent)<1450.)
                Accel+=Tangent*720.;
        }
    }
    if(Count==2 && Move->IsMovingOnGround())
    {
        // Feet brace against the pull. Moving backwards draws more length.
        // Release is the only impulse, with no artificial backwards warp.
        return true;
    }
    Accel=Accel.GetClampedToMaxSize(EBMElastic::MaxAcceleration);
    const double Brake=FMath::Max(0.,V.Size()-EBMElastic::MaxReleaseSpeed);
    if(Brake>0.) Accel=(Accel-V.GetSafeNormal()*Brake*5.).GetClampedToMaxSize(EBMElastic::MaxAcceleration);
    if(Dt>0.f && !Accel.ContainsNaN()) Move->AddForce(Accel*Move->Mass);
    return true;
}

bool FWeb::Release(AEBMCharacter& H,bool Allowed)
{
    if(!Active()) return false;
    if(!Live(H,Allowed)){Cancel(H);return true;}
    const bool Pair=Count==2;
    FVector Boost=FVector::ZeroVector;
    for(int32 I=0;I<Count;++I)
    {
        const FVector D=Pin[I].World-Detail::Chest(H);
        const double Kick=EBMElastic::ReleaseBoost(D.Size(),Rest(I),Detail::Level(H));
        Boost+=D.GetSafeNormal()*Kick;
    }
    if(Pair)
    {
        if(Seconds<.14 || Boost.Size()<45.){Cancel(H);return true;}
        const double Speed=FMath::Min(2360.,Boost.Size()*4.05);
        Boost=(Boost.GetSafeNormal()+FVector(0,0,.16)).GetSafeNormal()*Speed;
    }
    const FVector Velocity=(H.GetVelocity()*(Pair?.35:1.)+Boost).GetClampedToMaxSize(EBMElastic::MaxReleaseSpeed);
    const double Now=H.GetWorld()->GetTimeSeconds();
    const bool Train=Boost.Size()>80. && FVector::Dist(Start,H.GetActorLocation())>300. && Now>=NextAward;
    const FVector Origin=H.GetActorLocation();
    const FVector Centre=Pair?(Pin[0].World+Pin[1].World)*.5:Origin;
    const FVector Through=Forward;
    Cancel(H);
    if(Boost.IsNearlyZero() || Velocity.ContainsNaN()) return true;
    // Check the launch corridor again with the actual capsule and gravity.
    // Unlike a location ping, this is a momentum action with no destination.
    const double VThrough=FVector::DotProduct(Velocity,Through);
    const double Exit=FVector::DotProduct(Centre-Origin,Through)+80.;
    if(Pair && (VThrough<100. || VThrough*1.45<Exit))
    {
        H.Notify(TEXT("Hold a little longer to reach the gap."));
        return true;
    }
    const double Until=Pair?Exit/VThrough:.13;
    const int32 Steps=FMath::Clamp(FMath::CeilToInt(Until/.045),3,36);
    const double G=H.GetCharacterMovement()->GetGravityZ();
    FVector A=Origin;
    for(int32 I=1;I<=Steps;++I)
    {
        const double T=Until*I/Steps;
        const FVector B=Origin+Velocity*T+FVector(0,0,.5*G*T*T);
        if(!Detail::Passage(H,A,B))
        {
            H.Notify(TEXT("Something is in the way. Try another angle."));
            return true;
        }
        A=B;
    }
    H.LaunchCharacter(Velocity,true,true);
    if(Train)
    {
        H.Award(EEBMSkill::Elasticity,5);
        NextAward=Now+2.;
    }
    return true;
}

void FWeb::Cancel(AEBMCharacter& H)
{
    if(!Active()) return;
    for(auto& Part:Cord) if(auto* C=Part.Get()) C->SetVisibility(false);
    if(H.bGrappling && H.Anchor.Equals(Pin[0].World,1.))
    {
        H.bGrappling=false;
        H.Anchor=FVector::ZeroVector;
    }
    Count=0;
    Pin[0]=FPin{};
    Pin[1]=FPin{};
    Seconds=0.;
}
}

