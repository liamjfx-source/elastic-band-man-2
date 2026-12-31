#include "BTEFoundry.h"
namespace bte::art {
namespace {
// Original rail-yard signwriter's alphabet. Stroke chains on a six by nine cell.
std::string_view letter(char c){
    constexpr std::string_view capitals[]={
        "090320406369 0666", "09005061635404 5465685909", "6150100108195968",
        "09004062674909", "60000969 0454", "600009 0454","61501001081959686535",
        "0009 6069 0464", "0060 3039 0969","0060 5058391907",
        "0009 6006 2469","000969","0900356069","09006960","105061685919080110",
        "09005061645505","105061685919080110 3669","09005061635404 3469",
        "615010010314546568591908","0060 3039","000819596860","003960",
        "0009356960","0069 6009","003539 6035","00600969"};
    constexpr std::string_view numbers[]={
        "105061685919080110 0762","023039 0969","02105061630969","005061635464685909 2454",
        "5059 500666","6000045465685909","6050210308195968655404","006019",
        "145463615010010314 1405081959686554","096665611001031464"};
    if(c>='A'&&c<='Z')return capitals[c-'A'];
    if(c>='0'&&c<='9')return numbers[c-'0'];
    switch(c){
    case '-':return "0464";case '/':return "6009";case '+':return "0464 3137";
    case '!':return "3036 3839";case '.':return "3839";case '\'':return "3032";
    case ':':return "3233 3637";case '>':return "006409";case '<':return "600469";
    default:return "";
    }
}
}
void Mill::type(std::string_view str,V centre,V right,V up,double h,Ink ink,double squeeze){
    if(h<=0||str.empty())return;
    V u=right.unit(),v=up.unit(),n=u.cross(v);double step=h/9.,half=step*.61;
    double left=-.5*(8.6*(str.size()-1)+6.);
    for(char c:str){
        V prior{};bool fresh=true;auto path=letter(c);
        for(size_t i=0;i<path.size();){
            if(path[i]==' '){fresh=true;++i;continue;}
            if(i+1>=path.size())break;
            int x=path[i++]-'0',y=path[i++]-'0';
            V next=centre+u*((left+x)*step*squeeze)+v*((4.5-y)*step);
            if(!fresh){
                V dir=(next-prior).unit(),pad=dir*half*.75,off=dir.cross(n)*half;
                quad(prior-pad-off,next+pad-off,next+pad+off,prior-pad+off,ink);
            }
            fresh=false;prior=next;
        }
        left+=8.6;
    }
}
}
