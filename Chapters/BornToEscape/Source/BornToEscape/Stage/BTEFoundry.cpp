#include "BTEFoundry.h"
namespace bte::art {
Ink tone(Ink ink,double scale){
    auto value=[&](int shift){return uint32_t(clamp(double((ink.rgb>>shift)&255u)*scale,0,255))<<shift;};
    return {value(16)|value(8)|value(0),ink.finish};
}
Axes along(V up){
    V z=up.unit(),x=(std::abs(z.z)<.87?Z:Y).cross(z).unit();
    return {x,z.cross(x),z};
}
Axes spin(V axis,double angle){
    V k=axis.unit();double c=std::cos(angle),s=std::sin(angle);
    auto turn=[&](V v){return v*c+k.cross(v)*s+k*(k.dot(v)*(1.-c));};
    return {turn(X),turn(Y),turn(Z)};
}
Mill::Mill(SetPieces& all,const char* title,int quality):parts(all),group(all.size()),detail(quality){
    parts.emplace_back();batch().name=title;
}
Mill Mill::newPart(const char* name,Driver driver,bool shadow)const{
    Mill m(parts,name,detail);m.local=local;
    m.batch().animate=std::move(driver);m.batch().casts=shadow;return m;
}
Mill Mill::offset(V p,Axes basis,double scale)const{
    Mill m=*this;m.local=local*Transform{p,basis,scale};return m;
}
void Mill::light(V pos,uint32_t tint,double lumens,double range,V dir,double coneAngle,bool shadow){
    if(detail<1)return;
    batch().lights.push_back({local.point(pos),tint,lumens,range*local.scale,
                              local.basis.turn(dir).unit(),coneAngle,shadow});
}
uint32_t Mill::vert(Mesh& m,V p,V n,V tangent,double u,double v,Ink ink)const{
    auto& a=m.vertices;
    a.push_back({local.point(p),local.basis.turn(n),local.basis.turn(tangent),u,v,ink.rgb});
    return uint32_t(a.size()-1);
}
void Mill::face(Mesh& mesh,uint32_t a,uint32_t b,uint32_t c,uint32_t d){
    auto& i=mesh.indices;i.insert(i.end(),{a,b,c,a,c,d});
}
void Mill::cloth(int nx,int ny,double width,double height,Ink ink,
                 const std::function<V(double,double)>& at,bool period){
    if(nx<1||ny<1)return;
    Mesh& mesh=batch().sections[ink.finish];
    size_t stride=size_t(nx+1);
    std::vector<V> pts(stride*(ny+1));
    for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i)
        pts[j*stride+i]=at(double(i)/nx,double(j)/ny);
    for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i){
        int prev=i?i-1:period?nx-1:0;
        int next=i==nx?period?1:nx:i+1;
        V u=pts[j*stride+next]-pts[j*stride+prev];
        V v=pts[std::min(j+1,ny)*stride+i]-pts[std::max(j-1,0)*stride+i];
        V n=u.cross(v).unit();
        if(n.len2()<.8)n=along(u.len2()>.00001?u:X).y;
        auto k=vert(mesh,pts[j*stride+i],n,u.len2()>1.e-12?u.unit():along(n).x,
                    width*double(i)/nx,height*(1.-double(j)/ny),ink);
        if(i&&j)face(mesh,k-nx-2,k-nx-1,k,k-1);
    }
}
void Mill::quad(V a,V b,V c,V d,Ink ink,bool tile){
    auto& m=batch().sections[ink.finish];V t=(b-a).unit(),n=t.cross(d-a).unit();
    if(n.len2()<.5)return;
    double w=tile?distance(a,b):1.,h=tile?distance(a,d):1.;
    auto i=vert(m,a,n,t,tile?0.:1.,h,ink);
    vert(m,b,n,t,tile?w:0.,h,ink);vert(m,c,n,t,tile?w:0.,0,ink);vert(m,d,n,t,tile?0.:1.,0,ink);
    face(m,i,i+1,i+2,i+3);
}
void Mill::tri(V a,V b,V c,Ink ink){
    auto& m=batch().sections[ink.finish];V t=(b-a).unit(),n=t.cross(c-a).unit();
    if(n.len2()<.5)return;
    auto i=vert(m,a,n,t,0,0,ink);
    vert(m,b,n,t,distance(a,b),0,ink);vert(m,c,n,t,0,distance(a,c),ink);
    m.indices.insert(m.indices.end(),{i,i+1,i+2});
}
void Mill::plate(V p,V size,Ink ink,double round){
    V d=size*.5;
    if(std::min({d.x,d.y,d.z})<.00001)return;
    double r=detail?std::min({round,d.x*.9,d.y*.9,d.z*.9}):0.;
    // Sub-millimetre joins and engraved trim survive as flat faces on
    // compact devices. Keep full round-overs on the forms held in the hand.
    if(detail==1&&r*local.scale<.016)r=0.;
    const std::array<V,3> dir{X,Y,Z};
    const double dims[3]={d.x,d.y,d.z};
    for(int k=0;k<3;++k)for(double side:{-1.,1.}){
        double w=dims[(k+1)%3],h=dims[(k+2)%3];
        V n=dir[k]*side,a=dir[(k+1)%3]*side,b=dir[(k+2)%3];
        V c=p+n*dims[k];
        if(r<=0.){
            quad(c-a*w-b*h,c+a*w-b*h,c+a*w+b*h,c-a*w+b*h,ink);
            continue;
        }
        auto& m=batch().sections[ink.finish];uint32_t start=uint32_t(m.vertices.size());
        double xs[]={-w,-w+r,w-r,w},ys[]={-h,-h+r,h-r,h};
        for(int j=0;j<4;++j)for(int i=0;i<4;++i){
            V delta=n+a*double((i==3)-(i==0))+b*double((j==3)-(j==0));
            V normal=delta.unit(),pt=c+a*xs[i]+b*ys[j]+(normal-delta)*r;
            vert(m,pt,normal,(a-normal*normal.dot(a)).unit(),xs[i]+w,h-ys[j],ink);
            if(i&&j){
                uint32_t v=start+j*4+i;face(m,v-5,v-4,v,v-1);
            }
        }
    }
}
void Mill::bar(V a,V b,double width,double depth,Ink ink,double bevel){
    auto f=offset((a+b)*.5,along(b-a));f.plate({},{width,depth,distance(a,b)},ink,bevel);
}
void Mill::lathe(V a,V b,std::initializer_list<Profile> list,Ink ink,int count){
    V z=(b-a).unit();if(z.len2()<.5||list.size()<2)return;
    double span=distance(a,b);
    auto basis=along(z);
    int n=std::max(3,detail?count:std::min(count,8));
    if(detail==1){
        double maximum=0;
        for(auto profile:list)maximum=std::max(maximum,profile.r*local.scale);
        int cap=maximum<.022?5:maximum<.06?7:maximum<.12?10:maximum<.41?14:26;
        n=std::min(n,cap);
    }
    auto& m=batch().sections[ink.finish];
    Profile last=*list.begin();
    for(auto it=list.begin()+1;it!=list.end();++it){
        Profile now=*it;
        if(last.r+now.r<1.e-6){last=now;continue;}
        double rise=(now.z-last.z)*span,dr=now.r-last.r;
        if(std::abs(rise)+std::abs(dr)<1.e-9)continue;
        if(rise==0.&&(last.r==0.||now.r==0.)){
            // A flat end uses one centre and n perimeter samples. The UV
            // frame is planar so there is no repeated seam or zero-area fan.
            double r=std::max(last.r,now.r);
            V centre=a+z*(now.z*span),normal=dr>0.?-z:z;
            uint32_t base=vert(m,centre,normal,basis.x,r,r,ink);
            for(int i=0;i<n;++i){
                double theta=2.*pi*i/n;
                double x=r*std::cos(theta),y=r*std::sin(theta);
                V pt=centre+basis.x*x+basis.y*y;
                vert(m,pt,normal,basis.x,r+x,dr>0.?r+y:r-y,ink);
            }
            for(int i=0;i<n;++i){
                auto u=base+1+i,v=base+1+(i+1)%n;
                if(dr>0.)std::swap(u,v);
                m.indices.insert(m.indices.end(),{base,u,v});
            }
            last=now;continue;
        }
        for(int i=0;i<=n;++i){
            double theta=2.*pi*i/n;
            V tangent=basis.turn({-std::sin(theta),std::cos(theta),0});
            V radial=tangent.cross(z),normal=(radial*rise-z*dr).unit();
            double u=theta*std::max(last.r,now.r);
            auto v=vert(m,a+z*(last.z*span)+radial*last.r,normal,tangent,u,-last.z*span-last.r,ink);
            vert(m,a+z*(now.z*span)+radial*now.r,normal,tangent,u,-now.z*span-now.r,ink);
            if(i){
                if(last.r>0)m.indices.insert(m.indices.end(),{v-2,v,v+1});
                if(now.r>0)m.indices.insert(m.indices.end(),{v-2,v+1,v-1});
            }
        }
        last=now;
    }
}
void Mill::tube(V a,V b,double radius,Ink ink,int n){cone(a,b,radius,radius,ink,n);}
void Mill::cone(V a,V b,double r1,double r2,Ink ink,int n){
    lathe(a,b,{{0,0},{0,r1},{1,r2},{1,0}},ink,n);
}
void Mill::egg(V p,V r,Ink ink,int n,int m){
    if(detail==0){n=std::min(n,8);m=std::min(m,5);}
    if(detail==1){
        double scale=std::max({r.x,r.y,r.z})*local.scale;
        bool skin=ink.finish==Finish::Skin;
        n=std::min(n,skin?12:scale<.021?5:scale<.11?8:scale<.415?11:18);
        m=std::min(m,skin?7:scale<.021?3:scale<.11?5:scale<.415?7:10);
    }
    auto& layer=batch().sections[ink.finish];
    for(int j=0;j<=m;++j){
        double v=pi*(double(j)/m-.5);
        for(int i=0;i<=n;++i){
            double a=2.*pi*i/n;
            V dir{std::cos(v)*std::cos(a),std::cos(v)*std::sin(a),std::sin(v)};
            V normal=V{dir.x/r.x,dir.y/r.y,dir.z/r.z}.unit(),t=V{-r.x*std::sin(a),r.y*std::cos(a),0}.unit();
            uint32_t k=vert(layer,p+V{r.x*dir.x,r.y*dir.y,r.z*dir.z},normal,t,a*r.x,-v*r.z,ink);
            if(i>0&&j>0){
                if(j>1)layer.indices.insert(layer.indices.end(),{k-n-2,k-n-1,k});
                if(j<m)layer.indices.insert(layer.indices.end(),{k-n-2,k,k-1});
            }
        }
    }
}
void Mill::orb(V p,double r,Ink ink,int n){egg(p,{r,r,r},ink,n,std::max(4,n*2/3));}
void Mill::line(const std::vector<V>& path,double radius,Ink ink,int n,bool loop){
    int count=int(path.size());if(count<2)return;
    // When a wrist reaches a guide exactly, that span momentarily vanishes.
    // Only build tube frames from distinct consecutive points.
    for(int i=1;i<count+int(loop);++i){
        if((path[i%count]-path[i-1]).len2()>1.e-14)continue;
        std::vector<V> unique;
        for(auto p:path)if(unique.empty()||(p-unique.back()).len2()>1.e-14)unique.push_back(p);
        if(loop&&unique.size()>1&&(unique.front()-unique.back()).len2()<=1.e-14)unique.pop_back();
        if(unique.size()>=size_t(2+int(loop)))line(unique,radius,ink,n,loop);
        return;
    }
    if(detail==0)n=std::min(n,5);
    if(detail==1)n=std::min(n,radius*local.scale<.018?4:6);
    auto& m=batch().sections[ink.finish];V side{};double alongLen=0.;
    for(int i=0;i<count+int(loop);++i){
        V p=path[i%count],prev=path[(i+count-1)%count],next=path[(i+1)%count];
        V d=(((i||loop)?(p-prev).unit():V{})+((i<count-1||loop)?(next-p).unit():V{})).unit();
        if(d.len2()<.5)d=(p-prev).unit();
        if(!i||std::abs(side.dot(d))>.998)side=along(d).x;
        side=(side-d*side.dot(d)).unit();V other=d.cross(side);
        if(i)alongLen+=distance(p,prev);
        for(int j=0;j<=n;++j){
            double a=2.*pi*j/n;V norm=side*std::cos(a)+other*std::sin(a);
            uint32_t k=vert(m,p+norm*radius,norm,d.cross(norm),a*radius,-alongLen,ink);
            if(i&&j)face(m,k-n-2,k-n-1,k,k-1);
        }
    }
}
void Mill::bend(V start,V ctrl,V end,double r,Ink ink,int samples){
    std::vector<V> pts;for(int i=0;i<=samples;++i)pts.push_back(lerpPoint(start,ctrl,end,double(i)/samples));
    line(pts,r,ink,7);
}
void Mill::ring(V p,V axis,double r,double width,Ink ink,int n,double start,double stop){
    auto b=along(axis);std::vector<V> pts;
    bool full=std::abs(stop-start-2.*pi)<.00001;
    if(detail==0)n=std::min(n,14);
    if(detail==1)n=std::min(n,r*local.scale<.049?9:r*local.scale<.128?13:24);
    for(int i=0;i<n+int(!full);++i){
        double a=blend(start,stop,double(i)/n);pts.push_back(p+(b.x*std::cos(a)+b.y*std::sin(a))*r);
    }
    line(pts,width,ink,7,full);
}
void Mill::bolt(V p,V n,double r,Ink ink){
    if(!detail&&r<.022)return;
    if(detail==1&&r*local.scale<.021){
        tube(p,p+n*(r*1.23),r,ink,5);return;
    }
    tube(p,p+n*(r*.43),r*1.17,dark,8);
    tube(p+n*r*.41,p+n*r*1.25,r,ink,6);
    if(detail>1&&r>=.012)tube(p+n*r*1.24,p+n*r*1.31,r*.38,dark,6);
}
void Mill::stripe(V p,V a,V b,double w,double h,Ink color,double pitch){
    a=a.unit();b=b.unit();V n=a.cross(b);
    quad(p-a*w*.5-b*h*.5,p+a*w*.5-b*h*.5,p+a*w*.5+b*h*.5,p-a*w*.5+b*h*.5,black);
    for(double x=-w*.5;x+pitch<w*.5+.001;x+=pitch){
        V corner=p+a*x-b*h*.5+n*.002;
        quad(corner,corner+a*pitch*.51,corner+a*pitch+b*h,corner+a*pitch*.49+b*h,color);
    }
}
Budget budget(const SetPieces& parts){
    Budget b;
    for(auto& p:parts){
        b.lights+=p.lights.size();b.dynamic+=p.animate?1:0;
        for(auto& [k,m]:p.sections){
            ++b.batches;b.vertices+=m.vertices.size();b.triangles+=m.indices.size()/3;
        }
    }
    return b;
}
}
