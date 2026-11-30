// Tuning.h - gameplay tuning knobs (P1 owns the file; P3 fills the Humans/Society block).
// Purpose: ONE place for balance numbers so tuning is one edit. All values are integers.
// Complexity: O(1).
// Who uses it: P2 environment, P3 humans/society.
// NOTE: values under "P3 v1 additions" are PLACEHOLDER first guesses. Tune from Day 7.
#pragma once

namespace tge {

struct Tuning {
    // Environment (P2)
    int foodRegrowthPerTick   = 2;
    int fireSpreadChancePct   = 15;
    int floodRecedePerTick    = 5;

    // Humans (P3) - original P1 skeleton fields, unchanged
    int hungerPerTick         = 3;
    int starveDamageThreshold = 90;
    int theftChancePct        = 8;
    int rumorSpreadChancePct  = 20;

    // Society (P3) - original P1 skeleton fields, unchanged
    int leaderVoteThreshold   = 5;
    int embezzleChancePct     = 5;

    // ---- P3 v1 additions (PLACEHOLDER values) ----
    // Needs
    int thirstPerTick         = 4;
    int hungerEventOn         = 70;   // record a Hunger event when hunger reaches this
    int hungerEventOff        = 40;   // re-arm when hunger falls to this (hysteresis)
    int starveDamage          = 5;    // health lost per tick while hunger or thirst is 100
    // Decisions
    int switchMargin          = 10;   // new action must beat the current one by this much
    int urgentNeed            = 80;   // a need above this interrupts the current action
    // Crime
    int hoardLimit            = 12;
    int hoardTrustHit         = 10;
    int theftRadius           = 3;
    int witnessRadius         = 4;
    // Rumors and memory
    int beliefThreshold       = 30;   // below this a human will not repeat a rumor
    int minBelief             = 5;    // below this a rumor is not even believed
    int memoryDecayPct        = 97;   // recency decay per day
    // Families
    int gestationDays         = 270;
    int personalityDriftDays  = 30;   // personality moves at most +-1 per this many ticks
    // Population generator
    int popNoise              = 15;   // +- noise added to each template trait
    int popSpawnRadius        = 6;    // village radius in tiles
    int popMiddlePct          = 20;   // % of humans aged 36-55
    int popElderPct           = 10;   // % of humans aged 60-78
};

} // namespace tge