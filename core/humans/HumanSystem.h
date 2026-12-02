// HumanSystem.h - P3 system v0: needs, aging, Hunger events, starvation/thirst deaths.
// Purpose: the first P3 ISystem. Later versions add decisions and actions on top.
// Determinism: uses NO random numbers. Iterates humans in ascending id order (id == index).
//              All state lives in the Simulation (humans, history, metrics); the system only
//              holds the Tuning constants, so save/load needs nothing extra.
// Do NOT register together with tools/DemoSystem: both would age humans and change hunger.
// Complexity: O(humans) per tick.
// Who uses it: P3 tests and tools/P3Run now; the real simulation later.
#pragma once
#include "core/sim/ISystem.h"
#include "core/common/Tuning.h"

namespace tge {

class HumanSystem : public ISystem {
    Tuning tune_;
public:
    explicit HumanSystem(const Tuning& t = Tuning()) : tune_(t) {}
    void onTick(SimContext& ctx) override;
};

} // namespace tge