// Human.h - human contract. P3 owns the model; this is v1 (adds the full P3 attribute set).
// Purpose: plain-data human record used by P1 sim/history, P2 world, P3 society and P4 gui.
// Rules: all values are integers 0..100 unless noted (wealth may exceed 100).
//        Humans refer to each other by HumanId, never by pointer.
// v1 is ADDITIVE: every field P1 already used (hunger, health, wealth, happiness, inv, action)
//        keeps its meaning, and Attr selectors 0..3 keep P1's EditAttribute numbering.
// Complexity: O(1) plain data.
// Who uses it: everyone.
#pragma once
#include <string>
#include "core/common/Types.h"
#include "core/common/Fnv.h"

namespace tge {

struct Inventory {
    int food = 0, water = 0, wood = 0, stone = 0;
};

// Every action must have a real effect. A tie between equal scores breaks by this numeric order.
enum class ActionType : uint8_t {
    Idle = 0, Move,
    Eat, Drink, Rest, Forage,
    Farm,       // PENDING decision D3 (only regrowth may create food); may be deleted
    Work,
    Socialize, Gossip, Share, Steal, Hoard, Court,
    Flee, Rescue, Revenge, Embezzle,
    COUNT
};

// Death events carry param = (int)DeathCause. Numbers MATCH Narrator::deathCause on purpose.
// Thirst = 7 needs "case 7" added in Narrator::deathCause (ask P1).
enum class DeathCause : uint8_t {
    Starvation = 0, OldAge = 1, Fire = 2, Flood = 3, Sickness = 4, Violence = 5, Exposure = 6, Thirst = 7
};

// Every editable number on a Human. Selectors 0..3 are P1's original EditAttribute numbering.
enum class Attr : uint8_t {
    Hunger = 0, Health, Wealth, Happiness,                  // 0..3: legacy P1 selectors
    Thirst, Energy, Stress,                                 // needs
    Greed, Empathy, Aggression, Honesty, Ambition,          // personality
    Jealousy, Loyalty, Laziness, Sociability,
    Intelligence, Creativity,                               // cognition
    Foraging, Farming, Fighting,                            // skills
    Anger, Loneliness,                                      // emotion
    RomanticDrive,                                          // romance (first thing cut if late)
    COUNT
};
constexpr int ATTR_COUNT = (int)Attr::COUNT;
constexpr int ATTR_FIRST_TRAIT = (int)Attr::Greed;      // trait templates cover Greed..Fighting
constexpr int ATTR_LAST_TRAIT = (int)Attr::Fighting;

inline const char* attrName(Attr a) {
    switch (a) {
        case Attr::Hunger: return "hunger";
        case Attr::Health: return "health";
        case Attr::Wealth: return "wealth";
        case Attr::Happiness: return "happiness";
        case Attr::Thirst: return "thirst";
        case Attr::Energy: return "energy";
        case Attr::Stress: return "stress";
        case Attr::Greed: return "greed";
        case Attr::Empathy: return "empathy";
        case Attr::Aggression: return "aggression";
        case Attr::Honesty: return "honesty";
        case Attr::Ambition: return "ambition";
        case Attr::Jealousy: return "jealousy";
        case Attr::Loyalty: return "loyalty";
        case Attr::Laziness: return "laziness";
        case Attr::Sociability: return "sociability";
        case Attr::Intelligence: return "intelligence";
        case Attr::Creativity: return "creativity";
        case Attr::Foraging: return "foraging";
        case Attr::Farming: return "farming";
        case Attr::Fighting: return "fighting";
        case Attr::Anger: return "anger";
        case Attr::Loneliness: return "loneliness";
        case Attr::RomanticDrive: return "romanticDrive";
        default: return "?";
    }
}

// One remembered significant event. At most MEMORY_SLOTS per human (lowest score is evicted).
constexpr int MEMORY_SLOTS = 24;
struct Memory {
    EventId event = -1;
    Tick tick = 0;
    HumanId other = -1;
    int salience = 0;     // 0..100
    int valence = 0;      // -100..100
    int confidence = 0;   // 0..100
};

// "Why did he do it?" - filled by the decision engine, shown by the GUI.
// lines[] holds the full detail for the CHOSEN action only (max 8 considerations).
// runnerUp[] holds name + score only. NOT hashed and NOT saved (recomputed every tick).
struct Explanation {
    ActionType chosen = ActionType::Idle;
    int chosenScore = 0;
    struct Line { const char* what = ""; int value = 0, weight = 0, contribution = 0; };
    Line lines[8];
    int lineCount = 0;
    ActionType runnerUp[2] = {ActionType::Idle, ActionType::Idle};
    int runnerUpScore[2] = {0, 0};
};

struct Human {
    // identity
    HumanId id = -1;
    std::string name;
    int ageDays = 0;
    bool alive = true;
    TileCoord pos{0, 0};
    HumanId parent[2] = {-1, -1};   // cuttable with romance/births
    HumanId partner = -1;           // cuttable with romance/births
    int settlement = -1;            // -1 = none. ASSUMPTION: one settlement, id 0

    // needs (0 = fine, 100 = dying for hunger/thirst; energy 100 = full)
    int hunger = 0;
    int health = 100;
    int wealth = 0;      // P1 legacy: may exceed 100; used by the wealth index / Gini
    int happiness = 50;  // P1 legacy: no P3 mechanism yet (candidate for deletion)
    int thirst = 0;
    int energy = 100;
    int stress = 0;

    // personality
    int greed = 50, empathy = 50, aggression = 50, honesty = 50, ambition = 50;
    int jealousy = 50, loyalty = 50, laziness = 50, sociability = 50;
    // cognition (creativity is PENDING with Farm, decision D3)
    int intelligence = 50, creativity = 50;
    // skills (farming is PENDING with Farm, decision D3)
    int foraging = 10, farming = 10, fighting = 10;
    // emotion
    int anger = 0, loneliness = 0;
    // romance (cuttable)
    int romanticDrive = 50;

    // state
    Inventory inv;
    ActionType action = ActionType::Idle;
    TileCoord target{-1, -1};       // ASSUMPTION (decision D6): store only the target, P2's cache holds paths
    EventId lastHungerEvent = -1;   // Theft cites this as its cause
    bool hungerFlag = false;        // hysteresis for the Hunger event
    Memory memory[MEMORY_SLOTS];
    int memoryCount = 0;
    Explanation lastWhy;            // not hashed, not saved

    // Pointer to the field behind an Attr (nullptr for COUNT). Used by the GUI, EditAttribute,
    // the population generator and save/load. Every Attr must map to a distinct field (tested).
    int* attr(Attr a) {
        switch (a) {
            case Attr::Hunger: return &hunger;
            case Attr::Health: return &health;
            case Attr::Wealth: return &wealth;
            case Attr::Happiness: return &happiness;
            case Attr::Thirst: return &thirst;
            case Attr::Energy: return &energy;
            case Attr::Stress: return &stress;
            case Attr::Greed: return &greed;
            case Attr::Empathy: return &empathy;
            case Attr::Aggression: return &aggression;
            case Attr::Honesty: return &honesty;
            case Attr::Ambition: return &ambition;
            case Attr::Jealousy: return &jealousy;
            case Attr::Loyalty: return &loyalty;
            case Attr::Laziness: return &laziness;
            case Attr::Sociability: return &sociability;
            case Attr::Intelligence: return &intelligence;
            case Attr::Creativity: return &creativity;
            case Attr::Foraging: return &foraging;
            case Attr::Farming: return &farming;
            case Attr::Fighting: return &fighting;
            case Attr::Anger: return &anger;
            case Attr::Loneliness: return &loneliness;
            case Attr::RomanticDrive: return &romanticDrive;
            default: return nullptr;
        }
    }
    const int* attr(Attr a) const { return const_cast<Human*>(this)->attr(a); }

    // Canonical state for stateHash(). Everything except lastWhy.
    void hashInto(Fnv& f) const {
        f.add32((uint32_t)id);
        f.addStr(name.data(), name.size());
        f.add32((uint32_t)ageDays);
        f.addBool(alive);
        f.add16((uint16_t)pos.x); f.add16((uint16_t)pos.y);
        f.add32((uint32_t)parent[0]); f.add32((uint32_t)parent[1]);
        f.add32((uint32_t)partner);
        f.add32((uint32_t)settlement);
        for (int i = 0; i < ATTR_COUNT; ++i) f.add32((uint32_t)*attr((Attr)i));
        f.add32((uint32_t)inv.food); f.add32((uint32_t)inv.water);
        f.add32((uint32_t)inv.wood); f.add32((uint32_t)inv.stone);
        f.add8((uint8_t)action);
        f.add16((uint16_t)target.x); f.add16((uint16_t)target.y);
        f.add32((uint32_t)lastHungerEvent);
        f.addBool(hungerFlag);
        f.add32((uint32_t)memoryCount);
        for (int i = 0; i < memoryCount && i < MEMORY_SLOTS; ++i) {
            const Memory& m = memory[i];
            f.add32((uint32_t)m.event);
            f.add64((uint64_t)m.tick);
            f.add32((uint32_t)m.other);
            f.add32((uint32_t)m.salience);
            f.add32((uint32_t)m.valence);
            f.add32((uint32_t)m.confidence);
        }
    }
};

} // namespace tge