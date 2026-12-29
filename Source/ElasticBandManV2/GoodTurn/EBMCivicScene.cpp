#if __has_include("../Storybook/EBMStorybook.h") && __has_include("../Journey/EBMJourney.h")
#include "EBMCivic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace EBMCivic
{
void FPost::Clear()
{
    if(auto* A=Cabinet.Get()) A->Destroy();
    *this=FPost{};
}

bool FPost::Visible(AEBMCharacter& Hero) const
{
    const auto* A=Cabinet.Get();
    const auto* S=Support.Get();
    const auto* Base=Owner.Get();
    if(!A || !S || !Base || A->IsHidden() || !A->GetStaticMeshComponent()->IsVisible() ||
       !A->GetStaticMeshComponent()->GetStaticMesh() || A->GetWorld()!=Hero.GetWorld() ||
       Base->GetWorld()!=Hero.GetWorld() || !A->GetActorLocation().Equals(Foot,1.) ||
       S->GetMobility()!=EComponentMobility::Static || !S->IsRegistered() || !S->IsQueryCollisionEnabled() ||
       !S->IsVisible() || !IsValid(S->GetOwner()) || S->GetOwner()->IsHidden()) return false;
    FHitResult Floor;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMPostSupport),false,&Hero);
    Query.AddIgnoredActor(Base);
    if(auto* Seat=Hero.GetAttachParentActor()) Query.AddIgnoredActor(Seat);
    return Hero.GetWorld()->LineTraceSingleByChannel(Floor,Foot+FVector(0,0,21),Foot-FVector(0,0,15),
        ECC_WorldStatic,Query) && Floor.IsValidBlockingHit() && Floor.GetComponent()==S &&
        Floor.ImpactPoint.Equals(Foot-FVector(0,0,1.),3.);
}

bool FPost::Place(AEBMCharacter& Hero,AActor& Base,const FTransform& Frame,int32 Id)
{
    const bool City=Id>=Village;
    auto* W=Hero.GetWorld();
    const auto* Movement=Hero.GetCharacterMovement();
    if(!W || !Movement || Frame.ContainsNaN()) return false;
    const FVector Origin=Frame.GetLocation();
    FCollisionQueryParams Ground(SCENE_QUERY_STAT(EBMFindPost),false,&Hero);
    Ground.AddIgnoredActor(&Base);
    FCollisionQueryParams Space(SCENE_QUERY_STAT(EBMPostSpace),false);
    const auto Body=FCollisionShape::MakeBox(FVector(63.,63.,91.));
    const int32 Tries=City?12:24;
    for(int32 K=0;K<Tries;++K)
    {
        // The #104 centre is 46 m inwards from its road. Stay on the
        // forecourt margins outside both garage bays and crossing strips.
        const double Side=(K%2?1.:-1.)*(1910.+170.*((K/2)%2));
        const FVector Point=City?
            Frame.TransformPosition(FVector(-3140.+K/4*300.,Side,0.)):
            Origin+FRotator(0,Frame.Rotator().Yaw+(15.*K),0).Vector()*773.;
        FHitResult Floor;
        if(!W->LineTraceSingleByChannel(Floor,Point+FVector(0,0,169),Point-FVector(0,0,191),
            ECC_WorldStatic,Ground) || !Floor.IsValidBlockingHit()) continue;
        auto* Pad=Floor.GetComponent();
        auto* Surface=Floor.GetActor();
        if(!Pad || !Surface || Surface->IsHidden() || Pad->GetMobility()!=EComponentMobility::Static ||
           Pad->IsSimulatingPhysics() || !Pad->IsVisible() || !Movement->IsWalkable(Floor) ||
           Pad->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block || Floor.ImpactNormal.Z<.995 ||
           FMath::Abs(Floor.ImpactPoint.Z-Origin.Z)>(City?19.:143.)) continue;
        if(City && (!Surface->ActorHasTag(TEXT("EBM_MERIDIAN_2526")) ||
           !Surface->ActorHasTag(TEXT("EBM_MERIDIAN_ROAD")) ||
           Pad->GetCollisionResponseToChannel(ECC_Vehicle)!=ECR_Block)) continue;

        const FVector Axis=City?Frame.GetUnitAxis(EAxis::Y)*(Side>0?-1.:1.):
            (Origin-Point).GetSafeNormal2D();
        const FVector Root=Floor.ImpactPoint+FVector(0,0,1);
        const FVector Entry=Root+Axis*128.;
        if(FVector::Dist2D(Hero.GetActorLocation(),Root)<210. ||
           W->OverlapBlockingTestByChannel(Root+FVector(0,0,103),FQuat::Identity,ECC_Pawn,Body,Space) ||
           W->OverlapBlockingTestByChannel(Entry+FVector(0,0,100),FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeCapsule(46.f,92.f),Space) ||
           W->LineTraceTestByChannel((City?Entry:Origin)+FVector(0,0,68),Root+FVector(0,0,88),ECC_Visibility,Ground)) continue;
        bool Clear=true;
        for(const auto& P:{Root+FVector(51,0,0),Root-FVector(51,0,0),Root+FVector(0,51,0),
                           Root-FVector(0,51,0),Entry})
        {
            FHitResult Hit;
            if(!W->LineTraceSingleByChannel(Hit,P+FVector(0,0,25),P-FVector(0,0,27),ECC_WorldStatic,Ground) ||
               !Hit.IsValidBlockingHit() || Hit.GetComponent()!=Pad || !Movement->IsWalkable(Hit) ||
               FMath::Abs(Hit.ImpactPoint.Z-Floor.ImpactPoint.Z)>7.) {Clear=false;break;}
        }
        if(!Clear) continue;
        FActorSpawnParameters Params;
        Params.ObjectFlags|=RF_Transient;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* A=W->SpawnActor<AStaticMeshActor>(Root,Axis.Rotation(),Params);
        if(!A) continue;
        auto* Part=A->GetStaticMeshComponent();
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        A->SetActorEnableCollision(false);
        A->Tags.AddUnique(TEXT("EBM_CYCLE_HELP"));
        Owner=&Base;
        Cabinet=A;
        Anchor=Frame;
        Foot=Root;
        Support=Pad;
        Look=INDEX_NONE;
        return true;
    }
    return false;
}

bool FPost::Load(AEBMCharacter& Hero,UStaticMesh& Mesh,int32 Visual)
{
    auto* A=Cabinet.Get();
    if(!A) return false;
    auto* P=A->GetStaticMeshComponent();
    if(!P || !P->IsRegistered() || (P->GetStaticMesh()!=&Mesh && !P->SetStaticMesh(&Mesh)) ||
       P->GetStaticMesh()!=&Mesh) return false;
    Look=Visual;
    return Visible(Hero);
}

bool FScene::Admitted() const
{
    const auto* A=Host.Get();
    return A && Admit && Admit(*A) && A->IsActorTickEnabled() && Centres.Num()==Town &&
           A->GetActorTransform().Equals(Original,.01);
}
void FScene::Withdraw()
{
    for(int32 I=Village;I<Total;++I) Posts[I].Clear();
    Host.Reset();
    Admit=nullptr;
    Centres.Reset();
}
void FScene::Forget()
{
    for(auto& Post:Posts) Post.Clear();
    Session.Invalidate();
}

bool FScene::Current(AEBMCharacter& Hero,int32 Id) const
{
    if(!Valid(Id)) return false;
    const auto& P=Posts[Id];
    const auto* Run=UEBMJourney::Find(Hero);
    if(!Run || Run->Ticket().Session!=Session || P.Look!=FReport(*Run).Model(Id) || !P.Visible(Hero)) return false;
    if(Id>=Village) return Admitted() && P.Owner==Host && Centres[Id-Village].Equals(P.Anchor,.01);
    const auto* Node=EBMBook::Bound(Hero,Local[Id]);
    return Node && P.Owner.Get()==Node && Node->GetActorTransform().Equals(P.Anchor,.01);
}

int32 FScene::Beside(AEBMCharacter& Hero) const
{
    int32 Found=INDEX_NONE;
    for(int32 I=0;I<Total;++I)
    {
        const auto& P=Posts[I];
        if(!P.Cabinet.IsValid() || FVector::Dist2D(Hero.GetActorLocation(),P.Foot)>225. ||
           !Current(Hero,I) || !EBMBook::Beside(Hero,*P.Cabinet.Get(),225.)) continue;
        if(Found!=INDEX_NONE) return INDEX_NONE;
        Found=I;
    }
    return Found;
}

void FScene::Refresh(AEBMCharacter& Hero,const UEBMJourney& Book,double Now,const TArray<TObjectPtr<UStaticMesh>>& Library)
{
    if(Session!=Book.Ticket().Session) Forget();
    Session=Book.Ticket().Session;
    const FReport Report(Book);
    const bool City=Admitted();
    for(int32 I=0;I<Total;++I)
    {
        auto& P=Posts[I];
        if(I>=Village && !City)
        {
            if(P.Cabinet.IsValid() || P.Owner.IsValid()) P.Clear();
            continue;
        }
        if(P.Cabinet.IsValid() && (!P.Owner.IsValid() || (I<Village &&
           !P.Owner->GetActorTransform().Equals(P.Anchor,.01)) ||
           FVector::Dist2D(Hero.GetActorLocation(),P.Foot)>22000.)) P.Clear();
        const int32 Visual=Report.Model(I);
        if(!P.Cabinet.IsValid())
        {
            if(Now<P.Next) continue;
            P.Next=Now+1.5;
            AActor* Base=I<Village?static_cast<AActor*>(EBMBook::Bound(Hero,Local[I])):Host.Get();
            if(!Base) continue;
            const auto Frame=I<Village?Base->GetActorTransform():Centres[I-Village];
            if(FVector::Dist2D(Hero.GetActorLocation(),Frame.GetLocation())>15500. ||
               !P.Place(Hero,*Base,Frame,I)) continue;
        }
        if(!Library.IsValidIndex(Visual) || !IsValid(Library[Visual].Get()) ||
           !P.Load(Hero,*Library[Visual].Get(),Visual))
        {
            P.Clear();
            P.Next=Now+1.5;
            continue;
        }
        const double D=FVector::Dist2D(Hero.GetActorLocation(),P.Foot);
        if(D>450.) P.Noticed=false;
        if(!P.Noticed && D<225. && Current(Hero,I) && EBMBook::Beside(Hero,*P.Cabinet.Get(),225.))
        {
            Hero.Notify(Report.Chipped(I)?TEXT("Cycle posts   /   Fix this lamp for free"):
                TEXT("Adventure book   /   Cycle posts"));
            P.Noticed=true;
        }
    }
}
}
#endif

