#pragma once
// A continuous colour field across adjacent ground faces in the optional
// landscape edition. Values in display-space bytes, converted to linear in UE.
#include "R48SurfaceFormat.h"
#include <algorithm>
#include <cmath>

namespace R48Scree
{
struct Colour {double red,green,blue;};

inline double ease(double a, double b, double value)
{
    const double t=std::clamp((value-a)/(b-a),0.,1.);
    return t*t*(3.-2.*t);
}

inline Colour lerp(Colour a,Colour b,double t)
{
    return {a.red+(b.red-a.red)*t,a.green+(b.green-a.green)*t,a.blue+(b.blue-a.blue)*t};
}

inline Colour evaluate(const R48Surface::Vertex& v)
{
    const double x=v.x*.01,y=v.y*.01,z=2800.+v.z*.01;
    const double up=v.nz/32760.;
    const double aspect=v.ny/32760.;
    // Contour variation is continuous across changes in terrain density.
    const double ridge=.45*std::sin(x*.011+y*.007+z*.015)+.31*std::cos(z*.036-x*.018)
                       +.24*std::sin(x*.049-y*.032);
    const double seam=.46*std::sin(z*.152+y*.084)+.31*std::cos(x*.136-y*.114)
                      +.23*std::sin(z*.265-x*.136+y*.113);
    const double ledge=ease(.53,.88,up+.066*ridge+.053*seam);
    const double forest=ease(1680.,1930.,z+76.*ridge)*(1.-ease(1975.,2250.,z+46.*seam));
    const double frost=ease(2030.,2450.,z-126.*ridge-103.*aspect+66.*seam);
    const double drift=ease(2500.,3380.,z+184.*ridge+120.*seam);
    const Colour rock=lerp({71.,68.,70.},{153.,143.,134.},.46+.34*seam+.13*ridge);
    const Colour meadow=lerp({94.,106.,78.},{152.,160.,108.},.55+.31*ridge+.14*seam);
    const Colour understorey=lerp({54.,75.,63.},{104.,123.,86.},.52+.25*seam+.22*ridge);
    const Colour pasture=lerp(meadow,understorey,forest);
    const Colour ice=lerp({157.,178.,193.},{219.,231.,241.},.55+.23*ridge+.19*seam);
    const Colour snow=lerp(ice,{239.,243.,247.},drift*.67);
    const double rocks=ease(.49,.78,up+.075*seam+.065*aspect+.09*drift);
    return lerp(lerp(rock,pasture,ledge),snow,frost*rocks);
}
} // namespace R48Scree
