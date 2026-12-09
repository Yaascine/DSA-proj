// HumanSystem.h - P3 system v1: needs, utility decisions, intents, resolution, deaths.
// Purpose: the P3 ISystem. One onTick runs four phases:
//          1) needs   : age, hunger, thirst, Hunger events                      (all humans, ascending id)
//          2) decide  : look around, score actions, pick one, fill the Explanation, QUEUE one intent
//                       (reads the world and the human's own state; writes only the human's own
//                        action/target/lastWhy)
//          3) resolve : sort the intents by a hash key (NOT by id, so nobody always wins a contested
//                       item), then apply them one by one, rechecking that they are still possible
//          4) end     : derived wealth, starvation damage / regeneration, deaths
// Actions in v1: Idle, Eat, Drink, Rest, Forage. Walking is part of Forage/Drink (ActionType::Move is
//          reserved for later travel such as Work, Flee, Rescue).
// Determinism: NO random numbers. Ties break by ActionType value. Everything a decision reads is saved
//          and hashed (Human fields + World), so save/load mid-run gives the same hash.
//          The members below (intents_, stats_, sortStats_) are scratch/diagnostics: not saved, not hashed.
// Do NOT register together with tools/DemoSystem: both would age humans and change hunger.
// Register tools/P3Ecology (or P2's environment) BEFORE this system so food regrows first.
// Complexity: O(humans * search area) per tick; sorting the intents is O(n log n) with our mergeSort.
// Who uses it: P3 tests and tools/P3Run now; the real simulation later.
#pragma once
#include "core/sim/ISystem.h"
#include "core/common/Tuning.h"
#include "core/dsa/DynArray.h"
#include "core/dsa/DsaStats.h"
#include "core/humans/Human.h"

namespace tge {

namespace humansys {

// What one human wants to do this tick. Queued by the decide phase, applied by the resolve phase.
enum class IntentKind : uint8_t { Step, Take, Eat, Drink, Rest };

struct Intent {
    uint64_t key = 0;                 // sort key: mix(tick, id), see intentKey
    HumanId id = -1;
    IntentKind kind = IntentKind::Eat;
    TileCoord tile{0, 0};             // Step: the tile to walk to. Take: the tile to pick food from.
};

// splitmix64-style mix of (tick, id). No RNG draw. Different every tick, so the order in which
// contested intents are resolved changes every tick and no id is always first.
uint64_t intentKey(Tick tick, HumanId id);

// Resolve order: smaller key first, ties by smaller id. Plain function (our sorts take no captures).
bool intentLess(const Intent& a, const Intent& b);

} // namespace humansys

class HumanSystem : public ISystem {
public:
    // Counters for tests and tools. NOT saved, NOT hashed (a loaded game starts them at 0).
    struct Stats {
        long long foodEaten = 0;        // food units eaten (conservation check)
        long long foodForaged = 0;      // food units taken from tiles
        long long drinks = 0;
        long long steps = 0;
        long long failedTakes = 0;      // arrived, but another human had already emptied the tile
        long long actionSwitches = 0;   // times a human's chosen action differed from yesterday's
        long long interrupts = 0;       // times a still-running action (feasible, unfinished) was replaced
        long long actionDays[ACTION_COUNT] = {};   // human-days spent per chosen action
    };

private:
    Tuning tune_;
    Stats stats_;
    DsaStats sortStats_;                  // comparisons/swaps of our mergeSort (diagnostics)
    DynArray<humansys::Intent> intents_;  // cleared at the start of every decide phase

    void updateNeeds(SimContext& ctx);
    void decide(SimContext& ctx);
    void resolve(SimContext& ctx);
    void endOfTick(SimContext& ctx);

public:
    explicit HumanSystem(const Tuning& t = Tuning()) : tune_(t) {}
    void onTick(SimContext& ctx) override;

    const Stats& stats() const { return stats_; }
    const DsaStats& sortStats() const { return sortStats_; }
    const Tuning& tuning() const { return tune_; }
};

} // namespace tge
