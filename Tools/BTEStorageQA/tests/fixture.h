// A synthetic codec fixture. No game, player identifier or chapter inputs.
#pragma once
#include "Core/BTEArchive.h"
#include "Core/BTEEncounters.h"

inline bte::Snapshot syntheticIsland() {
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
    return snap;
}
