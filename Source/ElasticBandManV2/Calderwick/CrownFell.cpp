#include "CalderwickVisit.h"

// The same measured road coordinates drive the warnings, ballistic endpoints,
// local damage and cooling patches. Compact mode removes only decorative ejecta.
void FCalderwickVisit::Erupt(AEBMCharacter* H,FVector Pawn,double Now)
{
    using namespace Calderwick;
    const double Elapsed=FMath::Max(0.,Now-Epoch);
    constexpr double Period=96.;
    const int32 Cycle=FMath::FloorToInt(Elapsed/Period);
    const double T=FMath::Fmod(Elapsed,Period);
    const bool Sparse=Host.bReducedEffects||!H||FVector::Dist2D(Pawn,Crater)>1120.;
    if(Cycle!=Eruption)
    {
        Volley.Reset();
        Eruption=Cycle;
        FRandomStream R(3359+7919*Cycle);
        const int32 First=R.RandRange(0,Vents.Num()-1);
        for(int32 I=0;I<3;++I)
        {
            FMissile Shot;
            Shot.End=Vents[(First+I*2)%Vents.Num()];
            Shot.Flight=R.FRandRange(8.7f,10.6f);
            Shot.Delay=14.+I*3.8;
            Volley.Add(Shot);
        }
    }
    const double Pulse=FMath::Clamp((T-6.)/7.,0.,1.)*FMath::Clamp((41.-T)/15.,0.,1.);
    // Volumetric silhouette in wind, with a wind-shifted top and a hot core.
    const int32 Smoke=Sparse?11:32;
    for(int32 I=0;I<Smoke;++I)
    {
        const double U=FMath::Fmod((Elapsed+I*(21./Smoke))/21.,1.);
        const double Spin=U*12.+I*4.3;
        const double D=(11.+U*59.+Pulse*26.)*FMath::Min(1.,(1.-U)*7.);
        const FVector Lift(116.*U*U+U*28.*FMath::Sin(Spin),-55.*U+26.*U*FMath::Cos(Spin),
                           9.+U*(227.+Pulse*88.));
        Mark(U<.26?TEXT("Fume"):TEXT("Ash"),Crater+Lift,FVector(D*1.28,D,D*1.23),Spin*20.);
    }
    const int32 Jets=Sparse?11:43;
    for(int32 I=0;I<Jets;++I)
    {
        const double Duration=1.2+double(I%5)*.31;
        const double U=FMath::Fmod(Elapsed/Duration+I*.381966,1.);
        const double A=I*2.4+.21*FMath::Sin(Elapsed*.38+I);
        const double D=(9.+I%7*4)*U;
        const double Arc=4.*U*(1.-U)*(15.+Pulse*(59.+I%4*18.));
        const double Size=1.7+I%4*.74+Pulse*2.;
        Mark(I%4?TEXT("Clast"):TEXT("Spark"),Crater+FVector(D*FMath::Cos(A),D*FMath::Sin(A),Arc),
             FVector(Size,Size,Size*(1.1+Pulse*.68)),I*47.+U*100.,U*310.);
    }

    if(H&&Pawn.Z>-.6&&FVector::DistSquared2D(Pawn,Crater)<FMath::Square(411.))
    {
        for(int32 I=0;I<LavaBeds.Num();++I)
        {
            const FVector D=Pawn-LavaBeds[I];
            // A trestle above an active seam stays safe. The floor beneath a
            // buried laboratory never inherits heat from the surface.
            if(FMath::Abs(D.Z)>1.85||D.SizeSquared2D()>FMath::Square(LavaRadii[I]))continue;
            if(Hurt(*H,18,TEXT("Molten rock"),Now))H=nullptr;
            break;
        }
    }
    for(auto& Shot:Volley)
    {
        const double U=(T-Shot.Delay)/Shot.Flight;
        const double Since=T-Shot.Delay-Shot.Flight;
        const FVector Offset=Pawn-Shot.End;
        const bool Street=H&&FMath::Abs(Offset.Z)<3.&&Offset.SizeSquared2D()<FMath::Square(86.);
        auto Path=[&](double A)
        {
            return FMath::Lerp(Crater,Shot.End,A)+FVector(0.,0.,4.*233.*A*(1.-A));
        };
        if(U>=0.&&U<1.)
        {
            Mark(TEXT("Clast"),Path(U),FVector(4.1),680.*U,947.*U);
            for(int32 I=1;I<=(Sparse?5:17);++I)
            {
                const double R=I/(Sparse?6.:18.);
                const double A=U-R*.073;
                if(A<=0.)break;
                Mark(I%3?TEXT("Spark"):TEXT("Fume"),Path(A),FVector(3.65*(1.-R)),I*92.+T*84.);
            }
            if(Street&&Shot.WarnedAt<0.)
            {
                Shot.WarnedAt=Now;
                H->Notify(TEXT("Crown Fell eruption   /   Clear the amber impact zone!"));
            }
            if(!Street)Shot.WarnedAt=-1.;
            PaintStrike(FStrike{Shot.End,0.,5.25,0.,true},false,U);
        }
        if(Since<0.||Since>=14.)continue;
        if(!Shot.bFired)
        {
            Shot.bFired=true;
            if(Street&&Shot.WarnedAt>=0.&&Now-Shot.WarnedAt>=1.5&&Since<.45&&
               Offset.SizeSquared2D()<FMath::Square(5.25)&&FMath::Abs(Offset.Z)<1.55)
            {
                if(Hurt(*H,19,TEXT("Volcanic impact"),Now))H=nullptr;
            }
        }
        if(Since<1.55)
        {
            const double A=Since/1.55;
            const int32 Pieces=Sparse?10:26;
            for(int32 I=0;I<Pieces;++I)
            {
                const double Angle=I*2.*PI/Pieces;
                const double D=A*(2.9+I%4*.71);
                const FVector Rise(D*FMath::Cos(Angle),D*FMath::Sin(Angle),4.*A*(1.-A)*(2.+I%5));
                Mark(I%3?TEXT("Spark"):TEXT("Clast"),Shot.End+Rise,FVector(.55*(1.-A)+.09),Angle*100.,A*750.);
            }
            Mark(TEXT("Fume"),Shot.End+FVector(0.,0.,1.+7.*A),FVector(6.-3.*A),A*90.);
        }
        const double Size=4.8*FMath::Clamp(1.-Since/14.,0.,1.)+.04;
        Mark(TEXT("Melt"),Shot.End,FVector(2.*Size,2.*Size,.047));
        if(H&&Since>=1.55&&FMath::Abs(Offset.Z)<.44&&
           FMath::Abs(Offset.X)<Size&&FMath::Abs(Offset.Y)<Size)
            if(Hurt(*H,9,TEXT("Hot ash"),Now))H=nullptr;
    }
}
