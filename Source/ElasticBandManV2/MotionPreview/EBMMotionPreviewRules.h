#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

// Presentation only. No input, movement, damage or collision changes.
namespace EBMMotionPreview
{
enum class Clip { Native, Idle, Jump, Land, Hang, Mantle, BandPing, Stretch };
struct Frame { Clip clip = Clip::Native; float seconds = 0; };
struct Input
{
    bool suspended = false; // mounted, skiing, rides, menus, death/recovery
    bool grounded = false;
    bool hanging = false;   // actual accepted roof hold, not any grapple
    bool mantling = false;
    bool aiming = false;    // actual accepted stretch charge with valid target
    float charge = 0;       // actual normalized charge, not key-down duration
    float speed = 0;        // horizontal cm/s
};
inline float Clamp(float x, float hi)
{
    static_assert(sizeof(float)==sizeof(std::uint32_t) && std::numeric_limits<float>::is_iec559);
    std::uint32_t bits; std::memcpy(&bits,&x,sizeof(bits));
    return (bits & 0x7f800000u)==0x7f800000u ? 0.f : std::clamp(x,0.f,hi);
}
class Player
{
    static constexpr float FPS = 30.f;
    bool initialized = false, wasGrounded = false, wasHanging = false, wasMantling = false;
    float elapsed = 0, releaseFrom = 0;
    enum class Action { None, Recoil, Ping, Landing, Climb } action = Action::None;
    Frame current{};
    Frame Set(Clip clip, float seconds) { current = {clip, seconds}; return current; }
    void Start(Action next) { action = next; elapsed = 0; }
public:
    void Reset() { *this = Player{}; }
    // Call ONLY when existing movement code accepts an actual stretch launch.
    void StretchReleased()
    {
        releaseFrom = current.clip == Clip::Stretch ? std::min(current.seconds, 18.f/FPS) : 0.f;
        Start(Action::Recoil);
    }
    // Call once per actual outgoing ping, not while attack is merely selected.
    void Ping() { if (action != Action::Recoil && action != Action::Climb) Start(Action::Ping); }
    Frame Step(Input in, float dt)
    {
        if (in.suspended) { Reset(); return {}; }
        dt = Clamp(dt, .25f);
        const bool landed = initialized && !wasGrounded && in.grounded;
        const bool startedMantle = in.mantling && !wasMantling;
        const bool enteredHang = in.hanging && !wasHanging;
        initialized = true; wasGrounded = in.grounded; wasHanging = in.hanging; wasMantling = in.mantling;
        if (startedMantle) Start(Action::Climb);
        else if (enteredHang) Start(Action::None);
        else if (landed && !in.mantling && !in.hanging) Start(Action::Landing);
        if (in.mantling || action == Action::Climb)
        {
            if (!in.mantling && (!in.grounded || elapsed >= 24.f/FPS)) Start(Action::None);
            else { elapsed += dt; return Set(Clip::Mantle, std::min(elapsed,24.f/FPS)); }
        }
        if (in.hanging)
        {
            if (current.clip != Clip::Hang) elapsed = 0;
            elapsed += dt; action = Action::None;
            return Set(Clip::Hang, std::fmod(elapsed,45.f/FPS));
        }
        if (in.aiming && in.grounded && action != Action::Recoil)
        {
            action = Action::None; elapsed = 0;
            return Set(Clip::Stretch, Clamp(in.charge,1.f)*18.f/FPS);
        }
        if (action == Action::Recoil)
        {
            elapsed += dt;
            constexpr float peak = 18.f/FPS, end = 38.f/FPS;
            const float windup = (peak-releaseFrom)*.25f;
            if (elapsed < windup) return Set(Clip::Stretch, releaseFrom + elapsed*4.f);
            const float position = peak + elapsed-windup;
            if (position < end) return Set(Clip::Stretch, position);
            Start(Action::None);
        }
        if (action == Action::Landing)
        {
            elapsed += dt;
            if (in.grounded && elapsed < 12.f/FPS) return Set(Clip::Land, elapsed);
            Start(Action::None);
        }
        if (action == Action::Ping)
        {
            elapsed += dt;
            if (elapsed < 15.f/FPS) return Set(Clip::BandPing, elapsed);
            Start(Action::None);
        }
        if (!in.grounded)
        {
            if (current.clip != Clip::Jump) elapsed = 0;
            elapsed += dt;
            return Set(Clip::Jump,std::min(elapsed,18.f/FPS));
        }
        if (Clamp(in.speed,100000.f) >= 10.f) { elapsed = 0; return Set(Clip::Native,0); }
        if (current.clip != Clip::Idle) elapsed = 0;
        elapsed += dt;
        return Set(Clip::Idle,std::fmod(elapsed,90.f/FPS));
    }
};
}
