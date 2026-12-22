#include "../Source/ElasticBandManV2/Environment/EBMDayNightRules.h"

#include <cassert>
#include <cstdio>
#include <limits>
#include <string>

using namespace EBMDayNight;

namespace
{
bool Near(double A, double B, double Epsilon = 1e-9)
{
    return std::abs(A - B) <= Epsilon;
}

void CheckUnit(double A)
{
    assert(Finite(A) && A >= 0.0 && A <= 1.0);
}

void CheckColour(const RGB& Colour)
{
    CheckUnit(Colour.R);
    CheckUnit(Colour.G);
    CheckUnit(Colour.B);
}

void CheckClock()
{
    for (double Bad : {std::numeric_limits<double>::quiet_NaN(),
                       std::numeric_limits<double>::infinity(),
                       -std::numeric_limits<double>::infinity()})
    {
        assert(!Finite(Bad));
        assert(Wrap(Bad) == 12.0);
        assert(Clock(18, Bad) == 18.0);
        assert(DistanceWeight(Bad, 1500) == 0.0);
        assert(DistanceWeight(1500, Bad) == 0.0);
        assert(Near(Sample(Bad, Bad).Pitch, -34));
    }
    assert(Finite((std::numeric_limits<double>::max)()));
    assert(Near(Clock(12, 900), 18));
    assert(Near(Clock(0, 3600), 0));
    assert(Near(Clock(20, 1200), 4));
    assert(Near(Clock(22.5, 3600 * 10000.0 + 300), 0.5));
    assert(Near(Clock(22.5, -15), 22.5));
    assert(Near(Wrap(-27.5), 20.5));
    assert(Near(Wrap(-1e-30), 0));
    assert(Near(Wrap(24), 0));
    assert(Near(Wrap(std::numeric_limits<double>::infinity()), 12));
    assert(Near(Clock(4.0, std::numeric_limits<double>::quiet_NaN()), 4.0));

    // Simulate both update rates, including pauses and large real-time hitches.
    for (double Cadence : {0.25, 1.0, 19.5})
    {
        double Stepped = 8.25;
        for (int Tick = 1; Tick <= 20000; ++Tick)
        {
            Stepped = Clock(Stepped, Cadence);
            assert(Near(std::remainder(Stepped - Clock(8.25, Tick * Cadence), 24), 0, 1e-8));
        }
    }
}

void CheckSky()
{
    for (const double Peak : {18.0, 34.0, 58.0, 85.0})
    {
        const Sky Noon = Sample(12, Peak);
        assert(Near(Noon.Pitch, -Peak) && Near(Noon.YawOffset, 0));
        assert(Near(Noon.Direct, 1) && Near(Noon.Fill, 1) && Near(Noon.Haze, 1));
        assert(Near(Noon.SunTint.B, 1) && Near(Noon.FogTint.G, 1));
        assert(Near(Sample(6, Peak).YawOffset, -90));
        assert(Near(Sample(18, Peak).YawOffset, 90));
        assert(Sample(6.25, Peak).Haze > Sample(18.5, Peak).Haze);
        assert(Sample(6.25, Peak).SunTint.R > Sample(6.25, Peak).SunTint.B);
        const Sky Midnight = Sample(0, Peak);
        assert(Near(Midnight.Direct, 0) && Midnight.Fill > 0);
        assert(Midnight.SkyTint.B > Midnight.SkyTint.R);
        Sky Previous = Midnight;
        for (int Step = 1; Step <= 14400; ++Step)
        {
            const double H = Clock(0, Step * 0.25);
            const Sky Current = Sample(H, Peak);
            CheckUnit(Current.Direct);
            CheckUnit(Current.Fill);
            CheckColour(Current.SunTint);
            CheckColour(Current.SkyTint);
            CheckColour(Current.FogTint);
            assert(Current.Haze >= 1.0 && Current.Haze <= 1.64);
            assert(std::abs(Current.Pitch) <= Peak + 1e-9);
            if (H <= 6.0 || H >= 18.0) assert(Near(Current.Direct, 0));
            // At midnight the rotator can wrap by 360 degrees, the shadow must not jump.
            const double Change = std::remainder(Current.YawOffset - Previous.YawOffset, 360.0);
            assert(Change >= 0.0 && Change < 0.3);
            assert(std::abs(Current.Pitch - Previous.Pitch) < 0.026);
            assert(std::abs(Current.Direct - Previous.Direct) < 0.002);
            assert(std::abs(Current.Fill - Previous.Fill) < 0.003);
            Previous = Current;
        }
    }
    assert(Near(Sample(12, std::numeric_limits<double>::quiet_NaN()).Pitch, -34));
}

void CheckRooms()
{
    Room Fixture, Pane;
    for (const char* Invalid : {"", "ebm_night", "ebm_night=home.", "ebm_night=public.",
             "ebm_night=ambient.office", "ebm_switch=public.01", "ebm_night=home.bad tag",
             "ebm_night=home.bad/tag", "ebm_night=home.a=b"})
        assert(!ReadRoom(Invalid, Fixture));
    assert(!ReadRoom("ebm_night=home." + std::string(81, 'a'), Fixture));
    assert(ReadRoom("ebm_night=public.south_link-04", Fixture));
    assert(!Fixture.Home && Window(Fixture, 2.5) == 1 && Window(Fixture, 12.5) == 0);
    assert(Window(Fixture, std::numeric_limits<double>::quiet_NaN()) == 0);
    int LitAtDusk = 0, LitAtMidnight = 0;
    for (int I = 0; I < 128; ++I)
    {
        const std::string Tag = "ebm_night=home.terrace." + std::to_string(I);
        assert(ReadRoom(Tag, Fixture) && ReadRoom(Tag, Pane));
        assert(Fixture.Home && Pane.Home && Fixture.Seed == Pane.Seed);
        assert(Window(Fixture, 12) == 0 && Window(Fixture, 19) == 1);
        assert(Window(Fixture, 1) == 0 && Window(Fixture, 7) == 0);
        assert(Near(Window(Fixture, 0), Window(Fixture, 24)));
        LitAtDusk += Window(Fixture, 18) > 0;
        LitAtMidnight += Window(Fixture, 0) > 0;
        double Previous = Window(Fixture, 0);
        for (int S = 1; S <= 3600; ++S)
        {
            const double Current = Window(Fixture, Clock(0, S));
            CheckUnit(Current);
            assert(Near(Current, Window(Pane, Clock(0, S) - 24)));
            assert(std::abs(Current - Previous) < 0.056);
            Previous = Current;
        }
    }
    assert(LitAtDusk > 0 && LitAtDusk < 128);
    assert(LitAtMidnight > 0 && LitAtMidnight < 64);
}

void CheckLightBudget()
{
    assert(LightBudget(-1, false) == 0);
    assert(LightBudget(8, false) == 8);
    assert(LightBudget(999, false) == MaxLights);
    assert(LightBudget(999, true) == 0);
    assert(RankCm(250, 5000, 0) == 5000);
    assert(RankCm(250, 5000, 1) == 250);
    assert(BudgetWeight(0, 0) == 0);
    assert(BudgetWeight(4200, 5000) == 1);
    assert(BudgetWeight(5000, 5000) == 0);
    assert(BudgetWeight(5100, 5000) == 0);
    // Crossing between two lamps at a one-light cap. Both physical lamps
    // fade to zero at the swap while their emissive surfaces stay independent.
    double Previous = 1.0;
    for (int SceneCm = 0; SceneCm <= 2000; ++SceneCm)
    {
        const double Left = BudgetWeight(SceneCm, 2000 - SceneCm);
        const double Right = BudgetWeight(2000 - SceneCm, SceneCm);
        assert(Left == 0 || Right == 0);
        assert(std::abs(Previous - (Left + Right)) <= 0.03);
        Previous = Left + Right;
    }
    assert(DistanceWeight(-1, 10) == 0);
    assert(DistanceWeight(1, 0) == 0);
    assert(DistanceWeight(std::numeric_limits<double>::infinity(), 1500) == 0);
    assert(DistanceWeight(0, 5000) == 1);
    assert(DistanceWeight(5000, 5000) == 0);
    for (int I = 0; I <= 6000; ++I)
        assert(DistanceWeight(I, 5000) >= DistanceWeight(I + 1, 5000));
}
}

int main()
{
    CheckClock();
    CheckSky();
    CheckRooms();
    CheckLightBudget();
    std::puts("Day/night rules passed: 4 full solar tracks, 128 room schedules, clock and light limits.");
}
