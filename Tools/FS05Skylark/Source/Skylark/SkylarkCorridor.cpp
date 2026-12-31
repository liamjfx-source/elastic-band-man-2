#include "SkylarkCorridor.h"
#include <algorithm>
#include <cmath>

namespace fs05::skylark {
namespace corridor_detail {
constexpr std::size_t Limit=262144;
constexpr double Skin=.01; // one tenth of a millimetre, touching counts as blocked
double dot(Point a, Point b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
Point low(Point a, Point b) { return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)}; }
Point high(Point a, Point b) { return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)}; }
double unit(double n) { return std::clamp(n,0.,1.); }

bool nearBox(Point a, Point b, const Box& box, double radius) {
    double first=0., last=1.;
    const auto test=[&](double u,double v,double lo,double hi) {
        lo-=radius;
        hi+=radius;
        if (u==v) return u>=lo && u<=hi;
        const double s=(lo-u)/(v-u), t=(hi-u)/(v-u);
        first=std::max(first,std::min(s,t));
        last=std::min(last,std::max(s,t));
        return first<=last;
    };
    return test(a.x,b.x,box.min.x,box.max.x) &&
           test(a.y,b.y,box.min.y,box.max.y) &&
           test(a.z,b.z,box.min.z,box.max.z);
}

double gapSquared(Point a, Point b, Point c, Point d) {
    const Point u=b-a, v=d-c, w=a-c;
    const double uu=dot(u,u), vv=dot(v,v);
    const double uv=dot(u,v), uw=dot(u,w), vw=dot(v,w);
    if (uu<1.e-16 && vv<1.e-16) return dot(w,w);
    double s=0., t=0.;
    if (uu<1.e-16) t=unit(vw/vv);
    else if (vv<1.e-16) s=unit(-uw/uu);
    else {
        const double denom=uu*vv-uv*uv;
        if (denom>1.e-12*uu*vv) s=unit((uv*vw-uw*vv)/denom);
        t=(uv*s+vw)/vv;
        if (t<0.) { t=0.; s=unit(-uw/uu); }
        else if (t>1.) { t=1.; s=unit((uv-uw)/uu); }
    }
    const Point r=w+u*s-v*t;
    return dot(r,r);
}
} // namespace corridor_detail

bool Corridor::route(std::span<const Point> points, double radius, bool loop) {
    using namespace corridor_detail;
    if (!tree.empty()) return false;
    if (invalid || points.size()<(loop ? 3U : 2U) || points.size()>Limit ||
        !std::isfinite(radius) || radius<=0. || radius>1.e6) {
        invalid=true;
        return false;
    }
    const std::size_t count=points.size()-1+(loop?1U:0U);
    if (count>Limit-pieces.size()) { invalid=true; return false; }
    const Point side{radius,radius,radius};
    for (std::size_t i=0;i<count;++i) {
        const auto a=points[i], b=points[(i+1)%points.size()];
        Box extent{low(a,b)-side,high(a,b)+side};
        if (!a.valid() || !b.valid() || !extent.valid()) { invalid=true; return false; }
        if (i==points.size()-1 && (a-b).length()==0.) continue;
        pieces.push_back({a,b,extent,radius});
    }
    return true;
}

bool Corridor::detail(Box bounds) {
    if (!tree.empty()) return false;
    if (invalid || !bounds.valid() || pieces.size()>=corridor_detail::Limit) {
        invalid=true;
        return false;
    }
    pieces.push_back({{}, {},bounds,0.});
    return true;
}

std::size_t Corridor::group(std::size_t begin,std::size_t end) {
    using namespace corridor_detail;
    Box bounds=pieces[begin].bounds;
    for (std::size_t i=begin+1;i<end;++i) {
        bounds.min=low(bounds.min,pieces[i].bounds.min);
        bounds.max=high(bounds.max,pieces[i].bounds.max);
    }
    const auto node=tree.size();
    tree.push_back({bounds,begin,end});
    if (end-begin>6) {
        const Point span=bounds.max-bounds.min;
        const auto mid=begin+(end-begin)/2;
        const auto key=[span](const Piece& p) {
            const Point sum=p.bounds.min+p.bounds.max;
            if (span.z>span.x && span.z>span.y) return sum.z;
            return span.x>=span.y ? sum.x : sum.y;
        };
        std::nth_element(pieces.data()+begin,pieces.data()+mid,pieces.data()+end,
            [&](const Piece& a,const Piece& b){return key(a)<key(b);});
        const auto left=group(begin,mid);
        const auto right=group(mid,end);
        tree[node].left=left;
        tree[node].right=right;
    }
    return node;
}

bool Corridor::seal() {
    if (invalid || pieces.empty() || !tree.empty()) return false;
    group(0,pieces.size());
    return true;
}

bool Corridor::test(std::size_t node, Point start, Point finish, double radius) const {
    using namespace corridor_detail;
    const Node& part=tree[node];
    if (!nearBox(start,finish,part.bounds,radius)) return true;
    if (part.left) return test(part.left,start,finish,radius) && test(part.right,start,finish,radius);
    for (std::size_t i=part.begin;i<part.end;++i) {
        const Piece& item=pieces[i];
        if (!nearBox(start,finish,item.bounds,radius)) continue;
        if (!item.radius) return false;
        // A conservative allowance for almost-parallel very long segments.
        const double limit=radius+item.radius+1.1e-6*(finish-start).length();
        if (gapSquared(start,finish,item.first,item.last)<=limit*limit) return false;
    }
    return true;
}

bool Corridor::clear(Point start, Point finish, double radius) const {
    return !invalid && !tree.empty() && start.valid() && finish.valid() &&
           std::isfinite(radius) && radius>0. && radius<=1.e6 &&
           test(0,start,finish,radius+corridor_detail::Skin);
}
} // namespace fs05::skylark
