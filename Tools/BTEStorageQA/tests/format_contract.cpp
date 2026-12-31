// Cross-check the independent reader with the published LocalV2 codec alone.
// No World, Unreal, filesystem, player data or source modification.
#include "Core/BTEArchive.h"
#include "Core/BTEEncounters.h"
#include <iostream>
#include <stdexcept>

int main() {
    using namespace bte;
    Snapshot snap{};
    auto& progress = snap.progress;
    progress.room = Room::Island;
    progress.visits = (1u << (index(Room::Island) + 1)) - 1;
    progress.clamp = false;
    progress.free = progress.found = progress.archive = true;
    progress.joined = progress.met = progress.waved = progress.offer = true;
    progress.boss.stage = 2;
    progress.boss.phase = Boss::Down;
    for (auto eye : {Camera::Door, Camera::Coolant, Camera::Tracker})
        progress.eyes[index(eye)].dead = true;
    for (size_t i = 0; i < rigs; ++i)
        progress.mechanisms[i].caught = rigRoom(asRig(i)) < Room::Island;
    snap.returnAt = spawn(Room::Island);
    snap.revision = 100;
    uint64_t generation = 41;
    auto emit = [&](const char* label) {
        auto bytes = archive::encode(snap, generation);
        Snapshot decoded{};
        uint64_t actual{};
        if (!archive::decode(bytes, decoded, actual) || actual != generation ||
            archive::encode(decoded, actual) != bytes) throw std::runtime_error(label);
        // Hex on a pipe for the test reader. Never create game files.
        constexpr char digits[] = "0123456789abcdef";
        std::cout << label << ' ';
        for (auto byte : bytes) std::cout << digits[byte >> 4] << digits[byte & 15];
        std::cout << '\n';
        ++snap.revision;
        ++generation;
    };
    auto& home = progress.home;
    home.owned = home.tools = home.plan = true;
    home.harvest = 3;
    home.timber = 4;
    emit("start");
    home.packed = true;
    home.used = 3;
    home.timber = 1;
    emit("craft");
    home.packed = false;
    home.chest = true;
    home.at = {16.75, .5, 0};
    home.angle = pi / 2;
    emit("place");
    home.stored = true;
    home.stash = 1;
    home.timber = 0;
    emit("stow");
    emit("unchanged");
    home.at = {17.25, .25, 0};
    home.angle = -pi;
    emit("move");
    home.stash = 0;
    home.timber = 1;
    emit("retrieve");
    home.stash = 1;
    home.timber = 0;
    emit("stow");
    home.rested = true;
    home.respawn = snap.returnAt = sleepHere;
    emit("other");
    home.expanded = home.roofed = true;
    home.harvest = 63;
    home.timber = 1;
    home.used = 10;
    emit("other");
}
