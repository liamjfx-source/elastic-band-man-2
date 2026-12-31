#pragma once
#include "SkylarkFlight.h"
#include <array>

namespace fs05::skylark {

enum class Device : std::uint8_t { Keyboard, Xbox, Touch };
enum class Button : std::uint8_t { None, Forward, Back, Left, Right, Rise, Lower, Brake, Exit, Board, View };
struct Rect {
    double x = 0, y = 0, width = 0, height = 0;
    bool contains(double px, double py) const;
};
struct Zone {
    Button action = Button::None;
    Rect box{};
    const char* label() const;
};
struct Layout {
    // Safe rectangle in viewport pixels, after the host's safe-zone insets.
    Rect safe{};
    std::array<Zone,8> pads{};
    bool valid = false;
    bool seated = false;
    Button at(double x, double y) const;
    static Layout make(Rect safe, bool seated);
};

struct Stick {
    double forward = 0, steer = 0, viewX = 0, viewY = 0;
    bool rise = false, lower = false, brake = false, exit = false, enter = false, reset = false;
};
struct Finger {
    double x = 0, y = 0;
    bool down = false;
};
struct Input {
    Stick keys{}, pad{};
    std::array<Finger,10> touches{};
    double mouseX = 0, mouseY = 0, wheel = 0;
};
struct Commands {
    Intent drive{};
    double orbitX = 0, orbitY = 0, zoom = 0;
    bool board = false, reset = false, held = false;
    Device device = Device::Keyboard;
};
struct View {
    double yaw = 0, pitch = -14, length = 720;
    void update(const Commands& command, double dt, bool flying);
};
class Reader {
public:
    // A touch starts in one region and can never turn into an unrelated
    // button by crossing it. One look finger may coexist with held controls.
    Commands read(const Input& input, const Layout& layout, double dt);
    void release();
    Device device() const { return last; }
    bool lit(Button key) const;
    static const char* bindings(Device mode, bool seated);
private:
    struct Lock {
        Button key = Button::None;
        Finger finger{};
    };
    std::array<Lock,10> locks{};
    Layout prior{};
    Device last = Device::Keyboard;
    bool locked = true, oldBoard = true;
};

} // namespace fs05::skylark
