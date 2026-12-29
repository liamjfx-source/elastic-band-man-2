#pragma once
#include "CoreMinimal.h"
#include "Components/SplineMeshComponent.h"

namespace EBMLoopFlight
{
// Four cubic quarters meet with matching derivatives. X follows the
// section mesh. No imported skeleton, Niagara or extra renderer module.
struct FRing
{
    FVector Centre=FVector::ZeroVector;
    FQuat Turn=FQuat::Identity;
    double Wide=10.,Tall=10.,Thickness=1.;
    double Round=1.65685424949; // cubic derivative for a circle quadrant
    double Spin=0.;
    bool bShow=false;

    bool Place(TArray<TObjectPtr<USplineMeshComponent>>& Pieces,
               int32 First,const FVector& Reference) const
    {
        if(!Pieces.IsValidIndex(First+3) || Centre.ContainsNaN() || !Turn.IsNormalized() ||
           !FMath::IsFinite(Wide+Tall+Thickness+Round+Spin) || Wide<1. || Tall<1. ||
           Wide>240. || Tall>240. || Thickness<=0. || Thickness>4. ||
           FVector::DistSquared(Centre,Reference)>15000.*15000.) return false;
        const FQuat Basis=Turn*FQuat(FVector::UpVector,Spin);
        const FVector U=Basis.GetAxisX()*Wide;
        const FVector V=Basis.GetAxisY()*Tall;
        const FVector Normal=Basis.GetAxisZ();
        const FVector P[]={U,V,-U,-V,U};
        const FVector D[]={V,-U,-V,U,V};
        const FVector2D Scale(Thickness,Thickness);
        for(int32 I=0;I<4;++I)
        {
            auto* S=Pieces[First+I].Get();
            if(!IsValid(S) || !S->IsRegistered() || !S->GetStaticMesh()) return false;
            // Centre-local coordinates keep render data precise even far
            // from the world origin. The pieces have absolute transforms.
            S->SetWorldLocation(Centre,false,nullptr,ETeleportType::TeleportPhysics);
            S->SetSplineUpDir(Normal,false);
            S->SetStartScale(Scale,false);
            S->SetEndScale(Scale,false);
            S->SetStartAndEnd(P[I],D[I]*Round,P[I+1],D[I+1]*Round,false);
            S->UpdateMesh();
        }
        return true;
    }
};

struct FDisplay
{
    FRing Main,Echo;
    bool Draw(TArray<TObjectPtr<USplineMeshComponent>>& Pieces,const FVector& Reference) const
    {
        if(Main.bShow && !Main.Place(Pieces,0,Reference)) return false;
        if(Echo.bShow && !Echo.Place(Pieces,4,Reference)) return false;
        for(int32 I=0;I<Pieces.Num();++I)
        {
            auto* S=Pieces[I].Get();
            if(!IsValid(S)) return false;
            const bool Show=I<4?Main.bShow:Echo.bShow;
            if(S->IsVisible()!=Show) S->SetVisibility(Show);
        }
        return true;
    }
};
}

