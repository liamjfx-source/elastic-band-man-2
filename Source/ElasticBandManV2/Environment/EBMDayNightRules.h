#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string_view>

// All times are local game hours. Angles are degrees. Colours multiply authored
// linear-light values. These functions are also used by the portable tests.
namespace EBMDayNight
{
constexpr double DaySeconds = 3600.0;
constexpr double Radians = 0.017453292519943295;
constexpr int MaxLights = 32;

// The game compiler may optimise away std::isfinite under fast math.
// Check the binary64 exponent before passing untrusted input to libm.
inline bool Finite(double Value)
{
    static_assert(sizeof(double) == sizeof(std::uint64_t) && std::numeric_limits<double>::is_iec559);
    std::uint64_t Bits;
    std::memcpy(&Bits, &Value, sizeof(Bits));
    return (Bits & 0x7ff0000000000000ull) != 0x7ff0000000000000ull;
}

inline double Wrap(double Hours)
{
    if (!Finite(Hours)) return 12.0;
    const double Value = std::fmod(Hours, 24.0);
    const double Positive = Value < 0.0 ? Value + 24.0 : Value;
    return Positive < 24.0 ? Positive : 0.0;
}

inline double Clock(double StartingHour, double ElapsedSeconds)
{
    if (!Finite(ElapsedSeconds) || ElapsedSeconds <= 0.0) return Wrap(StartingHour);
    return Wrap(Wrap(StartingHour) + std::fmod(ElapsedSeconds, DaySeconds) * (24.0 / DaySeconds));
}

inline double Smooth(double A, double B, double Value)
{
    if (Value <= A) return 0.0;
    if (Value >= B) return 1.0;
    const double T = (Value - A) / (B - A);
    return T * T * (3.0 - 2.0 * T);
}

struct RGB
{
    double R, G, B;
};

inline RGB Mix(RGB A, RGB B, double T)
{
    return {A.R + (B.R - A.R) * T, A.G + (B.G - A.G) * T, A.B + (B.B - A.B) * T};
}

struct Sky
{
    double Pitch, YawOffset;
    double Direct, Fill, Haze;
    RGB SunTint, SkyTint, FogTint;
};

inline Sky Sample(double Hours, double NoonElevation)
{
    // Equinox path. The authored noon light sets both orientation and peak height.
    const double H = Wrap(Hours);
    const double Peak = (Finite(NoonElevation) && NoonElevation >= 18.0 &&
        NoonElevation <= 85.0 ? NoonElevation : 34.0) * Radians;
    const double Angle = (H - 12.0) * 15.0 * Radians;
    const double DayArc = std::cos(Angle);
    const double Elevation = std::asin(std::sin(Peak) * DayArc) / Radians;
    const double Azimuth = std::atan2(std::sin(Angle), std::cos(Peak) * DayArc) / Radians;
    const double Daylight = Smooth(-8.0, 8.0, Elevation);
    const double Golden = 1.0 - Smooth(0.0, 18.0, std::abs(Elevation));
    const double Morning = Smooth(3.75, 6.25, H) * (1.0 - Smooth(6.25, 9.5, H));
    const double Evening = Smooth(16.5, 18.5, H) * (1.0 - Smooth(18.5, 21.0, H));

    constexpr RGB White{1.0, 1.0, 1.0};
    const RGB SkyColour = Mix({0.42, 0.59, 1.0}, White, Daylight);
    const RGB HazeColour = Mix({0.06, 0.10, 0.22}, White, Daylight);
    return {
        -Elevation, Azimuth,
        Smooth(0.0, 1.0, DayArc) * Smooth(0.0, 4.0, Elevation),
        0.22 + 0.78 * Daylight,
        1.0 + 0.55 * Morning + 0.22 * Evening + 0.08 * (1.0 - Daylight),
        Mix(White, {1.0, 0.48, 0.21}, Golden),
        SkyColour,
        Mix(HazeColour, {0.80, 0.44, 0.27}, Golden * 0.7)
    };
}

struct Room
{
    bool Home = false;
    std::uint32_t Seed = 0;
};

// Component tags, deliberately separate from actor tags used by existing
// gameplay. A matching fixture + window pair always follows the same clock.
inline bool ReadRoom(std::string_view Tag, Room& Result)
{
    constexpr std::string_view Home = "ebm_night=home.";
    constexpr std::string_view Public = "ebm_night=public.";
    const bool IsHome = Tag.substr(0, Home.size()) == Home;
    if (!IsHome && Tag.substr(0, Public.size()) != Public) return false;
    Tag.remove_prefix(IsHome ? Home.size() : Public.size());
    if (Tag.empty() || Tag.size() > 80) return false;

    std::uint32_t Seed = 2166136261u;
    for (char C : Tag)
    {
        if (!((C >= 'a' && C <= 'z') || (C >= '0' && C <= '9') ||
              C == '.' || C == '-' || C == '_')) return false;
        Seed = (Seed ^ static_cast<std::uint32_t>(C)) * 16777619u;
    }
    // Sequential flat numbers should not all share a bedtime.
    Seed ^= Seed >> 16;
    Seed *= 0x7feb352du;
    Seed ^= Seed >> 15;
    Seed *= 0x846ca68bu;
    Seed ^= Seed >> 16;
    Result = {IsHome, Seed};
    return true;
}

inline double Window(const Room& Group, double Hours)
{
    // Use noon as the seam so homes can stay lit past midnight.
    const double ClockHour = Wrap(Hours);
    const double H = ClockHour < 12.0 ? ClockHour + 24.0 : ClockHour;
    const double Evening = 17.55 + 0.8 * (Group.Seed & 255u) / 255.0;
    const double Dawn = 29.85 + 0.7 * ((Group.Seed >> 8) & 255u) / 255.0;
    const double Night = Smooth(Evening, Evening + 0.3, H) * (1.0 - Smooth(Dawn, Dawn + 0.3, H));
    if (!Group.Home) return Night;
    const double Bed = 21.5 + 3.0 * ((Group.Seed >> 16) & 255u) / 255.0;
    const double Rise = 29.0 + 1.4 * ((Group.Seed >> 24) & 255u) / 255.0;
    return Night * (1.0 - Smooth(Bed, Bed + 0.18, H) + Smooth(Rise, Rise + 0.18, H));
}

inline int LightBudget(int Requested, bool LowCost)
{
    if (LowCost || Requested <= 0) return 0;
    return Requested < MaxLights ? Requested : MaxLights;
}

// A window warming up enters the budget from the outer edge instead of
// displacing an already bright neighbour on the first nonzero frame.
inline double RankCm(double DistanceCm, double RadiusCm, double Level)
{
    return DistanceCm + (RadiusCm - DistanceCm) * (1.0 - Level);
}

// The closest unselected light defines a soft edge. A tie at the cap
// therefore changes ownership at zero output, including on a moving camera.
inline double BudgetWeight(double Rank, double Cutoff)
{
    if (Cutoff <= 0.0) return 0.0;
    const double FadeWidth = Cutoff < 3000.0 ? 0.1 * Cutoff : 300.0;
    return 1.0 - Smooth(Cutoff - FadeWidth, Cutoff, Rank);
}

inline double DistanceWeight(double DistanceCm, double RadiusCm)
{
    if (!Finite(DistanceCm) || !Finite(RadiusCm) ||
        DistanceCm < 0.0 || RadiusCm <= 0.0) return 0.0;
    return 1.0 - Smooth(0.65 * RadiusCm, RadiusCm, DistanceCm);
}
}
