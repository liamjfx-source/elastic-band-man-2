// Shared island route and portable presentation checks for the storage probes.
#pragma once
#include "Finish.h"
#include "Core/BTEPerformance.h"
#include "Core/BTEScreen.h"
#include "Stage/BTEContact.h"
#include "Stage/BTEStage.h"
#include <iostream>

namespace {
using namespace bte;
using archive::Bytes;

void require(bool condition, const char* why) {
    if (!condition) throw std::runtime_error(why);
}

void sameStorage(const Cabin& a, const Cabin& b) {
    require(a.owned == b.owned && a.tools == b.tools && a.plan == b.plan &&
            a.chest == b.chest && a.packed == b.packed && a.stored == b.stored &&
            a.stash == b.stash && a.timber == b.timber && a.used == b.used &&
            a.harvest == b.harvest && a.angle == b.angle && distance(a.at, b.at) == 0.,
            "storage or committed pose changed");
}

struct Presentation {
    art::Production stage;
    art::SetPieces previous;
    int frames = 0;
    size_t peakVertices = 0;

    void sample(const World& game, const Director& pad, int tier) {
        // Exercise the boundary between a ghost outline and the much denser
        // wooden crate, including the first frame before any simulation step.
        art::SetPieces now;
        stage.moving(game, now, tier);
        auto budget = art::budget(now);
        peakVertices = std::max(peakVertices, budget.vertices);
        require(art::withinLimits(budget, tier, true), "live geometry exceeds chapter budget");
        for (size_t i = 0; i < now.size(); ++i) {
            const auto* prior = i < previous.size() ? &previous[i] : nullptr;
            const auto upload = art::contactUpload(prior, now[i]);
            for (const auto& [finish, mesh] : now[i].sections) {
                require(index(finish) >= 0 && index(finish) < art::finishes &&
                        mesh.indices.size() % 3 == 0, "invalid section");
                for (auto ix : mesh.indices) require(ix < mesh.vertices.size(), "live mesh index");
                for (const auto& v : mesh.vertices)
                    require(v.p.finite() && v.n.finite() && v.t.finite() &&
                            std::isfinite(v.u) && std::isfinite(v.v), "nonfinite live mesh");
                if (!upload.replace) {
                    require(prior && prior->sections.contains(finish), "new finish without replacement");
                    const auto& old = prior->sections.at(finish);
                    require(old.indices == mesh.indices && old.vertices.size() == mesh.vertices.size(),
                            "stale mesh section reused");
                }
            }
        }
        previous = std::move(now);
        auto coil = directCoil(game, pad);
        require(coil.body.finite() && coil.reach[0].finite() && coil.reach[1].finite(), "invalid Coil pose");
        ui::Layout layout;
        layout.size(pad.device == Device::Touch ? 720 : 1280, pad.device == Device::Touch ? 1280 : 720);
        layout.render(game, pad, {});
        require(!layout.graphics.empty(), "blank gameplay HUD");
        for (const auto& draw : layout.graphics) {
            const auto rect = draw.box;
            require(std::isfinite(rect.x) && std::isfinite(rect.y) &&
                    std::isfinite(rect.w) && std::isfinite(rect.h), "nonfinite HUD bounds");
        }
        if (pad.prompt.focusable)
            require(game.get(pad.prompt.target) != nullptr, "stale highlighted target");
        ++frames;
    }
};

struct IslandRoute : run::EndToEnd {
    const Cabin& homeState() const { return s().p.home; }

    void reachBench(bool canal) {
        continuous = true;
        lab(canal, canal);
        collector();
        if (canal) street(); else skyline();
        bridge();
        require(s().room() == Room::Island, "route did not reach island");
        go(11.92, 0.);
        use(K::Deed);
        go(10.91, 2.184);
        use({K::Branch, 1});
        go(8.95, 1.77);
        use({K::Branch, 0});
        go(14.025, 3.186);
        use(K::Tools);
        use(K::Plan);
        require(homeState().timber == 4, "expected two timber bundles");
    }
};
}
