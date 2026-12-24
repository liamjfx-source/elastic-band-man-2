#pragma once

#include <cmath>

// Geometry is measured in centimetres relative to the uphill coach, never
// world height. A mountain grade must not turn into an apparent foot gap.
namespace R48Footing
{
struct Reading
{
    double Aisle=1.e6,Window=1.e6,Cushion=1.e6,Top=-1.e6;
    int LeftCount=0,RightCount=0,HipCount=0;
    bool Valid=true;

    void sample(double x,double y,double z)
    {
        if(!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
        {
            Valid=false;
            return;
        }
        if(z>Top)Top=z;
        if(x>=742. && x<786. && y>=29. && y<=80.)
        {
            if(z-127.7<Cushion)Cushion=z-127.7;
            ++HipCount;
        }
        if(x<786. || x>897. || y<9. || y>100. || z>125.)return;
        if(y<54.4)
        {
            if(z-82.<Aisle)Aisle=z-82.;
            ++LeftCount;
        }
        else
        {
            if(z-82.<Window)Window=z-82.;
            ++RightCount;
        }
    }

    bool usable()const
    {
        return Valid && LeftCount>=8 && RightCount>=8 && HipCount>=8 &&
            Top>165. && Top<330. && Aisle>-85. && Window>-85. && std::abs(Cushion)<85.;
    }
};
} // namespace R48Footing
