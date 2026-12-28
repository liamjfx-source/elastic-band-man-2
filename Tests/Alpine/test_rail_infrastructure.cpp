// g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic Tests/Alpine/test_rail_infrastructure.cpp -o /tmp/rail-infra
#include "../../Source/ElasticBandManV2/AlpineRail/RailInfrastructure.h"
#ifdef EBM_SURVEY
#include "../../Source/ElasticBandManV2/AlpineRail/RailData.h"
#endif

#include <array>
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using EBMInfra::Box;
using EBMInfra::Finish;
using EBMInfra::Point;
using EBMInfra::build;
constexpr double Rad = .017453292519943295;
constexpr double Epsilon = 1.e-6;

struct XYZ
{
    double x, y, z;
    XYZ operator+(XYZ b) const {return {x+b.x, y+b.y, z+b.z};}
    XYZ operator-(XYZ b) const {return {x-b.x, y-b.y, z-b.z};}
    XYZ operator*(double k) const {return {k*x, k*y, k*z};}
    double dot(XYZ b) const {return x*b.x+y*b.y+z*b.z;}
};

// Independently reconstruct FRotator(pitch, yaw, roll) for the engine adapter.
struct Transform
{
    XYZ p, x, y, z;
    explicit Transform(const Box& b)
    {
        const double cy = std::cos(b.yaw*Rad), sy = std::sin(b.yaw*Rad);
        const double cp = std::cos(b.pitch*Rad), sp = std::sin(b.pitch*Rad);
        const double cr = std::cos(b.roll*Rad), sr = std::sin(b.roll*Rad);
        p = {b.x, b.y, b.z};
        x = {cp*cy, cp*sy, sp};
        y = {sr*sp*cy-cr*sy, sr*sp*sy+cr*cy, -sr*cp};
        z = {-cr*sp*cy-sr*sy, sr*cy-cr*sp*sy, cr*cp};
    }
    XYZ world(double a, double b, double c) const {return p+x*a+y*b+z*c;}
    XYZ local(XYZ u) const {return {(u-p).dot(x), (u-p).dot(y), (u-p).dot(z)};}
};

bool near(double a, double b) {return std::abs(a-b) < Epsilon;}
bool deck(const Box& b) {return b.finish == Finish::Concrete && b.length == 4200. && b.width == 515.;}

std::vector<Box> painted(const std::vector<Box>& boxes, Finish key)
{
    std::vector<Box> result;
    for (const Box& b : boxes)
        if (b.finish == key) result.push_back(b);
    return result;
}

void checkGaugeAndCadence()
{
    const auto pieces = build({{0, 0, 0, -40, 0}, {741, 0, 0, -40, 0},
                               {1773, 0, 0, -40, 0}, {4800, 0, 0, -40, 0}}, {});
    const auto ties = painted(pieces, Finish::Sleeper);
    assert(ties.size() == 80);
    for (std::size_t i=0; i<ties.size(); ++i)
    {
        const Box& t = ties[i];
        assert(near(t.x, 30.+i*60.) && near(t.y, 0.));
        assert(near(t.z+t.height*.5, -14.1));
        assert(near(t.width, 190.) && near(t.length, 22.));
    }
    for (Finish key : {Finish::Rail, Finish::Rack, Finish::Wire})
    {
        const auto runs = painted(pieces, key);
        assert(runs.size() == 6);
        for (std::size_t i=0; i<runs.size(); ++i)
        {
            const auto& b = runs[i];
            const double lateral = b.y*(i % 2 ? 1. : -1.);
            if (key == Finish::Rail)
            {
                assert(near(lateral-b.width*.5, 50.) && near(b.width, 6.));
                assert(near(b.z+b.height*.5, 0.));
            }
            if (key == Finish::Rack)
            {
                assert(near(lateral, 2.8) && near(b.width, 2.2));
                assert(near(b.z+b.height*.5, 7.));
            }
            if (key == Finish::Wire)
                assert(near(lateral, 42.) && near(b.z-b.height*.5, 480.));
        }
    }
    int poles = 0;
    for (const Box& b : painted(pieces, Finish::Mast))
        if (b.height > 500.)
        {
            assert(near(b.x, 1200.+2400.*poles));
            assert(b.y < -160. && b.pitch == 0.);
            ++poles;
        }
    assert(poles == 2);
}

void checkMitres()
{
    const auto pieces = build({{0, 0, 0, -42, 0}, {525, 0, 32, -8, 0},
                               {1040, 76, 73, 31, 0}, {1540, 151, 120, 78, 0},
                               {2075, 165, 170, 128, 0}}, {});
    for (Finish key : {Finish::Rail, Finish::Rack, Finish::Wire})
    {
        const auto runs = painted(pieces, key);
        assert(runs.size() == 8);
        for (std::size_t i=2; i<runs.size(); ++i)
        {
            const Box& a = runs[i-2];
            const Box& b = runs[i];
            const XYZ p = Transform(a).world(a.length*.5-.2, 0., a.height*.5);
            const XYZ q = Transform(b).world(.2-b.length*.5, 0., b.height*.5);
            assert(near(p.x, q.x) && near(p.y, q.y) && near(p.z, q.z));
        }
    }
}

void checkStation(double yaw, double grade)
{
    const XYZ origin = {262213., -153556., 22418.};
    const XYZ along = {std::cos(yaw*Rad), std::sin(yaw*Rad), 0.};
    const XYZ right = {-along.y, along.x, 0.};
    const auto position = [&](double u, double v, double z)
    {
        return origin+along*u+right*v+XYZ{0., 0., grade*u+z};
    };
    std::vector<Point> path;
    for (int i=-10; i<=10; ++i)
    {
        const XYZ p = position(i*550., 0., 0.);
        path.push_back({p.x, p.y, p.z, p.z-47., 0});
    }
    const auto boxes = build(path, {-1, 10, 10, 21});
    int platforms = 0, ramps = 0, signs = 0;
    for (const Box& b : boxes)
    {
        Transform t(b);
        if (b.finish == Finish::Roof && b.length == 250. && b.height == 64.)
        {
            const double u = along.dot(t.p-origin);
            const XYZ text = t.local(position(u < 0. ? -1690. : 1690., 600., 263.));
            assert(near(text.x, 0.) && near(text.y, -6.) && near(text.z, 0.));
            ++signs;
        }
        if (EBMInfra::walkable(b) && !deck(b))
        {
            ++ramps;
            assert(near(b.length*std::cos(b.pitch*Rad), 240.));
            assert(near(b.width*std::cos(b.roll*Rad), 1200.));
            // The rectangular ramp's centre skews slightly on grade.
            // Verify an unobstructed straight 2 m path as well as the
            // exact 2.4 m projected cross-section at each landing.
            for (double u : {1130., 1230., 1330.})
                for (int v=680; v<=1880; v+=100)
                {
                    const double height = 58.-(v-680.)*116./1200.;
                    const XYZ q = t.local(position(u, v, height));
                    assert(std::abs(q.x) <= b.length*.5+Epsilon);
                    assert(std::abs(q.y) <= b.width*.5+Epsilon);
                    assert(near(q.z, b.height*.5));
                }
            for (double dy : {-600., 600.})
                for (double dx : {-120., 120.})
                {
                    const double drift = dy*(116./1200.)*grade/(1.+grade*grade);
                    const XYZ q = t.local(position(1230.+drift+dx, 1280.+dy, -dy*116./1200.));
                    assert(near(q.z, b.height*.5));
                    assert(near(std::abs(q.x), b.length*.5));
                    assert(near(std::abs(q.y), b.width*.5));
                }
        }
        if (deck(b))
        {
            ++platforms;
            assert(EBMInfra::walkable(b));
            assert(near(b.height, 32.) && near(b.pitch, std::atan(grade)/Rad));
            assert(near((t.p-origin).dot(right)-b.width*.5, 165.));
            assert(near((t.p-origin).dot(right)+b.width*.5, 680.));
            for (double u : {-1400., -485., 0., 485., 1400.})
                for (double v : {260., 360., 470.})
                {
                    const XYZ local = t.local(position(u, v, 58.));
                    assert(std::abs(local.x) < b.length*.5 && std::abs(local.y) < b.width*.5);
                    assert(near(local.z, b.height*.5));
                }
            continue;
        }
        // Conservative bounds in the platform's grade-relative coordinates.
        double x0=1.e8, y0=1.e8, z0=1.e8, x1=-1.e8, y1=-1.e8, z1=-1.e8;
        double rampLow=1.e8, rampHigh=-1.e8;
        for (double a : {-.5, .5})
            for (double c : {-.5, .5})
                for (double d : {-.5, .5})
                {
                    const XYZ q = t.world(a*b.length, c*b.width, d*b.height)-origin;
                    const double x = along.dot(q), y = right.dot(q), z = q.z-grade*x-58.;
                    x0 = std::min(x0, x); x1 = std::max(x1, x);
                    y0 = std::min(y0, y); y1 = std::max(y1, y);
                    z0 = std::min(z0, z); z1 = std::max(z1, z);
                    const double aboveRamp = z+(y-680.)*116./1200.;
                    rampLow = std::min(rampLow, aboveRamp);
                    rampHigh = std::max(rampHigh, aboveRamp);
                }
        assert(x1 < -1400. || x0 > 1400. || y1 < 260. || y0 > 470. || z1 <= Epsilon || z0 > 300.);
        // Check a straight 1.8 m clear lane on the ramp in addition to the
        // waiting area, including the sign boards and both handrails.
        assert(x1 < 1140. || x0 > 1320. || y1 < 680. || y0 > 1880. ||
               rampHigh <= Epsilon || rampLow > 240.);
    }
    assert(platforms == 1 && ramps == 1 && signs == 2);
    for (Finish key : {Finish::Timber, Finish::Glass, Finish::Roof, Finish::Warning})
        assert(!painted(boxes, key).empty());
}

void checkStructures()
{
    std::vector<Point> line;
    for (int i=0; i<=36; ++i)
    {
        const int kind = i >= 3 && i <= 10 ? 1 : i >= 14 && i <= 22 ? 2 : i >= 25 ? 3 : 0;
        const double ground = kind == 1 ? -5200. : kind == 2 ? 1200. : kind == 3 ? 150. : -42.;
        line.push_back({i*500., 0., 0., ground, kind});
    }
    const auto boxes = build(line, {});
    int portals = 0, piers = 0, cuts = 0, braces = 0;
    for (const Box& b : boxes)
    {
        if (b.finish == Finish::Concrete && b.length == 120.)
        {
            assert(near(b.x, 6750.) || near(b.x, 11250.));
            ++portals;
        }
        if (b.finish == Finish::Wall && b.height > 5000.)
        {
            assert(b.z-b.height*.5 < -5400. && b.z+b.height*.5 > -100.);
            ++piers;
        }
        if (b.finish == Finish::Mast && b.width == 15. && b.height == 17.)
        {
            const Transform brace(b);
            const double p = brace.world(b.length*.5, 0., 0.).z;
            const double q = brace.world(-b.length*.5, 0., 0.).z;
            assert(near(std::max(p, q), -87.) && near(std::min(p, q), -335.));
            ++braces;
        }
        if (b.finish == Finish::Wall && b.x >= 12500.)
        {
            assert(std::abs(b.y)-b.width*.5 > 220. && b.z+b.height*.5 > 150.);
            ++cuts;
        }
        if ((b.finish != Finish::Wall && b.finish != Finish::Concrete) || b.x < 6600. || b.x > 11400.)
            continue;
        const Transform tf(b);
        for (int z=0; z<=480; z+=5)
            for (int y=-160; y<=160; y+=5)
            {
                if (z > 390 && std::abs(y) > 80) continue;
                const XYZ q = tf.local({b.x, double(y), double(z)});
                assert(std::abs(q.y) > b.width*.5 || std::abs(q.z) > b.height*.5);
            }
    }
    assert(portals == 10 && piers >= 2 && cuts >= 18 && braces >= 16);
}

void checkRouteScale()
{
    // Synthetic grade and structures stress the instance count. This is
    // independent of any version or licence of the geographic fixture.
    std::vector<Point> path;
    for (int i=0; i<=1698; ++i)
    {
        const int phase = i % 100;
        const int kind = phase < 10 ? 1 : phase < 22 ? 2 : phase < 34 ? 3 : 0;
        const double z = i*85.-120000.;
        const double floor = z+(kind == 1 ? -1250. : kind == 2 ? 2000. : kind == 3 ? 262. : -41.);
        path.push_back({i*550.-455000., -35000., z, floor, kind});
    }
    const auto result = build(path, {50, 350, 650, 1050, 1350, 1650});
    int decks = 0, bents = 0, floors = 0;
    std::array<int,13> counts{};
    for (const Box& b : result)
    {
        ++counts[static_cast<int>(b.finish)];
        if (deck(b)) ++decks;
        if (EBMInfra::walkable(b)) ++floors;
        if (b.finish == Finish::Concrete && b.height == 592.) ++bents;
        for (double v : {b.x, b.y, b.z, b.length, b.width, b.height, b.yaw, b.pitch, b.roll})
            assert(std::isfinite(v));
        assert(b.length > 0. && b.width > 0. && b.height > 0.);
    }
    assert(decks == 6 && bents == 18 && floors == 12);
    assert(result.size() < 39000);
    for (int n : counts) assert(n > 0);
    std::printf("Synthetic 9.339 km plan, 6 decks, %zu placements, %d sleepers\n",
                result.size(), counts[static_cast<int>(Finish::Sleeper)]);
}

#ifdef EBM_SURVEY
// A conservative OBB covers even the unrounded corners of each rigid half.
// Use the actual service poses and all 15 separating axes against the static
// scenery. The broad phase is sorted in world X and is independent of yaw.
struct Solid
{
    Box box;
    Transform tf;
    explicit Solid(Box b) : box(b), tf(b) {}

    double extent(XYZ axis) const
    {
        return .5*(std::abs(axis.dot(tf.x))*box.length+
                   std::abs(axis.dot(tf.y))*box.width+
                   std::abs(axis.dot(tf.z))*box.height);
    }

    bool overlaps(const Solid& other) const
    {
        const XYZ diff = tf.p-other.tf.p;
        const auto disjoint = [&](XYZ axis)
        {
            return axis.dot(axis) > 1.e-12 && std::abs(diff.dot(axis)) >=
                   extent(axis)+other.extent(axis)-1.e-7;
        };
        for (XYZ axis : {tf.x, tf.y, tf.z, other.tf.x, other.tf.y, other.tf.z})
            if (disjoint(axis)) return false;
        for (XYZ a : {tf.x, tf.y, tf.z})
            for (XYZ b : {other.tf.x, other.tf.y, other.tf.z})
                if (disjoint({a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x}))
                    return false;
        return true;
    }
};

void checkSurvey()
{
    const auto line = EBMRailData::makeLine();
    assert(line.ready);
    const auto parts = EBMRailData::buildStructures();
    assert(parts.size() < 39000);
    std::vector<Solid> scenery;
    std::vector<Box> decks, ramps;
    for (const Box& b : parts)
    {
        if (EBMInfra::walkable(b)) (deck(b) ? decks : ramps).push_back(b);
        if (b.finish != Finish::Sleeper && b.finish != Finish::Rail &&
            b.finish != Finish::Rack && b.finish != Finish::Ballast)
            scenery.emplace_back(b);
    }
    assert(decks.size() == line.stop.size() && ramps.size() == line.stop.size());
    for (int i=0; i<EBMAlpine::NumStations; ++i)
    {
        const auto station = line.station(i);
        for (double u : {-1400., -485., 0., 485., 1400.})
        {
            const auto p = station.platform(u, 360.);
            const XYZ q = Transform(decks[i]).local({p.x, p.y, p.z});
            assert(near(q.z, 16.) && std::abs(q.x) < 2100. && std::abs(q.y) < 257.5);
        }
        for (double v : {680., 1880.})
        {
            const auto p = station.platform(1230., v, v == 680. ? 58. : -58.);
            const XYZ q = Transform(ramps[i]).local({p.x, p.y, p.z});
            assert(near(q.z, 9.) && near(std::abs(q.y)*2., ramps[i].width));
        }
        // A plumb 1 m by 1 m player envelope follows the ramp, turns onto
        // the waiting strip and reaches both door positions. Check fixed
        // furniture and neighbouring trackside structures on the real route.
        const auto passage = [&](double u, double v, double height)
        {
            const auto p = station.platform(u, v, height+112.);
            const Solid player({Finish::Roof, p.x, p.y, p.z, 100., 100., 200., station.yaw, 0., 0.});
            for (const Solid& s : scenery)
            {
                if (EBMInfra::walkable(s.box) || std::abs(p.x-s.box.x) > 3400. ||
                    std::abs(p.y-s.box.y) > 3400.) continue;
                assert(!player.overlaps(s));
            }
        };
        for (int v=1880; v>=360; v-=20)
            passage(1230., v, 58.-std::max(0, v-680)*116./1200.);
        for (int u=1230; u>=-490; u-=20) passage(u, 360., 58.);
        passage(-485., 360., 58.);
        passage(485., 360., 58.);
    }
    std::sort(scenery.begin(), scenery.end(), [](const Solid& a, const Solid& b)
              {return a.tf.p.x < b.tf.p.x;});
    for (const Solid& s : scenery)
        assert(s.extent({1, 0, 0}) < 3200. && s.extent({0, 1, 0}) < 3200.);
    std::size_t count = 0;
    for (double d=line.stop.front(); d<line.stop.back()+25.; d+=25.)
    {
        const double distance = std::min(line.stop.back(), d);
        for (bool uphill : {true, false})
        {
            const auto c = line.coach(distance, uphill);
            Box car = {Finish::Roof, c.point.x, c.point.y, c.point.z, 1688., 265., 332.5,
                       c.yaw, c.pitch, 0.};
            const XYZ p = Transform(car).world(uphill ? 844. : -844., 0., 203.25);
            car.x = p.x; car.y = p.y; car.z = p.z;
            const Solid body(car);
            auto candidate = std::lower_bound(scenery.begin(), scenery.end(), p.x-4200.,
                [](const Solid& e, double x) {return e.tf.p.x < x;});
            for (; candidate != scenery.end() && candidate->tf.p.x <= p.x+4200.; ++candidate)
            {
                if (std::abs(candidate->tf.p.y-p.y) > 4200.) continue;
                if (body.overlaps(*candidate))
                {
                    const auto& b = candidate->box;
                    std::fprintf(stderr, "At %.2f m, coach %d intersects finish %d at "
                                 "(%.1f, %.1f, %.1f), size (%.1f, %.1f, %.1f)\n",
                                 distance*.01, int(uphill), int(b.finish), b.x, b.y, b.z,
                                 b.length, b.width, b.height);
                    assert(false);
                }
            }
            ++count;
        }
    }
    std::printf("R48, %zu placements, %zu sleepers, %zu articulated half poses\n",
                parts.size(), painted(parts, Finish::Sleeper).size(), count);
}

void pierSamples()
{
    // Pipe directly into the existing Landscape sampler. Never ship another
    // position file that could drift from RailProfile.inl.
    for (const Box& b : EBMRailData::buildStructures())
    {
        if (b.finish != Finish::Wall || b.length != 145. || b.width != 244.) continue;
        const Transform tf(b);
        for (double u : {-.5, 0., .5})
            for (double v : {-.5, 0., .5})
            {
                const XYZ p = tf.world(u*b.length, v*b.width, -b.height*.5);
                std::printf("%.5f %.5f %.5f\n", p.x, p.y, p.z);
            }
    }
}
#endif

void checkInvalidInputs()
{
    const Point a = {0., 0., 0., -40., 0};
    assert(build({}, {}).empty());
    assert(build({a}, {0}).empty());
    assert(build({a, a}, {}).empty());
    assert(build({a, {1., 1., 0., -1., 4}}, {}).empty());
    for (double invalid : {std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN()})
    {
        assert(build({a, {invalid, 1., 0., -40., 0}}, {}).empty());
        assert(build({a, {1., 1., 0., invalid, 0}}, {}).empty());
    }
}
} // namespace

int main(int argc, char** argv)
{
#ifdef EBM_SURVEY
    if (argc == 2 && !std::strcmp(argv[1], "--piers"))
    {
        pierSamples();
        return 0;
    }
#else
    (void)argv;
#endif
    if (argc != 1) return 2;
    checkInvalidInputs();
    checkGaugeAndCadence();
    checkMitres();
    for (double yaw : {-153., -90., -21., 0., 43., 90., 148.})
        for (double grade : {0., .06, .065, .085, .11, .20})
            checkStation(yaw, grade);
    checkStructures();
    checkRouteScale();
#ifdef EBM_SURVEY
    checkSurvey();
#endif
}
