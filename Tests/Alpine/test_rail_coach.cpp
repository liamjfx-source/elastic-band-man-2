// g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic Tests/Alpine/test_rail_coach.cpp -o /tmp/rail-coach
#include "../../Source/ElasticBandManV2/AlpineRail/RailCoach.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>

namespace
{
using EBMCoach::Box;
using EBMCoach::Finish;
constexpr double Rad = .017453292519943295;
constexpr double Eps = 1.e-6;
void check(bool passes, const char* message)
{
    if (!passes)
    {
        std::fprintf(stderr, "Coach check failed: %s\n", message);
        std::exit(EXIT_FAILURE);
    }
}
bool close(double a, double b) { return std::abs(a-b) < Eps; }

struct Vec
{
    double x, y, z;
    Vec operator-(Vec b) const { return {x-b.x, y-b.y, z-b.z}; }
    double dot(Vec b) const { return x*b.x+y*b.y+z*b.z; }
    Vec cross(Vec b) const { return {y*b.z-z*b.y, z*b.x-x*b.z, x*b.y-y*b.x}; }
};

// Test the rendered orientation, including signed bank and the two slopes.
struct Shape
{
    Box data;
    Vec centre, axes[3], low, high;
    double radius[3];

    explicit Shape(const Box& b) : data(b), centre{b.x,b.y,b.z},
        radius{b.length*.5, b.width*.5, b.height*.5}
    {
        const double cy = std::cos(b.yaw*Rad), sy = std::sin(b.yaw*Rad);
        const double cp = std::cos(b.pitch*Rad), sp = std::sin(b.pitch*Rad);
        const double cr = std::cos(b.roll*Rad), sr = std::sin(b.roll*Rad);
        axes[0] = {cy*cp, sy*cp, sp};
        axes[1] = {cy*sp*sr-sy*cr, sy*sp*sr+cy*cr, -cp*sr};
        axes[2] = axes[0].cross(axes[1]);
        const double x = span({1,0,0}), y = span({0,1,0}), z = span({0,0,1});
        low = {b.x-x, b.y-y, b.z-z};
        high = {b.x+x, b.y+y, b.z+z};
    }
    double span(Vec axis) const
    {
        double sum = 0.;
        for (int i = 0; i < 3; ++i) sum += radius[i]*std::abs(axes[i].dot(axis));
        return sum;
    }
    bool includes(Vec p) const
    {
        for (int i = 0; i < 3; ++i)
            if (std::abs((p-centre).dot(axes[i])) > radius[i]+Eps) return false;
        return true;
    }
    bool blocks(Vec a, Vec b) const
    {
        double first = 0., last = 1.;
        for (int i = 0; i < 3; ++i)
        {
            const double base = (a-centre).dot(axes[i]), slope = (b-a).dot(axes[i]);
            if (std::abs(slope) < Eps)
            {
                if (std::abs(base) > radius[i]) return false;
                continue;
            }
            const double at = -base/slope, half = radius[i]/std::abs(slope);
            first = std::max(first, at-half);
            last = std::min(last, at+half);
            if (first > last) return false;
        }
        return true;
    }
    bool touches(const Shape& other) const
    {
        if (low.x > other.high.x+Eps || low.y > other.high.y+Eps || low.z > other.high.z+Eps ||
            other.low.x > high.x+Eps || other.low.y > high.y+Eps || other.low.z > high.z+Eps)
            return false;
        const auto gap = [&](Vec axis)
        {
            return std::abs((centre-other.centre).dot(axis)) > span(axis)+other.span(axis)+Eps;
        };
        for (Vec a : axes) if (gap(a)) return false;
        for (Vec a : other.axes) if (gap(a)) return false;
        for (Vec a : axes)
            for (Vec b : other.axes)
                if (gap(a.cross(b))) return false;
        return true;
    }
};
using Model = std::vector<Shape>;

void connected(const Model& model, int part)
{
    // Each moving leaf and each coach assembly must form one contact graph.
    std::vector<std::size_t> pending, stack;
    for (std::size_t i = 0; i < model.size(); ++i)
        if (model[i].data.part == part) pending.push_back(i);
    check(!pending.empty(), "missing part");
    stack.push_back(pending.back());
    pending.pop_back();
    while (!stack.empty())
    {
        const std::size_t current = stack.back();
        stack.pop_back();
        for (std::size_t i = 0; i < pending.size(); )
        {
            if (model[current].touches(model[pending[i]]))
            {
                stack.push_back(pending[i]);
                pending[i] = pending.back();
                pending.pop_back();
            }
            else ++i;
        }
    }
    check(pending.empty(), "unattached fitting");
}

void profile(const Model& model)
{
    check(model.size() >= 600 && model.size() <= 1200, "instance budget");
    std::set<int> finishes;
    std::set<int> batches;
    std::array<int,2> seats{};
    std::array<bool,2> ends{};
    int shoes = 0, pinions = 0;
    double width = 0.;
    for (const Shape& s : model)
    {
        const Box& b = s.data;
        for (double v : {b.x,b.y,b.z,b.length,b.width,b.height,b.yaw,b.pitch,b.roll})
            check(std::isfinite(v), "non-finite transform");
        check(b.length > 0. && b.width > 0. && b.height > 0., "non-positive dimension");
        check(b.part >= 0 && b.part <= 6, "invalid group");
        check(s.low.x >= -1730.-Eps && s.high.x <= 1730.+Eps && s.low.z >= -Eps &&
              s.high.z <= 480.+Eps, "longitudinal or vertical clearance");
        if (b.part == 0) check(s.low.x >= 32.-Eps, "A invades articulation");
        if (b.part == 1) check(s.high.x <= -32.+Eps, "B invades articulation");
        width = std::max(width, std::max(s.high.y, -s.low.y));
        check(static_cast<int>(b.finish) >= 0 && static_cast<int>(b.finish) < 13,
              "finish outside native colour table");
        finishes.insert(static_cast<int>(b.finish));
        batches.insert(100*b.part+static_cast<int>(b.finish));
        if (b.finish == Finish::Red && b.z > 180. && b.z < 205.)
            ++seats.at(static_cast<std::size_t>(b.part));
        if (s.high.x > 1600. || s.low.x < -1600.)
        {
            // On the approach to a steeper grade the outer end is below
            // the local tangent. Preserve 16.5 cm over the 7 cm rack.
            check(s.low.z >= 23.5-Eps, "coupler vertical-transition margin");
            if (close(s.high.x, 1730.)) ends[0] = true;
            if (close(s.low.x, -1730.)) ends[1] = true;
        }
        if (s.low.y < 3.9 && s.high.y > -3.9)
        {
            check(s.low.z >= 7.-Eps, "rack intrusion");
            if (close(s.low.z, 7.)) ++pinions;
        }
        if (close(s.high.z, 480.)) ++shoes;
    }
    check(finishes.size() == 13 && close(width, 132.5), "palette or body width");
    check(batches.size() <= 55, "instanced material batch budget");
    check(ends[0] && ends[1], "34.60 metre coupler span");
    check(seats[0] == 52 && seats[1] == 52, "104 individual seat backs");
    check(pinions == 5 && shoes == 12, "rack and overhead interfaces");
    for (double side : {-1.,1.})
    {
        for (double x : {-1405.,-1225.,-90.,90.,1225.,1405.})
        {
            const Vec rail{x, side*53., 0.};
            check(std::any_of(model.begin(), model.end(), [&](const Shape& s)
            { return s.data.finish == Finish::Tyre && s.includes(rail); }), "tyre off rail");
        }
        for (double x : {-1255.,275.,1255.})
            for (double dx : {-7.8,7.8})
                check(std::any_of(model.begin(), model.end(), [&](const Shape& s)
                { return s.includes({x+dx, side*42., 480.}); }), "missed wire");
    }
}

bool moving(int part) { return part >= 2 && part <= 5; }

void entrances(const Model& model)
{
    std::set<int> supported;
    for (const Shape& leaf : model)
    {
        const int part = leaf.data.part;
        if (!moving(part)) continue;
        const double station = part < 4 ? 485. : -485.;
        const double offset = part % 2 ? 90. : -90.;
        const double centre = station+offset*43.5/90.;
        check(leaf.low.x >= centre-43.5-Eps && leaf.high.x <= centre+43.5+Eps &&
              leaf.low.y > 128. && leaf.low.z >= 58.-Eps && leaf.high.z <= 286.+Eps,
              "leaf placement");
        check(leaf.high.x+offset <= station-87. || leaf.low.x+offset >= station+87.,
              "open leaf blocks passage");
        // Linear motion makes the full swept bounds exact for these panels.
        check(leaf.data.yaw == 0. && leaf.data.pitch == 0. && leaf.data.roll == 0.,
              "non-axial door");
        for (const Shape& fixed : model)
        {
            if (moving(fixed.data.part)) continue;
            if (close(fixed.low.z, leaf.high.z) && leaf.low.x+std::min(0.,offset) >= fixed.low.x &&
                leaf.high.x+std::max(0.,offset) <= fixed.high.x &&
                fixed.low.y <= leaf.low.y && fixed.high.y >= leaf.high.y)
                supported.insert(part);
            const bool intrusion =
                leaf.low.x+std::min(0.,offset) < fixed.high.x-Eps &&
                leaf.high.x+std::max(0.,offset) > fixed.low.x+Eps &&
                leaf.low.y < fixed.high.y-Eps && leaf.high.y > fixed.low.y+Eps &&
                leaf.low.z < fixed.high.z-Eps && leaf.high.z > fixed.low.z+Eps;
            check(!intrusion, "obstacle in door sweep");
        }
    }
    check(supported.size() == 4, "continuous overhead guide on each door");
    for (double station : {-485.,485.})
    {
        for (const Shape& fixed : model)
        {
            if (moving(fixed.data.part)) continue;
            check(fixed.low.x >= station+87.-Eps || fixed.high.x <= station-87.+Eps ||
                  fixed.high.y <= 0. || fixed.high.z <= 58.+Eps || fixed.low.z >= 286.-Eps,
                  "cross aisle obstruction");
        }
        for (int side : {-1,1})
            for (int i = -86; i <= 86; ++i)
                check(std::any_of(model.begin(), model.end(), [&](const Shape& s)
                {
                    return moving(s.data.part) == (side > 0) &&
                           s.includes({station+i,side*130.,100.});
                }), "closed leaf discontinuity");
    }
}

void passenger(const Model& model)
{
    for (double end : {-1.,1.})
    {
        for (int i = 0; i <= 1465; ++i)
        {
            const double level = i < 300 || i >= 670 ? 82. :
                i < 373 ? 82.-24.*(i-300)/73. : i < 597 ? 58. : 58.+24.*(i-597)/73.;
            check(std::any_of(model.begin(), model.end(), [&](const Shape& s)
            {
                return s.data.finish == Finish::Floor && s.includes({i*end,0.,level});
            }), "deck seam");
        }
        for (const Shape& s : model)
        {
            if (end>0. && s.high.x>692. && s.low.x<918. &&
                s.high.z>153. && s.low.z<283.)
                for (double side : {-1.,1.})
                    for (int a=-32;a<=32;a+=4)
                        for (int b=-13;b<=19;b+=2)
                        {
                            const double yaw=(side*88.+a)*Rad;
                            check(!s.blocks({805.,side*57.,202.},
                                 {805.+154.*std::cos(yaw),side*57.+154.*std::sin(yaw),
                                  202.+154.*std::tan((b-2.)*Rad)}),"panned window sight line");
                        }
            // The 38 cm radius player can reach the saloon from each door.
            if (s.high.x > -1465. && s.low.x < 1465. && s.high.z > 82.+Eps && s.low.z < 262.)
                check(s.low.y >= 42.5-Eps || s.high.y <= -42.5+Eps, "aisle obstruction");
            for (double dx : {-47.,0.,47.})
                for (double z : {191.,214.,238.})
                    check(!s.blocks({end*805.,17.,213.5},{end*805.+dx,140.,z}),
                          "opaque geometry in scenic sight line");
            for (double side : {-1.,1.})
                for (double u : {-40.,-20.,0.,20.,40.})
                    for (double v : {-24.,-12.,0.,12.,24.})
                        check(!s.blocks({end*805.,side*57.,202.},
                                      {end*805.+4.+u,side*180.,198.+v}),
                              "seated camera obstruction");
            check(!s.blocks({end*805.,89.,216.},{end*805.,145.,216.}), "window-seat view");
            check(!s.blocks({end*441.5,0.,219.},{end*441.5,145.,206.}), "vestibule window");
        }
    }
}
} // namespace

int main(int argc, char** argv)
{
    const auto boxes = EBMCoach::build();
    Model model;
    for (const Box& box : boxes) model.emplace_back(box);
    profile(model);
    for (int i = 0; i < 7; ++i) connected(model, i);
    entrances(model);
    passenger(model);
    if (argc == 2 && std::strcmp(argv[1], "--boxes") == 0)
    {
        for (const Box& b : boxes)
            std::printf("%d %d %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g\n",
                        static_cast<int>(b.finish),b.part,b.x,b.y,b.z,b.length,b.width,b.height,
                        b.yaw,b.pitch,b.roll);
    }
    else std::printf("POLARIS coach passed: %zu boxes, 7 assemblies, 104 seats, 4 sliding leaves\n",
                     boxes.size());
}
