// PopulationGen.h - builds the starting population (P3). Tuning: tune.human.pop*.
// Purpose: turn templates + noise into humans placed on LAND in a village cluster.
// Determinism: uses ONLY the population RNG stream (sim.rngPop()); fixed iteration order.
// Complexity: O(count + tiles near the village centre).
// Who uses it: tests now; the headless runner, scenarios and GUI later.
#pragma once
#include "core/sim/Simulation.h"
#include "core/humans/Templates.h"
#include "core/common/Tuning.h"

namespace tge {
namespace PopulationGen {

// Land the village may stand on (not ocean, lake, mountain or snow).
bool isSpawnable(Terrain t);

// Fills a simulation (normally constructed with initialPop = 0) with `count` humans.
// Humans are created through Simulation::birthHuman (single id authority), then overwritten.
// sim.metrics().births is restored afterwards: the starting population is not "births".
// Returns how many humans were created (0 if there was no usable land or no templates).
int populate(Simulation& sim, int count, const DynArray<Template>& templates, const Tuning& tune);

} // namespace PopulationGen
} // namespace tge