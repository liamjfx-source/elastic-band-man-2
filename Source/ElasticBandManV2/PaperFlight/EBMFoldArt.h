#pragma once
#include "EBMFoldStory.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"

namespace EBMFold
{
inline constexpr const TCHAR* Models[]={
    TEXT("Seal"),TEXT("Nib"),TEXT("Tail"),
    TEXT("Ink"),TEXT("InkLeft"),TEXT("InkRight"),
    TEXT("Zip"),TEXT("ZipLeft"),TEXT("ZipRight"),
    TEXT("Skim"),TEXT("SkimLeft"),TEXT("SkimRight")
};
inline const FVector Up{0.,0.,1.};
using FPaperLibrary=TArray<TObjectPtr<UStaticMesh>>;
using FPiece=TWeakObjectPtr<UStaticMeshComponent>;

inline bool Paint(UStaticMeshComponent* Part,UStaticMesh* Mesh)
{
    if(!Part || !Mesh) return false;
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCastShadow(false);
    return Part->SetStaticMesh(Mesh) && Part->GetStaticMesh()==Mesh;
}

inline UStaticMeshComponent* AddPaper(AStaticMeshActor& A,UStaticMesh* Mesh)
{
    auto* P=NewObject<UStaticMeshComponent>(&A,NAME_None,RF_Transient);
    if(!Paint(P,Mesh)) return nullptr;
    A.AddInstanceComponent(P);
    P->SetupAttachment(A.GetRootComponent());
    P->RegisterComponent();
    return P->IsRegistered()?P:nullptr;
}

struct FKite
{
    FPiece Body,Left,Right,Tail;
    bool Ready() const
    {
        for(const auto* P:{&Body,&Left,&Right,&Tail})
            if(!P->IsValid() || !P->Get()->IsRegistered() || !P->Get()->IsVisible()) return false;
        return true;
    }

    bool Build(AStaticMeshActor& A,const FPaperLibrary& Data,int32 Index)
    {
        Body=AddPaper(A,Data[3+Index*3]);
        Left=AddPaper(A,Data[4+Index*3]);
        Right=AddPaper(A,Data[5+Index*3]);
        Tail=AddPaper(A,Data[2]);
        return Ready();
    }

    // Wings rotate at two paper score lines. The forked tail follows
    // the downstroke a little late, with a separate steering motion.
    void Pose(const FVector& Here,double Yaw,double Bank,double Beat,double Glide,double Scale)
    {
        const FQuat Frame=FRotator(5.5*FMath::Sin(Beat-.9)-2.,Yaw,Bank).Quaternion();
        auto Place=[&](const FPiece& P,FVector Pivot,FRotator Turn)
        {
            P->SetRelativeTransform(FTransform(Frame*Turn.Quaternion(),
                Here+Frame.RotateVector(Pivot*Scale),FVector(Scale)));
        };
        const double Sweep=12.+(1.-Glide)*43.*FMath::Sin(Beat);
        const double Twist=7.*FMath::Cos(Beat)*(1.-Glide);
        Place(Body,FVector::ZeroVector,FRotator::ZeroRotator);
        Place(Left,FVector(0,-2.5,1.),FRotator(Twist,0.,Sweep));
        Place(Right,FVector(0,2.5,1.),FRotator(Twist,0.,-Sweep));
        Place(Tail,FVector(-10.,0.,0.),FRotator(5.*FMath::Sin(Beat-1.3),.32*Bank,0.));
    }
};

struct FArt
{
    TWeakObjectPtr<AStaticMeshActor> Root;
    FPiece Pen;
    FKite Birds[Count];
    int32 Number=0;

    void Clear()
    {
        if(auto* A=Root.Get()) A->Destroy();
        *this=FArt{};
    }

    bool Ready() const
    {
        auto* A=Root.Get();
        if(!A || A->IsHidden() || !A->GetStaticMeshComponent()->IsRegistered() ||
           !A->GetStaticMeshComponent()->IsVisible() || !Pen.IsValid() || !Pen->IsRegistered()) return false;
        for(int32 I=0;I<Number;++I) if(!Birds[I].Ready()) return false;
        return true;
    }

    bool Build(UWorld& World,const FPaperLibrary& Data,const FVector& Base,int32 Index)
    {
        FActorSpawnParameters Args;
        Args.ObjectFlags|=RF_Transient;
        Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* A=World.SpawnActor<AStaticMeshActor>(Base,FRotator::ZeroRotator,Args);
        if(!A) return false;
        Root=A;
        A->SetActorEnableCollision(false);
        A->Tags.AddUnique(TEXT("EBM_PAPER_SWALLOWS"));
        if(!Paint(A->GetStaticMeshComponent(),Data[0])){Clear();return false;}
        Pen=AddPaper(*A,Data[1]);
        Number=Index==Count?Count:1;
        for(int32 I=0;I<Number;++I)
            if(!Birds[I].Build(*A,Data,Index==Count?I:Index)){Clear();return false;}
        if(!Ready()){Clear();return false;}
        return true;
    }

    static FVector Hover(int32 I,double Time)
    {
        const double T=Time*(1.6+.14*I)+2.*I;
        return FVector(28.*FMath::Cos(T),18.*FMath::Sin(2.*T),Flock[I].Height+6.*FMath::Sin(3.*T));
    }

    FVector Fly(int32 I,double Time,double Progress)
    {
        const double T=Time*(1.6+.14*I)+2.*I;
        const FVector V(-28.*FMath::Sin(T),36.*FMath::Cos(2.*T),0.);
        const double Fold=Progress*Progress*(3.-2.*Progress);
        const FVector Here=FMath::Lerp(Hover(I,Time),Up*142.,Fold);
        Birds[0].Pose(Here,V.Rotation().Yaw,15.*FMath::Cos(T),Time*13.+I,
                      .28+.21*FMath::Sin(T),1.);
        Pen->SetRelativeRotation(FRotator(0.,360.*Progress-90.,0.));
        return Here;
    }

    void Home(double Time,int32 End)
    {
        Pen->SetRelativeRotation(FRotator(0.,16.*Time,0.));
        for(int32 I=0;I<Count;++I)
        {
            const double A=Time*(End==1?.47:1.08)+I*(2.*UE_DOUBLE_PI/Count);
            const double R=End==1?41.:68.;
            const double Z=End==1?79.+9.*FMath::Sin(3.*A+I):133.+56.*FMath::Sin(A);
            Birds[I].Pose(FVector(R*FMath::Cos(A),R*FMath::Sin(A),Z),
                FMath::RadiansToDegrees(A)+90.,End==1?6.:21.,Time*(End==1?7.4:12.8)+I,.35,.72);
        }
    }
};
}
