#pragma once

#include <cmath>
#include <initializer_list>
#include <vector>

// Portable visual LOD. Units are cm from the train centre at railhead height.
// Box sizes are full dimensions. Apply FRotator(pitch, yaw, roll) in degrees.
// Parts 2/4 move -90 cm and 3/5 move +90 cm in the coach frame, before pose.
namespace EBMCoach
{
enum class Finish
{
    Orange, Silver, Skirt, Charcoal, Window, Metal, Tyre, White, Red, Seat, Door, Floor, Light
};

struct Box
{
    Finish finish;
    int part;
    double x, y, z, length, width, height, yaw, pitch, roll;
};

namespace detail
{
using F = Finish;
constexpr double Degrees = 57.2957795130823208768;

struct Builder
{
    std::vector<Box>& boxes;

    void box(F paint, int part, double x, double y, double z, double length,
             double width, double height, double yaw = 0., double pitch = 0.,
             double roll = 0.) const
    {
        boxes.push_back({paint, part, x, y, z, length, width, height, yaw, pitch, roll});
    }

    // The local +X axis of an Unreal rotator points in the given direction.
    void link(F paint, int part, double x0, double y0, double z0,
              double x1, double y1, double z1, double width, double height) const
    {
        const double dx = x1 - x0, dy = y1 - y0, dz = z1 - z0;
        const double planar = std::hypot(dx, dy);
        box(paint, part, (x0+x1)*.5, (y0+y1)*.5, (z0+z1)*.5,
            std::hypot(planar, dz), width, height, std::atan2(dy, dx)*Degrees,
            std::atan2(dz, planar)*Degrees);
    }

    // Top corners meet the two horizontal decks exactly. The centre of each
    // ramp is offset below the walking surface along its own normal.
    void ramp(int part, double x0, double z0, double x1, double z1) const
    {
        const double dx = x1-x0, dz = z1-z0;
        const double pitch = std::atan(dz/dx);
        box(F::Floor, part, (x0+x1)*.5+4.5*std::sin(pitch), 0.,
            (z0+z1)*.5-4.5*std::cos(pitch), std::hypot(dx, dz), 246., 9.,
            0., pitch*Degrees);
    }

    void decks(int part, int end) const
    {
        box(F::Floor, part, end*166., 0., 77.5, 268., 246., 9.);
        ramp(part, end*300., 82., end*373., 58.);
        box(F::Floor, part, end*485., 0., 53.5, 224., 246., 9.);
        ramp(part, end*597., 58., end*670., 82.);
        box(F::Floor, part, end*1068.5, 0., 77.5, 797., 246., 9.);
        box(F::Skirt, part, end*485., 0., 43., 224., 244., 12.);
        for (int side : {-1, 1})
        {
            box(F::Metal, part, end*485., side*127.75, 53.5, 174., 9.5, 9.);
            box(F::Charcoal, part, end*485., side*128., 43., 174., 9., 12.);
            box(F::Light, part, end*485., side*129.75, 290., 170., 3.5, 4.);
        }
    }

    void leaf(int part, double centre, int side, int slide) const
    {
        // These are external sliding leaves. No fixed wall occupies their
        // aperture or sweep. Both ends use the same absolute slide direction.
        const double x = centre + 43.5*slide;
        const double y = side*130.4;
        auto panel = [&](F paint, double offset, double z, double w, double h)
        {
            box(paint, part, x+slide*offset, y, z, w, 3.2, h);
        };
        panel(F::Tyre, -42., 172., 3., 228.);
        panel(F::Door, 1.5, 99., 84., 82.);
        panel(F::Charcoal, 1.5, 143., 84., 6.);
        panel(F::Door, 1.5, 280., 84., 12.);
        panel(F::Door, 39.5, 210., 8., 128.);
        panel(F::Charcoal, -36.5, 210., 8., 128.);
        panel(F::Charcoal, 32.5, 210., 6., 128.);
        panel(F::Window, -1.5, 265., 62., 18.);
        box(F::Metal, part, x+1.5*slide, side*132.25, 64., 84., .5, 6.);
        box(F::Red, part, x-29.*slide, side*132.25, 127., 8., .5, 8.);
    }

    void windows(int part, int end, int side, bool inner) const
    {
        const double begin = inner ? 32. : 572.;
        const double last = inner ? 398. : 1467.;
        auto strip = [&](F paint, double a, double b, double low, double high)
        {
            box(paint, part, end*(a+b)*.5, side*125.5, (low+high)*.5, b-a, 5., high-low);
        };
        // The skirt is cut up at each truck to reveal the wheel profiles.
        strip(F::Skirt, begin, last, 66., 88.);
        strip(F::Skirt, inner ? 134. : begin, inner ? last : 1180., 37., 66.);
        if (!inner) strip(F::Skirt, 1450., last, 37., 66.);
        strip(F::Orange, begin, last, 88., 134.);
        strip(F::Silver, begin, last, 134., 146.);
        strip(F::Charcoal, begin, last, 146., 153.);
        strip(F::Charcoal, begin, last, 285., 296.);
        strip(F::Silver, begin, last, 296., 308.);

        // Keep real openings even on devices with only opaque materials.
        // Tinted upper sliders form the dark transoms above the sight line.
        constexpr double InnerEnds[] = {54., 205., 365.};
        constexpr double OuterEnds[] = {603., 734., 876., 1018., 1160., 1302., 1440.};
        const double* edges = inner ? InnerEnds : OuterEnds;
        const int count = inner ? 2 : 6;
        strip(F::Charcoal, begin, edges[0], 153., 285.);
        strip(F::Charcoal, edges[count], last, 153., 285.);
        for (int i = 0; i < count; ++i)
        {
            const double a = edges[i] + (i == 0 ? 0. : 6.);
            const double b = edges[i+1] - (i+1 == count ? 0. : 6.);
            if (i != 0) strip(F::Charcoal, a-12., a, 153., 285.);
            strip(F::Window, a, b, 264., 285.);
            strip(F::Charcoal, a, b, 259., 264.);
            // Fine inner reveal catches the light along each lower edge.
            strip(F::Window, a, b, 153., 157.);
            for (double corner : {a, b})
                box(F::Charcoal, part, end*corner, side*125.5, 157., 9., 5.4, 9., 0., 45.);
        }
        const double cover = inner ? 242. : 1082.;
        box(F::Skirt, part, end*cover, side*128.23, 63., 74., .46, 35.);
        box(F::Metal, part, end*cover, side*128.23, 80.8, 74., .46, .6);
    }

    void flank(int part, int end, int side) const
    {
        windows(part, end, side, true);
        windows(part, end, side, false);
        box(F::Charcoal, part, end*485., side*125.5, 291., 174., 5., 10.);
        box(F::Silver, part, end*485., side*125.5, 302., 174., 5., 12.);
        // A continuous overhead guide supports both leaves at full travel.
        box(F::Tyre, part, end*485., side*130., 287., 358., 4., 2.);
        for (int slide : {-1, 1})
        {
            const int moving = (end > 0 ? 2 : 4) + (slide > 0 ? 1 : 0);
            leaf(side > 0 ? moving : part, end*485., side, slide);
        }
    }

    void pair(int part, int end, int side, double station, int forward) const
    {
        const double x = end*station, f = end*forward, y = side*82.;
        // One common seat pan and twin individual head pads. Keep 85 cm
        // between the banks for the current 76 cm player capsule.
        box(F::Metal, part, x+f*22., y, 98., 18., 29., 32.);
        box(F::Seat, part, x+f*32., y, 121., 45., 79., 14.);
        link(F::Seat, part, x+f*12., y, 118., x+f*5., y, 186., 79., 11.);
        for (int position : {-1, 1})
            box(F::Red, part, x+f*6., y+position*20., 194., 13., 37., 19., 0., f*6.);
    }

    void saloon(int part, int end, int side) const
    {
        pair(part, end, side, 729.4, -1);
        for (int i = 0; i < 5; ++i)
        {
            const double start = 734.+142.1*i;
            pair(part, end, side, start+2.7, 1);
            pair(part, end, side, start+139.4, -1);
            box(F::White, part, end*(start+71.05), side*108., 146., 30., 30., 4.);
        }
        if (side == end)
        {
            pair(part, end, side, 52.6, 1);
            for (double x : {142., 292.})
                box(F::Metal, part, end*x, side*118., 123., 5., 5., 82.);
            box(F::Orange, part, end*217., side*118., 165., 154., 6., 5.);
        }
        else
        {
            for (double x : {109.7, 194.3, 278.9}) pair(part, end, side, x, -1);
        }
        for (double x : {384., 586.})
        {
            box(F::Orange, part, end*x, side*70., 181.5, 5., 5., 247.);
            box(F::Silver, part, end*x, side*97.75, 150., 5., 50.5, 5.);
        }
        // Open overhead shelves, brackets, soft cases and a reading strip.
        box(F::Metal, part, end*1089., side*104., 257., 714., 38., 5.);
        box(F::Light, part, end*1089., side*88., 253.5, 710., 6., 2.);
        for (int i = 0; i <= 5; ++i)
            box(F::Silver, part, end*(734.+142.1*i), side*91., 282.25, 4., 4., 45.5);
        for (int i = 0; i < 3; ++i)
        {
            const double x = 805.+284.2*i+side*14.;
            box(i == 1 ? F::Red : F::Seat, part, end*x, side*104., 269.5, 60., 30., 20.);
            box(F::Charcoal, part, end*x, side*104., 280.5, 16., 4., 2.);
        }
        box(F::Light, part, end*740., side*46., 303.5, 1360., 9., 3.);
    }

    void cab(int part, int end) const
    {
        // Local +Y is the driver's side at either end. Return corners use
        // angled strips to continue the body bands round the raked nose.
        auto slab = [&](F paint, double x, double y, double z, double l, double w,
                        double h, double pitch = 0.)
        {
            box(paint, part, end*x, end*y, z, l, w, h, 0., end*pitch);
        };
        slab(F::Floor, 1546., 0., 77.5, 158., 246., 9.);
        slab(F::Charcoal, 1469., 0., 193.5, 4., 246., 223.);
        slab(F::Charcoal, 1641., 0., 121., 59., 174., 65.);
        slab(F::Skirt, 1648., 0., 72., 88., 171., 40.);
        slab(F::Metal, 1689., 0., 82., 20., 168., 18.);
        for (int side : {-1, 1})
        {
            const int s = end*side;
            slab(F::Skirt, 1546., 125.5*side, 62.5, 158., 5., 51.);
            slab(F::Charcoal, 1546., 125.*side, 192., 158., 4., 208.);
            // Tuck the upper edges of six short enamel sections behind the
            // silver slope. Their bottom edges stay flush with the skirt.
            for (int j = 0; j < 6; ++j)
            {
                const double h = 52.-5.*(j+.5);
                slab(F::Orange, 1467.+(j+.5)*158./6., side*128., 88.+h*.5,
                     158./6., 2., h);
            }
            link(F::Silver, part, end*1468., s*128.5, 140., end*1624., s*128.5,
                 110., 3.4, 12.);
            slab(F::Window, 1547., side*128., 237., 122., 2., 98.);
            for (double x : {1486., 1608.})
                for (double z : {188., 286.})
                    slab(F::Charcoal, x, side*128.1, z, 9., 2.6, 9., 45.);
            slab(F::Silver, 1546., side*125.5, 302., 158., 5., 12.);
            link(F::Charcoal, part, end*1622., s*124., 199., end*1670., s*85.,
                 199., 8., 216.);
            link(F::Window, part, end*1629., s*124., 237., end*1672., s*89.,
                 237., 3., 98.);
            link(F::Silver, part, end*1623., s*127., 110., end*1675., s*86.,
                 110., 4., 12.);
            link(F::Orange, part, end*1623., s*127., 98., end*1677., s*86.,
                 98., 4., 12.);
            link(F::Silver, part, end*1623., s*127., 302., end*1670., s*85.,
                 302., 4., 12.);
            link(F::Orange, part, end*1618., s*116., 315., end*1667., s*79.,
                 315., 20., 16.);
            link(F::Orange, part, end*1618., s*108., 328., end*1666., s*74.,
                 328., 20., 15.);
            link(F::Orange, part, end*1617., s*99., 339., end*1664., s*68.,
                 339., 22., 11.);
            link(F::Skirt, part, end*1623., s*123., 71., end*1690., s*83.,
                 71., 15., 42.);
            link(F::Tyre, part, end*1625., s*117., 38., end*1680., s*84.,
                 38., 24., 24.);
            link(F::Charcoal, part, end*1644., s*120., 70., end*1683., s*97.,
                 70., 4., 22.);
            link(F::Light, part, end*1648., s*120., 73., end*1659., s*113.5,
                 73., 4., 10.);
            link(F::Red, part, end*1669., s*107.5, 71., end*1677., s*103.,
                 71., 4., 8.);
        }
        slab(F::Charcoal, 1671., 0., 200., 7., 176., 218., 3.3);
        slab(F::Window, 1673., 31., 237., 3., 108., 98., 3.3);
        slab(F::Window, 1673., -71., 229., 3., 31., 92., 3.3);
        slab(F::Orange, 1677.5, -71., 133., 3., 33., 74., 3.3);
        for (double y : {-23., 85.})
            for (double z : {188., 286.})
                box(F::Charcoal, part, end*(1673.9+(237.-z)*.058), end*y, z,
                    3.2, 9., 9., 0., end*3.3, 45.);
        slab(F::Silver, 1680., 22., 110., 3., 134., 12.);
        slab(F::Orange, 1681., 0., 97.5, 3., 174., 13.);
        slab(F::Silver, 1676., -43., 203., 3., 4., 194., 3.3);
        slab(F::Silver, 1671., 22., 302., 3., 135., 12.);
        slab(F::Tyre, 1679., 40., 170., 9., 8., 8.);
        link(F::Tyre, part, end*1682., end*40., 170., end*1678., end*79.,
             242., 3., 3.);
        link(F::Charcoal, part, end*1679., end*56., 201., end*1675., end*93.,
             270., 3., 3.);
        slab(F::Orange, 1643., 0., 321., 57., 174., 31.);
        slab(F::Orange, 1654., 0., 327., 44., 147., 37.);
        slab(F::Charcoal, 1677., 0., 327., 6., 138., 29.);
        slab(F::Light, 1681., 0., 335., 2., 125., 4.);
        slab(F::Window, 1681., 0., 323., 2., 120., 13.);
        // Automatic coupler and train lines, out to the 17.30 m datum.
        slab(F::Charcoal, 1639., 0., 47., 45., 37., 12.);
        slab(F::Metal, 1650., 0., 36., 72., 20., 19.);
        slab(F::Tyre, 1695., 0., 37., 30., 30., 25.);
        // Leave 23.5 cm above the railhead at the outer face so the rack
        // can rise beneath the long overhang on a change of gradient.
        slab(F::Metal, 1717.5, 0., 38., 23., 49., 29.);
        slab(F::Charcoal, 1727., 9., 38., 6., 25., 17.);
        slab(F::Red, 1714., -30., 30., 17., 11., 9.);
    }

    void collector(int part, double x, int fold) const
    {
        for (int side : {-1, 1})
        {
            const double y = side*42., elbow = x+fold*66.;
            for (double dx : {-11., 56.})
                box(F::Window, part, x+dx*fold, y, 353., 12., 32., 6.);
            box(F::Metal, part, x+26.*fold, y, 357.5, 95., 31., 3.);
            link(F::Charcoal, part, x, y, 359., elbow, y, 417., 6., 4.);
            for (int fork : {-1, 1})
                link(F::Metal, part, elbow, y+fork*5., 417., x, y+fork*5., 475., 3., 3.);
            box(F::Tyre, part, elbow, y, 417., 5., 15., 5.);
            box(F::Metal, part, x, y, 475.5, 20., 15., 4.);
            for (double dx : {-7.8, 7.8})
                box(F::Tyre, part, x+dx, y, 478.75, 4., 48., 2.5);
        }
    }

    void roof(int part, int end) const
    {
        box(F::White, part, end*828.5, 0., 308., 1592.6, 246., 6.);
        box(F::Orange, part, end*828.5, 0., 330.5, 1593., 202., 39.);
        for (int side : {-1, 1})
        {
            box(F::Orange, part, end*828.5, side*125.5, 311., 1593., 5., 6.);
            box(F::Orange, part, end*828.5, side*122., 325., 1593., 32., 6.,
                0., 0., side*67.);
            box(F::Orange, part, end*828.5, side*109., 343.8, 1593., 20., 6.,
                0., 0., side*27.);
            box(F::Skirt, part, end*840., side*76., 352., 1568., 11., 4.);
            for (int i = 0; i < 7; ++i)
                box(F::Metal, part, end*(125.+230.*i), side*76., 354.7, 6., 11., 1.4);
        }
        box(F::Charcoal, part, end*1569., 0., 358., 138., 126., 16.);
        for (int j = 0; j < 6; ++j)
            box(F::Metal, part, end*(1512.+9.*j), 0., 367.5, 5., 116., 3.);
        for (int side : {-1, 1})
        {
            box(F::Skirt, part, end*1599., side*30., 367.75, 47., 47., 3.5);
            box(F::Tyre, part, end*1599., side*30., 368.5, 39., 39., 1.8, 45.);
        }
        collector(part, end*1255., -end);
        if (end > 0) collector(part, 275., 1);
    }

    void truck(int part, double centre) const
    {
        // Four intersecting diameters give an octagonal tyre with a flat
        // running face at Z=0. The tiny axial steps prevent surface flicker.
        for (int dir : {-1, 1})
        {
            const double x = centre+dir*90.;
            box(F::Metal, part, x, 0., 35.25, 13., 158., 13.);
            // Four driven pinion housings and one central brake pinion.
            const bool pinion = part != 6 || dir < 0;
            box(F::Charcoal, part, x, 0., 35.25, 58., 18., pinion ? 56.5 : 46.);
            for (int side : {-1, 1})
            {
                for (int i = 0; i < 4; ++i)
                    box(F::Tyre, part, x, side*53., 35.25, 70.5, 10.+.3*i,
                        29.20, 0., i*45.);
                box(F::Skirt, part, x, side*65., 35.25, 26., 14., 26., 0., 45.);
                box(F::Metal, part, x, side*80., 35.25, 18., 17., 18.);
            }
        }
        box(F::Charcoal, part, centre, 0., 68., 122., 157., 10.);
        for (int side : {-1, 1})
        {
            box(F::Skirt, part, centre, side*76., 52., 217., 15., 17.);
            box(F::Tyre, part, centre, side*79., 62., 73., 18., 13.);
        }
    }

    void joint() const
    {
        // Sleeve behind the ends of both articulated shells. An underlap
        // below the deck hides the wedge that opens on the outside of bends.
        box(F::Floor, 6, 0., 0., 77.5, 64., 222., 9.);
        box(F::Charcoal, 6, 0., 0., 76., 102., 221., 10.);
        box(F::Tyre, 6, 0., 0., 315.5, 102., 238., 23.);
        for (int side : {-1, 1})
        {
            box(F::Tyre, 6, 0., side*117.3, 178., 102., 12.6, 254.);
            for (int i = -2; i <= 2; ++i)
                box(F::Charcoal, 6, i*12., side*124.5, 194., 5., 5., 266.);
        }
        truck(6, 0.);
    }

    void half(int part, int end) const
    {
        decks(part, end);
        for (int side : {-1, 1})
        {
            flank(part, end, side);
            saloon(part, end, side);
        }
        cab(part, end);
        roof(part, end);
        truck(part, end*1315.);
        box(F::Charcoal, part, end*914., 0., 54., 474., 170., 38.);
        box(F::Skirt, part, end*237., 0., 55., 115., 188., 36.);
    }
};
} // namespace detail

inline std::vector<Box> build()
{
    std::vector<Box> boxes;
    boxes.reserve(1200);
    const detail::Builder builder{boxes};
    builder.half(0, 1);
    builder.half(1, -1);
    builder.joint();
    return boxes;
}
} // namespace EBMCoach
