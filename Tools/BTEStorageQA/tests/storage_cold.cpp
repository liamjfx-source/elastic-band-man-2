// C++20 only. Run via probe.py --cold. Each invocation owns a fresh process.
#include "storage_route.h"
#include "cold_archive.h"

namespace {
struct ColdRoute : IslandRoute {
    void play(cold::Trial& disk, bool canal, bool lit) {
        reachBench(canal);
        if (lit) {
            go(14.12, .62);
            go(17.8, 1.45);
            use(K::Fire);
            go(14.12, .62);
            go(14.025, 3.186);
        }
        require(homeState().fire == lit, "campfire setup");
        Snapshot last = w.snapshot();
        disk.save(last, "initial");
        auto save = [&](const char* step) {
            require(archive::milestone(last.progress, s()), "missed immediate write");
            last = w.snapshot();
            require(last.progress.home.fire == lit, "campfire changed");
            disk.save(last, step);
        };

        use(K::Build);
        save("craft");
        go(14.12, .62);
        go(15.13, .62);
        key(Action::Rotate);
        require(w.canPlace(), "unavailable first placement");
        const auto here = w.candidate();
        const auto angle = s().angle;
        Director director;
        director.reset(w);
        director.track(w);
        Presentation view;
        const int tier = canal ? 1 : 2;
        view.sample(w, director, tier);
        w.clearEvents();
        Input pressed;
        pressed.hold(Button::Interact);
        director.drive(w, pressed, 0.);
        const Cabin built = homeState();
        require(built.chest && !built.packed && built.angle == angle && distance(here, built.at) == 0.,
                "first placement did not use preview");
        int hits = 0;
        for (const auto& sound : w.events()) hits += sound.sound == Sound::Hammer;
        require(hits == 1, "expected a single hammer event");
        disk.cut("place-action");
        save("place");
        view.sample(w, director, tier);
        disk.cut("place-frame");
        for (int frame = 0; frame < 30; ++frame) {
            director.drive(w, pressed, frame == 0 ? .32 : 1. / 60.);
            view.sample(w, director, tier);
            sameStorage(built, homeState());
            require(w.revision() == last.revision, "held use repeated");
        }
        disk.cut("place-held");
        pressed.hold(Button::Interact, false);
        director.drive(w, pressed, 1. / 60.);
        use(K::Stow);
        save("stow");
        use(K::Move);
        go(14.719, .214);
        go(15.499, .214);
        key(Action::Rotate);
        require(w.canPlace() && distance(w.candidate(), built.at) > 0., "unavailable move");
        sameStorage(last.progress.home, w.snapshot().progress.home);
        disk.cut("move-preview");
        require(w.use(K::Place), "loaded move rejected");
        save("move");
        use(K::Retrieve);
        save("retrieve");
        throw std::runtime_error("unknown cut point");
    }
};

struct FollowUp : IslandRoute {
    // Continue on foot from the actual return point. All new interactions
    // stay in this temporary World and must never write back to the journal.
    void tryStorage(bool lit) {
        go(11.59, 0.);
        if (homeState().packed) {
            const Cabin paid = homeState();
            go(14.24, 3.384);
            use(K::Build);
            sameStorage(paid, homeState());
            go(14.12, .62);
            go(15.13, .62);
            key(Action::Rotate);
            require(w.canPlace(), "recovered kit cannot be placed");
            use(K::Place);
        } else {
            go(14.12, .62);
            go(15.499, .214);
        }
        require(homeState().chest && !homeState().packed && homeState().used == 3 &&
                homeState().fire == lit && !w.use(K::Build), "lost or double-charged chest");
        if (homeState().timber) use(K::Stow);
        const auto full = homeState();
        require(full.stash == 1 && !full.timber && !w.use(K::Stow), "failed deposit after resume");
        use(K::Move);
        key(Action::Rotate);
        key(Action::Cancel);
        sameStorage(full, homeState());
        use(K::Retrieve);
        require(homeState().timber == 1 && homeState().stash == 0 && !w.use(K::Retrieve),
                "failed withdrawal after resume");
        use(K::Stow);
        sameStorage(full, homeState());
        require(homeState().fire == lit, "campfire changed after interaction");
    }
};

void restart(cold::Trial& disk, uint64_t expected, bool lit) {
    const auto saved = disk.recover(expected);
    FollowUp journey;
    World& fresh = journey.w;
    require(fresh.resume(saved) && fresh.state().room() == Room::Island &&
            !fresh.state().movingChest && fresh.state().hand.mode == Work::Free &&
            !fresh.get(Kind::Place) && fresh.events().empty(), "stale action, sound or preview");
    const auto& home = fresh.state().p.home;
    require(home.fire == lit && home.packed == (expected == 2) && home.chest == (expected >= 3) &&
            home.stored == (expected >= 4) && home.timber == int(expected < 4 || expected == 6) &&
            home.timber + home.stash == 1 && home.used == 3 && home.harvest == 3, "stock mismatch");
    sameStorage(saved.progress.home, home);
    const auto bytes = archive::encode(saved, expected);
    require(archive::encode(fresh.snapshot(), expected) == bytes, "changed checkpoint on resume");
    Director director;
    director.reset(fresh);
    director.track(fresh);
    Presentation view;
    for (int tier : {1, 2}) view.sample(fresh, director, tier);
    require(archive::encode(fresh.snapshot(), expected) == bytes, "presentation mutated checkpoint");
    journey.tryStorage(lit);
}

int mainImpl(int argc, char** argv) {
    require(argc == 5, "run with probe.py --cold");
    const std::string_view mode = argv[1], point = argv[2], path = argv[3], fire = argv[4];
    require(fire == "lit" || fire == "out", "campfire argument");
    if (mode == "write") {
        require(path == "roof" || path == "canal", "route argument");
        cold::Trial disk(point, true);
        ColdRoute journey;
        journey.play(disk, path == "canal", fire == "lit");
        return 1;
    }
    require(mode == "read" && path == "resume" && point.size() == 1 &&
            point[0] >= '2' && point[0] <= '6', "recovery argument");
    cold::Trial disk("", false);
    restart(disk, point[0] - '0', fire == "lit");
    return 0;
}
}

int main(int argc, char** argv) {
    try {
        return mainImpl(argc, argv);
    } catch (const std::exception& failure) {
        std::cerr << "Storage01 cold HOLD - " << failure.what() << std::endl;
        return 1;
    }
}
