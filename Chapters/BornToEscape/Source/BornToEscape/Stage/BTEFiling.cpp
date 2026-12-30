#include "BTETesting.h"
namespace bte::art::testhall {
// This print documents the bridge and three lights. The only likeness of
// Experiment 001 is the owner's skeletal asset, including on security screens.
void drawing(Mill& m,V p,V right,V up,double h){
    V x=right*h,y=up*h;V n=up.cross(right).unit()*.00031;
    auto at=[&](double a,double b,double near){return p+x*a+y*b+n*near;};
    auto frame=[&](double x0,double y0,double x1,double y1,int index,Ink paint){
        m.quad(at(x0,y0,index),at(x0,y1,index),at(x1,y1,index),at(x1,y0,index),paint);
    };
    frame(-.686,-.594,.686,.517,0,sheet);
    frame(-.64,-.448,.64,.473,1,{0x47453a,Finish::Paper});
    frame(-.64,-.447,.64,-.231,2,{0x757062,Finish::Paper});
    for(int j=-7;j<=7;++j){
        double start=j*.083-.035;
        frame(start,-.248,start+.074,-.198+noise(j+143)*.079,3,tone(iron,.79));
    }
    for(double k:{-1.,1.}){
        frame(k*.41-.04,-.313,k*.41+.04,.171,4,bronze);
        frame(k*.41-.045,.17,k*.41+.045,.196,4,peel);
        V a=at(k*.41,.176,5),b=at(0,-.067,5);
        m.bend(a,at(.29*k,-.042,5),b,.011*h,peel,9);
        m.tube(a,at(k*.602,-.142,5),.007*h,peel,6);
    }
    frame(-.616,-.147,.61,-.107,6,peel);
    for(int j=-1;j<=1;++j){
        V a=at(0,-.085,8),b=at(.249*j,.398-.063*(j!=0),8);
        m.tube(a,b,.0091*h,cream,5);m.orb(b,.021*h,cream,6);
    }
    m.type("FREEDOM",at(0,-.52,7),right,up,h*.075,iron);
}
void print(Mill& m,V p,bool desk){
    auto frame=m.newPart("Found photograph",[p](const Cue& c){
        double lift=c.p().photo?1.:0.;
        return Transform{V{-.036,0,.072}*lift}*about(p,Y,-.38*lift);
    });
    auto w=frame.offset(p,spin(Y,desk?.655:.13));
    w.plate({.005,0,0},{.014,.298,.249},oak,.006);
    drawing(w,-X*.003,Y,Z,.209);
    if(!desk){
        m.plate(p+X*.178,{.346,.29,.015},iron);
        m.plate(p+V{.323,0,-.067},{.047,.291,.152},walnut);
    }
}
namespace {
void files(Mill& m,int number){
    m.plate({.419,0,1.458},{.081,2.317,2.913},walnut);
    for(int k=-1;k<=1;++k)m.plate({0,k*1.118,1.478},{.954,.059,2.956},oak,.007);
    for(int i=0;i<7;++i){
        V shelf{.01,0,.067+.47*i};
        m.plate(shelf,{.983,2.274,.062},tone(walnut,1.23),.006);
        m.plate(shelf-X*.501,{.028,2.29,.047},bronze);
        if(i==6)continue;
        for(int j=0;j<2;++j){
            V base=shelf+V{-.097,(j-.5)*1.126,.031};
            int serial=number*13+i*2+j;
            if(serial%3==1){
                for(int a=0;a<2;++a){
                    V at=base+V{0,(a-.5)*.538,.156};
                    m.plate(at,{.654,.497,.31},tone(peel,.77+.1*a),.008);
                    m.plate(at+Z*.138,{.675,.518,.058},oak,.009);
                    m.plate(at-X*.33,{.021,.249,.122},sheet);
                    m.plate(at-X*.342,{.011,.121,.032},bronze);
                }
            }else{
                int n=serial%2?7:9;
                for(int a=0;a<n;++a){
                    double h=.261+.129*noise(serial*49+a);
                    V pt=base+V{0,.108*(a-4),h*.5};
                    m.plate(pt,{.537,.103,h},tone(a%2?jade:walnut,.52+noise(a+serial)*.92),.006);
                    for(double z:{-.124,.128})m.plate(pt+V{-.271,0,z*h/.351},{.011,.1,.012},peel);
                    m.plate(pt+V{-.277,0,.016},{.012,.074,.131},tone(sheet,.94));
                }
            }
        }
    }
    label(m,{-.512,.01,2.894},"FILE / "+std::to_string(100+number),.054,cream);
}
void spoolDeck(Mill& m){
    V p{3.843,-3.465,1.302};
    auto body=m.offset(p,spin(Z,-pi*.5));
    brassFrame(body,{.051,0,0},{.187,.864,.622},teal);
    for(double k:{-1.,1.}){
        V pos{3.843+.201*k,-3.392,1.416};
        auto drive=m.newPart("Magnetic spool",[pos](const Cue& c){
            return about(pos,Y,c.p().record?c.t*2.87:0.);
        });
        drive.tube(pos-Y*.028,pos+Y*.005,.142,iron,20);
        drive.tube(pos+Y*.007,pos+Y*.033,.098,copper,20);
        drive.ring(pos+Y*.036,Y,.145,.012,steel,23);
        for(int j=0;j<3;++j)drive.tube(pos+Y*.036,pos+Y*.036+spin(Y,2.*pi*j/3.).turn(X)*.144,.014,brass,8);
        drive.bolt(pos+Y*.035,Y,.027,zinc);
        m.tube(pos+Z*.111,pos+Z*.111-X*.401*k,.004,black,5);
    }
    for(int i=0;i<5;++i)body.plate({-.068,.053*i-.134,-.118},{.076,.044,.077},i==3?red:cream,.006);
    label(body,{-.053,0,-.236},"NIGHT SHIFT",.033,cream);
}
void ledger(Mill& m){
    V origin=archiveFile;
    auto spread=m.offset(origin,spin(Y,-.321));
    m.plate(origin+V{.102,0,-.041},{.472,.721,.076},walnut,.013);
    spread.plate({.046,0,.024},{.491,.693,.043},tone(walnut,.55),.007);
    for(double k:{-1.,1.}){
        auto book=spread.offset({.043,k*.163,.061},spin(X,k*.061));
        book.plate({},{.467,.315,.037},sheet,.004);
        book.tube({-.219,-k*.151,.022},{.209,-k*.151,.022},.004,peel,7);
        if(k<0){
            drawing(book,{.029,0,.026},Y,X,.192);
            book.type("NIGHT / 7",{-.143,0,.025},Y,X,.021,bronze);
        }else{
            book.type("001",{.168,0,.024},Y,X,.069,red);
            book.type("HE WAVED",{.088,0,.022},Y,X,.022,iron);
            for(int i=0;i<6;++i){
                double length=.103+noise(i+72)*.138;
                book.plate({.042-i*.023,.114-length*.5,.022},{.002,length,.001},bronze);
            }
            book.type("RESET",{-.135,.047,.023},Y,X,.032,dark);
            book.bar({-.157,-.061,.025},{-.112,.116,.025},.005,.003,red);
            book.type("NO",{-.182,-.077,.024},Y,X,.033,red);
        }
    }
    spread.ring({.176,-.282,.081},Y,.041,.003,brass,24);
    auto seen=m.newPart("Archive seal",[](const Cue& c){return hide(!c.p().archive);});
    seen.plate({7.121,-.257,1.071},{.103,.239,.004},peel);
    seen.type("001",{7.121,-.257,1.074},Y,X,.044,red);
}
}
void records(Mill& m){
    for(int i=0;i<3;++i)for(int k:{-1,1}){
        auto shelf=m.offset({4.11+i*3.14,k*4.1,0},spin(Z,k*pi*.5));
        files(shelf,2*i+(k>0));
    }
    spoolDeck(m);
    station(m,{7.52,-.31,0},2.82,.894,walnut);
    drawer(m,{7.068,-.311,.68},1.01,.581,walnut,false);
    drawer(m,{7.068,.657,.68},.721,.58,walnut,false);
    drawer(m,{7.068,-1.283,.68},.721,.58,walnut,false);
    ledger(m);print(m,{7.127,.759,1.084},true);
    V j{7.072,-1.398,1.072};
    m.plate(j+V{.181,0,-.064},{.353,.514,.075},walnut,.009);
    for(int k:{-1,1})m.tube(j+V{.081,k*.199,-.079},j+V{.081,k*.199,.049},.022,brass);
    for(int k=0;k<3;++k){
        V a=j+V{.081,-.199,k*.014},b=j+V{.081,.199,k*.014};
        m.ring((a+b)*.5,Z,.206,.005,loops[k],28);
    }
    gauge(m,j+V{.256,0,.121},.104,.427);
    m.tube(j+V{.271,0,-.086},j+V{.271,0,.082},.027,bronze);
    articulated(m,{7.819,.564,.966},true);
    // Green banker lamp. Light source sits under a rolled opaque shade.
    V p{7.81,-.581,.967};
    m.lathe(p,p+Z*.097,{{0,0},{0,.123},{.32,.119},{.45,.081},{.76,.068},{1,.038}},brass,19);
    m.tube(p+Z*.081,p+Z*.486,.018,brass,10);
    m.bend(p+Z*.481,p+Z*.744,p+V{-.261,0,.732},.018,brass,12);
    V bulb=p+V{-.26,0,.661};
    m.lathe(bulb-Y*.205,bulb+Y*.205,{{0,.08},{.04,.11},{.96,.11},{1,.08}},
        {0x196e49,Finish::Lacquer},23);
    m.egg(bulb-Z*.086,{.067,.159,.051},warm,12,6);
    for(double k:{-1.,1.})m.ring(bulb+Y*(k*.18),Y,.108,.007,brass,16);
    m.light(bulb-Z*.15,0xffcf86,93.,1.95,{-.35,0,-1},46.,true);
    notepad(m,{7.52,.563,.963});teacup(m,{7.298,.272,.964});
    for(int j=0;j<4;++j){
        V pt{7.685,-.948,.967+j*.046};
        auto stack=m.offset(pt,spin(Z,.09*std::sin(j*17.)));
        stack.plate({},{.364,.243,.044},j%2?teal:walnut,.006);
        stack.plate({0,-.12,0},{.334,.005,.033},sheet);
    }
}
}
