#include "EBMTugCourse.h"

namespace EBMTug
{
bool FStand::Make(AEBMCharacter& H,UStaticMesh* const* Meshes)
{
    auto& W=*H.GetWorld();
    FActorSpawnParameters Spawn;
    Spawn.ObjectFlags|=RF_Transient;
    Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* A=W.SpawnActor<AActor>(Basis.GetLocation(),Basis.Rotator(),Spawn);
    if(!A) return false;
    Frame=A;
    auto* Root=NewObject<USceneComponent>(A,NAME_None,RF_Transient);
    Root->SetMobility(EComponentMobility::Static);
    A->SetRootComponent(Root);
    Root->SetWorldTransform(Basis);
    Root->RegisterComponent();
    if(!Root->IsRegistered()) return false;
    A->Tags.AddUnique(TEXT("EBM_TUG_GATE"));
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Shapes));++I)
    {
        auto* S=NewObject<UStaticMeshComponent>(A,NAME_None,RF_Transient);
        S->SetMobility(EComponentMobility::Movable);
        S->SetupAttachment(Root);
        S->SetCanEverAffectNavigation(false);
        S->SetGenerateOverlapEvents(false);
        S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        S->SetStaticMesh(Meshes[I]);
        S->SetVisibility(I<4);
        S->RegisterComponent();
        if(!S->IsRegistered() || S->GetStaticMesh()!=Meshes[I]) return false;
        Art[I]=S;
    }
    Pose(0.);
    auto Solid=[&](int32 I,const FVector& Centre,const FVector& Half)
    {
        auto* B=NewObject<UBoxComponent>(A,NAME_None,RF_Transient);
        B->SetMobility(EComponentMobility::Static);
        B->SetupAttachment(Root);
        B->SetRelativeLocation(Centre);
        B->InitBoxExtent(Half);
        B->SetCanEverAffectNavigation(false);
        B->SetGenerateOverlapEvents(false);
        B->SetCollisionObjectType(ECC_WorldStatic);
        B->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        B->SetCollisionResponseToAllChannels(ECR_Ignore);
        B->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        // The click path can still hit the solid lintel behind the floating
        // knob when the camera is level and there is only sky beyond it.
        B->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        B->CanCharacterStepUpOn=ECB_No;
        B->RegisterComponent();
        Barriers[I]=B;
        return B->IsRegistered() && B->IsQueryCollisionEnabled();
    };
    // 2.26 m clear width and a 1.10 m opening. Only the shutter disappears.
    return Solid(0,{0.,0.,167.},{90.,143.,57.}) &&
           Solid(1,{0.,-128.,54.},{90.,15.,56.}) && Solid(2,{0.,128.,54.},{90.,15.,56.}) &&
           Solid(3,{-78.,0.,54.},{9.,113.,56.});
}

bool FStand::Intact(AEBMCharacter& H,bool CheckBase)
{
    if(!Owns(H) || !Ground.IsValid() || !Ground->IsRegistered() ||
       !Frame->GetActorEnableCollision() || !Frame->GetActorTransform().Equals(Basis,.1)) return false;
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Shapes));++I)
    {
        auto* S=Art[I].Get();
        if(!S || !S->IsRegistered() || S->GetOwner()!=Frame.Get() || !S->GetStaticMesh() ||
           S->IsVisible()!=(I==4?Open:I==5?Won:true)) return false;
    }
    for(int32 I=0;I<4;++I)
    {
        auto* B=Barriers[I].Get();
        if(!B || B->GetOwner()!=Frame.Get() || !B->IsRegistered() ||
           B->IsQueryCollisionEnabled()!=(I<3 || !Open) ||
           B->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block) return false;
    }
    if(!CheckBase) return true;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMTugSupport),false,&H);
    Q.AddIgnoredActor(Frame.Get());
    for(const double Y:{-128.,0.,128.})
    {
        const auto P=At(FVector(0.,Y,0.));
        FHitResult Floor;
        if(!H.GetWorld()->LineTraceSingleByChannel(Floor,P+Up*26.,P-Up*22.,ECC_Pawn,Q) ||
           !Floor.IsValidBlockingHit() || Floor.GetComponent()!=Ground.Get() ||
           FMath::Abs(Floor.ImpactPoint.Z-P.Z)>5.) return false;
    }
    return true;
}

void FStand::Pose(double Alpha)
{
    const double Stretch=64.*Alpha;
    Art[2]->SetRelativeLocation(Handle-FVector(Stretch,0.,0.));
    Art[3]->SetRelativeLocation(FVector(-90.,0.,151.));
    Art[3]->SetRelativeScale3D(FVector(1.+Stretch/36.,1.,1.));
    // Wind the flexible striped screen onto its spindle above the opening.
    // Until fully wound the original barrier remains solid.
    Art[1]->SetRelativeLocation(FVector(-78.,0.,110.*Alpha));
}

void FStand::Observe(AEBMCharacter& H,double Now)
{
    const auto* M=H.GetCharacterMovement();
    const auto* Cap=H.GetCapsuleComponent();
    const FVector P=Local(H.GetActorLocation());
    const bool Grounded=M && M->IsMovingOnGround() && M->CurrentFloor.IsWalkableFloor() &&
        M->CurrentFloor.HitResult.GetComponent()==Ground.Get() && Cap && Cap->IsQueryCollisionEnabled() &&
        Cap->GetCollisionResponseToChannel(ECC_WorldStatic)==ECR_Block &&
        !H.IsHidden() && H.GetActorEnableCollision() && !H.GetAttachParentActor() &&
        !H.ReachHand.Active() && !H.bCharging && !H.bGrappling && !H.IsPlayingRootMotion() &&
        FMath::Abs(P.Z-Cap->GetScaledCapsuleHalfHeight())<23.;
    if(!Grounded || FMath::Abs(P.Y)>150. || P.X>545. || P.X< -860. || P.ContainsNaN())
    {
        Since=-1.;
        Step=0;
        return;
    }
    const double Dt=Now-Since;
    const bool Fold=M && H.CoilRoll.Busy() && H.bIsCrouched &&
        FMath::IsNearlyEqual(double(Cap->GetScaledCapsuleRadius()),38.,1.) &&
        Cap->GetScaledCapsuleHalfHeight()<=44.;
    if(Since<0. || Dt<0. || Dt>.22 || FVector::Dist2D(P,Prev)>FMath::Min(108.,12.+1120.*Dt) ||
       (FMath::Abs(P.X)<94. && (!Fold || FMath::Abs(P.Y)>77.))) Step=0;
    if(P.X<=-135.) Step=1;
    if(Step==1 && Fold && P.X>=-90. && P.X<=-8. && FMath::Abs(P.Y)<=77.) Step=2;
    if(Step==2 && Fold && Folded && Prev.X<=0. && P.X>0. &&
       FMath::Abs(Prev.Y)<=77. && FMath::Abs(P.Y)<=77.) Step=3;
    if(Step==3 && P.X<0.) Step=2;
    if(Step==3 && P.X>=90. && Prev.X<90. && Folded) Step=4;
    if(Step==4 && P.X<90.) Step=2;
    Prev=P;
    Since=Now;
    Folded=Fold;
    if(Step!=4 || P.X<129. || H.bIsCrouched || H.CoilRoll.Busy() ||
       Cap->GetScaledCapsuleHalfHeight()<82. || !AEBMController::CanReach(H)) return;
    Step=0;
    auto* Run=UEBMJourney::Find(H);
    if(!Run || !Owns(H)) return;
    const bool Repeat=Run->Get(Page,Badge)==1;
    if(!Repeat)
    {
        EBMJourney::FChange Award(H);
        if(!Award.Claim(Page,Badge) || !Award.Commit())
        {
            H.Notify(TEXT("Roll back and try again when your book is ready."));
            return;
        }
    }
    Won=true;
    Art[5]->SetVisibility(true);
    H.Notify(Repeat?TEXT("Through again! Find your ribbon in the book."):
                    TEXT("You won the Spring Ribbon! Save your adventure to keep it."));
}
}

