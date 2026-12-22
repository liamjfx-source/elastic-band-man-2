#include "EBMArcadeRules.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace EBMRivercrestArcade;
int main()
{
    Run R;
    for(unsigned S=1;S<=300;++S)
    {
        R.Start(Game::Timing,0.,S);
        for(int I=0;I<5;++I)
        {
            const double T=R.Since+R.TargetCentre()/(1.12+I*.27);
            assert(std::abs(R.Cursor(T)-R.TargetCentre())<.000001);
            R.Press(0,T);
        }
        assert(R.State==Phase::Result&&R.Score==750&&R.Rounds==5);
        R.Press(0,3.9); assert(R.Score==750);
        R.Start(Game::Memory,12.,S);
        for(int I=3;I<=8;++I)
        {
            assert(R.Light(R.Since+.50)==R.Pattern[0]);
            R.Press(R.Pattern[0],R.Since+.1);
            assert(R.Index==0);
            R.Tick(R.Since+.45+I*.69);
            for(int J=0;J<I;++J)
            {
                const double At=R.Since+.1+J*.11;
                R.Press(R.Pattern[J],At);
            }
        }
        assert(R.State==Phase::Result&&R.Score==1470&&R.Rounds==6);
        R.Start(Game::Memory,5.,S);R.Tick(8.);
        R.Press((R.Pattern[0]+1)%4,8.1);
        assert(R.State==Phase::Result&&R.Misses==1);
        R.Start(Game::Memory,5.,S); R.Tick(8.);R.Tick(17.1);
        assert(R.State==Phase::Result);
        R.Start(Game::Targets,50.,S);
        for(int I=0;I<16;++I)
        {
            int Last=R.Lit;R.Press(Last,50.+I*.15);
            assert(R.Lit!=Last&&R.Lit>=0&&R.Lit<=3);
        }
        assert(R.Score==800&&R.Rounds==16);
        R.Press((R.Lit+1)%4,53.);assert(R.Score==790&&R.Misses==1);
        R.Tick(57.);assert(R.Misses==2);
        R.Tick(68.);assert(R.State==Phase::Result);
        R.Press(R.Lit,68.5);assert(R.Score==790);
    }
    std::cout<<"ARCADE_RULES_PASS 300 seeds, timing 5 stops, memory 3-8 steps and misses/timeouts, target score/retarget and deadline\n";
}
