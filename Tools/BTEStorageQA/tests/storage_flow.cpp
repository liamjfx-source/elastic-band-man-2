// Detached, in-memory regression. Build with probe.py against verified Remap01.
// Drive the existing chapter test route, including the Collector and crossing.
// No save editor, teleport, native player paths or parallel game implementation.
#include "storage_route.h"

namespace {
void roundTrip(const World& game) {
    const auto snap = game.snapshot();
    const auto bytes = archive::encode(snap, 7);
    Snapshot decoded;
    uint64_t generation = 0;
    require(!bytes.empty() && archive::decode(bytes, decoded, generation) && generation == 7,
            "invalid checkpoint");
    World fresh;
    require(fresh.resume(decoded) && fresh.state().hand.mode == Work::Free &&
            !fresh.state().movingChest && !fresh.get(Kind::Place), "preview survived resume");
    sameStorage(snap.progress.home, fresh.state().p.home);
    require(archive::encode(fresh.snapshot(), generation) == bytes, "resume changed checkpoint");
}

void interruptedWrite(const Snapshot& previous, const World& after) {
    // An artificial adjacent sequence, independent of any player profile.
    const auto first = archive::encode(previous, 1);
    const auto next = archive::encode(after.snapshot(), 2);
    require(!first.empty() && !next.empty(), "could not serialise placement pair");
    require(archive::milestone(previous.progress, after.state()), "storage mutation missed immediate save");
    for (size_t cut : {size_t(0), next.size()/2, next.size()-1, next.size()}) {
        archive::Journal book;
        Snapshot recovered;
        const Bytes tail(next.begin(), next.begin() + cut);
        require(book.read(first, tail, recovered), "lost both generations");
        const bool complete = cut == next.size();
        require(book.sequence == (complete ? 2u : 1u), "selected wrong generation");
        require(archive::encode(recovered, book.sequence) == (complete ? next : first), "hybrid checkpoint");
    }
}

struct StorageTrial : IslandRoute {
    void prepare(bool canal) {
        reachBench(canal);
        auto unspent = w.snapshot();
        use(K::Build);
        interruptedWrite(unspent, w);
        const Cabin kit = homeState();
        require(kit.packed && !kit.chest && kit.used == 3 && kit.timber == 1, "wrong kit cost");
        require(!w.use(K::Build) && !w.use(K::Place), "repeated craft or obstructed placement");
        sameStorage(kit, homeState());
        key(Action::Cancel);
        roundTrip(w);
        continuous = false;
        reload("cancelled paid kit");
        go(11.59, 0.);
        go(14.24, 3.384);
        use(K::Build);
        sameStorage(kit, homeState());
        require(!w.use(K::Place), "bench must reject a re-opened preview");
        go(14.12, .62);
        go(15.13, .62);
        require(w.canPlace(), "first legal plot position");
        roundTrip(w);
    }

    void exercise(int turns, Device device, int tier) {
        w.options.simple = tier == 1;
        for (int i = 0; i < turns; ++i) key(Action::Rotate);
        Director pad;
        pad.device = device;
        pad.reset(w);
        Presentation view;
        auto sample = [&] {
            pad.track(w);
            view.sample(w, pad, tier);
        };
        sample();
        require(pad.prompt.target.kind == K::Place && pad.prompt.focusable, "no placement action");
        auto expected = w.candidate();
        auto rotation = s().angle;
        auto packed = w.snapshot();
        Input held;
        held.device = device;
        held.hold(Button::Interact);
        pad.drive(w, held, 0.);
        require(homeState().chest && !homeState().packed && !s().movingChest &&
                s().hand.mode == Work::Free && !w.get(K::Place), "placement did not finish");
        require(!w.get(K::Build) && w.get(K::Stow) && w.get(K::Move), "stale crate targets");
        require(homeState().used == 3 && homeState().timber == 1 && !homeState().stash &&
                homeState().angle == rotation && distance(homeState().at, expected) == 0.,
                "placement changed payment or ignored the preview");
        interruptedWrite(packed, w);
        view.sample(w, pad, tier);
        roundTrip(w);
        const Cabin built = homeState();
        auto revision = w.revision();
        for (double dt : {tick, 1./60., 1./30., .32, .75}) {
            pad.drive(w, held, dt);
            view.sample(w, pad, tier);
            sameStorage(built, homeState());
            require(w.revision() == revision, "held use repeated into next interaction");
        }
        held.hold(Button::Interact, false);
        pad.drive(w, held, 1./60.);
        require(!w.use(K::Place) && !w.use(K::Build) && !w.use(K::Retrieve), "stale action accepted");
        sameStorage(built, homeState());
        auto placed = w.snapshot();
        use(K::Stow);
        require(homeState().stored && homeState().stash == 1 && homeState().timber == 0 &&
                !w.use(K::Stow), "empty backpack credited the chest");
        interruptedWrite(placed, w);
        sample();
        roundTrip(w);
        auto full = homeState();
        use(K::Move);
        key(Action::Rotate);
        sample();
        pad.focusLost(w);
        require(s().paused, "focus loss failed to pause");
        roundTrip(w);
        pad.pick(w, Choice::Resume);
        key(Action::Cancel);
        sameStorage(full, homeState());
        sample();
        use(K::Move);
        go(14.719, .214);
        go(15.499, .214);
        key(Action::Rotate);
        require(w.canPlace() && distance(w.candidate(), full.at) > 0., "missing move destination");
        expected = w.candidate();
        rotation = s().angle;
        roundTrip(w);
        auto moving = w.snapshot();
        sameStorage(full, moving.progress.home);
        sample();
        require(w.use(K::Place), "legal relocation rejected");
        interruptedWrite(moving, w);
        sample();
        full.at = expected;
        full.angle = rotation;
        sameStorage(full, homeState());
        roundTrip(w);
        require(!w.use(K::Place), "double relocation");
        auto beforeTake = w.snapshot();
        use(K::Retrieve);
        require(homeState().stash == 0 && homeState().timber == 1 && !w.use(K::Retrieve), "double withdrawal");
        interruptedWrite(beforeTake, w);
        sample();
        roundTrip(w);
        use(K::Stow);
        sameStorage(full, homeState());
        go(14.663, -2.092);
        go(16.437, -2.131);
        use(K::Bed);
        wait(sleepTime + .5);
        require(homeState().rested && !s().resting(), "tent wake");
        for (int repeat = 0; repeat < 2; ++repeat) {
            reload("moved chest after sleep");
            sameStorage(full, homeState());
            require(homeState().rested && distance(s().pos, sleepHere) < .001, "wrong respawn");
            pad.reset(w);
            sample();
        }
        std::cout << " storage samples=" << view.frames << " peak_live_vertices=" << view.peakVertices << '\n';
    }
};
}

int main() {
    try {
        int cases = 0;
        for (bool canal : {false, true}) {
            StorageTrial journey;
            journey.prepare(canal);
            for (int tier : {1, 2}) for (auto device : {Device::Keys, Device::Xbox, Device::Touch}) {
                for (int turns = 0; turns < 4; ++turns) {
                    std::cout << (canal ? "canal" : "roof") << " tier=" << tier
                              << " device=" << index(device) << " turns=" << turns << std::endl;
                    StorageTrial test = journey;
                    test.exercise(turns, device, tier);
                    ++cases;
                }
            }
        }
        std::cout << "Storage01 portable cases=" << cases << " (logical inputs only)" << std::endl;
        return cases == 48 ? 0 : 1;
    } catch (const std::exception& failure) {
        std::cerr << "Storage01 HOLD - " << failure.what() << std::endl;
        return 1;
    }
}
