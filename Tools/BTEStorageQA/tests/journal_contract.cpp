// Standalone file contract for the public Writer and Journal implementations.
// No World. Artificial state for the codec only. Never pass game data or paths.
#include "cold_archive.h"
#include "fixture.h"
#include <iostream>

namespace {
using namespace bte;

void writeSynthetic(cold::Trial& disk, bool lit) {
    auto snap = syntheticIsland();
    auto& home = snap.progress.home;
    home.owned = home.tools = home.plan = true;
    home.fire = lit;
    home.harvest = 3;
    home.timber = 4;
    auto save = [&](const char* step) {
        ++snap.revision;
        disk.save(snap, step);
    };
    save("initial");
    home.packed = true;
    home.used = 3;
    home.timber = 1;
    save("craft");
    home.packed = false;
    home.chest = true;
    home.at = {16.75, .5, 0};
    home.angle = pi / 2;
    save("place");
    home.stored = true;
    home.timber = 0;
    home.stash = 1;
    save("stow");
    home.at = {17., 0., 0.};
    home.angle = pi;
    save("move");
    home.timber = 1;
    home.stash = 0;
    save("retrieve");
    throw std::runtime_error("unexpected step");
}
}

int main(int argc, char** argv) {
    try {
        cold::check(argc == 5, "use check_format.py --journal");
        const std::string_view mode = argv[1], point = argv[2], label = argv[3], fire = argv[4];
        cold::check(fire == "lit" || fire == "out", "campfire flag");
        if (mode == "write" && label == "synthetic") {
            cold::Trial disk(point, true);
            writeSynthetic(disk, fire == "lit");
            return 1;
        }
        cold::check(mode == "read" && label == "resume" && point.size() == 1 &&
                    point[0] >= '2' && point[0] <= '6', "recovery mode");
        cold::Trial disk("", false);
        const auto selected = disk.recover(point[0] - '0');
        cold::check(selected.progress.home.fire == (fire == "lit"), "campfire flag changed");
        return 0;
    } catch (const std::exception& failure) {
        std::cerr << "Journal HOLD - " << failure.what() << std::endl;
        return 1;
    }
}
