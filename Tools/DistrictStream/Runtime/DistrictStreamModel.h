#pragma once

#include "CoreMinimal.h"

namespace EBMDS
{
    // Generated arrays hold ordinary character data only. Nothing in the
    // persistent catalog resolves an asset while constructing the world.
    struct FBatch
    {
        const TCHAR* Tag;
        const TCHAR* Low;
        const TCHAR* High;
        double X, Y, Z;
    };

    struct FCell
    {
        const TCHAR* Key;
        const TCHAR* Package;
        double MinX, MinY, MaxX, MaxY;
        int64 Bytes;
        int32 Triangles;
        int32 First, Count;
        int64 MapBytes;

        double Distance(const FVector2D& XY) const
        {
            const double X = FMath::Clamp(XY.X, MinX, MaxX);
            const double Y = FMath::Clamp(XY.Y, MinY, MaxY);
            return (XY - FVector2D(X, Y)).Size();
        }
    };

    struct FLimits
    {
        int64 Bytes;
        int32 Triangles, Levels, Parallel;
        double Admit, Evict, Delay, Horizon, Lead, Landing;
        int64 PhysicalReserve, CommitReserve;
    };

    struct FUse
    {
        int64 Bytes = 0;
        int32 Triangles = 0;
        int32 Levels = 0;
        void Include(const FCell& C)
        {
            Bytes += C.Bytes;
            Triangles += C.Triangles;
            ++Levels;
        }
        bool Fits(const FCell& C, const FLimits& L) const
        {
            return Bytes + C.Bytes <= L.Bytes && Triangles + C.Triangles <= L.Triangles &&
                Levels < L.Levels;
        }
    };

    struct FHint
    {
        FVector2D XY = FVector2D::ZeroVector;
        double Until = 0.;
        bool bRequired = false;
    };

    inline FVector2D LimitVector(const FVector2D& V, double Max)
    {
        const double Size = V.Size();
        return Size > Max ? V * (Max / Size) : V;
    }

    struct FObserver
    {
        FVector2D Position = FVector2D::ZeroVector;
        FVector2D Velocity = FVector2D::ZeroVector;
        FVector2D Camera = FVector2D::ZeroVector;
        FVector2D Look = FVector2D::ZeroVector;
        FVector2D ViewMotion = FVector2D::ZeroVector;
        double Zoom = 0.;
        bool bValid = false;
    };

    struct FChoice
    {
        int32 Index;
        double Score;
    };

    // Negative scores protect an imminent landing and the current footprint.
    // Project along five distinct points of the motion path. A turn or change
    // of vehicle replaces this prediction without changing the destination.
    inline double Rank(const FCell& C, const FLimits& L, const FObserver& O,
                       const FHint* Hints, int32 HintCount, double Now,
                       bool bResident, double& LastNear)
    {
        double Score = 1.e12;
        if (O.bValid)
        {
            const double D = C.Distance(O.Position);
            const double Range = L.Admit + FMath::Min(O.Zoom * .15, L.Admit * .32);
            if (D <= Range)
            {
                LastNear = Now;
                Score = D <= L.Landing ? -200000. + D : D;
            }
            else if (bResident && (D <= L.Evict || Now - LastNear <= L.Delay))
                Score = 60000. + D;

            const FVector2D Delta = LimitVector(O.Velocity * L.Horizon, L.Lead);
            for (int32 I = 1; I <= 5; ++I)
            {
                const double Ahead = C.Distance(O.Position + Delta * (.2 * I));
                if (Ahead < Range * .8)
                    Score = FMath::Min(Score, 3200. + Ahead + I * 750.);
            }

            // A map pan is not an interest source. Use the actual render camera.
            const double View = FMath::Min(C.Distance(O.Camera), C.Distance(O.Look));
            if (View < Range * .85) Score = FMath::Min(Score, 18000. + View);
            // A remote driving camera can follow a vehicle with a stationary
            // or unpossessed driver. Sample only finite continuous motion.
            const FVector2D Travel = LimitVector(O.ViewMotion * L.Horizon, L.Lead);
            if (Travel.SizeSquared() > 400. * 400.)
            {
                const double Along = FMath::Min(C.Distance(O.Camera + Travel * .5),
                                                C.Distance(O.Camera + Travel));
                if (Along < Range) Score = FMath::Min(Score, 11000. + Along);
            }
        }
        for (int32 I = 0; I < HintCount; ++I)
        {
            const FHint& Hint = Hints[I];
            if (Now >= Hint.Until) continue;
            const double D = C.Distance(Hint.XY);
            if (D > L.Admit * .75) continue;
            const double Cost = Hint.bRequired && D <= L.Landing ? -300000. : (D <= L.Landing ? -40000. : 7800.);
            Score = FMath::Min(Score, Cost + D);
        }
        if (bResident && Score < 1.e11) Score -= 900.;
        return Score;
    }
}
