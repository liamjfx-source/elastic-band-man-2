#pragma once

// Centimetre placements for centred unit-box static meshes. Pure C++17.
// Geometry only. Rail motion, terrain cutting, materials and collision belong
// to the host. Input follows the uphill axis even on the downhill service.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace EBMInfra
{
enum class Finish {Rail, Rack, Sleeper, Ballast, Mast, Wire, Concrete, Wall, Roof, Timber, Glass, Warning, Snow};

struct Point
{
    double x, y, z, ground; // Railhead and terrain are both absolute elevations.
    int structure;         // 0 surface, 1 bridge, 2 tunnel, 3 cutting.
};

struct Box
{
    Finish finish;
    double x, y, z, length, width, height, yaw, pitch, roll;
};

// These are the only two box families intended as passenger floor collision.
inline constexpr bool walkable(const Box& b)
{
    return b.finish == Finish::Concrete &&
        ((b.length == 4200. && b.width == 515. && b.height == 32.)
        || (b.height == 18. && b.width > 1200. && b.width < 1210. && b.roll > 0.));
}

// Station frame in horizontal centimetres, measured from the track axis.
// The walkway, reverse route to the train and native test use one slope.
struct Ramp
{
    static constexpr double Centre=1230.,Half=120.,Top=680.,Bottom=1880.;
    static constexpr double Length=Bottom-Top,Middle=(Top+Bottom)*.5;
    static constexpr double Height=116.,Slope=Height/Length;
    static constexpr double surface(double side)
    {
        return side<=Top ? 58. : side>=Bottom ? -58. : 58.-(side-Top)*Slope;
    }
};

inline constexpr bool handrail(const Box& b)
{
    return b.finish==Finish::Timber && b.width>Ramp::Length && b.width<Ramp::Length+10. &&
           b.height==8. && b.roll>0.;
}

// Small trim and markings must never act as collision steps. The sloped
// timber at hand height stops players going through the sides of the ramp.
inline constexpr bool blocksWalker(const Box& b)
{
    return walkable(b) || handrail(b) ||
        (b.finish==Finish::Timber && b.height>=40.) ||
        (b.finish==Finish::Glass && b.height>60.) ||
        (b.finish==Finish::Wall && b.height>25.) ||
        (b.finish==Finish::Roof && b.width>50.);
}

namespace Detail
{
constexpr double Degrees = 57.29577951308232;
constexpr double TiePitch = 60.;
constexpr double MastPitch = 2400.;
constexpr double PierPitch = 1400.;

inline bool finiteCoord(double v)
{
    // Reject malformed survey rows even in builds compiled with fast math.
    std::uint64_t bits;
    static_assert(sizeof(v) == sizeof(bits));
    std::memcpy(&bits, &v, sizeof(bits));
    return (bits & 0x7ff0000000000000ULL) != 0x7ff0000000000000ULL && std::abs(v) <= 1.e8;
}

struct Right
{
    double x, y;
};

inline Right rightOf(const Point& a, const Point& b)
{
    const double dx = b.x-a.x, dy = b.y-a.y;
    const double plan = std::hypot(dx, dy);
    return {-dy/plan, dx/plan};
}

inline Right joint(const Right& a, const Right& b)
{
    // Intersect parallel offsets, so even the outside head and wire meet
    // exactly on the bend. Bound the mitre at a malformed sharp reversal.
    const double k = (std::max)(1., 1.+a.x*b.x+a.y*b.y);
    return {(a.x+b.x)/k, (a.y+b.y)/k};
}

inline Point between(const Point& a, const Point& b, double t)
{
    return {a.x+(b.x-a.x)*t, a.y+(b.y-a.y)*t, a.z+(b.z-a.z)*t,
            a.ground+(b.ground-a.ground)*t, t < .5 ? a.structure : b.structure};
}

inline Point shift(Point p, const Right& r, double y)
{
    p.x += r.x*y;
    p.y += r.y*y;
    return p;
}

// Local X follows grade, Y points to the right when travelling uphill and
// Z is normal to the track. An optional world Z offset is applied last.
struct Frame
{
    Point origin;
    double fx, fy, cp, sp, length, yaw, pitch;

    Frame(Point p, const Point& a, const Point& b) : origin(p)
    {
        const double dx = b.x-a.x, dy = b.y-a.y, dz = b.z-a.z;
        const double plan = std::hypot(dx, dy);
        length = std::hypot(plan, dz);
        fx = dx/plan;
        fy = dy/plan;
        cp = plan/length;
        sp = dz/length;
        yaw = std::atan2(dy, dx)*Degrees;
        pitch = std::atan2(dz, plan)*Degrees;
    }

    void add(std::vector<Box>& out, Finish finish, double x, double y, double z,
             double depth, double width, double height, double roll=0., double lift=0.) const
    {
        const double along = x*cp-z*sp;
        out.push_back({finish, origin.x+fx*along-fy*y, origin.y+fy*along+fx*y,
                       origin.z+sp*x+cp*z+lift, depth, width, height, yaw, pitch, roll});
    }

    // Plumb foundations and masts. These must not lean with a steep grade.
    void upright(std::vector<Box>& out, Finish finish, double y, double bottom, double top,
                 double depth, double width) const
    {
        out.push_back({finish, origin.x-fy*y, origin.y+fx*y, origin.z+(bottom+top)*.5,
                       depth, width, top-bottom, yaw, 0., 0.});
    }
};

inline void track(std::vector<Box>& out, const Point& a, const Point& b,
                  const Right& ra, const Right& rb)
{
    for (double sign : {-1., 1.})
    {
        const auto run = [&](Finish finish, double centre, double width, double top, double height)
        {
            const Point u = shift(a, ra, centre*sign), v = shift(b, rb, centre*sign);
            if (std::hypot(v.x-u.x, v.y-u.y) < .01) return;
            const Frame f(between(u, v, .5), u, v);
            f.add(out, finish, 0., 0., -height*.5, f.length+.4, width, height, 0., top);
        };
        run(Finish::Rail, 53., 6., 0., 14.1);
        run(Finish::Rack, 2.8, 2.2, 7., 21.1);
        run(Finish::Wire, 42., 1.2, 481.2, 1.2);
    }
}

inline void tunnel(std::vector<Box>& out, const Frame& f, double depth, bool portal)
{
    // Five facets leave the collectors, saloon and roof corners clear.
    const double thick = portal ? 56. : 36.;
    const Finish material = portal ? Finish::Concrete : Finish::Wall;
    for (double side : {-1., 1.})
    {
        f.add(out, material, 0., side*249., 130., depth, thick, 380.);
        f.add(out, material, 0., side*185., 430., depth, 286., thick,
              side*std::atan2(240., 128.)*Degrees);
    }
    f.add(out, material, 0., 0., 550., depth, 270., thick);
}

inline void truss(std::vector<Box>& out, const Frame& f, double length)
{
    // Deep underslung steelwork for high spans such as Findelbach. The
    // diagonals rise to the deck stringers, leaving the windows unobstructed.
    constexpr double rise = 248.;
    const double diagonal = std::hypot(f.length*.5, rise);
    const double angle = std::atan2(rise, f.length*.5)*Degrees;
    for (double side : {-1., 1.})
    {
        f.add(out, Finish::Mast, 0., side*164., -335., length, 22., 24.);
        f.add(out, Finish::Mast, 0., side*164., -211., 15., 16., rise);
        for (double dir : {-1., 1.})
        {
            f.add(out, Finish::Mast, dir*f.length*.25, side*164., -211.,
                  diagonal, 15., 17.);
            out.back().pitch += dir*angle;
        }
    }
    f.add(out, Finish::Mast, 0., 0., -335., 23., 330., 18.);
}

inline void formation(std::vector<Box>& out, const Point& a, const Point& b,
                      int kind, bool atStop, double overlap, double& nextPier)
{
    const Frame f(between(a, b, .5), a, b);
    const double length = f.length+overlap;
    const double drop = (std::max)(a.z-a.ground, b.z-b.ground);
    // The host grades non-bridge track to a rail -58 cm bed. Let ballast
    // overlap that surface by a few centimetres, including on the grade.
    const double depth = kind == 1 ? 15. : std::clamp(drop-14., 44., 65.);
    f.add(out, Finish::Ballast, 0., 0., -20.8-depth*.5, length, 226., depth);
    if (kind == 1)
    {
        f.add(out, Finish::Concrete, 0., 0., -54., length, 438., 36.4);
        if (drop >= 430.) truss(out, f, length);
        for (double side : {-1., 1.})
        {
            f.add(out, Finish::Wall, 0., 155.*side, -87., length, 36., 31.);
            if (side < 0. || !atStop)
                f.add(out, Finish::Concrete, 0., 210.*side, 20., length, 17., 112.);
        }
        while (nextPier < f.length)
        {
            const Point base = between(a, b, nextPier/f.length);
            const double gap = base.z-base.ground;
            if (gap > 122.)
            {
                const Frame pier(base, a, b);
                // A centreline sample alone underestimates the drop under
                // the downhill corners of the pier on the 5 m terrain grid.
                pier.upright(out, Finish::Wall, 0., -gap-275., -88., 145., 244.);
                pier.add(out, Finish::Concrete, 0., 0., -87., 185., 364., 32.);
                if (gap > 800.)
                {
                    pier.upright(out, Finish::Wall, 0., -gap-291., -gap*.68, 177., 279.);
                    pier.upright(out, Finish::Concrete, 0., -gap*.68-29., -gap*.68+4., 187., 297.);
                    pier.add(out, Finish::Concrete, 0., 0., -344., 177., 366., 25.);
                }
            }
            nextPier += PierPitch;
        }
        nextPier -= f.length;
        return;
    }
    nextPier = PierPitch*.5;
    if (drop > 78.)
        f.add(out, Finish::Wall, 0., 0., -(drop+92.)*.5, length, 240., drop-76.);
    if (kind == 2)
        tunnel(out, f, length, false);
    else if (kind == 3)
    {
        const double crown = (std::max)(82., 32.-(std::min)(a.z-a.ground, b.z-b.ground));
        for (double side : {-1., 1.})
            if (side < 0. || !atStop)
                f.add(out, Finish::Wall, 0., side*246., (crown-72.)*.5,
                      length, 36., crown+72.);
    }
}

inline void mast(std::vector<Box>& out, const Frame& f)
{
    const bool bore = f.origin.structure == 2, bridge = f.origin.structure == 1;
    if (!bore)
    {
        const double y = bridge ? -227. : -206.;
        const double base = bridge ? -39. : (std::min)(-74., f.origin.ground-f.origin.z-20.);
        if (bridge) f.upright(out, Finish::Wall, -216., -73., -36., 68., 76.);
        f.upright(out, Finish::Concrete, y, base, 29., 44., 44.);
        f.upright(out, Finish::Mast, y, 29., 556., 15., 15.);
        f.upright(out, Finish::Mast, (y+85.)*.5, 521., 533., 12., 103.-y);
    }
    for (double side : {-1., 1.})
    {
        f.upright(out, Finish::Mast, side*42., 498., bore ? 538. : 522., 5., 5.);
        f.upright(out, Finish::Glass, side*42., 481., 499., 9., 9.);
    }
}

inline void ramp(std::vector<Box>& out, const Frame& f)
{
    // A +Y ramp is crossfall in the track frame. Compensate for pitch:
    // at fixed horizontal station X the world slope is -tan(roll)/cos(pitch).
    // Tangent-relative elevations at Y=680 and 1880 are +58 and -58 cm.
    constexpr double slope = Ramp::Slope;
    const double roll = std::atan(slope*f.cp);
    const double cr = std::cos(roll), sr = std::sin(roll);
    const auto flight = [&](Finish finish, double offset, double rise, double span, double height)
    {
        const double u = Ramp::Centre+offset;
        const double x = u+f.sp*cr*height*.5, y = Ramp::Middle-sr*height*.5;
        out.push_back({finish, f.origin.x+f.fx*x-f.fy*y, f.origin.y+f.fy*x+f.fx*y,
                       f.origin.z+u*f.sp/f.cp+rise-f.cp*cr*height*.5,
                       span/f.cp, Ramp::Length/cr, height, f.yaw, f.pitch, roll*Degrees});
    };
    flight(Finish::Concrete, 0., 0., 2.*Ramp::Half, 18.);
    for (double side : {-1., 1.})
    {
        flight(Finish::Warning, side*116., 5., 7., 6.);
        flight(Finish::Timber, side*116., 94., 8., 8.);
        for (int i=-2; i<=2; ++i)
        {
            const double dy = i*292.;
            const double x = Ramp::Centre+side*116.+dy*slope*f.sp*f.cp;
            Frame post = f;
            post.origin.x += f.fx*x;
            post.origin.y += f.fy*x;
            post.origin.z += x*f.sp/f.cp-dy*slope;
            post.upright(out, Finish::Mast, Ramp::Middle+dy, -3., 90., 7., 7.);
        }
    }
    for (double dy : {-470., -210., 50., 310.})
    {
        const double top = -slope*dy-16.;
        f.add(out, Finish::Wall, Ramp::Centre/f.cp, Ramp::Middle+dy, (top-68.)*.5*f.cp,
              204., 42., (top+68.)*f.cp);
    }
}

inline void station(std::vector<Box>& out, Frame f, std::size_t ordinal)
{
    // The origin of the *finished surface* is lifted in world Z. Its plane
    // is exactly 58 cm over the local tangent at every longitudinal point.
    const double foundation = (std::max)(145., f.origin.z-f.origin.ground+64.);
    ramp(out, f);
    f.origin.z += 58.;
    const auto add = [&](Finish material, double x, double y, double z,
                         double length, double width, double height, double roll=0.)
    {
        f.add(out, material, x, y, z, length, width, height, roll);
    };
    add(Finish::Concrete, 0., 422.5, -16., 4200., 515., 32.);
    add(Finish::Wall, 0., 422.5, -32.-foundation*.5, 4180., 492., foundation);
    add(Finish::Warning, 0., 208., .35, 4192., 14., .7);
    if (ordinal == 1)
    {
        // At Findelbach the outer edge crosses a steep fall away from the
        // surveyed centreline. Plumb concrete bents reach 7 m below deck.
        for (int i=-4; i<=4; ++i)
        {
            Frame bent = f;
            const double x = i*470.;
            bent.origin.x += x*f.fx*f.cp;
            bent.origin.y += x*f.fy*f.cp;
            bent.origin.z += x*f.sp;
            for (double y : {297., 583.})
            {
                bent.upright(out, Finish::Concrete, y, -700., -108., 76., 85.);
                bent.upright(out, Finish::Wall, y, -728., -676., 127., 132.);
            }
            bent.upright(out, Finish::Concrete, 429., -213., -146., 96., 451.);
        }
    }

    // Timber and stone waiting shelter, glazed windbreak, two pitched
    // eaves and a boarding sign back at either approach. The strip from
    // Y=260 to 470 stays open even at the canopy and bench ends.
    const int bays = ordinal == 0 || ordinal == 5 ? 4 : 3;
    const double bay = 405., half = bays*bay*.5;
    for (int i=0; i<=bays; ++i)
    {
        const double x = -half+bay*i;
        for (double y : {513., 654.})
            add(Finish::Timber, x, y, 162., 17., 17., 324.);
        if (i == bays) break;
        const double m = x+bay*.5;
        add(Finish::Wall, m, 654., 47., bay-17., 16., 94.);
        add(Finish::Glass, m, 654., 205., bay-17., 5., 222.);
        add(Finish::Timber, m, 654., 94., bay-17., 14., 9.);
        add(Finish::Timber, m, 654., 250., bay-17., 13., 7.);
        if (i == 1) continue;
        for (double dx : {-103., 103.})
            add(Finish::Wall, m+dx, 600., 19., 18., 51., 38.);
        add(Finish::Timber, m, 600., 42., 288., 52., 8.);
        add(Finish::Timber, m, 622., 67., 288., 8., 42.);
    }
    for (double side : {-1., 1.})
    {
        add(Finish::Timber, 0., side < 0. ? 513. : 654., 313., 2.*half+80., 20., 28.);
        const double angle = side*std::atan2(45., 96.);
        const double y = 584.+side*48.;
        add(Finish::Roof, 0., y, 337.5, 2.*half+112., 108., 14., angle*Degrees);
        if (ordinal >= 2)
            add(Finish::Snow, 0., y+std::sin(angle)*11., 337.5+std::cos(angle)*11.,
                2.*half+110., 108., 8., angle*Degrees);
        // The text renderer uses horizontal X=+/-1690 and world Z=+263.
        // Convert to local station axes before fitting the backing.
        const double z = 205.*f.cp;
        const double x = (side*1690.+z*f.sp)/f.cp;
        for (double dx : {-102., 102.})
            add(Finish::Timber, x+dx, 615., (z+33.)*.5, 11., 11., z+33.);
        add(Finish::Roof, x, 606., z, 250., 9., 64.);
    }
    add(ordinal >= 2 ? Finish::Snow : Finish::Roof, 0., 584., ordinal >= 2 ? 371. : 365.,
        2.*half+110., 18., 13.);
}
} // namespace Detail

inline std::vector<Box> build(const std::vector<Point>& line, const std::vector<int>& stops)
{
    using namespace Detail;
    std::vector<Box> out;
    if (line.size() < 2) return out;
    const std::size_t n = line.size();
    std::vector<Right> seams(n);
    std::vector<double> distances(n);
    std::vector<bool> stationAt(n, false);
    for (std::size_t i=0; i<n; ++i)
    {
        const Point& p = line[i];
        if (!finiteCoord(p.x) || !finiteCoord(p.y) || !finiteCoord(p.z) || !finiteCoord(p.ground)
            || p.structure < 0 || p.structure > 3) return {};
        if (!i) continue;
        const Point& a = line[i-1];
        const double plan = std::hypot(p.x-a.x, p.y-a.y);
        if (plan < .1) return {};
        distances[i] = distances[i-1]+std::hypot(plan, p.z-a.z);
        const Right current = rightOf(a, p);
        if (i > 1) seams[i-1] = joint(seams[i-1], current);
        else seams[0] = current;
        seams[i] = current;
    }
    std::vector<double> stationDistances;
    for (int index : stops)
        if (index >= 0 && static_cast<std::size_t>(index) < n)
            stationAt[static_cast<std::size_t>(index)] = true;
    for (std::size_t i=0; i<n; ++i)
        if (stationAt[i]) stationDistances.push_back(distances[i]);

    out.reserve(n*11+static_cast<std::size_t>(distances.back()/TiePitch)+stationDistances.size()*72);
    double tie = TiePitch*.5, pole = MastPitch*.5, pier = PierPitch*.5;
    for (std::size_t i=1; i<n; ++i)
    {
        const Point& a = line[i-1];
        const Point& b = line[i];
        const Frame f(between(a, b, .5), a, b);
        const Right& ra = seams[i-1];
        const Right& rb = seams[i];
        track(out, a, b, ra, rb);
        const double flare = (std::max)(std::abs(ra.x*f.fx+ra.y*f.fy),
                                       std::abs(rb.x*f.fx+rb.y*f.fy));
        const double overlap = .6+550.*flare;
        const auto near = std::lower_bound(stationDistances.begin(), stationDistances.end(),
                                           distances[i-1]-2450.);
        const bool platform = near != stationDistances.end() && *near <= distances[i]+2450.;
        if (a.structure == b.structure)
            formation(out, a, b, a.structure, platform, overlap, pier);
        else
        {
            formation(out, a, f.origin, a.structure, platform, overlap, pier);
            formation(out, f.origin, b, b.structure, platform, overlap, pier);
            if (a.structure == 2 || b.structure == 2) tunnel(out, f, 120., true);
        }
        while (tie < f.length)
        {
            f.add(out, Finish::Sleeper, tie-f.length*.5, 0., -21.1, 22., 190., 14.);
            tie += TiePitch;
        }
        tie -= f.length;
        while (pole < f.length)
        {
            mast(out, Frame(between(a, b, pole/f.length), a, b));
            pole += MastPitch;
        }
        pole -= f.length;
    }
    std::size_t ordinal = 0;
    for (std::size_t i=0; i<n; ++i)
    {
        if (!stationAt[i]) continue;
        const Point& a = line[i ? i-1 : i];
        const Point& b = line[i+1 < n ? i+1 : i];
        if (std::hypot(b.x-a.x, b.y-a.y) < .1) continue;
        station(out, Frame(line[i], a, b), ordinal++);
    }
    return out;
}
} // namespace EBMInfra
