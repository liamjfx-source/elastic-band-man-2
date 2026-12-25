#include "EBMInlineSkates.h"
#include "Components/StaticMeshComponent.h"
#if __has_include("../Journey/EBMJourney.h") && __has_include("../HandAndRoll/Body.inl")
#define EBM_SKATE_CONNECTED 1
#include "EBMSkateStep.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool UEBMInlineSkates::Ready() const
{
    if(!IsRegistered() || !Run || Models.Num()!=int32(UE_ARRAY_COUNT(EBMSkate::Art)) ||
       Parts.Num()!=2*EBMSkate::PerFoot) return false;
    for(const auto& Model:Models) if(!IsValid(Model.Get())) return false;
    for(const auto& P:Parts)
        if(!IsValid(P.Get()) || !P->IsRegistered()) return false;
    return true;
}

bool UEBMInlineSkates::Glide(ACharacter* Actor,const FVector& Acceleration,float& Speed,float& Friction,float& Brake)
{
    if(!IsInGameThread() || Speed<250.f || Speed>800.f || !FMath::IsFinite(Speed) ||
       Acceleration.ContainsNaN()) return false;
    auto* H=Cast<AEBMCharacter>(Actor);
    if(!H) return false;
    auto* C=H->FindComponentByClass<UEBMInlineSkates>();
    if(!C || !C->Ready() || !C->Run->bLinked) return false;
    const auto* Game=UEBMJourney::Find(*H);
    if(!Game || Game->Ticket().Session!=C->Run->Session || !EBMSkate::FRun::Free(*H,Game)) return false;
    const double Since=H->GetWorld()->GetTimeSeconds()-C->Run->ReadyAt;
    if(Since<0. || Since>.14 || C->Run->Body.Get()!=H->GetMesh() ||
       C->Run->Skin.Get()!=H->GetMesh()->GetSkeletalMeshAsset()) return false;
    const FVector V=H->GetVelocity().GetSafeNormal2D();
    const FVector Push=Acceleration.GetSafeNormal2D();
    const double Down=FVector::DotProduct(H->GetCharacterMovement()->CurrentFloor.HitResult.ImpactNormal,Push);
    const bool BrakeNow=FVector::DotProduct(V,Push)<-.35;
    // Existing controller selects walk/run. Resist climbs and keep a
    // short glide after release. Reverse input keeps full stopping force.
    Speed=FMath::Min(1140.f,Speed*float(FMath::Clamp(1.47+Down*.66,1.19,1.65)));
    if(!BrakeNow)
    {
        Friction=Push.IsNearlyZero()?1.1f:3.2f;
        Brake=Push.IsNearlyZero()?830.f:1330.f;
    }
    C->Run->Driven=GFrameCounter;
    return true;
}

void UEBMInlineSkates::Capture(USkeletalMeshComponent* Body,bool Free,EBMCoilReach::FFrame& Out)
{
    if(!IsInGameThread() || !Free || !IsValid(Body)) return;
    auto* H=Cast<AEBMCharacter>(Body->GetOwner());
    if(!H || H->GetMesh()!=Body) return;
    auto* C=H->FindComponentByClass<UEBMInlineSkates>();
    if(!C || !C->Ready()) return;
    const auto* Game=UEBMJourney::Find(*H);
    if(!Game || !EBMSkate::FRun::Free(*H,Game) || !C->Run->Bind(*H,*Game)) return;
    if(!C->Run->Step(*H,Out)) C->Fold();
}
#endif

UEBMInlineSkates::UEBMInlineSkates()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

bool UEBMInlineSkates::Available(AEBMCharacter& Hero)
{
#if defined(EBM_SKATE_CONNECTED)
    auto* C=Hero.FindComponentByClass<UEBMInlineSkates>();
    auto* Mesh=Hero.GetMesh();
    if(!C || !C->Ready() || !Mesh || !UEBMCoilAnim::Find(Hero)) return false;
    const auto* Skin=Mesh->GetSkeletalMeshAsset();
    if(!Skin) return false;
    EBMCoilReach::FRig Sample;
    return Sample.Bind(Mesh->GetSkeletalMeshAsset());
#else
    return false;
#endif
}

void UEBMInlineSkates::Install(AEBMCharacter& Hero)
{
#if defined(EBM_SKATE_CONNECTED)
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMInlineSkates")) ||
       FParse::Param(FCommandLine::Get(),TEXT("EBMNoStretchPose")) ||
       !EBMJourney::Enabled() || !AEBMController::UnifiedStretchEnabled() ||
       Hero.GetNetMode()!=NM_Standalone || !Hero.HasAuthority() || !Hero.GetMesh() ||
       Hero.FindComponentByClass<UEBMInlineSkates>() ||
       !Cast<UEBMPingMovement>(Hero.GetCharacterMovement())) return;
    TArray<TObjectPtr<UStaticMesh>> Loaded;
    for(const auto* Label:EBMSkate::Art)
    {
        const FString Name=FString::Printf(TEXT("/Game/Generated/InlineSkates/I01/SM_%s.SM_%s"),Label,Label);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Name,nullptr,LOAD_NoWarn);
        if(!Mesh || Mesh->GetPathName()!=Name)
        {
            UE_LOG(LogTemp,Warning,TEXT("Wheel Club closed. Missing I01 mesh %s"),Label);
            return;
        }
        Loaded.Add(Mesh);
    }
    auto* C=NewObject<UEBMInlineSkates>(&Hero,NAME_None,RF_Transient);
    C->Models=MoveTemp(Loaded);
    C->Run=MakeShared<EBMSkate::FRun>();
    Hero.AddInstanceComponent(C);
    C->RegisterComponent();
    C->AddTickPrerequisiteComponent(Hero.GetMesh());
    C->AddTickPrerequisiteComponent(Hero.GetCharacterMovement());
    for(int32 I=0;I<2*EBMSkate::PerFoot;++I)
    {
        auto* Part=NewObject<UStaticMeshComponent>(&Hero,NAME_None,RF_Transient);
        Hero.AddInstanceComponent(Part);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetVisibility(false);
        Part->SetupAttachment(Hero.GetRootComponent());
        const int32 K=I%EBMSkate::PerFoot;
        Part->SetStaticMesh(C->Models[K==0?0:K==1?3:K<6?1:2]);
        Part->RegisterComponent();
        C->Parts.Add(Part);
        if(!Part->IsRegistered() || !Part->GetStaticMesh())
        {
            for(auto& Bit:C->Parts) if(IsValid(Bit.Get())) Bit->DestroyComponent();
            C->Parts.Reset();
            C->DestroyComponent();
            return;
        }
    }
#endif
}

void UEBMInlineSkates::Fold()
{
#if defined(EBM_SKATE_CONNECTED)
    if(Run) Run->Cool();
#endif
    for(auto& Part:Parts)
        if(IsValid(Part.Get()) && Part->IsVisible()) Part->SetVisibility(false);
}

void UEBMInlineSkates::TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Group,Tick);
#if defined(EBM_SKATE_CONNECTED)
    // Retain the original post-bone owner. Do not consume distance from
    // requested velocity, a stopped pose, travel or a previous adventure.
    if(!Run || (Run->Prepared==MAX_uint64 && !Run->bLinked)) return;
    auto* H=Cast<AEBMCharacter>(GetOwner());
    auto* Game=H?UEBMJourney::Find(*H):nullptr;
    if(!Game || Run->Session!=Game->Ticket().Session || Run->Prepared!=GFrameCounter ||
       Run->Body.Get()!=H->GetMesh() || !Ready() || !EBMSkate::FRun::Free(*H,Game))
    {Fold();return;}
    const FVector Pos=H->GetActorLocation();
    const FVector Delta=Pos-Run->Previous;
    const double Distance=Delta.Size2D();
    const bool Driven=Run->bLinked && Run->Driven==GFrameCounter && Dt>0.f && Dt<=.14f &&
        Distance>.04 && Distance<=Dt*1280.+2. && FMath::Abs(Delta.Z)<Distance*.5+3. &&
        H->GetVelocity().Size2D()>21. && FVector::DotProduct(Delta,Run->Front)>Distance*.60;
    const int32 Paint=EBMSkate::Colour(*Game);
    const int32 Metres=int32(Game->Get(EBMSkate::Club,TEXT("metres")));
    const int32 Stars=EBMSkate::Badges(Metres);
    FTransform Ankles[2];
    for(int32 S=0;S<2;++S)
    {
        auto& Boot=Run->Boot[S];
        auto* ColourPart=Parts[S*EBMSkate::PerFoot+1].Get();
        if(ColourPart->GetStaticMesh()!=Models[3+Paint].Get())
            ColourPart->SetStaticMesh(Models[3+Paint]);
        const auto Joint=H->GetMesh()->GetSocketTransform(S?TEXT("foot_r"):TEXT("foot_l"),RTS_World);
        const FQuat Axis=(Joint.GetRotation()*Boot.Neutral).GetNormalized();
        if(ColourPart->GetStaticMesh()!=Models[3+Paint].Get() || Joint.ContainsNaN() ||
           !Joint.GetLocation().Equals(Boot.Ankle,3.2) || Axis.AngularDistance(Boot.Axis)>.145)
        {Fold();return;}
        Ankles[S]=FTransform(Axis,Joint.GetLocation());
        if(Driven && Boot.Lift<1.85)
        {
            const double Travel=FVector::DotProduct(Delta,Axis.GetAxisX());
            Boot.Angle=FMath::Fmod(Boot.Angle+Travel/EBMSkate::Radius,2.*UE_DOUBLE_PI);
        }
    }
    for(int32 S=0;S<2;++S)
    {
        const FTransform& Joint=Ankles[S];
        const auto& Boot=Run->Boot[S];
        for(int32 I=0;I<EBMSkate::PerFoot;++I)
        {
            auto* Part=Parts[S*EBMSkate::PerFoot+I].Get();
            const bool Visible=I<6+Stars;
            if(Visible)
            {
                FVector Local=FVector::ZeroVector;
                FQuat Q=FQuat::Identity;
                if(I>=2 && I<6)
                {
                    Local=FVector(EBMSkate::HubX[I-2],0.,EBMSkate::Radius-EBMSkate::Seat);
                    Q=FQuat(FVector::RightVector,Boot.Angle);
                }
                else if(I>=6)
                    Local=FVector(2.8-(I-6)*3.6,(S?1.:-1.)*8.3,5.8);
                Part->SetWorldTransform(FTransform(Joint.GetRotation()*Q,Joint.TransformPosition(Local)));
            }
            if(Part->IsVisible()!=Visible) Part->SetVisibility(Visible);
        }
    }
    Run->Previous=Pos;
    Run->ReadyAt=H->GetWorld()->GetTimeSeconds();
    Run->bLinked=true;
    if(Driven && Metres<EBMSkate::Finish)
    {
        Run->Partial+=Distance;
        if(Run->Partial>=EBMSkate::Block*100.)
        {
            if(EBMSkate::Record(*H,*Game)) Run->Partial-=EBMSkate::Block*100.;
            else Run->Partial=0.;
        }
    }
#endif
}

void UEBMInlineSkates::EndPlay(const EEndPlayReason::Type Reason)
{
    Fold();
    if(Reason!=EEndPlayReason::Destroyed && Reason!=EEndPlayReason::Quit)
        for(auto& Part:Parts) if(IsValid(Part.Get())) Part->DestroyComponent();
    Parts.Reset();
    Models.Reset();
    Run.Reset();
    Super::EndPlay(Reason);
}
#if defined(EBM_SKATE_CONNECTED)
#undef EBM_SKATE_CONNECTED
#endif
