// Accepted attack on the local pawn. Never saved, replicated or used to hit.
#pragma once
#include "CoreMinimal.h"

namespace EBMBandShot
{
struct FCue
{
    FVector Origin=FVector::ZeroVector, Destination=FVector::ZeroVector;
    double At=-1.;
    bool Special=false;

    void Fire(const FVector& From,const FVector& To,double Now,bool bSpecial)
    {
        Origin=From;
        Destination=To;
        Special=bSpecial;
        At=Now;
    }
    void Clear(){At=-1.;}
};
}

