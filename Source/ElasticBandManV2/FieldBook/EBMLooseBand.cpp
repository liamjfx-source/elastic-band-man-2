#include "EBMLooseBand.h"
#include "../EBMWorld.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#if __has_include("../Journey/EBMJourney.h")
#include "../Journey/EBMJourney.h"
#endif

AEBMLooseBand::AEBMLooseBand()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickInterval=.04f;
    Loop=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("LooseBand"));
    SetRootComponent(Loop);
    Loop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Loop->SetGenerateOverlapEvents(false);
    Loop->SetCanEverAffectNavigation(false);
    Loop->SetCastShadow(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Rod(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Base(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(Rod.Succeeded()) Loop->SetStaticMesh(Rod.Object);
    if(Base.Succeeded()) Loop->SetMaterial(0,Base.Object);
}

void AEBMLooseBand::Drop(AEBMCharacter& H,AEBMNode& N,const FGuid& Session)
{
    auto* W=H.GetWorld();
    if(!W || !Session.IsValid() || !H.HasAuthority() || W->GetNetMode()!=NM_Standalone) return;
    const FVector P=N.GetActorLocation();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMFieldFloor),false,&N);
    Q.AddIgnoredActor(&H);
    FHitResult Ground;
    if(!W->LineTraceSingleByChannel(Ground,P+FVector(0,0,20),P-FVector(0,0,250),ECC_WorldStatic,Q) ||
       Ground.bStartPenetrating || Ground.ImpactNormal.Z<.72) return;
    const FVector RestPoint=Ground.ImpactPoint+FVector(0,0,57);
    if(W->OverlapBlockingTestByChannel(RestPoint,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(30.f),Q)) return;
    FActorSpawnParameters Params;
    Params.Owner=&H;
    Params.ObjectFlags|=RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* B=W->SpawnActor<AEBMLooseBand>(RestPoint,FRotator::ZeroRotator,Params);
    if(!B) return;
    if(!B->Loop->GetStaticMesh()){B->Destroy();return;}
    auto* Mat=B->Loop->CreateDynamicMaterialInstance(0);
    if(!Mat){B->Destroy();return;}
    Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.08f,1.f,.47f));
    constexpr int32 Segments=18;
    auto Point=[](int32 I)
    {
        const double Angle=2.*UE_DOUBLE_PI*I/Segments;
        return FVector(18.*FMath::Cos(Angle),0,18.*FMath::Sin(Angle));
    };
    for(int32 I=0;I<Segments;++I)
    {
        const FVector A=Point(I),End=Point(I+1);
        B->Loop->AddInstance(FTransform(FRotationMatrix::MakeFromZ(End-A).ToQuat(),(End+A)*.5,
                            FVector(.045,.045,((End-A).Size()+1.)*.01)));
    }
    B->Origin=Session;
    B->Rest=RestPoint;
    B->SetLifeSpan(12.f);
}

void AEBMLooseBand::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
#if defined(EBM_JOURNEY_RECEIPTS_V1)
    auto* H=Cast<AEBMCharacter>(GetOwner());
    auto* Run=IsValid(H)?UEBMJourney::Find(*H):nullptr;
    if(bSpent || !Run || !Run->Writable() || Run->Ticket().Session!=Origin || H->Bands<=0)
    {
        Destroy();
        return;
    }
    Age+=DeltaSeconds;
    const FVector Here=Rest+FVector(0,0,5.*FMath::Sin(Age*4.5));
    SetActorLocationAndRotation(Here,FRotator(0,Age*110.,0));
    if(H->Bands>=H->MaxBands() || H->GetAttachParentActor() || !H->GetActorEnableCollision() ||
       H->IsHidden() || FVector::DistSquared(H->GetActorLocation(),Here)>145.*145.) return;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMFieldCollect),false,H);
    Q.AddIgnoredActor(this);
    if(GetWorld()->LineTraceTestByChannel(H->GetActorLocation(),Here,ECC_Visibility,Q) ||
       GetWorld()->LineTraceTestByChannel(H->GetActorLocation(),Here,ECC_Pawn,Q)) return;
    const int32 Amount=FMath::Min(8,H->MaxBands()-H->Bands);
    EBMJourney::FChange T(*H);
    if(T.Mend(Amount) && T.Emit(TEXT("Absorb"),TEXT("band"),Amount) && T.Commit())
    {
        bSpent=true;
        H->Notify(FString::Printf(TEXT("Loose band   +%d health"),Amount));
        Destroy();
    }
#else
    Destroy();
#endif
}

