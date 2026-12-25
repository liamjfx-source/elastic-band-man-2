#include "EBMKitePost.h"
#include "../EBMWorld.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#if __has_include("../Meridian/EBMMeridianCity.h") && __has_include("../Workshop/EBMWorkshop.h") && __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h")
#define EBM_KITE_STREET 1
#include "EBMKiteAddresses.h"
#include "../Meridian/EBMMeridianCity.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/StrongObjectPtr.h"

namespace EBMPost
{
static bool Released(AEBMMeridianCity* City)
{
    return IsValid(City) && City->bSiteReleased && City->IsActorTickEnabled() &&
        City->GetNetMode()==NM_Standalone && !City->IsHidden() &&
        City->ActorHasTag(TEXT("EBM_MERIDIAN_2526")) &&
        City->GetActorScale3D().Equals(FVector::OneVector,.0001) &&
        FMath::Abs(City->GetActorRotation().Roll)<.01 && FMath::Abs(City->GetActorRotation().Pitch)<.01;
}

static bool Frames(AEBMMeridianCity* City,int32 I,FTransform& Door,FTransform& Desk)
{
    if(!Released(City) || I<0 || I>=Count) return false;
    const auto& B=Sites[I];
    const FTransform Room=FTransform(FRotator(0,B.Yaw,0),FVector(100.*B.X,100.*B.Y,0.))*City->GetActorTransform();
    Door=FTransform(FVector(-50.*B.Depth,0.,5.))*Room;
    Desk=FTransform(FVector(21.5*B.Depth,-18.*B.Width,108.55))*Room;
    return true;
}

// Both samples must hit the same original #108 structural cell. Any
// obstructing actor, unstreamed floor, sealed frontage or moved desk closes it.
static UStaticMeshComponent* Surface(AEBMCharacter& H,int32 I,FVector At,double Above,double Below)
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMPostSurface),true,&H);
    FHitResult R;
    if(!H.GetWorld()->LineTraceSingleByChannel(R,At+FVector(0,0,Above),At-FVector(0,0,Below),
       ECC_Visibility,Q) || !R.IsValidBlockingHit() || R.ImpactNormal.Z<.96 ||
       FMath::Abs(R.ImpactPoint.Z-At.Z)>3.) return nullptr;
    auto* Part=Cast<UStaticMeshComponent>(R.GetComponent());
    auto* A=R.GetActor();
    if(!IsValid(Part) || !Part->IsVisible() || !Part->IsRegistered() || !Part->GetStaticMesh() ||
       Part->GetMobility()!=EComponentMobility::Static || !IsValid(A) || A->IsHidden() ||
       !A->ActorHasTag(TEXT("EBM_MERIDIAN_FUTURE")) || !A->ActorHasTag(TEXT("EBM_FUTURE_STRUCTURE")) ||
       Part->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block) return nullptr;
    const FString Expected=FString::Printf(TEXT("SM_Tower_%s_Structure"),Sites[I].Building);
    return Part->GetStaticMesh()->GetName()==Expected?Part:nullptr;
}

static bool Built(AEBMCharacter& H,int32 I,const FTransform& Door,const FTransform& Desk)
{
    auto* Support=Surface(H,I,Desk.GetLocation(),103.,25.);
    if(!Support || Surface(H,I,Desk.TransformPosition(FVector(-144.,0.,-103.55)),98.,24.)!=Support) return false;
    const FVector Outside=Door.TransformPosition(FVector(-65.,0.,123.));
    const FVector Inside=Door.TransformPosition(FVector(113.,0.,123.));
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMPostEntry),true,&H);
    return !H.GetWorld()->LineTraceTestByChannel(Outside,Inside,ECC_Visibility,Q);
}

enum EArt : int32 { Bird,Left,Right,Letterbox,Kite,ArtCount };
struct FDisplay
{
    TWeakObjectPtr<AActor> Frame;
    TWeakObjectPtr<UStaticMeshComponent> Parts[ArtCount];
    TWeakObjectPtr<UTextRenderComponent> Banner;
    double CheckAt=0.;
    bool bBuilt=false;
    bool bDay=false;

    bool Complete() const
    {
        if(!Frame.IsValid() || !Banner.IsValid() || Frame->IsHidden()) return false;
        for(const auto& Part:Parts) if(!Part.IsValid() || !Part->IsRegistered()) return false;
        return true;
    }

    void Close()
    {
        if(auto* Actor=Frame.Get()) Actor->Destroy();
        *this=FDisplay{};
    }
};

struct FStreet
{
    TWeakObjectPtr<AEBMMeridianCity> City;
    TStrongObjectPtr<UStaticMesh> Assets[ArtCount+1];
    TWeakObjectPtr<UStaticMeshComponent> Parcel;
    TWeakObjectPtr<USkeletalMesh> Fitted;
    FDisplay Display[Count];
    double Seek=0.;
    bool bLoaded=false,bMissing=false;
    int32 Previous=0;
    double Celebration=0.;

    bool Load()
    {
        if(bLoaded || bMissing) return bLoaded;
        constexpr const TCHAR* Names[]={TEXT("Bird"),TEXT("Left"),TEXT("Right"),TEXT("Box"),TEXT("Starling"),TEXT("Satchel")};
        for(int32 I=0;I<=ArtCount;++I)
        {
            const FString Path=FString::Printf(TEXT("/Game/Generated/KitePost/K01/SM_%s.SM_%s"),Names[I],Names[I]);
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
            if(!IsValid(Mesh) || Mesh->GetPathName()!=Path)
            {
                UE_LOG(LogTemp,Warning,TEXT("Kite Post needs its K01 models. Missing %s."),Names[I]);
                bMissing=true;
                return false;
            }
            Assets[I].Reset(Mesh);
        }
        bLoaded=true;
        return true;
    }

    void Close()
    {
        for(auto& D:Display) D.Close();
        if(Parcel.IsValid()) Parcel->DestroyComponent();
        Parcel.Reset();
        Fitted.Reset();
        City.Reset();
    }

    bool Block(AEBMCharacter& H,double Now)
    {
        if(Released(City.Get()) && City->GetWorld()==H.GetWorld()) return true;
        if(City.IsStale() || City.IsValid()) Close();
        if(Now<Seek) return false;
        Seek=Now+2.;
        AEBMMeridianCity* Found=nullptr;
        for(TActorIterator<AEBMMeridianCity> It(H.GetWorld());It;++It)
        {
            if(!Released(*It)) continue;
            if(Found) return false;
            Found=*It;
        }
        City=Found;
        return Found!=nullptr;
    }

    bool Build(AEBMCharacter& H,int32 I,const FTransform& Door,const FTransform& Desk)
    {
        auto& D=Display[I];
        if(!Load()) return false;
        FActorSpawnParameters P;
        P.Owner=City.Get();
        P.ObjectFlags|=RF_Transient;
        P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Frame=H.GetWorld()->SpawnActor<AActor>(Desk.GetLocation(),Desk.Rotator(),P);
        if(!Frame) return false;
        D.Frame=Frame;
        Frame->SetActorEnableCollision(false);
        Frame->Tags.AddUnique(TEXT("EBM_NO_GRIP"));
        auto* Root=NewObject<USceneComponent>(Frame,NAME_None,RF_Transient);
        Frame->AddInstanceComponent(Root);
        Frame->SetRootComponent(Root);
        Root->SetMobility(EComponentMobility::Movable);
        Root->RegisterComponent();
        Root->SetWorldTransform(Desk);
        for(int32 J=0;J<ArtCount;++J)
        {
            auto* M=NewObject<UStaticMeshComponent>(Frame,NAME_None,RF_Transient);
            D.Parts[J]=M;
            Frame->AddInstanceComponent(M);
            M->SetupAttachment((J==Left || J==Right)?static_cast<USceneComponent*>(D.Parts[Bird].Get()):Root);
            M->SetMobility(EComponentMobility::Movable);
            M->SetStaticMesh(Assets[J].Get());
            M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetGenerateOverlapEvents(false);
            M->SetCanEverAffectNavigation(false);
            M->SetCastShadow(J==Letterbox);
            M->RegisterComponent();
        }
        D.Parts[Letterbox]->SetRelativeLocation(FVector(0.,-54.,.45));
        D.Parts[Left]->SetRelativeLocation(FVector(0.,-10.8,2.1));
        D.Parts[Right]->SetRelativeLocation(FVector(0.,10.8,2.1));
        auto* Label=NewObject<UTextRenderComponent>(Frame,NAME_None,RF_Transient);
        Frame->AddInstanceComponent(Label);
        D.Banner=Label;
        Label->SetupAttachment(Root);
        Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Label->SetCastShadow(false);
        Label->SetHorizontalAlignment(EHTA_Center);
        Label->SetVerticalAlignment(EVRTA_TextCenter);
        Label->SetWorldSize(27.f);
        Label->RegisterComponent();
        Label->SetWorldTransform(FTransform(FRotator(0.,Door.Rotator().Yaw+180.,0.),
            Door.TransformPosition(FVector(-47.,0.,265.))));
        if(!D.Complete()){D.Close();return false;}
        D.bBuilt=true;
        D.bDay=!Open(Sites[I],EBMLocalTime::Read(H.GetWorld()));
        return true;
    }

    void Carry(AEBMCharacter& H,bool bRequested)
    {
        auto* Body=H.GetMesh();
        auto* Skin=Body?Body->GetSkeletalMeshAsset():nullptr;
        if(Parcel.IsValid() && (Fitted.Get()!=Skin || Parcel->GetAttachParent()!=Body))
        {
            Parcel->DestroyComponent();
            Parcel.Reset();
            Fitted.Reset();
        }
        // Both legacy inventory keys can mean an actively carried pair of
        // skis. Give the gear and all alternate body owners priority.
        const FName Joint(TEXT("spine_02"));
        const bool Show=bRequested && Skin && Body->IsVisible() && H.GetCapsuleComponent() &&
            H.GetActorEnableCollision() && !H.bCharging && !H.bGrappling && !H.GetAttachParentActor() &&
            !H.Inventory.FindRef(TEXT("Rental ski kit")) && !H.Inventory.FindRef(TEXT("Owned ski kit")) &&
            H.GetCharacterMovement() && H.GetCharacterMovement()->IsMovingOnGround();
        if(Parcel.IsValid())
        {
            if(Parcel->IsVisible()!=Show) Parcel->SetVisibility(Show);
            return;
        }
        if(!Show || !Load()) return;
        const auto& Ref=Skin->GetRefSkeleton();
        const int32 Index=Ref.FindBoneIndex(Joint);
        if(Index==INDEX_NONE || Ref.GetNum()!=47) return;
        FTransform Rest=Ref.GetRefBonePose()[Index];
        for(int32 P=Ref.GetParentIndex(Index);P!=INDEX_NONE;P=Ref.GetParentIndex(P))
            Rest*=Ref.GetRefBonePose()[P];
        Rest*=Body->GetRelativeTransform();
        if(Rest.ContainsNaN() || Rest.GetScale3D().GetAbs().GetMin()<.001) return;
        const FTransform Back(FRotator(0.,0.,-9.),FVector(-20.,0.,113.-H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
        auto* BagMesh=NewObject<UStaticMeshComponent>(&H,NAME_None,RF_Transient);
        H.AddInstanceComponent(BagMesh);
        BagMesh->SetupAttachment(Body,Joint);
        BagMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        BagMesh->SetCanEverAffectNavigation(false);
        BagMesh->SetGenerateOverlapEvents(false);
        BagMesh->SetCastShadow(false);
        BagMesh->SetStaticMesh(Assets[ArtCount].Get());
        BagMesh->SetRelativeTransform(Back.GetRelativeTransform(Rest));
        BagMesh->RegisterComponent();
        Parcel=BagMesh;
        Fitted=Skin;
    }

    void Tick(AEBMCharacter& H,double Now)
    {
        auto* Run=UEBMJourney::Find(H);
        if(!Run || H.IsHidden() || H.Bands<=0)
        {
            if(City.IsValid() || City.IsStale() || Parcel.IsValid()) Close();
            return;
        }
        if(!Block(H,Now)) return;
        Carry(H,Bag(*Run)!=INDEX_NONE);
        const int32 Mask=Sent(*Run);
        if(Previous!=Mask){Previous=Mask;Celebration=Now+2.1;}
        const auto Time=EBMLocalTime::Read(H.GetWorld());
        for(int32 I=0;I<Count;++I)
        {
            auto& D=Display[I];
            FTransform Door,Desk;
            if(!Frames(City.Get(),I,Door,Desk) || FVector::DistSquared(H.GetActorLocation(),Door.GetLocation())>
               FMath::Square(D.Frame.IsValid()?16200.:13700.))
            {
                if(D.Frame.IsValid() || D.bBuilt) D.Close();
                continue;
            }
            if(Now>=D.CheckAt)
            {
                if(!Built(H,I,Door,Desk))
                {
                    D.Close();
                    D.CheckAt=Now+.8;
                    continue;
                }
                if(!D.Complete())
                {
                    D.Close();
                    if(!Build(H,I,Door,Desk)){D.CheckAt=Now+2.;continue;}
                }
                D.CheckAt=Now+.84;
            }
            if(!D.Complete()) continue;
            const auto& Shop=Sites[I];
            const bool Day=Open(Shop,Time);
            if(Day!=D.bDay)
            {
                D.bDay=Day;
                D.Banner->SetText(FText::FromString(FString::Printf(TEXT("%s   %s   /   %s"),Shop.Number,Shop.Name,
                                      Day?TEXT("OPEN"):TEXT("POST"))));
                D.Banner->SetTextRenderColor(Day?Shop.Tint:FColor(162,194,244));
            }
            const bool Near=FVector::DistSquared(Desk.GetLocation(),H.GetActorLocation())<630.*630.;
            const double Beat=Now*(Now<Celebration?11.:Near?6.8:4.7)+I;
            const double Bob=FMath::Sin(Now*2.3+I);
            auto* M=D.Parts[Bird].Get();
            M->SetRelativeLocation(FVector(-6.,-54.,Day?62.+4.*Bob:38.));
            const FVector To=Desk.InverseTransformPosition(H.GetActorLocation())-M->GetRelativeLocation();
            const double Yaw=Near && Day?FMath::Clamp(FMath::UnwindDegrees(To.Rotation().Yaw-180.),-48.,48.):0.;
            M->SetRelativeRotation(FRotator(Day?Bob*4.:-12.,Yaw,Day?Bob*3.:0.));
            const double Flap=Day?24.*FMath::Sin(Beat):-57.;
            D.Parts[Left]->SetRelativeRotation(FRotator(0,0,Flap));
            D.Parts[Right]->SetRelativeRotation(FRotator(0,0,-Flap));
            if(D.Parts[Kite]->IsVisible()!=(Mask==Full)) D.Parts[Kite]->SetVisibility(Mask==Full);
            if(Mask==Full)
            {
                D.Parts[Kite]->SetRelativeLocation(FVector(29.,-98.+9.*Bob,121.+12.*FMath::Cos(Now*1.9)));
                D.Parts[Kite]->SetRelativeRotation(FRotator(-8.,10.*Bob,9.*Bob));
            }
        }
    }
};
}
#endif

UEBMKitePost::UEBMKitePost()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickInterval=.25f;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

void UEBMKitePost::Install(AEBMCharacter& H)
{
#if defined(EBM_KITE_STREET)
    if(!EBMJourney::Enabled() || !FParse::Param(FCommandLine::Get(),TEXT("EBMKitePost")) ||
       !H.HasAuthority() || H.GetNetMode()!=NM_Standalone || H.FindComponentByClass<UEBMKitePost>()) return;
    auto* C=NewObject<UEBMKitePost>(&H,NAME_None,RF_Transient);
    H.AddInstanceComponent(C);
    C->Street=MakeShared<EBMPost::FStreet>();
    C->RegisterComponent();
#endif
}

bool UEBMKitePost::Address(int32 I,FTransform& Door,FTransform& Desk) const
{
#if defined(EBM_KITE_STREET)
    return Street && !Street->bMissing && EBMPost::Frames(Street->City.Get(),I,Door,Desk);
#else
    return false;
#endif
}

bool UEBMKitePost::AtDesk(int32 I) const
{
#if defined(EBM_KITE_STREET)
    auto* H=Cast<AEBMCharacter>(GetOwner());
    FTransform Door,Desk;
    if(!H || !H->GetCapsuleComponent() || !Address(I,Door,Desk) || !EBMBook::Ready(*H)) return false;
    const auto& D=Street->Display[I];
    if(!D.bBuilt || !D.Complete() ||
       !D.Frame->GetActorTransform().Equals(Desk,.15)) return false;
    const FVector Feet=H->GetActorLocation()-FVector(0,0,H->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const FVector Local=Desk.InverseTransformPosition(Feet);
    if(Local.ContainsNaN() || Local.X> -55. || Local.X< -253. || FMath::Abs(Local.Y)>138. ||
       FMath::Abs(Local.Z+103.55)>18. || !EBMPost::Built(*H,I,Door,Desk)) return false;
    FVector Floor=Feet;
    Floor.Z=Door.GetLocation().Z;
    if(!EBMPost::Surface(*H,I,Floor,54.,22.)) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMPostTalk),true,H);
    return !H->GetWorld()->LineTraceTestByChannel(Feet+FVector(0,0,140.),
        Desk.TransformPosition(FVector(-27.,-37.,32.)),ECC_Visibility,Q);
#else
    return false;
#endif
}

void UEBMKitePost::TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Group,Tick);
#if defined(EBM_KITE_STREET)
    if(auto* H=Cast<AEBMCharacter>(GetOwner());H && Street)
    {
        Street->Tick(*H,H->GetWorld()->GetTimeSeconds());
        bool Near=Street->Parcel.IsValid() && Street->Parcel->IsVisible();
        for(const auto& D:Street->Display) if(D.Frame.IsValid()) {Near=true;break;}
        const float Interval=Near?1.f/30.f:.25f;
        if(PrimaryComponentTick.TickInterval!=Interval) SetComponentTickInterval(Interval);
    }
#endif
}
void UEBMKitePost::EndPlay(const EEndPlayReason::Type Reason)
{
#if defined(EBM_KITE_STREET)
    if(Street) Street->Close();
    Street.Reset();
#endif
    Super::EndPlay(Reason);
}
