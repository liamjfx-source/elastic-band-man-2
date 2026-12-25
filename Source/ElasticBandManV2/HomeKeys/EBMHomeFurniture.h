#pragma once
#include "EBMListings.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace EBMHomes
{
// Only the current nearby set is presented. The persistent data consists
// of item state, never a transform or a reference to the previous level.
struct FFurniture
{
    FString Id;
    TWeakObjectPtr<AActor> Site,Display;
    TWeakObjectPtr<UStaticMeshComponent> Hour,Minute;
    FVector Source=FVector::ZeroVector,Feet=FVector::ZeroVector;
    FRotator Yaw=FRotator::ZeroRotator;
    int32 Signature=-1;
    double Retry=0.;

    void Reset()
    {
        if(auto* A=Display.Get()) A->Destroy();
        *this=FFurniture{};
    }
    bool AtTable(AEBMCharacter& H) const
    {
        if(!Display.IsValid() || FVector::Dist2D(Feet,H.GetActorLocation())>310.) return false;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMHomeWork),false,&H);
        Q.AddIgnoredActor(Display.Get());
        return !H.GetWorld()->LineTraceTestByChannel(H.GetActorLocation()+FVector(0,0,30),
                                                     Feet+FVector(0,0,90),ECC_Visibility,Q);
    }
    bool Ready(AEBMCharacter& H,const UEBMJourney& Run) const
    {
        auto* A=Site.Get();
        if(!A || Signature<0 || !Owned(Run,Id) || !EBMBook::Ready(H) ||
           FVector::DistSquared(Source,A->GetActorLocation())>4.) return false;
        if(Id==Camp)
            return Bound(H,EStation::Tent)==A && Beside(H,*A,420.);
        auto* Home=Address(H.GetWorld(),Id);
        return Home && Home==A && Home->Inside(H) && Beside(H,*A,420.);
    }

    bool Floor(AEBMCharacter& H,AActor& SiteActor,bool Tent)
    {
        auto* W=H.GetWorld();
        auto* Move=H.GetCharacterMovement();
        if(!W || !Move) return false;
        const auto Point=SiteActor.GetActorLocation();
        FCollisionQueryParams F(SCENE_QUERY_STAT(EBMFurnitureFloor),false,&H);
        F.AddIgnoredActor(&SiteActor);
        FCollisionQueryParams Space(SCENE_QUERY_STAT(EBMFurnitureSpace),false);
        const auto Volume=FCollisionShape::MakeBox(FVector(71,128,80));
        // Other non-blocking markers at camp do not appear in sweeps.
        // Read nearby reservations once per placement, never per frame.
        TArray<FVector> Reserved;
        if(Tent) for(TActorIterator<AActor> It(W);It;++It)
        {
            if(It->Tags.IsEmpty() || FVector::DistSquared(It->GetActorLocation(),Point)>600.*600.) continue;
            for(const auto& Tag:It->Tags)
                if(Tag==TEXT("EBM_FERRY_LIGHT") || Tag.ToString().StartsWith(TEXT("EBM_NEIGHBOUR=")))
                    {Reserved.Add(It->GetActorLocation());break;}
        }
        for(int32 I=0;I<(Tent?16:1);++I)
        {
            const double Axis=SiteActor.GetActorRotation().Yaw+45.*(I%8);
            const FVector Candidate=Point+FRotator(0,Axis,0).Vector()*(Tent?(285.+80.*(I/8)):0.);
            const FRotator Facing(0,Tent?Axis+180.:Axis,0);
            FHitResult Hit;
            if(!W->LineTraceSingleByChannel(Hit,Candidate+FVector(0,0,145),Candidate-FVector(0,0,220),ECC_WorldStatic,F) ||
               Hit.bStartPenetrating || !Move->IsWalkable(Hit) || Hit.ImpactNormal.Z<.97 ||
               FMath::Abs(Hit.ImpactPoint.Z-Point.Z)>(Tent?150.:16.)) continue;
            const FVector Here=Hit.ImpactPoint+FVector(0,0,1.);
            if(W->OverlapBlockingTestByChannel(Here+FVector(0,0,84),Facing.Quaternion(),ECC_Pawn,Volume,Space) ||
               W->LineTraceTestByChannel(Point+FVector(0,0,52),Here+FVector(0,0,86),ECC_Visibility,F)) continue;
            bool Flat=true;
            for(double X:{-42.,48.}) for(double Y:{-104.,102.})
            {
                const FVector Edge=Here+Facing.RotateVector(FVector(X,Y,0));
                FHitResult Side;
                if(!W->LineTraceSingleByChannel(Side,Edge+FVector(0,0,18),Edge-FVector(0,0,18),ECC_WorldStatic,F) ||
                   Side.bStartPenetrating || !Move->IsWalkable(Side) || FMath::Abs(Side.ImpactPoint.Z-Here.Z)>5.) Flat=false;
            }
            if(!Flat) continue;
            if(Reserved.ContainsByPredicate([&](const FVector& P) {
                return FVector::DistSquared(P,Here)<180.*180.;
            })) continue;
            Feet=Here;
            Yaw=Facing;
            return true;
        }
        return false;
    }

    void Build(AEBMCharacter& H,int32 Mask)
    {
        if(auto* A=Display.Get()) A->Destroy();
        Hour.Reset();
        Minute.Reset();
        Signature=-1;
        if(!Mask){Signature=0;return;}
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        if(!Cube || !Cylinder || !Base) return;
        FActorSpawnParameters Params;
        Params.ObjectFlags|=RF_Transient;
        Params.Owner=&H;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* A=H.GetWorld()->SpawnActor<AActor>(Feet,Yaw,Params);
        if(!A) return;
        auto* Root=NewObject<USceneComponent>(A,NAME_None,RF_Transient);
        A->AddInstanceComponent(Root);
        A->SetRootComponent(Root);
        Root->RegisterComponent();
        A->SetActorLocationAndRotation(Feet,Yaw);
        A->SetActorEnableCollision(false);
        A->Tags.AddUnique(TEXT("EBM_HOME_FURNITURE"));
        const FLinearColor Wood(.56f,.255f,.086f),Edge(.16f,.061f,.029f),Leg(.055f,.09f,.105f);
        const FLinearColor Jade(.086f,.49f,.41f),Gold(1.f,.62f,.11f),Ivory(.93f,.9f,.74f);
        auto Piece=[&](UStaticMesh* Mesh,FVector At,FVector Size,FLinearColor Tint,FRotator R=FRotator::ZeroRotator)
        {
            auto* P=NewObject<UStaticMeshComponent>(A,NAME_None,RF_Transient);
            A->AddInstanceComponent(P);
            P->SetupAttachment(Root);
            P->SetRelativeTransform(FTransform(R.Quaternion(),At,Size*.01));
            P->SetCanEverAffectNavigation(false);
            P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            P->SetStaticMesh(Mesh);
            P->SetCastShadow(false);
            if(auto* M=P->CreateDynamicMaterialInstance(0,Base)) M->SetVectorParameterValue(TEXT("Color"),Tint);
            P->RegisterComponent();
            return P;
        };
        if(Mask&1)
        {
            Piece(Cube,{26,89,45},{40,43,6},Jade);
            for(double Side:{-1.,1.}) for(double Lean:{-1.,1.})
                Piece(Cube,{26,89+Side*(Lean>0?15.:19.),21},{3,3,51},Leg,FRotator(Lean*32.,0,0));
            Piece(Cylinder,{26,89,22},{5,5,44},Gold,FRotator(0,0,90));
        }
        if(Mask&2)
        {
            for(double End:{-1.,1.})
            {
                for(double Side:{-1.,1.}) Piece(Cube,{21.*Side,-31.+End*64.,38},{8,8,76},Leg);
                Piece(Cube,{0,-31.+End*64.,18},{49,6,6},Edge);
            }
            Piece(Cube,{0,-31,18},{5,126,5},Edge);
            for(int32 I=0;I<3;++I) Piece(Cube,{-21.+21.*I,-31,78},{20.4,150,6},Wood);
            Piece(Cube,{-30,-31,97},{4,149,40},Edge);
            for(int32 I=0;I<3;++I)
                Piece(Cube,{18,-76.+45.*I,66},{14,43,15},Jade);
            for(int32 I=0;I<3;++I)
                Piece(Cube,{26,-76.+45.*I,66},{3,16,3},Gold);
        }
        if(Mask&4)
        {
            Piece(Cylinder,{-25,-35,104},{32,32,5},Gold,FRotator(90,0,0));
            Piece(Cylinder,{-22,-35,104},{28,28,2},Ivory,FRotator(90,0,0));
            Hour=Piece(Cube,{-20,-35,104},{1,1.8,8},Leg);
            Minute=Piece(Cube,{-19,-35,104},{1,1,12},Leg);
        }
        if(Mask&8)
        {
            Piece(Cylinder,{-5,22,83},{19,19,4},Leg);
            Piece(Cylinder,{-5,22,99},{3,3,32},Gold);
            Piece(Cylinder,{-5,22,118},{26,26,17},(Mask&16)?Ivory*2.f:Jade);
            if(Mask&16)
            {
                auto* Light=NewObject<UPointLightComponent>(A,NAME_None,RF_Transient);
                A->AddInstanceComponent(Light);
                Light->SetupAttachment(Root);
                Light->SetRelativeLocation(FVector(4,22,114));
                Light->SetLightColor(FLinearColor(1.f,.72f,.38f));
                Light->SetIntensity(340.f);
                Light->SetAttenuationRadius(370.f);
                Light->SetCastShadows(false);
                Light->RegisterComponent();
            }
        }
        if(Mask&32)
        {
            Piece(Cube,{0,-80,84},{20,23,6},Leg);
            Piece(Cylinder,{0,-80,94},{6,6,15},Gold);
            Piece(Cylinder,{0,-80,106},{20,20,14},Gold);
            Piece(Cylinder,{0,-80,114},{25,25,3},Gold);
            for(double Side:{-1.,1.}) Piece(Cylinder,{0,-80+Side*12.,104},{3,3,14},Gold,FRotator(0,0,Side*40.));
        }
        Signature=Mask;
        Display=A;
    }

void Refresh(AEBMCharacter& H,const UEBMJourney& Run)
    {
        auto* W=H.GetWorld();
        AActor* Found=nullptr;
        FString Current;
        for(TActorIterator<AEBMHomeSite> It(W);It;++It)
        {
            if(!It->Inside(H)) continue;
            const FString Label=It->Listing.ToString();
            if(Found || Address(W,Label)!=*It || !Owned(Run,Label)){Reset();return;}
            Found=*It;
            Current=Label;
        }
        if(!Found)
        {
            auto* Tent=Bound(H,EStation::Tent);
            if(Tent && FVector::DistSquared(Tent->GetActorLocation(),H.GetActorLocation())<2600.*2600.)
            {
                Found=Tent;
                Current=Camp;
            }
        }
        if(!Found){if(!Id.IsEmpty()) Reset();return;}
        if(Site.Get()!=Found || Current!=Id || !Found->GetActorLocation().Equals(Source,2.))
        {
            const double Now=W->GetTimeSeconds();
            if(!Id.IsEmpty()) Reset();
            if(Now<Retry) return;
            if(!Floor(H,*Found,Current==Camp)){Retry=Now+3.;return;}
            Site=Found;
            Source=Found->GetActorLocation();
            Id=Current;
        }
        auto Read=[&](const TCHAR* K){return Run.Get(Page,Key(Id,K));};
        const int32 Mask=(Read(TEXT("seat"))?1:0) | (Read(TEXT("bench"))?2:0) |
            (Read(TEXT("clock"))?4:0) | (Read(TEXT("light"))?8:0) |
            (Read(TEXT("light"))==2?16:0) | (Read(TEXT("prize")) && Receipted(Run)?32:0);
        if(Mask!=Signature || (Mask && !Display.IsValid())) Build(H,Mask);
        if(!Hour.IsValid() || !Minute.IsValid()) return;
        const auto T=EBMLocalTime::Read(W);
        if(!T.bAvailable) return;
        auto Rotate=[](UStaticMeshComponent* Hand,double Degrees,double Length,double X)
        {
            const FRotator R(0.,0.,Degrees);
            Hand->SetRelativeLocationAndRotation(FVector(X,-35.,104.)+R.RotateVector(FVector(0,0,Length*.5)),R);
        };
        Rotate(Hour.Get(),T.Minutes*.5,8.,-20.);
        Rotate(Minute.Get(),T.Minutes*6.,12.,-19.);
    }
};
}

