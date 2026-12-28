#include "R48Footing.h"
#include <cassert>
#include <limits>

int main()
{
    R48Footing::Reading Reading;
    assert(!Reading.usable());
    Reading.sample(760.,52.,233.);
    for(int i=0;i<8;++i)
    {
        Reading.sample(840.,40.,82.-.35+i*.01);
        Reading.sample(841.,65.,82.+8.7+i*.01);
        Reading.sample(769.,53.,127.7-1.3+i*.01);
    }
    // Outside either foot volume or too high. A shell trim, arm and seat
    // side should not skew the actual low measurements.
    Reading.sample(920.,40.,72.);
    Reading.sample(840.,-20.,52.);
    Reading.sample(805.,56.,145.);
    assert(Reading.usable() && Reading.LeftCount==8 && Reading.RightCount==8);
    assert(Reading.Top==233. && std::abs(Reading.Aisle+.35)<1.e-6);
    assert(std::abs(Reading.Window-8.7)<1.e-6 && std::abs(Reading.Cushion+1.3)<1.e-6);
    Reading.sample(810.,55.,std::numeric_limits<double>::quiet_NaN());
    assert(!Reading.usable());
}
