#include "EBMWorld.h"
#include "EBMElasticRules.h"
#include "Components/PrimitiveComponent.h"
#include "EBMWoodlandGameMode.h"
#include "EBMWoodlandRules.h"
#include "EBMProgression.h"
#include "EBMCombat.h"
#include "EBMRecovery.h"
#include "EBMInventory.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "DrawDebugHelpers.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"
namespace {
const FString Modes[]={TEXT("Move"),TEXT("Gather"),TEXT("Craft"),TEXT("Combat")};
void Tint(UStaticMeshComponent* Mesh,const FLinearColor& Color){
 if(UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"))){auto* Mat=Mesh->CreateDynamicMaterialInstance(0,Base);if(Mat)Mat->SetVectorParameterValue(TEXT("Color"),Color);}
}
AEBMNode* SpawnNode(UWorld* World,EEBMKind Kind,const TCHAR* Name,FVector Pos,FVector Size,FLinearColor Color,int32 L=1){auto* N=World->SpawnActor<AEBMNode>(Pos,FRotator::ZeroRotator); if(N)N->Configure(Kind,Name,Size,Color,L); return N;}
}
AEBMNode::AEBMNode(){PrimaryActorTick.bCanEverTick=true;Shape=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shape"));SetRootComponent(Shape);static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));if(Cube.Succeeded())Shape->SetStaticMesh(Cube.Object);Shape->SetCollisionProfileName(TEXT("BlockAll"));}
void AEBMNode::Tick(float D){Super::Tick(D);if(bDepleted&&GetWorld()->GetTimeSeconds()>RespawnAt){if(bHasHome)ReturnHome();bDepleted=false;HP=MaxHP;SetActorHiddenInGame(false);SetActorEnableCollision(true);}}
void AEBMNode::SetHome(const FVector& Point,double Radius){Home=Point;HomeRadius=Radius;bHasHome=Radius>0;}
bool AEBMNode::WithinHome(const FVector& Point) const {return !bHasHome||EBMWoodland::WithinLeash(Point.X-Home.X,Point.Y-Home.Y,HomeRadius);}
void AEBMNode::ReturnHome(){if(bHasHome){SetActorLocation(Home,false,nullptr,ETeleportType::TeleportPhysics);NextAttack=0;}}
void AEBMNode::Configure(EEBMKind K,const FString& Name,const FVector& Size,const FLinearColor& Color,int32 Difficulty){Kind=K;Label=Name;Level=Difficulty;MaxHP=HP=K==EEBMKind::Enemy?50+Difficulty*12:3;SetActorScale3D(Size/100.f);Tint(Shape,Color);}
AEBMCharacter::AEBMCharacter(){PrimaryActorTick.bCanEverTick=true; GetCapsuleComponent()->InitCapsuleSize(38,90);bUseControllerRotationYaw=false;GetCharacterMovement()->bOrientRotationToMovement=true;GetCharacterMovement()->RotationRate=FRotator(0,600,0);GetCharacterMovement()->MaxWalkSpeed=420;GetCharacterMovement()->AirControl=.5f;GetCharacterMovement()->JumpZVelocity=490;Arm=CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));Arm->SetupAttachment(RootComponent);Arm->TargetArmLength=480;Arm->bUsePawnControlRotation=true;Arm->bDoCollisionTest=true;Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));Camera->SetupAttachment(Arm);Proxy=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FallbackOnly"));Proxy->SetupAttachment(RootComponent);Proxy->SetCollisionEnabled(ECollisionEnabled::NoCollision);static ConstructorHelpers::FObjectFinder<UStaticMesh> Capsule(TEXT("/Engine/BasicShapes/Sphere.Sphere"));if(Capsule.Succeeded())Proxy->SetStaticMesh(Capsule.Object);Proxy->SetRelativeScale3D(FVector(.72,.72,1.7));GetMesh()->SetRelativeLocation(FVector(0,0,-90));GetMesh()->SetRelativeRotation(FRotator(0,-90,0));XP.Init(0,EBMProgression::SkillCount);
 Arm->ProbeSize=16; Arm->ProbeChannel=ECC_Camera;
 static ConstructorHelpers::FObjectFinder<UStaticMesh> BandMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 for(int32 I=0;I<3;++I){
    auto* Band=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("ElasticTether%d"),I));
    Band->SetupAttachment(RootComponent);
    Band->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Band->SetCastShadow(false); Band->SetVisibility(false);
    if(BandMesh.Succeeded()) Band->SetStaticMesh(BandMesh.Object);
    ElasticBands.Add(Band);
 }
}
void AEBMCharacter::BeginPlay(){
    Super::BeginPlay();
    Tint(Proxy,FLinearColor(1,.7,.05));
    const FLinearColor Colours[]={FLinearColor(1,.85,.02),FLinearColor(1,.03,.02),FLinearColor(.02,.28,1)};
    for(int32 I=0;I<ElasticBands.Num();++I) Tint(ElasticBands[I],Colours[I]);
    // Never swap to another character during an action. Optional clips must use the hero skeleton.
    if(auto* Skin=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/EBM/EBM_Character.EBM_Character"))){
        GetMesh()->SetSkeletalMesh(Skin); Proxy->SetVisibility(false);
        auto LoadClip=[Skin](const TCHAR* Path)->UAnimSequence*{
            auto* Clip=LoadObject<UAnimSequence>(nullptr,Path);
            return Clip&&Clip->GetSkeleton()==Skin->GetSkeleton()?Clip:nullptr;
        };
        WalkClip=LoadClip(TEXT("/Game/Characters/EBM/EBM_Walk.EBM_Walk"));
        RunClip=LoadClip(TEXT("/Game/Characters/EBM/EBM_Run.EBM_Run"));
        IdleClip=LoadClip(TEXT("/Game/ArtApproved/Character/AS_EBM_Idle.AS_EBM_Idle"));
        JumpClip=LoadClip(TEXT("/Game/ArtApproved/Character/AS_EBM_Jump.AS_EBM_Jump"));
        HangClip=LoadClip(TEXT("/Game/ArtApproved/Character/AS_EBM_Hang.AS_EBM_Hang"));
        AttackClip=LoadClip(TEXT("/Game/ArtApproved/Character/AS_EBM_BandPing.AS_EBM_BandPing"));
    }
}
void AEBMCharacter::UpdateCharacterPresentation(){
    const float Speed=GetVelocity().Size2D();
    auto* Movement=GetCharacterMovement();
    UAnimSequence* Clip=nullptr;
    bool Loop=true; float Rate=1.f;
    if(bGrappling && HangClip && Movement->IsFalling() && GetVelocity().Size()<180 && Anchor.Z>GetActorLocation().Z){
        Clip=HangClip.Get();
    }else if(Movement->IsFalling()){
        Clip=JumpClip.Get(); Loop=false;
    }else if(AttackClip && GetWorld()->GetTimeSeconds()<AttackAnimUntil && Speed<80){
        Clip=AttackClip.Get(); Loop=false;
    }else if(Speed<10){
        Clip=IdleClip.Get();
    }else{
        Clip=Speed>500&&RunClip?RunClip.Get():WalkClip.Get();
        Rate=FMath::Clamp(Speed/(Clip==RunClip.Get()?720.f:420.f),.2f,2.f);
    }
    auto* Instance=GetMesh()->GetSingleNodeInstance();
    // Missing optional clips: hold the current pose; do not play a running cycle in the air.
    if(!Clip){if(Instance)Instance->SetPlayRate(0.f);return;}
    if(!Instance||Instance->GetCurrentAsset()!=Clip){
        GetMesh()->PlayAnimation(Clip,Loop);Instance=GetMesh()->GetSingleNodeInstance();
    }
    if(Instance)Instance->SetPlayRate(Rate);
}
int32 AEBMCharacter::Level(EEBMSkill S) const
{
    const int32 Index = static_cast<int32>(S);
    return XP.IsValidIndex(Index) ? EBMProgression::LevelForXp(XP[Index]) : 1;
}
int32 AEBMCharacter::MaxBands() const { return EBMProgression::MaxBands(Level(EEBMSkill::Capacity)); }
void AEBMCharacter::Award(EEBMSkill S, int32 Amount)
{
    const int32 Index = static_cast<int32>(S);
    if (!XP.IsValidIndex(Index) || Amount <= 0) return;
    const int32 Old = Level(S);
    XP[Index] = EBMProgression::AwardXp(XP[Index], Amount);
    const int32 NewLevel = Level(S);
    if (NewLevel <= Old) return;
    if (S == EEBMSkill::Capacity)
        Bands = EBMProgression::RestoreBandsOnLevelUp(Bands, Old, NewLevel);
    static const TCHAR* SkillNames[] = { TEXT("Elasticity"), TEXT("Band Capacity"), TEXT("Gathering"), TEXT("Salvaging"), TEXT("Crafting"), TEXT("Construction") };
    Notify(FString::Printf(TEXT("%s level up! %d -> %d"), SkillNames[Index], Old, NewLevel));
}
bool AEBMCharacter::AddItem(const FString& Item, int32 Amount)
{
    if (Item.IsEmpty()) return false;
    int32 Next = 0;
    if (!EBMInventory::TryAdd(Inventory.FindRef(Item), Amount, Next)) return false;
    Inventory.Add(Item, Next);
    return true;
}
bool AEBMCharacter::TakeItem(const FString& Item, int32 Amount)
{
    if (Item.IsEmpty()) return false;
    int32 Next = 0;
    if (!EBMInventory::TryTake(Inventory.FindRef(Item), Amount, Next)) return false;
    if (Next == 0) Inventory.Remove(Item);
    else Inventory.Add(Item, Next);
    return true;
}
void AEBMCharacter::Notify(const FString& Text){Notice=Text;NoticeUntil=GetWorld()->GetTimeSeconds()+5;}
void AEBMCharacter::Select(AEBMNode* N)
{
    if (Target.Get() != N) PendingSpecial.Reset();
    Target = IsValid(N) && !N->bDepleted ? N : nullptr;
    if (!Target) return;
    if (N->Kind == EEBMKind::Enemy) Mode = TEXT("Combat");
    else if (N->Kind == EEBMKind::Tree || N->Kind == EEBMKind::Rock || N->Kind == EEBMKind::Scrap) Mode = TEXT("Gather");
    else if (N->Kind == EEBMKind::Sawmill || N->Kind == EEBMKind::Workbench) Mode = TEXT("Craft");
    // Retargeting must never reset the shared combat cooldown.
    NextAction = 0;
    Notify(N->Label);
}
void AEBMCharacter::Act()
{
    if (!IsValid(Target) || Target->bDepleted) return;
    if (Target->Kind == EEBMKind::Enemy) { Ping(false); return; }
    const float Distance = FVector::Dist2D(GetActorLocation(), Target->GetActorLocation());
    if (Distance > 280) { Notify(TEXT("Move closer to interact")); Target = nullptr; return; }
    switch (Target->Kind)
    {
    case EEBMKind::Tree:
    case EEBMKind::Rock:
    case EEBMKind::Scrap:
    {
        const bool Tree = Target->Kind == EEBMKind::Tree;
        const bool Scrap = Target->Kind == EEBMKind::Scrap;
        const FString Item = Tree ? TEXT("Logs") : Scrap ? TEXT("Scrap metal") : TEXT("Stone");
        if (!AddItem(Item, 1)) { Notify(TEXT("Item count cannot be increased safely")); Target = nullptr; break; }
        Award(Scrap ? EEBMSkill::Salvaging : EEBMSkill::Gathering, 12);
        Notify(Tree ? TEXT("+1 log") : Scrap ? TEXT("+1 scrap metal") : TEXT("+1 stone"));
        if (--Target->HP <= 0)
        {
            Target->bDepleted = true;
            Target->RespawnAt = GetWorld()->GetTimeSeconds() + 12;
            Target->SetActorHiddenInGame(true);
            Target->SetActorEnableCollision(false);
            Target = nullptr;
        }
        break;
    }
    case EEBMKind::Sawmill:
    {
        const auto Result = EBMInventory::ProcessLogs(Inventory.FindRef(TEXT("Logs")), Inventory.FindRef(TEXT("Timber")));
        if (Result.Status == EBMInventory::Outcome::Success)
        {
            Inventory.Remove(TEXT("Logs"));
            Inventory.Add(TEXT("Timber"), Result.Timber);
            Award(EEBMSkill::Crafting, Result.Xp);
            Notify(FString::Printf(TEXT("Processed %d logs into %d timber"), Result.Processed, Result.Processed * 2));
        }
        else if (Result.Status == EBMInventory::Outcome::MissingMaterials) Notify(TEXT("Bring logs to the sawmill"));
        else Notify(TEXT("Cannot process logs safely; nothing was spent"));
        Target = nullptr;
        break;
    }
    case EEBMKind::Workbench:
    {
        const auto Result = EBMInventory::CraftAxe(Inventory.FindRef(TEXT("Timber")), Inventory.FindRef(TEXT("Scrap metal")), Inventory.FindRef(TEXT("Basic axe")));
        if (Result.Status == EBMInventory::Outcome::Success)
        {
            if (Result.Timber == 0) Inventory.Remove(TEXT("Timber")); else Inventory.Add(TEXT("Timber"), Result.Timber);
            if (Result.Scrap == 0) Inventory.Remove(TEXT("Scrap metal")); else Inventory.Add(TEXT("Scrap metal"), Result.Scrap);
            Inventory.Add(TEXT("Basic axe"), Result.Axes);
            Award(EEBMSkill::Crafting, Result.Xp);
            Notify(TEXT("Crafted a basic axe"));
        }
        else if (Result.Status == EBMInventory::Outcome::MissingMaterials) Notify(TEXT("Axe: requires 2 timber and 3 scrap metal (prototype recipe)"));
        else Notify(TEXT("Cannot craft axe safely; nothing was spent"));
        Target = nullptr;
        break;
    }
    case EEBMKind::Shop:
    {
        if (!Aggro.IsEmpty()) { Notify(TEXT("Escape combat before securing loot")); Target = nullptr; break; }
        const auto Secured = EBMRecovery::Secure(Money, AdventureLoot, Inventory.FindRef(TEXT("Healing bundle")), AdventureBundles);
        if (Secured.Success)
        {
            Money = Secured.Money;
            if (Secured.Bundles > 0) Inventory.Add(TEXT("Healing bundle"), Secured.Bundles);
            AdventureLoot = 0; AdventureBundles = 0;
            Notify(TEXT("Adventure valuables sold and bundles secured"));
        }
        else Notify(TEXT("Cannot secure loot safely; nothing was lost"));
        Target = nullptr; break;
    }
    case EEBMKind::Hospital:
        if (Aggro.IsEmpty()) { Bands = MaxBands(); Notify(TEXT("Health restored")); }
        else Notify(TEXT("Escape combat before hospital treatment"));
        Target = nullptr; break;
    default: Target = nullptr; break;
    }
}
void AEBMCharacter::Ping(bool bSpecial)
{
    if (!HasAuthority() || !IsValid(Target) || Target->Kind != EEBMKind::Enemy || Target->bDepleted || Target->HP <= 0) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (!bSpecial && Now < NextCombatAt) return;
    const int32 Elasticity = Level(EEBMSkill::Elasticity);
    const FVector Origin = GetActorLocation();
    const FVector Destination = Target->GetActorLocation();
    if (!Target->WithinHome(Origin)) { Target=nullptr; PendingSpecial.Reset(); return; }
    if (FVector::Dist(Origin, Destination) > EBMProgression::AttackRangeCm(Elasticity)) return;
    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    if (GetWorld()->LineTraceSingleByChannel(Hit, Origin, Destination, ECC_Visibility, Params) && Hit.GetActor() != Target) return;
    if (bSpecial)
    {
        if (Special < EBMCombat::SpecialCost) { PendingSpecial.Reset(); return; }
        if (Now < NextCombatAt) { PendingSpecial = Target.Get(); return; }
        PendingSpecial.Reset();
        if (!EBMCombat::SpendSpecial(Special)) return;
    }
    NextCombatAt = Now + EBMCombat::AttackInterval(Elasticity);
    AttackAnimUntil=Now+0.35;
    Aggro.AddUnique(Target);
    const auto Strike = EBMCombat::Resolve(Elasticity, Target->Level, Target->HP,
        FMath::RandRange(1, 100), FMath::RandRange(1, 100),
        FMath::RandRange(1, EBMProgression::MaxHit(Elasticity)), bSpecial);
    DrawDebugLine(GetWorld(), Origin + FVector(0, 0, 30), Destination,
        bSpecial ? FColor::Cyan : FColor::Yellow, false, .17f, 0, 3);
    if (Strike.damage == 0) { Notify(TEXT("Miss")); return; }
    Target->HP -= Strike.damage;
    Notify(FString::Printf(TEXT("%s%d | enemy %d/%d"), Strike.critical ? TEXT("Critical ") : TEXT("Hit "), Strike.damage, Target->HP, Target->MaxHP));
    Award(EEBMSkill::Elasticity, Strike.ElasticXp());
    Award(EEBMSkill::Capacity, Strike.CapacityXp());
    if (Target->HP == 0)
    {
        AdventureLoot = EBMCombat::AddLoot(AdventureLoot, Target->Level);
        int32 NextBundleCount = 0;
        const bool bBundleAdded = EBMInventory::TryAdd(AdventureBundles, 1, NextBundleCount);
        if (bBundleAdded) AdventureBundles = NextBundleCount;
        Target->bDepleted = true;
        Target->RespawnAt = Now + 15.0;
        Target->SetActorEnableCollision(false);
        Target->SetActorHiddenInGame(true);
        Aggro.Remove(Target);
        Target = nullptr;
        Notify(bBundleAdded ? TEXT("Enemy defeated: loot and healing bundle") : TEXT("Enemy defeated: loot collected"));
    }
}
void AEBMCharacter::Heal()
{
    if (!HasAuthority()) return;
    const auto Result = EBMRecovery::Heal(Bands, MaxBands(), Inventory.FindRef(TEXT("Healing bundle")), AdventureBundles);
    if (!Result.Success) return;
    Bands = Result.Bands; AdventureBundles = Result.Unsecured;
    if (Result.Secured == 0) Inventory.Remove(TEXT("Healing bundle"));
    else Inventory.Add(TEXT("Healing bundle"), Result.Secured);
    Notify(TEXT("Healing bundle used"));
}
void AEBMCharacter::CancelGrapple(){
    bGrappling=false; AnchorComponent.Reset(); Anchor=FVector::ZeroVector;
    AnchorLocal=FVector::ZeroVector; RopeRestLength=0;
    for(const auto& Band:ElasticBands) if(IsValid(Band.Get())) Band->SetVisibility(false);
}
void AEBMCharacter::BeginGrapple(const FVector& P,UPrimitiveComponent* Surface){
    if(!HasAuthority()||Bands<=0||bGrappling||!IsValid(Surface)||P.ContainsNaN()) return;
    if(Surface->Mobility!=EComponentMobility::Static||Surface->IsSimulatingPhysics()||
       Surface->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block) return;
    if(const auto* Node=Cast<AEBMNode>(Surface->GetOwner())) if(Node->Kind!=EEBMKind::Scenery)return;
    const FVector Origin=GetActorLocation();
    const double Distance=FVector::Dist(P,Origin);
    if(Distance>EBMProgression::GrappleRangeCm(Level(EEBMSkill::Elasticity))||Distance<EBMElastic::MinRope) return;
    FHitResult Hit; FCollisionQueryParams Params; Params.AddIgnoredActor(this);
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Origin,P+(P-Origin).GetSafeNormal()*5,ECC_Visibility,Params)||
       Hit.GetComponent()!=Surface||FVector::Dist(Hit.ImpactPoint,P)>30) return;
    Anchor=P; AnchorComponent=Surface; AnchorLocal=Surface->GetComponentTransform().InverseTransformPosition(P);
    GrappleStart=Origin; RopeRestLength=EBMElastic::RestLength(Distance);
    bGrappling=true; bCharging=false; Charge=0; Target=nullptr; PendingSpecial.Reset();
}
void AEBMCharacter::UpdateElasticMotion(float D){
    if(!HasAuthority())return;
    auto* Movement=GetCharacterMovement();
    if(bCharging){
        if(bGrappling||!Movement->IsMovingOnGround()||Bands<=0){bCharging=false;Charge=0;}
        else if(FMath::IsFinite(D)&&D>0) Charge=FMath::Min(1.f,Charge+FMath::Min(D,.1f));
    }
    if(!bGrappling)return;
    auto* Surface=AnchorComponent.Get();
    if(Bands<=0||!IsValid(Surface)||Surface->Mobility!=EComponentMobility::Static||
       Surface->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block){CancelGrapple();return;}
    Anchor=Surface->GetComponentTransform().TransformPosition(AnchorLocal);
    const FVector Origin=GetActorLocation(), Delta=Anchor-Origin;
    const double Distance=Delta.Size();
    const int32 Skill=Level(EEBMSkill::Elasticity);
    if(Anchor.ContainsNaN()||Distance<25||Distance>EBMProgression::GrappleRangeCm(Skill)*1.2){CancelGrapple();return;}
    FHitResult Hit; FCollisionQueryParams Params; Params.AddIgnoredActor(this);
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Origin,Anchor+Delta.GetSafeNormal()*5,ECC_Visibility,Params)||
       Hit.GetComponent()!=Surface||FVector::Dist(Hit.ImpactPoint,Anchor)>30){CancelGrapple();return;}
    const FVector Dir=Delta.GetSafeNormal();
    const double Inward=FVector::DotProduct(GetVelocity(),Dir);
    const double Accel=EBMElastic::Pull(Distance,RopeRestLength,Inward,Skill);
    Movement->AddForce(Dir*Accel*Movement->Mass);
    // Three coloured, collisionless tether strands; the approved skeletal mesh never changes.
    const FVector Hand=GetMesh()->DoesSocketExist(TEXT("hand_r"))?
        GetMesh()->GetSocketLocation(TEXT("hand_r")):Origin+FVector(0,0,35);
    const FVector Line=Anchor-Hand;
    if(Line.SizeSquared()<1){for(const auto& Band:ElasticBands) if(IsValid(Band.Get())) Band->SetVisibility(false);return;}
    FVector Side=FVector::CrossProduct(Line.GetSafeNormal(),FVector::UpVector).GetSafeNormal();
    if(Side.IsNearlyZero()) Side=FVector::CrossProduct(Line.GetSafeNormal(),FVector::RightVector).GetSafeNormal();
    for(int32 I=0;I<ElasticBands.Num();++I){
        auto* Band=ElasticBands[I].Get();
        if(!IsValid(Band)||!Band->GetStaticMesh()) continue;
        const FVector Offset=Side*(I-1)*3;
        Band->SetWorldLocationAndRotation((Anchor+Hand)*.5+Offset,FRotationMatrix::MakeFromZ(Line).Rotator());
        Band->SetWorldScale3D(FVector(.025,.025,FMath::Max(.01,Line.Size()/100.0)));
        Band->SetVisibility(true);
    }
}
void AEBMCharacter::EndGrapple(){
    if(!bGrappling)return;
    if(!HasAuthority()||!AnchorComponent.IsValid()){CancelGrapple();return;}
    const FVector Delta=Anchor-GetActorLocation();
    const double Boost=EBMElastic::ReleaseBoost(Delta.Size(),RopeRestLength,Level(EEBMSkill::Elasticity));
    const bool Earned=Boost>80 && FVector::Dist(GrappleStart,GetActorLocation())>300 &&
        GetWorld()->GetTimeSeconds()>=NextTraversalXp;
    const FVector Desired=(GetVelocity()+Delta.GetSafeNormal()*Boost).GetClampedToMaxSize(EBMElastic::MaxReleaseSpeed);
    CancelGrapple();
    if(Boost>0)LaunchCharacter(Desired,true,true);
    if(Earned){Award(EEBMSkill::Elasticity,5);NextTraversalXp=GetWorld()->GetTimeSeconds()+2;}
}
void AEBMCharacter::ReleaseJump(){
    if(!bCharging)return;
    bCharging=false; const float Held=Charge;Charge=0;
    if(!HasAuthority()||bGrappling||Bands<=0||!GetCharacterMovement()->IsMovingOnGround())return;
    const double Speed=EBMElastic::BounceSpeed(Held,Level(EEBMSkill::Elasticity));
    if(Speed>0){
        Target=nullptr;PendingSpecial.Reset();LaunchCharacter(FVector(0,0,Speed),false,true);
        if(Held>.4f&&GetWorld()->GetTimeSeconds()>=NextTraversalXp){
            Award(EEBMSkill::Elasticity,2);NextTraversalXp=GetWorld()->GetTimeSeconds()+2;
        }
    }
}
void AEBMCharacter::Recover()
{
    if (!HasAuthority() || Bands > 0) return;
    const auto Result = EBMRecovery::OnDeath(Money, AdventureLoot, AdventureBundles, Level(EEBMSkill::Capacity));
    Money = Result.Money; AdventureLoot = 0; AdventureBundles = 0; Bands = Result.Bands;
    for (const auto& Enemy:Aggro) if (IsValid(Enemy.Get())) Enemy->ReturnHome();
    Target = nullptr; Aggro.Empty(); PendingSpecial.Reset(); CancelGrapple(); bCharging = false; Charge = 0; AttackAnimUntil=0;
    Mode = TEXT("Move"); NextAction = 0; NextCombatAt = GetWorld()->GetTimeSeconds() + 1.0;
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->ClearAccumulatedForces();
    // Use the current prototype hospital frontage, not the building interior.
    const auto* Woodland = GetWorld()->GetAuthGameMode<AEBMWoodlandGameMode>();
    const bool bMoved = Woodland ? Woodland->TryRecover(this) : TeleportTo(FVector(1700,1000,110), GetActorRotation(), false, false);
    Notify(FString::Printf(TEXT("%s | fee GBP %d | lost GBP %d and %d unsecured bundles | XP retained"),
        bMoved ? TEXT("Hospital recovery") : TEXT("Recovered; hospital spawn blocked"), Result.Paid, Result.LostMoney, Result.LostBundles));
}
void AEBMCharacter::Tick(float D){Super::Tick(D);
UpdateElasticMotion(D);UpdateCharacterPresentation();
float Now=GetWorld()->GetTimeSeconds();Special=EBMCombat::Recharge(Special,D);
if (!HasAuthority()) return;
if (PendingSpecial.IsValid() && PendingSpecial.Get() != Target.Get()) PendingSpecial.Reset();
if (IsValid(Target) && Target->Kind == EEBMKind::Enemy)
{
    if (Now >= NextCombatAt && PendingSpecial.Get() == Target.Get())
    {
        PendingSpecial.Reset();
        Ping(true);
    }
    else Ping(false);
}
else if (IsValid(Target) && Now >= NextAction) { NextAction = Now + 1.f; Act(); }
for (int32 I = Aggro.Num() - 1; I >= 0; --I)
{
    auto* N = Aggro[I].Get();
    if (IsValid(N) && N->bHasHome && !N->WithinHome(GetActorLocation()))
    { N->ReturnHome(); if (Target.Get()==N) { Target=nullptr; PendingSpecial.Reset(); } Aggro.RemoveAt(I); continue; }
    if (!IsValid(N) || N->bDepleted || FVector::Dist(N->GetActorLocation(), GetActorLocation()) > 1900)
    { Aggro.RemoveAt(I); continue; }
    FVector Delta = GetActorLocation() - N->GetActorLocation();
    if (Delta.Size() > 250)
    {
        Delta.Z = 0;
        const double Step=FMath::Min(Delta.Size(), FMath::Max(0.0, static_cast<double>(D)*180.0));
        const FVector Move=Delta.GetSafeNormal()*Step;
        if (N->WithinHome(N->GetActorLocation()+Move)) N->AddActorWorldOffset(Move,true);
        continue;
    }
    FHitResult EnemyHit;
    FCollisionQueryParams EnemyParams;
    EnemyParams.AddIgnoredActor(N);
    if (GetWorld()->LineTraceSingleByChannel(EnemyHit, N->GetActorLocation(), GetActorLocation(), ECC_Visibility, EnemyParams) && EnemyHit.GetActor() != this) continue;
    if (Now >= N->NextAttack)
    {
        N->NextAttack = Now + 1.4f;
        Bands = FMath::Max(0, Bands - EBMCombat::EnemyDamage(N->Level));
        if (Bands == 0) { Recover(); break; }
    }
}}
void AEBMController::BeginPlay(){Super::BeginPlay();bShowMouseCursor=true;SetControlRotation(FRotator(-22,0,0));}
void AEBMController::SetMode(int32 Index){if(auto* P=Cast<AEBMCharacter>(GetPawn()))P->Mode=Modes[FMath::Clamp(Index,0,3)];}
void AEBMController::ApplyLook(float X,float Y){FRotator R=GetControlRotation();R.Yaw+=X*.18f;R.Pitch=FMath::Clamp(R.Pitch-Y*.18f,-80.f,-5.f);SetControlRotation(R);}
void AEBMController::ClickAt(float X,float Y){auto* P=Cast<AEBMCharacter>(GetPawn());if(!P)return;int32 W,H;GetViewportSize(W,H);if(Y>H-62){SetMode(FMath::Clamp(FMath::FloorToInt(X/FMath::Max(1.f,W/4.f)),0,3));return;}if(X<100&&Y>H-263&&Y<H-215){P->bRunning=!P->bRunning;return;}if(X>W-100&&Y>H-210){if(Y<H-155){P->Heal();return;}if(Y<H-105){P->Ping(true);return;}}FVector O,D;if(!DeprojectScreenPositionToWorld(X,Y,O,D))return;FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(P);GetWorld()->LineTraceSingleByChannel(Hit,O,O+D*15000,ECC_Visibility,Q);P->Select(Cast<AEBMNode>(Hit.GetActor()));}
void AEBMController::StartGrab(float X,float Y){auto* P=Cast<AEBMCharacter>(GetPawn());if(!P)return;FVector O,D;if(!DeprojectScreenPositionToWorld(X,Y,O,D))return;FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(P);if(GetWorld()->LineTraceSingleByChannel(Hit,O,O+D*22000,ECC_Visibility,Q))P->BeginGrapple(Hit.ImpactPoint,Hit.GetComponent());}
void AEBMController::PlayerTick(float Dt){Super::PlayerTick(Dt);auto* P=Cast<AEBMCharacter>(GetPawn());if(!P)return;float MX=0,MY=0;GetMousePosition(MX,MY);const bool Mouse=IsInputKeyDown(EKeys::LeftMouseButton),Right=IsInputKeyDown(EKeys::RightMouseButton),Space=IsInputKeyDown(EKeys::SpaceBar),Run=IsInputKeyDown(EKeys::LeftShift);if(Mouse&&!WasMouse)ClickAt(MX,MY);if(Right&&!WasRight)StartGrab(MX,MY);if(!Right&&WasRight)P->EndGrapple();if(Space&&!WasSpace)P->bCharging=true;if(!Space&&WasSpace)P->ReleaseJump();if(IsInputKeyDown(EKeys::MiddleMouseButton)){float X,Y;GetInputMouseDelta(X,Y);ApplyLook(X,Y);}if(IsInputKeyDown(EKeys::MouseScrollUp))P->Arm->TargetArmLength=FMath::Clamp(P->Arm->TargetArmLength-50,220.f,1800.f);if(IsInputKeyDown(EKeys::MouseScrollDown))P->Arm->TargetArmLength=FMath::Clamp(P->Arm->TargetArmLength+50,220.f,1800.f);if(IsInputKeyDown(EKeys::H)&&!WasHeal)P->Heal();if(IsInputKeyDown(EKeys::Q)&&!WasSpecial)P->Ping(true);WasHeal=IsInputKeyDown(EKeys::H);WasSpecial=IsInputKeyDown(EKeys::Q);WasMouse=Mouse;WasRight=Right;WasSpace=Space;const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};for(int32 I=0;I<4;++I){bool B=IsInputKeyDown(Keys[I]);if(B&&!WasMode[I])SetMode(I);WasMode[I]=B;}
float F=(IsInputKeyDown(EKeys::W)?1.f:0.f)-(IsInputKeyDown(EKeys::S)?1.f:0.f), R=(IsInputKeyDown(EKeys::D)?1.f:0.f)-(IsInputKeyDown(EKeys::A)?1.f:0.f);int32 W,H;GetViewportSize(W,H);TArray<FVector2D> LookTouches;for(int32 I=0;I<10;++I){float X,Y;bool Down;GetInputTouchState(static_cast<ETouchIndex::Type>(I),X,Y,Down);FVector2D V(X,Y);if(Down&&!TouchDown[I]){TouchStart[I]=TouchPrev[I]=V;TouchRole[I]=Y>H-62?4:(X>W-100&&Y>H-265&&Y<H-213)?5:(X<100&&Y>H-263&&Y<H-215)?4:(X<W*.43f&&Y>H*.62f)?1:(X>W-100&&Y>H-105)?3:(X>W-100&&Y>H-210)?4:2;if(TouchRole[I]==3)P->bCharging=true;if(TouchRole[I]==5)StartGrab(W*.5f,H*.5f);if(TouchRole[I]==4)ClickAt(X,Y);}
if(Down&&TouchRole[I]==1){R+=FMath::Clamp((V.X-TouchStart[I].X)/65.f,-1.f,1.f);F-=FMath::Clamp((V.Y-TouchStart[I].Y)/65.f,-1.f,1.f);}if(Down&&TouchRole[I]==2){LookTouches.Add(V);if(LookTouches.Num()==1&&FVector2D::Distance(V,TouchStart[I])>12)ApplyLook(V.X-TouchPrev[I].X,V.Y-TouchPrev[I].Y);}if(!Down&&TouchDown[I]){if(TouchRole[I]==2&&FVector2D::Distance(TouchPrev[I],TouchStart[I])<12)ClickAt(TouchPrev[I].X,TouchPrev[I].Y);if(TouchRole[I]==3)P->ReleaseJump();if(TouchRole[I]==5)P->EndGrapple();}if(Down)TouchPrev[I]=V;TouchDown[I]=Down;}
if(LookTouches.Num()==2){float Dist=FVector2D::Distance(LookTouches[0],LookTouches[1]);if(PinchDistance>0)P->Arm->TargetArmLength=FMath::Clamp(P->Arm->TargetArmLength+(PinchDistance-Dist)*2,220.f,1800.f);PinchDistance=Dist;}else PinchDistance=0;
P->GetCharacterMovement()->MaxWalkSpeed=(Run||P->bRunning)?720:420;if(FMath::Abs(F)+FMath::Abs(R)>.12f){P->Target=nullptr;const FRotator Yaw(0,GetControlRotation().Yaw,0);P->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X),FMath::Clamp(F,-1.f,1.f));P->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y),FMath::Clamp(R,-1.f,1.f));}}
void AEBMHUD::DrawHUD(){Super::DrawHUD();auto* P=Cast<AEBMCharacter>(GetOwningPawn());if(!P||!Canvas)return;float W=Canvas->ClipX,H=Canvas->ClipY;auto* Font=GEngine->GetSmallFont();DrawRect(FLinearColor(0,0,0,.72),10,10,FMath::Min(W-20,350.f),118);DrawText(FString::Printf(TEXT("Bands %d/%d | GBP %d (+%d loot)"),P->Bands,P->MaxBands(),P->Money,P->AdventureLoot),FLinearColor::White,18,16,Font,1.2);DrawText(FString::Printf(TEXT("Elasticity %d | Capacity %d | Special %d%%"),P->Level(EEBMSkill::Elasticity),P->Level(EEBMSkill::Capacity),FMath::RoundToInt(P->Special)),FLinearColor::Yellow,18,38,Font);DrawText(FString::Printf(TEXT("Logs %d | Timber %d | Stone %d | Scrap %d"),P->Inventory.FindRef(TEXT("Logs")),P->Inventory.FindRef(TEXT("Timber")),P->Inventory.FindRef(TEXT("Stone")),P->Inventory.FindRef(TEXT("Scrap metal"))),FLinearColor::White,18,60,Font);DrawText(P->Notice,FLinearColor::White,18,82,Font);DrawText(FString::Printf(TEXT("Bundles %d (+%d at risk) | Axes %d"),P->Inventory.FindRef(TEXT("Healing bundle")),P->AdventureBundles,P->Inventory.FindRef(TEXT("Basic axe"))),FLinearColor::White,18,104,Font);for(int I=0;I<4;++I){DrawRect(P->Mode==Modes[I]?FLinearColor(.55,.36,.05,.9):FLinearColor(.03,.05,.07,.85),I*W/4+2,H-60,W/4-4,56);DrawText(Modes[I],FLinearColor::White,I*W/4+8,H-40,Font,1.25);}DrawRect(FLinearColor(0,0,0,.4),20,H-210,100,100);DrawText(TEXT("MOVE"),FLinearColor::White,40,H-170,Font);DrawRect(FLinearColor(0,0,0,.7),20,H-263,80,48);DrawText(P->bRunning?TEXT("Walk"):TEXT("Run"),FLinearColor::White,30,H-248,Font);DrawRect(FLinearColor(0,0,0,.7),W-98,H-263,94,48);DrawText(TEXT("Grapple"),FLinearColor::White,W-90,H-248,Font);for(int I=0;I<3;++I){DrawRect(FLinearColor(0,0,0,.7),W-98,H-210+I*52,94,48);DrawText(I==0?TEXT("Heal"):I==1?TEXT("Special"):TEXT("Jump"),FLinearColor::White,W-90,H-195+I*52,Font,1.15);}for(TActorIterator<AEBMNode> It(GetWorld());It;++It){auto* N=*It;if(N->bDepleted)continue;if(N->Kind==EEBMKind::Scenery||FVector::Dist(N->GetActorLocation(),P->GetActorLocation())>2200)continue;FVector2D Screen;if(GetOwningPlayerController()->ProjectWorldLocationToScreen(N->GetActorLocation()+FVector(0,0,130),Screen)){DrawText(N->Label,FLinearColor::White,Screen.X,Screen.Y,Font);}}}
AEBMGameMode::AEBMGameMode(){DefaultPawnClass=AEBMCharacter::StaticClass();PlayerControllerClass=AEBMController::StaticClass();HUDClass=AEBMHUD::StaticClass();}
void AEBMGameMode::StartPlay(){Super::StartPlay();UWorld* W=GetWorld();if(!W)return;auto Green=FLinearColor(.19,.42,.16),Brown=FLinearColor(.32,.18,.07),Grey=FLinearColor(.35,.35,.37),Blue=FLinearColor(.12,.36,.65);SpawnNode(W,EEBMKind::Scenery,TEXT("Ground"),FVector(1200,0,-50),FVector(6400,5200,100),Green);SpawnNode(W,EEBMKind::Scenery,TEXT("Road"),FVector(1500,0,3),FVector(4800,390,6),Grey);SpawnNode(W,EEBMKind::Tent,TEXT("Woodland tent"),FVector(-700,-500,65),FVector(220,180,130),FLinearColor(.72,.44,.09));for(int I=0;I<9;++I)SpawnNode(W,EEBMKind::Tree,TEXT("Tree - gather logs"),FVector(-900+I%3*300,-1000-I/3*340,150),FVector(90,90,300),Brown);for(int I=0;I<4;++I){SpawnNode(W,EEBMKind::Rock,TEXT("Rock"),FVector(-600+I*200,650,60),FVector(110,100,120),Grey);SpawnNode(W,EEBMKind::Scrap,TEXT("Scrap"),FVector(700+I*220,-420,45),FVector(85,85,90),Blue);}SpawnNode(W,EEBMKind::Sawmill,TEXT("Sawmill - process logs"),FVector(1000,-780,120),FVector(360,280,240),Brown);SpawnNode(W,EEBMKind::Workbench,TEXT("Workbench - craft axe"),FVector(1450,-780,70),FVector(160,120,140),Brown);SpawnNode(W,EEBMKind::Shop,TEXT("Shop - sell loot"),FVector(1400,550,120),FVector(320,240,240),Blue);SpawnNode(W,EEBMKind::Hospital,TEXT("Hospital"),FVector(1700,1350,160),FVector(380,300,320),FLinearColor(.9,.9,.9));for(int I=0;I<3;++I)SpawnNode(W,EEBMKind::Scenery,TEXT("Terraced house"),FVector(2000+I*240,-800,230),FVector(220,270,460),FLinearColor(.53,.25,.15));SpawnNode(W,EEBMKind::Scenery,TEXT("Training tower"),FVector(2500,700,500),FVector(350,350,1000),Grey);SpawnNode(W,EEBMKind::Enemy,TEXT("Failed Experiment - Lv 1"),FVector(3100,-600,90),FVector(100,100,180),FLinearColor(.8,.06,.04),1);SpawnNode(W,EEBMKind::Enemy,TEXT("Lab Guardian - Lv 50"),FVector(3500,700,110),FVector(140,140,220),FLinearColor(.5,.05,.6),50);if(auto* PC=W->GetFirstPlayerController())if(APawn* Pawn=PC->GetPawn())Pawn->SetActorLocation(FVector(-550,-180,110));}
