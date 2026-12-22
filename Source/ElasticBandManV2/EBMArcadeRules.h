#pragma once
#include <cstdint>

namespace EBMRivercrestArcade
{
enum class Game : uint8_t { Timing, Memory, Targets };
enum class Phase : uint8_t { Preview, Play, Result };
struct Run
{
    Game Mode = Game::Targets;
    Phase State = Phase::Preview;
    uint32_t Seed = 1u;
    int32_t Pattern[12] = {};
    int32_t Length = 3, Index = 0, Score = 0, Rounds = 0, Misses = 0;
    int32_t Lit = -1;
    double Since = 0.0, Deadline = 0.0, Next = 0.0;
    uint32_t Random()
    {
        Seed ^= Seed << 13; Seed ^= Seed >> 17; Seed ^= Seed << 5; return Seed;
    }
    void Start(Game In, double Now, uint32_t Key)
    {
        *this = Run{};
        Mode = In; Seed = Key ? Key : 1u; Since = Now;
        if (Mode == Game::Memory)
        {
            for (int i = 0; i < 12; ++i) Pattern[i] = static_cast<int>(Random() % 4u);
        }
        else
        {
            State = Phase::Play;
            if (Mode == Game::Targets)
            {
                Lit = static_cast<int>(Random() % 4u);
                Deadline = Now + 18.; Next = Now + 1.22;
            }
        }
    }
    int Light(double Now) const
    {
        if (Mode == Game::Targets) return Lit;
        if (Mode == Game::Memory && State == Phase::Preview)
        {
            const double T = Now - Since - .42;
            if (T < 0.) return -1;
            const int I = static_cast<int>(T / .69); 
            return I < Length && (T - I * .69) < .45 ? Pattern[I] : -1;
        }
        return -1;
    }
    double Cursor(double Now) const
    {
        const double Age = (Now-Since) * (1.12+Rounds*.27);
        if (Age < 0.) return 0.;
        const auto P = static_cast<uint64_t>(Age);
        const double F = Age-static_cast<double>(P);
        return P%2u ? 1.-F : F;
    }
    double TargetCentre() const { return Rounds % 3 == 0 ? .58 : (Rounds % 3 == 1 ? .31 : .72); }
    double TargetWidth() const { return .090 - Rounds*.009; }
    void NextTarget(double Now)
    {
        Lit = (Lit + 1 + static_cast<int>(Random()%3u)) % 4;
        Next = Now + (Score >= 200 ? .76 : 1.16);
    }
    void Tick(double Now)
    {
        if (State == Phase::Result) return;
        if (Mode == Game::Memory && State == Phase::Preview && Now >= Since + .42 + Length*.69)
        {
            State = Phase::Play; Deadline = Now + 9.; Since = Now;
        }
        if (Mode == Game::Memory && State == Phase::Play && Now >= Deadline) State = Phase::Result;
        if (Mode == Game::Targets && Now >= Deadline) { State=Phase::Result;return; }
        if (Mode == Game::Targets && Now >= Next) { ++Misses; NextTarget(Now); }
    }
    void Press(int32_t Cell,double Now)
    {
        Tick(Now);
        if (State != Phase::Play || Cell < 0 || Cell > 3) return;
        if (Mode == Game::Timing)
        {
            double Error=Cursor(Now)-TargetCentre();
            if (Error<0.) Error=-Error;
            if (Error<=TargetWidth()) Score += Error<=.02 ? 150 : 100;
            else ++Misses;
            if (++Rounds>=5) State=Phase::Result;
            else Since=Now;
        }
        else if (Mode == Game::Memory)
        {
            if (Pattern[Index]!=Cell) {++Misses;State=Phase::Result;return;}
            Score += 30; ++Index;
            if (Index == Length)
            {
                Score+=80; ++Rounds; Index=0; 
                if (Length>=8) State=Phase::Result;
                else {++Length;State=Phase::Preview;Since=Now;}
            }
        }
        else
        {
            if (Lit==Cell) { Score+=50; ++Rounds; NextTarget(Now); }
            else { ++Misses; if (Score>=10) Score-=10; }
        }
    }
};
}
