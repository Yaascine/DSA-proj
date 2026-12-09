// Tuning.h - gameplay tuning knobs (P1 owns the file; P3 owns the HumanTuning block).
// Purpose: ONE place for balance numbers so tuning is one edit. All values are integers.
// Rule: tuning is NOT changed while a simulation runs, so it is neither saved nor hashed.
//       If an experiment ever changes tuning at runtime, add those fields to save + hash FIRST.
// Complexity: O(1).
// Who uses it: P2 environment (the three top-level fields), P3 humans/society (tune.human.*).
// NOTE: every value in HumanTuning is a PLACEHOLDER first guess. Tune from Day 7.
#pragma once

namespace tge {

// Everything P3 can tune. Read it as: need -> action -> score -> crime.
struct HumanTuning {
    // ---- Needs (per tick = per day) ----
    int hungerPerTick         = 3;    // hunger gained per day
    int thirstPerTick         = 4;    // thirst gained per day
    int hungerEventOn         = 70;   // record a Hunger event when hunger reaches this
    int hungerEventOff        = 40;   // re-arm when hunger falls to this (hysteresis)
    int starveDamage          = 5;    // health lost per tick while hunger or thirst is 100
    int healthRegenPerTick    = 1;    // health gained per tick ...
    int regenBelow            = 50;   // ... while hunger AND thirst are both below this

    // ---- Doing things (Day 3 actions) ----
    int eatRelief             = 20;   // hunger removed by ONE food (GUESS: 1 food = a snack)
    int eatUntil              = 20;   // Eat finishes when hunger is at or below this
    int drinkRelief           = 40;   // thirst removed by one Drink action
    int drinkUntil            = 10;   // Drink finishes when thirst is at or below this
    int forageMax             = 3;    // most food one Forage action can pick up (skill lowers it)
    int forageGoal            = 6;    // Forage finishes when the pack holds this much food
    int searchRadius          = 12;   // how far (in tiles) a human looks for food or water
    int restGain              = 10;   // energy gained per Rest action
    int restUntil             = 90;   // Rest finishes when energy reaches this
    int exertionCost          = 2;    // energy lost per walking/foraging action

    // ---- Decisions: utility weights (see HumanSystem.cpp, one block per action) ----
    int idleScore             = 35;   // baseline: Idle wins when nothing scores higher
    int switchMargin          = 10;   // a new action must beat the current one by this much
    int urgentNeed            = 80;   // a need above this interrupts the current action
    int nearFalloff           = 8;    // "nearby" value = 100 - nearFalloff * distance (min 0)
    int wEatHunger            = 10;   // Eat: hunger (quadratic)
    int wForageHunger         = 8;    // Forage: hunger not covered by carried food (quadratic)
    int wForageNear           = 2;    // Forage: food is close
    int wForageLazy           = 2;    // Forage: laziness counts AGAINST
    int wDrinkThirst          = 8;    // Drink: thirst (quadratic)
    int wDrinkNear            = 2;    // Drink: water is close
    int wRestTired            = 1;    // Rest: tiredness (quadratic)

    // ---- Crime (Day 4+) ----
    int hoardLimit            = 12;
    int hoardTrustHit         = 10;
    int theftRadius           = 3;
    int witnessRadius         = 4;
    int theftChancePct        = 8;    // original P1 skeleton field (not used yet)

    // ---- Rumors and memory (Day 5+) ----
    int beliefThreshold       = 30;   // below this a human will not repeat a rumor
    int minBelief             = 5;    // below this a rumor is not even believed
    int memoryDecayPct        = 97;   // recency decay per day
    int rumorSpreadChancePct  = 20;   // original P1 skeleton field (not used yet)

    // ---- Society (Day 6+) ----
    int leaderVoteThreshold   = 5;    // original P1 skeleton field (not used yet)
    int embezzleChancePct     = 5;    // original P1 skeleton field (not used yet)

    // ---- Families (cut first) ----
    int gestationDays         = 270;
    int personalityDriftDays  = 30;   // personality moves at most +-1 per this many ticks

    // ---- Population generator ----
    int popNoise              = 15;   // +- noise added to each template trait
    int popSpawnRadius        = 6;    // village radius in tiles
    int popMiddlePct          = 20;   // % of humans aged 36-55
    int popElderPct           = 10;   // % of humans aged 60-78

    // ---- P1 skeleton field that nothing uses (the death rule is "hunger or thirst == 100") ----
    int starveDamageThreshold = 90;
};

struct Tuning {
    // Environment (P2) - unchanged and still loose, as agreed
    int foodRegrowthPerTick   = 2;
    int fireSpreadChancePct   = 15;
    int floodRecedePerTick    = 5;

    // Humans and society (P3)
    HumanTuning human;
};

} // namespace tge
