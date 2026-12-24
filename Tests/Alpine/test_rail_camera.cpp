// Tests the same damping, angle limits and orbit used by the native controller.
#include "RailCamera.h"
#include "RailData.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string_view>

namespace
{
using namespace EBMRailCamera;
long checks=0;
void test(bool value,const char* what)
{
    ++checks;
    if (!value) {std::fprintf(stderr,"Camera failed: %s\n",what);std::exit(1);}
}
bool close(double a,double b){return std::abs(a-b)<1.e-7;}
void rest(const Head& h)
{
    test(close(h.pitch(),0.) && close(h.yaw(),0.),"angles at rest");
    test(close(h.fov(0),87.) && close(h.fov(1),87.) && close(h.fov(2),61.)
          && close(h.fov(3),78.) && close(h.fov(4),84.),"stock fields of view");
    for (int d:{-1,1})
        test((h.offset(d)-Position{-2350.*d,-1560.,775.}).length()<1.e-7,"orbit at rest");
}
void limits()
{
    Head h;
    rest(h);
    const double bad=std::numeric_limits<double>::quiet_NaN();
    for (int i=0;i<600;++i)
    {
        h.input(0,0.,0.,0.,.11,-.13,.14,1./60.);
        h.input(0,0.,bad,1.,1.,1.,1.,.1);
        h.input(0,1.,1.,1.,1.,1.,1.,-1.);
        h.input(9,1.,1.,1.,1.,1.,1.,.1);
        h.advance(.02);
        h.advance(bad);
    }
    rest(h);
    h.input(0,2.,4.,3.,0.,0.,0.,.01);
    Head other=h;
    h.advance(.4);
    for (int i=0;i<48;++i) other.advance(1./120.);
    test(close(h.yaw(),other.yaw()) && close(h.pitch(),other.pitch()) &&
         close(h.fov(0),other.fov(0)),"damping independent of sampling rate");
    for (int view:{0,1,3,4})
    for (int sign:{1,-1})
    {
        h.reset();
        h.input(view,sign*4800.,-sign*3800.,20.,0.,0.,0.,.02);
        h.advance(5.);
        test(close(h.yaw(),sign*(view==4?12.:32.)),"yaw stops");
        test(close(h.pitch(),view==4?sign*11.:sign>0?19.:-13.),"pitch stops");
        test(close(h.fov(view),view==4?49.:view==3?42.:32.),"zoom in");
        h.input(view,0.,0.,-100.,0.,0.,0.,.02);
        h.advance(5.);
        test(close(h.fov(view),view==4?84.:view==3?78.:87.),"zoom out");
        h.reset();
        rest(h);
    }
}
void orbit()
{
    const auto track=EBMRailData::makeLine();
    test(track.ready,"rail data");
    for (int way:{1,-1})
    {
        Head h;
        Position last=h.offset(way);
        // Continuous full rotations across the -180/180 discontinuity.
        for (int n=0;n<=36000;++n)
        {
            const double u=(way>0?n:36000-n)/36000.;
            const double s=track.stop.front()+(track.stop.back()-track.stop.front())*u;
            const auto pose=track.centre(s);
            h.input(Head::Chase,0.,0.,0.,1.,std::sin(n*.02),std::cos(n*.007),1./60.);
            h.advance(1./60.);
            const auto offset=h.offset(way);
            test(offset.finite() && offset.length()>2050. && offset.length()<2930. &&
                 offset.z>95. && (offset-last).length()<150.,"bounded smooth orbit");
            test(h.fov(2)>=45. && h.fov(2)<=61.,"exterior field of view");
            last=offset;
            const double a=pose.yaw/DegPerRad,p=pose.pitch/DegPerRad;
            const double x=offset.x*std::cos(p)-offset.z*std::sin(p);
            const auto camera=pose.point+Position{
                x*std::cos(a)-offset.y*std::sin(a),x*std::sin(a)+offset.y*std::cos(a),
                200.+offset.z*std::cos(p)+offset.x*std::sin(p)};
            for (bool front:{true,false})
            {
                const auto car=track.coach(s,front);
                for (double along:{100.,815.,1610.})
                    test((camera-car.platform((front?1.:-1.)*along,0.,200.)).length()>330.,
                         "unobstructed orbit does not enter either coach");
            }
        }
    }
}
void composition(bool write,bool fitted=false)
{
    const Position eye=Head::seatEye(fitted),window=Head::window(1.,true);
    test((Head::window(-1.,true)-Head::window(-1.,false)).length()==0.,"opposite window unchanged");
    test(close(window.y-Head::window(1.,false).y,35.),"occupied window clears passenger");
    for (int k=0;k<=8;++k)
    {
        Head h;
        h.input(Head::Seat,0.,0.,k,0.,0.,0.,1./60.);
        h.advance(4.);
        const Position focus=h.seatFocus(fitted);
        const double distance=(focus-eye).length();
        test(fitted?(distance>150. && distance<165.):(distance>165. && distance<180.),"eye spacing");
        test(close(focus.x,790.-23.*k/8.) &&
             close(focus.z,fitted?166.5+27.5*k/8.:168.+31.*k/8.),
             "lift focus with zoom");
        if (write)
            std::printf("%.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",
                eye.x,eye.y,eye.z,focus.x,focus.y,focus.z,h.fov(Head::Seat),Head::seatAspect,
                window.x,window.y,window.z);
        h.reset();
        test(close(h.seatFocus(fitted).z,fitted?166.5:168.) && close(h.fov(Head::Seat),84.),"composed reset");
    }
}
void rays()
{
    for (int side:{-1,1})
    for (int yaw=-32;yaw<=32;yaw+=4)
    for (int pitch=-13;pitch<=19;pitch+=2)
    {
        Head h;
        h.input(side>0?0:1,yaw/.22,-pitch/.22,0.,0.,0.,0.,1./60.);
        h.advance(4.);
        const double a=(side*88.+h.yaw())/DegPerRad,b=(-2.+h.pitch())/DegPerRad;
        std::printf("%d %.8f %.8f %.8f\n",side,154.*std::cos(a),154.*std::sin(a),154.*std::tan(b));
    }
}
}
int main(int argc,char** argv)
{
    if (argc==2 && std::string_view(argv[1])=="--rays") {rays();return 0;}
    if (argc==2 && std::string_view(argv[1])=="--framing") {composition(true);return 0;}
    if (argc==2 && std::string_view(argv[1])=="--fitted") {composition(true,true);return 0;}
    limits();
    composition(false);
    composition(false,true);
    orbit();
    std::printf("Camera passed %ld checks over 72002 bidirectional poses\n",checks);
}
