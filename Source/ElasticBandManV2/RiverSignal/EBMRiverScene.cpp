#if __has_include("../Workshop/EBMWorkshop.h") && __has_include("../CombatKit/EBMCombatKit.h") && __has_include("../Journey/EBMJourney.h")
#include "EBMRiverWork.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

namespace EBMRiver
{
static constexpr const TCHAR* Pieces[]={
    TEXT("Plinth"),TEXT("Handwheel"),TEXT("Lock"),TEXT("Warning"),
    TEXT("Cover"),TEXT("Penny"),TEXT("Fin")
};

bool FScene::Create(AEBMCharacter& H,const FSite& Site)
{
    Close();
    constexpr auto Metal=TEXT("/Game/Generated/RiverSignal/R01/M_Meridian_Metal.M_Meridian_Metal");
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,Metal,nullptr,LOAD_NoWarn);
    if(!IsValid(Finish) || Finish->GetPathName()!=Metal) return false;
    UStaticMesh* Art[UE_ARRAY_COUNT(Pieces)]{};
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Pieces));++I)
    {
        const auto Path=FString::Printf(TEXT("/Game/Generated/RiverSignal/R01/SM_%s.SM_%s"),Pieces[I],Pieces[I]);
        Art[I]=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        if(!IsValid(Art[I]) || Art[I]->GetPathName()!=Path || Art[I]->GetMaterial(0)!=Finish) return false;
    }
    FActorSpawnParameters Spawn;
    Spawn.ObjectFlags|=RF_Transient;
    Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* A=H.GetWorld()->SpawnActor<AActor>(Site.At[1],FRotator::ZeroRotator,Spawn);
    if(!A) return false;
    Root=A;
    auto* Pivot=NewObject<USceneComponent>(A,NAME_None,RF_Transient);
    A->AddInstanceComponent(Pivot);
    A->SetRootComponent(Pivot);
    Pivot->SetMobility(EComponentMobility::Movable);
    Pivot->RegisterComponent();
    A->SetActorEnableCollision(false);
    A->SetActorLocation(Site.At[1]);
    const int32 MeshOf[]={0,0,1,1,2,2,3,4,5,6};
    static_assert(UE_ARRAY_COUNT(MeshOf)==PartCount);
    for(int32 I=0;I<PartCount;++I)
    {
        auto* Part=NewObject<UStaticMeshComponent>(A,NAME_None,RF_Transient);
        Parts[I]=Part;
        A->AddInstanceComponent(Part);
        Part->SetupAttachment(Pivot);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(I==Fish || I==Tail);
        Part->SetStaticMesh(Art[MeshOf[I]]);
        Part->SetVisibility(false);
        Part->RegisterComponent();
        if(!Part->IsRegistered() || Part->GetStaticMesh()!=Art[MeshOf[I]]){Close();return false;}
    }
    return Valid();
}

void FScene::Close()
{
    if(Root.IsValid()) Root->Destroy();
    Root.Reset();
    for(auto& P:Parts) P.Reset();
}

bool FScene::Valid() const
{
    if(!Root.IsValid() || Root->IsHidden() || Root->IsActorBeingDestroyed()) return false;
    for(auto& P:Parts)
        if(!P.IsValid() || !P->IsRegistered() || !IsValid(P->GetStaticMesh()))
            return false;
    return true;
}

void FScene::Paint(const FSite& Site,const UEBMJourney& Run,double Now,int32 Working,double Progress,double Alert)
{
    if(!Valid()) return;
    const auto Q=Site.Works.GetRotation();
    auto Draw=[&](int32 Index,bool Show,const FVector& Pos,const FQuat& Angle)
    {
        auto* P=Parts[Index].Get();
        if(Show) P->SetWorldLocationAndRotation(Pos,Angle);
        if(P->IsVisible()!=Show) P->SetVisibility(Show);
    };
    const double T=FMath::Clamp(Progress,0.,1.);
    const FVector Up(0,0,1);
    const bool Both=Run.Get(Page,Keys[0]) && Run.Get(Page,Keys[1]);
    for(int32 I=0;I<2;++I)
    {
        const bool Done=Run.Get(Page,Keys[I])!=0;
        const auto At=Site.At[I]+Up*2.3;
        const double Angle=Done?250.:(Working==I?250.*T:0.);
        Draw(BaseA+I,true,At,Q);
        Draw(TurnA+I,!Done,At,Q*FRotator(0,Angle,0).Quaternion());
        Draw(BankA+I,Done,At,Q);
    }
    const auto Over=Site.Surface.GetLocation()+Up*2.;
    // The existing red face stays in place throughout the warning. Only the
    // edge chevrons rise. No shrinking safety footprint, no strobing.
    Draw(Hot,!Both,Over+Up*(.7+FMath::Clamp(Alert,0.,1.)*39.),Q);
    Draw(Cool,Both,Over,Q);

    const bool Found=Run.Get(Page,Keys[2])!=0;
    const double Rise=Both?17.+(Working==2?35.*T:0.):0.;
    const auto Pos=Site.At[2]+Up*(15.+Rise+1.9*FMath::Sin(Now*1.3));
    const auto Body=Q*FRotator(-3.,18.+9.*FMath::Sin(Now*1.84),6.*FMath::Cos(Now*2.1)).Quaternion();
    Draw(Fish,!Found,Pos,Body);
    Draw(Tail,!Found,Pos+Body.RotateVector(FVector(-24,0,0)),
         Body*FRotator(0.,21.*FMath::Sin(Now*(Both?6.3:2.3)),0.).Quaternion());
}
}
#endif

