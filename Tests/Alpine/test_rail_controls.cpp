// Portable service replay and rejection probes for the native input test.
// No keyboard, controller, Unreal HUD or game window is present in this test.
#include "RailData.h"
#include "RailTickets.h"
#include "R48Controls.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace R48Controls;
    using namespace EBMAlpine;
    const auto Line=EBMRailData::makeLine();
    for(int fps:{10,30,60,120,165,240})
    {
        Service S;
        EBMRailTickets::HomeTicket Pass{true,-1};
        int P=0,D=5,Cash=4,View=0;
        bool Hidden=false;
        assert(S.start(Line));
        auto Leave=[&](){
            const int Prior=S.boardedAt();
            const auto Code=Pass.leave(S,Cash,true);
            if(Code==Result::DoorsShut)return;
            assert(Code==Result::Accepted);
            P=S.station();
            D=Pass.prefer(P,Prior==P?(P==5?0:5):Prior,Cash);
            View=0;
            Hidden=false;
        };
        for(const auto& Aim:Steps)
        {
            switch(Aim.Input)
            {
                case Action::KeyRight:do{D=(D+1)%6;}while(D==P);break;
                case Action::PadLeft:do{D=(D+5)%6;}while(D==P);break;
                case Action::TileOne:D=1;break;
                case Action::TilePeak:D=5;break;
                case Action::DragOff:case Action::KeyHome:break;
                case Action::PadWait:case Action::KeyWait:
                    assert(S.waitFor(P,D,true)==Result::Accepted);break;
                case Action::PanelBoard:case Action::PanelUse:case Action::KeyBoard:
                case Action::PadUse:case Action::KeyUse:
                    if(S.riding())Leave();
                    else if(Pass.offer(P,D,Cash)==EBMRailTickets::Offer::Reserved)
                        D=0;
                    else if(Pass.board(S,P,D,Cash,true,true)==Result::Accepted)P=-1;
                    break;
                case Action::PadSkip:case Action::KeySkip:
                    assert(S.skip()==Result::Accepted);Leave();break;
                case Action::KeyView:case Action::PadView:++View;break;
                case Action::KeyHide:case Action::PadShow:Hidden=!Hidden;break;
                case Action::KeyCall:case Action::PanelCall:case Action::PadCall:
                    assert(S.nextCall()==Result::Accepted);break;
                case Action::Depart:
                    assert(clockStep(S,Aim.Input));break;
            }
            for(int i=0;i<fps/4+2;++i)S.advance(1./fps);
            assert(matches(Aim,S,P,D,Cash,Pass.pausedAt,View,Hidden));
            assert(!matches(Aim,S,P+1,D,Cash,Pass.pausedAt,View,Hidden));
            assert(!matches(Aim,S,P,D+1,Cash,Pass.pausedAt,View,Hidden));
            assert(!matches(Aim,S,P,D,Cash+2,Pass.pausedAt,View,Hidden));
            assert(!matches(Aim,S,P,D,Cash,Pass.pausedAt+1,View,Hidden));
            assert(!matches(Aim,S,P,D,Cash,Pass.pausedAt,View+1,Hidden));
            assert(!matches(Aim,S,P,D,Cash,Pass.pausedAt,View,!Hidden));
        }
        assert(!S.riding() && S.station()==0 && S.arrivals()==10 && Cash==0 && Pass.pausedAt==-1);
    }
    std::printf("PASS %d input expectations at 6 rates, 6 state corruptions per step. Portable only.\n",Count);
}
