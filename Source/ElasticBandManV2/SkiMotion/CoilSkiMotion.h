#pragma once

// V2-010D / #88. One value per local character, on the presentation thread.
// All inputs are observations. Nothing here accepts purchases, moves the
// capsule, authorises a lift, changes movement modes or writes a save.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace CoilSki
{
enum class Action : std::uint8_t
{
#define COIL_SKI_CLIP(Key, Frames, Repeats) Key,
#include "SkiClips.inl"
#undef COIL_SKI_CLIP
    Count
};
inline constexpr std::size_t Count = static_cast<std::size_t>(Action::Count);
inline constexpr std::size_t Index(Action A) { return static_cast<std::size_t>(A); }

struct ClipInfo { const char* Name; int Intervals; bool Loop; };
inline constexpr ClipInfo Clips[] = {
#define COIL_SKI_CLIP(Key, Frames, Repeats) {"AN_Coil_Ski_" #Key, Frames, Repeats != 0},
#include "SkiClips.inl"
#undef COIL_SKI_CLIP
};
namespace Mark
{
#define COIL_SKI_MARK(Key, FrameNumber) inline constexpr float Key = static_cast<float>(FrameNumber);
#include "Fitting.inl"
#undef COIL_SKI_MARK
}
inline constexpr float Duration(Action A) { return Clips[Index(A)].Intervals/30.f; }
static_assert(Clips[Index(Action::Fit)].Intervals == Clips[Index(Action::Remove)].Intervals);
static_assert(Clips[Index(Action::Fit)].Intervals == static_cast<int>(Mark::Complete));

inline float Saturate(float X) { return std::clamp(X, 0.f, 1.f); }
inline float Smooth(float A, float B, float Value)
{
    const float T = Saturate((Value-A)/(B-A));
    return T*T*(3.f-2.f*T);
}
inline float Phase(float Current, float Cycles)
{
    const float Next = Current + Cycles;
    return Next-std::floor(Next);
}
inline float Follow(float Current, float Target, float Dt, float Response)
{
    return Current + (Target-Current)*(1.f-std::exp(-Dt/Response));
}

// Both accepted #89 kit types use this one contract. Never infer ownership
// from an animation, a map name, the visibility of a prop or the previous ride.
enum class Kit : std::uint8_t { Absent, Stowed, Carry, Mounted };
enum class Ride : std::uint8_t { None, Chair, Cabin };
enum class Stage : std::uint8_t { Inactive, Boarding, Riding, Rising };

struct Input
{
    Kit Equipment = Kit::Absent;
    bool Supported = false;       // walkable support under the capsule
    bool Powder = false;          // confirmed off-piste surface
    bool Brake = false;
    bool OtherAction = false;     // grappling, charging, rail, coaster, etc.
    bool Discontinuity = false;   // changed pawn, teleported or restored save
    float Speed = 0.f;           // actual horizontal cm/s
    float Vertical = 0.f;        // cm/s, positive up
    float Heading = 0.f;         // radians, clockwise positive
    float Lateral = 0.f;         // cm/s across heading, positive to right
    float Forward = 0.f;         // signed input, no fabricated push-off
    float Steering = 0.f;        // signed input, positive right
    float LipLoad = 0.f;         // optional 0..1 anticipation from an actual lip
    float LandingIn = -1.f;      // optional swept prediction in seconds, -1 unknown

    bool Valid() const
    {
        return std::isfinite(Speed) && Speed>=0.f && std::isfinite(Vertical) &&
            std::isfinite(Heading) && std::isfinite(Lateral) && std::isfinite(Forward) &&
            std::isfinite(Steering) && std::isfinite(LipLoad) && std::isfinite(LandingIn);
    }
};

struct Sample { float Weight = 0.f, T = 0.f; };

struct Frame
{
    std::array<Sample,Count> Samples{};
    Kit Equipment = Kit::Absent;
    float Coverage = 0.f;       // blends from the existing animation
    float KitFrame = 0.f;       // 0 packed through 144 fitted, also on removal
    float Surface = 0.f;        // grounded slope weight
    float Pressure = 0.f;       // visual impact only
    bool Transition = false;
    bool Supported = false;
    bool Any() const { return Coverage>0.f; }
    float Weight(Action A) const { return Samples[Index(A)].Weight; }

    void Put(Action A, float Amount, float T)
    {
        if (Amount > 0.f) Samples[Index(A)] = {Amount, Saturate(T)};
    }
    void Normalise()
    {
        float Sum = 0.f;
        for (auto& S : Samples)
        {
            if (S.Weight < .001f) S.Weight = 0.f;
            Sum += S.Weight;
        }
        if (!(Sum > 0.f)) { Coverage = 0.f; return; }
        for (auto& S : Samples) S.Weight /= Sum;
    }
};

// A transport must already own its rider. No route selection or timer can
// produce a passenger. A blocked landing stays seated until explicitly cleared.
struct Seat
{
    Ride Vehicle = Ride::None;
    Stage State = Stage::Inactive;
    float Progress = 0.f;      // actual boarding/rising transaction, not journey progress
    float SeatedSeconds = 0.f;
    bool Confirmed = false;
    bool ExitCleared = false;
};

inline Frame Passenger(const Seat& In)
{
    Frame Out;
    if (!In.Confirmed || (In.Vehicle!=Ride::Chair && In.Vehicle!=Ride::Cabin) ||
        In.State==Stage::Inactive || !std::isfinite(In.Progress) || !std::isfinite(In.SeatedSeconds))
        return Out;
    const bool Chair = In.Vehicle==Ride::Chair;
    const auto Board = Chair ? Action::ChairBoard : Action::CabinBoard;
    const auto Cruise = Chair ? Action::ChairRide : Action::CabinRide;
    const auto Stand = Chair ? Action::ChairExit : Action::CabinExit;
    const float P = Saturate(In.Progress);
    Out.Equipment = Kit::Stowed;
    Out.Coverage = 1.f;
    if (In.State==Stage::Boarding) Out.Put(Board,1.f,P);
    else
    {
        const float Up = In.State==Stage::Rising && In.ExitCleared ? Smooth(0.f,.20f,P) : 0.f;
        Out.Put(Cruise,1.f-Up,Phase(0.f,(std::max)(0.f,In.SeatedSeconds)/Duration(Cruise)));
        Out.Put(Stand,Up,P);
    }
    Out.Normalise();
    return Out;
}

class Player
{
    bool Initialised = false, WasMounted = false, WasSupported = false;
    float Fitted = 0.f, Intro = 0.f, LastHeading = 0.f, LastVertical = 0.f;
    float Turn = 0.f, Slide = 0.f, Snow = 0.f, Drive = 0.f, Brake = 0.f;
    float Stride = 0.f, Breath = 0.f, Cycle = 0.f, Push = 0.f;
    float FlightTime = 0.f, LandTime = 10.f, Impact = 0.f;
    float CoastingSide = 1.f, Lip = 0.f;
    bool Rising = false;

    void Walk(const Input& In, float Dt, Frame& Out)
    {
        const float Moving = Smooth(5.f,66.f,In.Speed);
        const float Running = Smooth(415.f,545.f,In.Speed);
        // Gait lengths from Classic Coil Walk (24 intervals) and Run (18).
        const float StrideCm = 336.f+96.f*Running;
        Stride = Phase(Stride,Dt*std::clamp(In.Speed/StrideCm,0.f,2.75f));
        Out.Put(Action::Carry,1.f-Moving,Breath);
        Out.Put(Action::CarryWalk,Moving*(1.f-Running),Stride);
        Out.Put(Action::CarryRun,Moving*Running,Stride);
    }

    void Track(const Input& In, float Dt, bool Fresh)
    {
        // Wrap across north. Large discontinuities must never select a carve.
        const float Change = std::remainder(std::remainder(In.Heading,6.28318531f)-
            std::remainder(LastHeading,6.28318531f),6.28318531f);
        const float Yaw = Fresh || Dt<.0001f || std::abs(Change)>.55f ?
            0.f : std::clamp(Change/(1.35f*Dt),-1.f,1.f);
        LastHeading = In.Heading;
        const float InputTurn = std::clamp(In.Steering,-1.f,1.f);
        const float Drift = std::clamp(In.Lateral/(std::max)(In.Speed,125.f),-1.f,1.f);
        const float TurnTarget = std::clamp(InputTurn*.64f+Yaw*.43f-Drift*.22f,-1.f,1.f);
        const bool Stopping = In.Brake || In.Forward<-.18f;
        Turn = Follow(Turn,TurnTarget,Dt,.116f);
        Slide = Follow(Slide,Drift,Dt,.095f);
        if (Brake<.20f)
        {
            if (std::abs(Turn)>.10f) CoastingSide = Turn>0.f ? 1.f : -1.f;
            else if (std::abs(Slide)>.09f) CoastingSide = Slide<0.f ? 1.f : -1.f;
        }
        Brake = Follow(Brake,Stopping ? 1.f : 0.f,Dt,Stopping?.068f:.12f);
        Snow = Follow(Snow,In.Powder ? 1.f : 0.f,Dt,.18f);
        Drive = Follow(Drive,Stopping ? 0.f : Saturate(In.Forward),Dt,.09f);
        Cycle = Phase(Cycle,Dt*(.42f+.39f*Smooth(65.f,1350.f,In.Speed)));
        Push = Phase(Push,Dt*(.81f+.56f*Smooth(0.f,410.f,In.Speed)));
    }

    void Slope(const Input& In, Frame& Out, float Weight) const
    {
        const float Travel = Smooth(8.f,190.f,In.Speed);
        const float StopWeight = Weight*Brake*Smooth(3.f,100.f,In.Speed);
        const float Edge = Smooth(335.f,720.f,In.Speed);
        Out.Put(Action::Plough,StopWeight*(1.f-Edge),Cycle);
        Out.Put(CoastingSide<0.f ? Action::CheckLeft : Action::CheckRight,StopWeight*Edge,Cycle);
        Weight -= StopWeight;

        const float Pushing = Drive*(1.f-Smooth(270.f,575.f,In.Speed))*(1.f-Brake);
        Out.Put(Action::PolePush,Weight*Pushing,Push);
        Weight *= 1.f-Pushing;
        Out.Put(Action::Ready,Weight*(1.f-Travel),Cycle);
        Weight *= Travel;
        const float Carving = Smooth(.035f,.88f,std::abs(Turn))*Smooth(40.f,460.f,In.Speed);
        const float PowderWeight = Snow*(.91f-.48f*Carving);
        Out.Put(Action::Powder,Weight*PowderWeight,Cycle);
        Weight *= 1.f-PowderWeight;
        Out.Put(Turn<0.f ? Action::CarveLeft : Action::CarveRight,Weight*Carving,Cycle);
        const float Straight = Weight*(1.f-Carving);
        const float Fast = Smooth(540.f,1240.f,In.Speed);
        Out.Put(Action::Tuck,Straight*Fast,Cycle);
        Out.Put(Action::Glide,Straight*(1.f-Fast),Cycle);
    }

    void Mounted(const Input& In, float Dt, bool Fresh, Frame& Out)
    {
        if (!In.Supported)
        {
            if (Fresh || WasSupported)
            {
                FlightTime = 0.f;
                Rising = !Fresh && In.Vertical>30.f;
                LandTime = 10.f;
            }
            FlightTime += Dt;
            const float Elapsed = FlightTime/Duration(Action::Takeoff);
            const float Lift = Rising ? 1.f-Smooth(.70f,1.f,Elapsed) : 0.f;
            // A short drop over a terrain break is not a jump command.
            // Fade out of the last support pose even without a ramp marker.
            const float Clear = Fresh ? 1.f : Smooth(0.f,.076f,FlightTime);
            const float Down = In.Vertical>=0.f ? 0.f :
                (In.LandingIn>=0.f ? 1.f-Smooth(.015f,Duration(Action::Reach),In.LandingIn)
                                   : Smooth(0.f,225.f,-In.Vertical));
            const float Open = Rising ? 1.f-Smooth(.025f,.095f,FlightTime) : 0.f;
            Out.Put(Action::Load,(1.f-Clear)*Open*Lip,Lip);
            Slope(In,Out,(1.f-Clear)*(1.f-Open*Lip));
            Out.Put(Action::Takeoff,Clear*Lift,Elapsed);
            Out.Put(Action::Air,Clear*(1.f-Lift)*(1.f-Down),
                    Phase(0.f,(std::max)(0.f,FlightTime-Duration(Action::Takeoff))/Duration(Action::Air)));
            Out.Put(Action::Reach,Clear*(1.f-Lift)*Down,Down);
            Out.Surface = 1.f-Clear;
            return;
        }
        if (!Fresh && !WasSupported)
        {
            Impact = Smooth(.025f,.15f,FlightTime)*(.38f+.62f*Smooth(65.f,315.f,-LastVertical));
            LandTime = 0.f;
        }
        else LandTime = (std::min)(10.f, LandTime+Dt);
        FlightTime = 0.f;
        const float T = Saturate(LandTime/Duration(Action::Land));
        const float Landing = Impact*(1.f-Smooth(.50f,1.f,T));
        Out.Pressure = Landing*Smooth(0.f,.22f,T)*(1.f-Smooth(.22f,.68f,T));
        Out.Put(Action::Land,Landing,T);
        Lip = In.Speed>60.f ? Saturate(In.LipLoad) : 0.f;
        const float Load = Smooth(0.f,.46f,Lip)*(1.f-Landing);
        Out.Put(Action::Load,Load,Lip);
        Slope(In,Out,(1.f-Landing)-Load);
        Out.Surface = 1.f;
    }

public:
    void Reset() { *this = Player{}; }

    Frame Advance(const Input& In, float Seconds)
    {
        Frame Out;
        Out.Equipment = In.Equipment;
        Out.Supported = In.Supported;
        if (!std::isfinite(Seconds) || Seconds<0.f || !In.Valid() || In.OtherAction ||
            (In.Equipment!=Kit::Carry && In.Equipment!=Kit::Mounted) ||
            (In.Equipment==Kit::Carry && !In.Supported))
        {
            Reset();
            return Out;
        }
        if (In.Discontinuity) Reset();
        const bool On = In.Equipment==Kit::Mounted;
        const bool Fresh = !Initialised;
        const float Dt = (std::min)(Seconds,.125f);
        if (Fresh)
        {
            Initialised = true;
            WasMounted = On;
            WasSupported = In.Supported;
            LastHeading = In.Heading;
            // Re-entering from #89 or loading a save must not replay an equip.
            Fitted = On ? Mark::Complete : 0.f;
        }
        Intro = (std::min)(1.f,Intro+Dt/.14f);
        Out.Coverage = Smooth(0.f,1.f,Intro);
        Breath = Phase(Breath,Dt/Duration(Action::Carry));
        if (On) Track(In,Dt,Fresh || !WasMounted);
        else
        {
            Brake = Turn = Snow = Drive = Slide = Lip = FlightTime = Impact = 0.f;
            LandTime = 10.f;
        }

        const float Goal = On ? Mark::Complete : 0.f;
        if (Fitted!=Goal)
        {
            // A transition is only cosmetic. Reverse from the current contact
            // frame if the accepted state changes. Never hold movement for it.
            if (!In.Supported || In.Speed>=125.f)
            {
                Fitted = Goal;
                Intro = .18f;
                Out.Coverage = Smooth(0.f,1.f,Intro);
            }
            else
            {
                const float Step = Dt*(30.f+165.f*Smooth(10.f,105.f,In.Speed));
                Fitted = std::clamp(Fitted+(On ? Step : -Step),0.f,Mark::Complete);
            }
        }
        Out.KitFrame = Fitted;
        if (Fitted!=Goal)
        {
            Out.Transition = true;
            const float T = Fitted/Mark::Complete;
            Out.Put(On ? Action::Fit : Action::Remove,1.f,On ? T : 1.f-T);
            Out.Surface = Smooth(Mark::ShareLoad,Mark::BoardsDown,Fitted);
            // The first/last frames match the Carry and Ready idle poses.
            Cycle = Breath = Stride = Push = 0.f;
        }
        else if (On) Mounted(In,Dt,Fresh || !WasMounted,Out);
        else Walk(In,Dt,Out);
        WasMounted = On;
        WasSupported = In.Supported;
        LastVertical = In.Vertical;
        Out.Normalise();
        return Out;
    }
};
} // namespace CoilSki
