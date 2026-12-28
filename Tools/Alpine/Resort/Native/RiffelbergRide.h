#pragma once

// Opt-in trial policy. No world, player, transport purse or saves are modified.
// Plan source and ODbL notice are in QPlan.inl. Distances here are centimetres.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace EBMResortQ
{
struct PlanPoint { int East, South; };
inline constexpr PlanPoint Plan[] = {
#include "QPlan.inl"
};
inline constexpr std::size_t PlanSize = sizeof(Plan) / sizeof(Plan[0]);
inline constexpr double TravelSeconds = 450.0;
inline constexpr double DoorSeconds = 1.60;
inline constexpr double GripHeight = 381.;
inline constexpr int Seats = 8;
enum class Stop : std::uint8_t { Furi, Riffelberg };
enum class Phase : std::uint8_t { Unavailable, Boarding, Closing, Moving, Opening, Arrived };

struct Support
{
    // Fraction of measured PLAN chainage, not source vertex index or elapsed
    // time. The host supplies real, reviewed world support elevations. A
    // source plan vertex is not evidence for a tower at that position.
    double Fraction;
    double GripZ;
    double SagToNext;
};

struct Pose
{
    double East = 0., South = 0., FloorZ = 0., YawRadians = 0.;
    double LeftX = 0., RightX = 0., Outward = 0., Progress = 0.;
};

namespace Detail
{
inline double Unit(double Value)
{
    return Value < 0. ? 0. : Value > 1. ? 1. : Value;
}

inline double Smooth(double Value)
{
    const double X = Unit(Value);
    return X*X*(3.-2.*X);
}

// A detachable cabin slows to a halt for accessible boarding in this trial.
// Integrate the speed ramp instead of easing the entire seven-minute line.
inline double DistanceRatio(double Seconds)
{
    constexpr double Ramp = 12.;
    constexpr double Area = TravelSeconds - Ramp;
    const double T = Unit(Seconds / TravelSeconds)*TravelSeconds;
    const double R = TravelSeconds - T;
    if (T < Ramp) return T*T/(2.*Ramp*Area);
    if (R < Ramp) return 1.-R*R/(2.*Ramp*Area);
    return (T - .5*Ramp)/Area;
}
}

class Cable
{
    struct Sample { double Fraction, Distance; };
    // Plan[1] is OSM node 240240214, the Schweigmatten station reference.
    // This is a profile control point, not a promise that a passenger can board.
    static std::array<double, PlanSize> PlanDistances()
    {
        std::array<double, PlanSize> D{};
        for (std::size_t I = 1; I < PlanSize; ++I)
        {
            const auto& A = Plan[I-1];
            const auto& B = Plan[I];
            D[I] = D[I-1]+std::hypot(double(B.East-A.East), double(B.South-A.South));
        }
        return D;
    }
    inline static const std::array<double, PlanSize> Chain = PlanDistances();
    std::vector<Support> Supports;
    std::vector<Sample> Arc;

    struct XY { double East, South; };

    static XY InPlan(double Distance)
    {
        const double Target = std::clamp(Distance, 0., Chain.back());
        const std::size_t I = static_cast<std::size_t>(
            std::lower_bound(Chain.begin()+1, Chain.end(), Target)-Chain.begin());
        const double U = (Target-Chain[I-1])/(Chain[I]-Chain[I-1]);
        return {Plan[I-1].East+(Plan[I].East-Plan[I-1].East)*U,
                Plan[I-1].South+(Plan[I].South-Plan[I-1].South)*U};
    }

    double Height(double F) const
    {
        const auto It = std::lower_bound(Supports.begin()+1, Supports.end(), F,
            [](const Support& Knot, double Value) { return Knot.Fraction < Value; });
        const auto& A = *(It-1);
        const auto& B = *It;
        const double U = Detail::Unit((F-A.Fraction)/(B.Fraction-A.Fraction));
        // Parabolic span approximation. Never invent the missing sag.
        return A.GripZ+(B.GripZ-A.GripZ)*U-4.*A.SagToNext*U*(1.-U);
    }

public:
    static double SchweigmattenFraction() { return Chain[1]/Chain.back(); }
    bool Ready() const { return Arc.size() >= 2; }

    // Use a candidate so a rejected profile cannot erase a working cable.
    static bool Fit(const std::vector<Support>& Input, Cable& Output)
    {
        if (Input.size() < 3 || Input.size() > 256 || Input.front().Fraction != 0. ||
            Input.back().Fraction != 1. || Input.back().SagToNext != 0. ||
            Input.back().GripZ <= Input.front().GripZ) return false;
        bool HasDip = false;
        for (std::size_t I = 0; I < Input.size(); ++I)
        {
            const auto& H = Input[I];
            if (!std::isfinite(H.Fraction) || !std::isfinite(H.GripZ) || !std::isfinite(H.SagToNext) ||
                std::abs(H.GripZ) > 1.e9 || H.SagToNext < 0. || H.SagToNext > 1.e6 ||
                (I > 0 && H.Fraction-Input[I-1].Fraction < 1.e-6)) return false;
            if (std::abs(H.Fraction-SchweigmattenFraction()) < 1.e-8)
                HasDip = H.GripZ < Input.front().GripZ;
        }
        // Operator elevations are station levels, never absolute wire heights.
        // Preserve the initial descent without inventing an offset to the grip.
        if (!HasDip) return false;
        Cable Candidate;
        Candidate.Supports = Input;
        const auto& D = Chain;
        // Integrate path length at every plan turn and support, then every
        // two metres within the interval. Up and down use the same arc table.
        std::vector<double> Knots;
        for (auto Value : D) Knots.push_back(Value/D.back());
        for (auto H : Input) Knots.push_back(H.Fraction);
        std::sort(Knots.begin(), Knots.end());
        Knots.erase(std::unique(Knots.begin(), Knots.end()), Knots.end());
        double Z = Input.front().GripZ;
        Candidate.Arc.push_back({0., 0.});
        for (std::size_t I = 1; I < Knots.size(); ++I)
        {
            const double A = Knots[I-1], B = Knots[I];
            const int N = static_cast<int>(std::ceil((B-A)*D.back()/200.));
            for (int J = 1; J <= N; ++J)
            {
                const double F = J == N ? B : A+(B-A)*J/N;
                const double Z1 = Candidate.Height(F);
                const auto Last = Candidate.Arc.back();
                const double S = Last.Distance + std::hypot((F-Last.Fraction)*D.back(), Z1-Z);
                if (S > Last.Distance) Candidate.Arc.push_back({F, S});
                Z = Z1;
            }
        }
        if (!Candidate.Ready() || Candidate.Arc.back().Fraction != 1.) return false;
        Output = Candidate;
        return true;
    }

    bool Locate(double Along, Pose& Out) const
    {
        if (!Ready() || !std::isfinite(Along)) return false;
        const double S = Detail::Unit(Along) * Arc.back().Distance;
        const auto It = std::lower_bound(Arc.begin()+1, Arc.end(), S,
            [](const Sample& Pt, double Value) { return Pt.Distance < Value; });
        const auto& A = *(It-1);
        const auto& B = *It;
        const double F = Detail::Unit(A.Fraction+(B.Fraction-A.Fraction)*
                                             ((S-A.Distance)/(B.Distance-A.Distance)));
        const double Target = F*Chain.back();
        const XY Point = InPlan(Target);
        // Blend the view over three metres each side of each bend. Positions
        // remain on the original polyline in both directions, including at Q.
        constexpr double HalfWindow = 300.;
        const XY Before = InPlan(Target-HalfWindow);
        const XY After = InPlan(Target+HalfWindow);
        Out.East = Point.East;
        Out.South = Point.South;
        Out.FloorZ = Height(F)-GripHeight;
        Out.YawRadians = std::atan2(After.South-Before.South, After.East-Before.East);
        Out.Progress = Detail::Unit(Along);
        return true;
    }
};

struct Clearances
{
    // Supply fresh results from the host. The two station checks must be
    // independent. Defaulting to false holds the passenger in a safe state.
    bool DoorSweepClear = false;
    bool FuriLanding = false;
    bool RiffelbergLanding = false;
    bool Safe(Stop Which) const { return Which == Stop::Furi ? FuriLanding : RiffelbergLanding; }
};

class Trip
{
    Cable Wire;
    Phase State = Phase::Unavailable;
    Stop Dock = Stop::Furi;
    double Door = 0.;     // Door animation clock, zero is closed.
    double Time = 0.;
    int Occupied = -1;    // One local player. No replicated seat ownership.
    bool Reopening = false;

public:
    Phase Current() const { return State; }
    Stop Station() const { return Dock; } // Departure during travel.
    Stop Destination() const { return Dock == Stop::Furi ? Stop::Riffelberg : Stop::Furi; }
    int Seat() const { return Occupied; }

    bool Install(const std::vector<Support>& Profile, Stop Initial, bool SiteApproved)
    {
        if (!SiteApproved || Occupied != -1 || (State != Phase::Unavailable && State != Phase::Boarding) ||
            (Initial != Stop::Furi && Initial != Stop::Riffelberg) || !Cable::Fit(Profile, Wire))
            return false;
        Dock = Initial;
        Door = DoorSeconds;
        Time = 0.;
        Reopening = false;
        State = Phase::Boarding;
        return true;
    }

    // The native host owns a valid local passenger, a reserved journey
    // and the actual seated pose. Merely approaching grants no ride.
    bool CanBoard(Stop At, int SeatIndex, const Clearances& Site) const
    {
        return State == Phase::Boarding && At == Dock && Occupied == -1 && SeatIndex >= 0 &&
            SeatIndex < Seats && Site.DoorSweepClear && Site.Safe(Dock);
    }
    bool Board(Stop At, int SeatIndex, const Clearances& Site)
    {
        if (!CanBoard(At, SeatIndex, Site)) return false;
        Occupied = SeatIndex;
        return true;
    }
    bool Depart(const Clearances& Site)
    {
        if (State != Phase::Boarding || Occupied == -1 || !Site.Safe(Dock) ||
            !Site.Safe(Destination()) || !Site.DoorSweepClear) return false;
        State = Phase::Closing;
        return true;
    }
    bool Skip()
    {
        if (State != Phase::Moving) return false;
        Time = TravelSeconds;
        return true;  // Still locked until arrival checks pass.
    }
    bool CanRelease(const Clearances& Site) const
    {
        return Occupied != -1 && (State == Phase::Boarding || State == Phase::Arrived) &&
               Door == DoorSeconds && Site.Safe(Dock) && Site.DoorSweepClear;
    }
    // Commit only after the host has restored possession at the measured
    // exit. A failed landing leaves the same passenger assigned for retry.
    bool Released(const Clearances& Site, bool PlacedOnFoot)
    {
        if (!PlacedOnFoot || !CanRelease(Site)) return false;
        Occupied = -1;
        State = Phase::Boarding;
        return true;
    }
    void Advance(double Seconds, const Clearances& Site)
    {
        if (!(Seconds > 0.) || !std::isfinite(Seconds)) return;
        switch (State)
        {
        case Phase::Closing:
            if (!Site.DoorSweepClear || !Site.Safe(Dock) || !Site.Safe(Destination()))
            {
                Reopening = true;
                State = Phase::Opening;
                return;
            }
            Door = Seconds >= Door ? 0. : Door-Seconds;
            if (Door == 0.) { Time = 0.; State = Phase::Moving; }
            break;
        case Phase::Moving:
            Time = Seconds >= TravelSeconds-Time ? TravelSeconds : Time+Seconds;
            if (Time == TravelSeconds && Site.Safe(Destination()) && Site.DoorSweepClear)
            {
                Dock = Destination();
                Time = 0.;
                Reopening = false;
                State = Phase::Opening;
            }
            break;
        case Phase::Opening:
            if (!Site.DoorSweepClear || !Site.Safe(Dock)) return;
            Door = Seconds >= DoorSeconds-Door ? DoorSeconds : Door+Seconds;
            if (Door == DoorSeconds)
            {
                State = Reopening ? Phase::Boarding : Phase::Arrived;
                Reopening = false;
            }
            break;
        default: break;
        }
    }
    bool Sample(Pose& Result) const
    {
        if (State == Phase::Unavailable) return false;
        const double T = State == Phase::Moving ? Detail::DistanceRatio(Time) : 0.;
        if (!Wire.Locate(Dock == Stop::Furi ? T : 1.-T, Result)) return false;
        const double Key = 32.*Door/DoorSeconds;
        Result.Outward = 10.2*Detail::Smooth(Key/5.);
        Result.RightX = 58.8*Detail::Smooth((Key-5.)/27.);
        Result.LeftX = -Result.RightX;
        return true;
    }
};
}
