#pragma once
#include "BTEDirector.h"
namespace bte::ui {
// Logical coordinates, 720 high in landscape. All projected guide markers,
// touch targets, paused panels and gamepad labels share one layout.
struct Point {
    double x=0,y=0;
    Point operator+(Point b)const{return {x+b.x,y+b.y};}
    Point operator-(Point b)const{return {x-b.x,y-b.y};}
    Point operator*(double k)const{return {x*k,y*k};}
    double length()const{return std::sqrt(x*x+y*y);}
};
struct Rect {
    double x=0,y=0,w=0,h=0;
    bool inside(Point p)const{return p.x>=x&&p.x<=x+w&&p.y>=y&&p.y<=y+h;}
    Point centre()const{return {x+w*.5,y+h*.5};}
};
enum class Align : uint8_t { Left, Middle, Right };
enum class Ink : uint8_t { Box, Line, Type, Ring, Dot };
struct Draw {
    Ink kind=Ink::Box;
    Rect box{};
    uint32_t rgb=0;
    double a=1.,r=0.;
    std::string words{};
    Align align=Align::Left;
    bool bold=false;
};
struct Target {
    Rect box;
    Button button;
    int choice=-1;
};
struct Intro {
    bool title=false,unreadable=false;
    int cursor=0,total=0;
    std::string label,when;
    std::string fatal,notice,subtitle;
    bool warning=false;
};
struct Layout {
    double width=1280.,height=720.,units=1.;
    std::vector<Draw> graphics;
    std::vector<Target> buttons;
    void size(double w,double h);
    void render(const World& game,const Director& director,const Intro& status);
    Point stick()const{return {132,height-128};}
    void touch(Point at);
private:
    void box(Rect area,uint32_t rgb,double alpha=1.,double radius=0.);
    void line(Point p,Point q,double size,uint32_t rgb,double alpha=1.);
    void disc(Point p,double r,uint32_t rgb,double alpha=1.);
    void ring(Point p,double r,double size,uint32_t rgb,double alpha=1.);
    void type(Point p,std::string text,double height,double maxW,uint32_t rgb,
              Align a=Align::Left,bool heavy=false,double opacity=1.);
    double paragraph(Point p,const std::string& words,double size,double w,uint32_t c,Align a,int maxRows=4);
    void pad(Rect r,std::string text,Button b,uint32_t fill,uint32_t colour,int row=-1);
    void title(const Intro& status,const Director& d);
    void pause(const World& w,const Director& d);
    void film(const World& w,const Director& d,const Intro& s);
    void subtitle(std::string speaker,std::string words,const Options& o,bool letterbox);
    void overlay(const World& w,const Director& d,const Intro& s);
    void compass(const World& w,const Director& d);
    void collectorCues(const World& w,const Director& d);
    void touchPad(const World& w,const Director& d);
};
struct ContactState {
    int mode=0;
    Point start{},last{};
    Button button=Button::Count;
    int row=-1;
};
struct Glass {
    std::array<ContactState,10> fingers{};
    Point stick{};
    int chosen=-1;
    bool look=false;
    void feed(const Layout& l,Input& input,int index,bool pressed,Point screen,bool pad);
    void release();
};
}
