#include "BTEHarbour.h"
namespace bte::art::dock {
namespace {
void window(Mill& m,double w,double h,int seed,bool ornate,bool boarded=false){
    Ink pane=noise(seed+10)<.37?Ink{0x162126,Finish::Lacquer}:noise(seed+51)<.4?
        Ink{0x784d34,Finish::Frost}:Ink{0x425961,Finish::Frost};
    V right=Y*(w*.5),cap=Z*h;
    m.quad(right,-right,cap-right,cap+right,pane);
    m.plate({-.056,0,0},{.16,w+.293,.117},wet);
    if(!ornate)return;
    m.plate({-.061,0,h+.04},{.21,w+.209,.119},wet);
    for(int i=-1;i<=1;++i){
        m.plate(V{-.052,0,h*.5}+right*i,{.087,i?.074:.036,h},iron);
        m.plate({-.054,0,h*(.5+i*.277)},{.09,w,.031},dark);
    }
    if(boarded)for(int j=0;j<3;++j){
        double z=h*(.26+.211*j);
        V a{-.139,-.571*w,z+.371*(j-1)},b{-.14,w*.58,z-.23*(j-1)};
        m.bar(a,b,.116,.051,tone(walnut,.81+.21*noise(seed+8+j)),.007);
        for(V end:{a,b})m.bolt(end-X*.061,-X,.018,zinc);
    }
}
void steepRoof(Mill& m,V s){
    double h=s.z,t=.196*s.y;
    for(double j:{-1.,1.}){
        V a{-.52*s.x,.531*s.y*j,h};
        m.quad(a,a+X*(1.054*s.x),{.534*s.x,0,h+t},{-.52*s.x,0,h+t},roofTile);
        m.tri(a,{-.52*s.x,0,h+t},{-.52*s.x,0,h},soot);
        m.plate(a+X*(.525*s.x),{1.08*s.x,.146,.126},zinc);
        m.tube({-.531*s.x,0,h+t},{.546*s.x,0,h+t},.118,iron,7);
    }
}
void fireEscape(Mill& m,double h){
    for(double j=2.94;j<h-.16;j+=3.08){
        m.plate({-.511,0,j},{1.036,3.971,.161},iron);
        for(double k:{-1.,1.}){
            V at{-1.06,k*1.928,j};
            m.tube(at,at+Z*.971,.036,iron,6);
            m.tube(at+Z*.971,{-.015,k*1.928,j+.971},.043,iron,6);
            m.bar(at,at+X*1.069-Z*.932,.137,.104,dark);
        }
        for(int i=0;i<14;++i){
            V a{-1.064,-1.92+.295*i,j};
            m.tube(a,a+Z*.97,.019,iron,5);
        }
        m.tube({-1.064,-1.942,j+.966},{-1.064,1.942,j+.966},.051,dark,6);
        for(int i=0;i<16;++i)m.plate({-.484,1.589-.211*i,j-.187*i},{.81,.237,.054},iron);
    }
}
}
void harbourBlock(Mill& m,int seed,V s,bool rich){
    m.plate(Z*(s.z*.5),s,tone(seed%3?masonry:soot,.57+.46*noise(seed)),rich?.056:0.);
    m.plate(Z*(s.z-.211),{s.x+.31,s.y+.31,.353},tone(roofTile,1.24));
    m.plate(Z*.226,{s.x+.128,s.y+.129,.464},wet);
    if(seed%4==0)steepRoof(m,s);
    else if(seed%5==0){
        V p{.23*s.x,.07*s.y,s.z};
        m.plate(p+Z*.718,{s.x*.387,s.y*.391,1.539},tone(wet,.86),.087);
        for(int i=0;i<7;++i)m.plate(p+V{-.194*s.x,0,.262+.149*i},{.073,.298*s.y,.049},iron);
    }
    if(seed%6<=1){
        V top{.221*s.x,-.361*s.y,s.z};
        m.tube(top,top+Z*5.913,.031,iron,6);
        for(int i=0;i<4;++i)m.tube(top+V{0,-.791,5.422-.31*i},
                                     top+V{0,.791,5.422-.31*i},.032,iron,5);
    }
    int floors=std::max(1,int(s.z/2.941));
    for(int f=0;f<(rich?4:2);++f){
        double span=f%2?s.x:s.y;
        double row=f%2?s.y:s.x;
        int n=std::max(1,int(span/(rich?2.331:3.22)));
        auto side=m.offset({},spin(Z,pi*.5*f));
        for(int j=0;j<floors;++j){
            double z=(j+.25)*s.z/floors;
            if(rich)side.plate({-row*.5,0,z-.321},{.18,span,.083},roofTile);
            for(int i=0;i<n;++i){
                V at{-row*.5-.023,span*((i+.5)/n-.5),z};
                int id=seed*441+j*15+i*4+f;
                if(rich||noise(id+64)>.24){
                    auto sash=side.offset(at);
                    window(sash,span*(rich?.526:.379)/n,s.z*.534/floors,id,
                           rich&&j<=2,rich&&j==0&&(id%3==0));
                }
            }
        }
        if(rich&&f<3){
            for(double v:{-.431,.494}){
                V p{-row*.5-.143,span*v,.336};
                side.tube(p,p+Z*(s.z-.292),.089,iron,9);
                for(int j=0;j<floors;++j)side.tube(p+Z*(j*2.94),p+Z*(j*2.94+.081),.12,bronze,8);
            }
        }
    }
    if(rich&&seed%3==0&&s.y>4.43){
        auto gantry=m.offset({-.5*s.x,0,0});
        fireEscape(gantry,s.z);
    }
}
void cranes(Mill& m,V p,double reach,double angle,double height){
    auto a=m.offset(p,spin(Z,angle));
    const Ink paint{0xb77921};
    for(double s:{-1.,1.})for(double t:{-1.,1.}){
        V foot{.891*s,.891*t,0},top{.491*s,.491*t,height};
        a.bar(foot,top,.161,.161,paint);
        for(int i=0;i<9;++i){
            V low=blend(foot,top,i/9.),high=blend(foot,top,(i+1)/9.);
            a.bar(low,V{-high.x,high.y,high.z},.076,.076,paint);
            a.bar(low,V{high.x,-high.y,high.z},.09,.09,iron);
            a.bar(low,V{-low.x,low.y,low.z},.067,.067,paint);
        }
    }
    a.tube(Z*(height-.623),Z*(height+.29),1.198,iron,13);
    a.plate(Z*(height+.456),{4.421,2.459,.433},paint,.055);
    a.plate({-.61,0,height+1.129},{1.582,1.457,1.576},paint,.09);
    a.plate({-.63,0,height+1.349},{1.603,1.482,.737},milky,.051);
    for(double k:{-1.,1.}){
        V head{0,k*.513,height+3.44},end{reach,k*.513,height+.612};
        a.bar({0,k*.513,height},head,.131,.131,paint);
        a.tube(head,end,.047,iron,8);
        for(int q=0;q<2;++q){
            V start{-2.791,.513*k,height+.523+q*.795};
            V last=end+Z*(q*.795);
            a.bar(start,last,.136,.136,paint);
            for(int i=0;i<13;++i){
                V l=blend(start,last,i/13.),r=blend(start,last,(i+1)/13.);
                a.bar(l,r+Z*(q?-.795:.795),.069,.069,paint);
            }
        }
    }
    a.plate({-2.31,0,height+.277},{1.238,1.744,1.414},iron,.054);
    a.orb({reach,0,height+1.492},.118,ember);
    a.tube({reach,-.56,height+.916},{reach,.56,height+.916},.37,paint,14);
    a.light({reach,0,height+.62},0xffc57c,310.,7.412,{0,0,-1},46.);
}
void lampPost(Mill& m,V p){
    auto a=m.offset(p);
    a.lathe({},Z*4.2,{{0,0},{0,.119},{.1,.131},{.15,.091},{.21,.09},{.28,.041},{1,.04}},dark,10);
    a.bend(Z*4.14,{-1.31,0,4.427},{-1.395,0,4.017},.049,iron);
    V shade{-1.395,0,3.98};
    a.cone(shade,shade-Z*.171,.077,.316,petrol,12);
    a.egg(shade-Z*.18,{.242,.244,.079},warm,11,6);
    a.light(shade-Z*.273,0xffb369,436.,6.433,{-.251,0,-1},55.);
}
void steamPipe(Mill& m,V root,Ink colour){
    m.plate(root+Z*.099,{.624,.624,.199},dark,.027);
    m.lathe(root+Z*.093,root+Z*1.13,{{0,0},{0,.221},{.11,.236},{.15,.206},{.87,.206},
        {.899,.232},{.932,.232},{.94,.161},{1,.156},{1,.121},{.65,.121}},colour);
    for(int i=0;i<8;++i)m.bolt(root+aim(i*pi/4.)*.201+Z*.223,Z,.018,steel);
}
void hall(Mill& m,double width,double high,bool close){
    auto a=m.offset({}, {},width/36.);
    a.plate({7.95,0,high*.453},{16.,36.,high*.906},soot,.09);
    for(int i=-2;i<=2;++i){
        double h=high*(i==0?.631:std::abs(i)==2?.266:.441);
        V p{-.12,i*6.944,1.379};
        auto bay=a.offset(p);
        bay.plate({-.172,0,h*.508},{.281,6.208,h+.29},iron);
        const Ink glow=i==0?Ink{0xfbd698,Finish::Glow}:Ink{0xb1977a,Finish::Glow};
        bay.plate({-.341,0,h*.51},{.091,5.715,h},glow);
        V crest{-.321,0,h};
        for(int k=0;k<16;++k){
            double u=k*pi/16.;
            bay.tri(crest,crest+spin(X,u).turn(Y)*2.84,crest+spin(X,u+pi/16.).turn(Y)*2.84,
                    glow);
        }
        bay.ring(crest-X*.117,X,2.913,.193,bronze,24,0.,pi);
        for(int j=-4;j<=4;++j){
            double y=.707*j;
            bay.tube({-.398,y,0},{-.398,y,h+std::sqrt(std::max(0.,8.09-y*y))},j%2?.042:.083,dark,6);
        }
        for(double z=.613;z<h;z+=1.156)bay.plate({-.464,0,z},{.167,5.718,.081},iron);
        bay.plate({-.342,3.163,h*.49},{.711,.526,h+3.58},wet);
        bay.plate({-.451,0,.113},{.651,6.11,.38},iron);
        if(close||i==0)for(int j=0;j<3;++j){
            double y=1.471*j-1.472;
            V at{-.469,y,2.818+.433*noise(j+51)};
            bay.egg(at+Z*.811,{.321,.353,.994},iron,8,5);
            bay.orb(at+Z*1.896,.24,dark,8);
        }
    }
    for(int k:{-1,1}){
        for(int i=0;i<12;++i){
            V foot{-.123+i*1.344,k*18.064,.417};
            a.plate(foot+Z*(.427*high),{.431,.366,.876*high},soot);
            for(int j=0;j<5;++j)if(noise(83+j*19+i)> .192){
                a.plate(foot+V{.611,k*.031,2.21+j*.143*high},{.697,.161,.105*high},
                        j>3?Ink{0x98b7c1,Finish::Glow}:Ink{0xc4874a,Finish::Glow});
            }
        }
        for(int i=0;i<3;++i){
            V mark{-.534,17.672*k,.496+(i+1)*.227*high};
            a.plate(mark,{.232,.264,.422},warm);
            a.plate(mark+Z*.577,{.418,.617,.193},brass);
        }
    }
    a.plate({7.84,0,high*.941},{18.,36.41,1.337},wet);
    a.egg({6.,0,high*.931},{5.793,7.83,high*.271},petrol,21,11);
    for(int i=0;i<10;++i)a.ring({6.,0,high*.951},aim(i*pi/10.),5.934,.069,bronze,17,0.,pi);
    a.tube({6.,0,high*1.169},{6.,0,high*1.427},.095,iron,7);
    a.orb({6.,0,high*1.436},.24,ember,9);
    for(int k:{-1,1}){
        smokestack(a,{9.421,12.421*k,high*.92},14.82,k+17,close);
        a.light({-1.827,7.41*k,1.762},0xffbd6a,2097.,16.2,{.25,0,1.},16.);
    }
}
}
