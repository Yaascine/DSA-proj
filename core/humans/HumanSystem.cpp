// HumanSystem.cpp - see HumanSystem.h. Read it top to bottom: helpers, then the four phases.
#include "core/humans/HumanSystem.h"
#include "core/humans/Utility.h"
#include "core/sim/SimContext.h"
#include "core/dsa/Sorting.h"
#include <vector>

namespace tge {

namespace humansys {

uint64_t intentKey(Tick tick, HumanId id) {
    uint64_t z = (uint64_t)tick * 0x9e3779b97f4a7c15ULL + (uint64_t)(uint32_t)id;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

bool intentLess(const Intent& a, const Intent& b) {
    return a.key != b.key ? a.key < b.key : a.id < b.id;
}

} // namespace humansys

namespace {

using humansys::Intent;
using humansys::IntentKind;
using utility::Consideration;
using utility::Curve;

// ---------------------------------------------------------------- small helpers

int iabs(int v) { return v < 0 ? -v : v; }

int chebyshev(TileCoord a, TileCoord b) {
    int dx = iabs(a.x - b.x), dy = iabs(a.y - b.y);
    return dx > dy ? dx : dy;
}

bool inBounds(const World& w, int x, int y) {
    return x >= 0 && y >= 0 && x < w.width() && y < w.height();
}

bool isWaterTerrain(Terrain t) {
    return t == Terrain::Lake || t == Terrain::Ocean || t == Terrain::DeepOcean;
}

// Water on this tile or on one of its 8 neighbours: a human standing here can drink.
bool waterNextTo(const World& w, TileCoord c) {
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx) {
            int x = c.x + dx, y = c.y + dy;
            if (inBounds(w, x, y) && isWaterTerrain(w.tile({(int16_t)x, (int16_t)y}).terrain)) return true;
        }
    return false;
}

// A "spot" is a tile a human can stand on (World::passable) and use:
//   Food  : the tile still holds food
//   Water : water is within one step
enum class Spot { Food, Water };

bool spotOk(const World& w, TileCoord c, Spot kind) {
    if (!inBounds(w, c.x, c.y) || !w.passable(c)) return false;
    if (kind == Spot::Food) return w.tile(c).stock[(int)Resource::Food] > 0;
    return waterNextTo(w, c);
}

// Nearest spot within `radius`, scanning rings outward (distance 0, 1, 2, ...), each ring row by row,
// left to right. The first match wins, so the answer is deterministic. dist = ring number.
bool findSpot(const World& w, TileCoord from, int radius, Spot kind, TileCoord& out, int& dist) {
    for (int r = 0; r <= radius; ++r) {
        for (int dy = -r; dy <= r; ++dy) {
            // top and bottom rows of the ring: every tile; middle rows: only the two ends
            int stepX = (dy == -r || dy == r) ? 1 : 2 * r;
            for (int dx = -r; dx <= r; dx += stepX) {
                TileCoord c{(int16_t)(from.x + dx), (int16_t)(from.y + dy)};
                if (spotOk(w, c, kind)) { out = c; dist = r; return true; }
            }
        }
    }
    return false;
}

// One 4-neighbour step toward `to`: the axis with the bigger gap first, then the other axis.
// Returns false when both are blocked (known limitation until P2's findPath exists).
bool stepToward(const World& w, TileCoord from, TileCoord to, TileCoord& next) {
    int dx = to.x - from.x, dy = to.y - from.y;
    int sx = dx > 0 ? 1 : (dx < 0 ? -1 : 0);
    int sy = dy > 0 ? 1 : (dy < 0 ? -1 : 0);
    TileCoord viaX{(int16_t)(from.x + sx), from.y};
    TileCoord viaY{from.x, (int16_t)(from.y + sy)};
    const bool xFirst = iabs(dx) >= iabs(dy);
    for (int pass = 0; pass < 2; ++pass) {
        const bool tryX = (pass == 0) == xFirst;
        if (tryX) { if (sx != 0 && w.passable(viaX)) { next = viaX; return true; } }
        else      { if (sy != 0 && w.passable(viaY)) { next = viaY; return true; } }
    }
    return false;
}

// Has the current action reached its own finish rule? (Idle and unused actions: always finished.)
bool actionFinished(const Human& h, const HumanTuning& T) {
    switch (h.action) {
        case ActionType::Eat:    return h.hunger <= T.eatUntil || h.inv.food <= 0;
        case ActionType::Drink:  return h.thirst <= T.drinkUntil;
        case ActionType::Rest:   return h.energy >= T.restUntil;
        case ActionType::Forage: return h.inv.food >= T.forageGoal;
        default:                 return true;
    }
}

// How much one Forage action picks up: skill-scaled, between 1 and forageMax.
int forageYield(const Human& h, const HumanTuning& T) {
    int y = T.forageMax * (h.foraging + 25) / 75;
    return y < 1 ? 1 : (y > T.forageMax ? T.forageMax : y);
}

// One action's worth of considerations, built fresh every decision.
struct Option {
    bool feasible = false;
    int count = 0;
    Consideration c[utility::MAX_CONSIDERATIONS];
};

void addLine(Option& o, const char* what, Curve curve, int input, int weight) {
    if (o.count >= utility::MAX_CONSIDERATIONS) return;
    Consideration& c = o.c[o.count++];
    c.what = what;                    // string literals only
    c.curve = curve;
    c.input = input;
    c.weight = weight;
}

} // namespace

// ---------------------------------------------------------------- the tick

void HumanSystem::onTick(SimContext& ctx) {
    updateNeeds(ctx);
    decide(ctx);
    resolve(ctx);
    endOfTick(ctx);
}

// Phase 1: time passes for everybody.
void HumanSystem::updateNeeds(SimContext& ctx) {
    const HumanTuning& T = tune_.human;
    DynArray<Human>& humans = *ctx.humans;
    History& history = *ctx.history;

    for (size_t i = 0; i < humans.size(); ++i) {      // ascending id (id == index)
        Human& h = humans[i];
        if (!h.alive) continue;                       // dead humans never act

        h.ageDays++;
        h.setAttr(Attr::Hunger, h.hunger + T.hungerPerTick);
        h.setAttr(Attr::Thirst, h.thirst + T.thirstPerTick);

        // One Hunger event per hunger episode: fires when hunger reaches hungerEventOn,
        // re-arms when it falls to hungerEventOff. Theft later cites lastHungerEvent as its cause.
        if (!h.hungerFlag && h.hunger >= T.hungerEventOn) {
            h.lastHungerEvent = history.record(EventType::Hunger, ctx.tick, {h.id}, h.pos,
                                               h.hunger, {}, EF_VERIFIED);
            h.hungerFlag = true;
        } else if (h.hungerFlag && h.hunger <= T.hungerEventOff) {
            h.hungerFlag = false;
        }
    }
}

// Phase 2: every human chooses ONE action and queues ONE intent. Reads shared state, changes none.
void HumanSystem::decide(SimContext& ctx) {
    const HumanTuning& T = tune_.human;
    const World& world = *ctx.worldObj;
    DynArray<Human>& humans = *ctx.humans;
    intents_.clear();

    for (size_t i = 0; i < humans.size(); ++i) {
        Human& h = humans[i];
        if (!h.alive) continue;

        // ---- 1) look around: where is food, where is water?
        // Standing on a good spot beats everything; a walker keeps its committed target while it
        // is still good (no dithering between two equally near tiles); otherwise search.
        TileCoord foodSpot{-1, -1}, waterSpot{-1, -1};
        int foodDist = 0, waterDist = 0;
        bool haveFood = false, haveWater = false;

        if (h.inv.food < T.forageGoal) {              // a full pack does not forage: skip the search
            if (spotOk(world, h.pos, Spot::Food)) { foodSpot = h.pos; foodDist = 0; haveFood = true; }
            else if (h.action == ActionType::Forage && spotOk(world, h.target, Spot::Food) &&
                     chebyshev(h.pos, h.target) <= T.searchRadius) {
                foodSpot = h.target; foodDist = chebyshev(h.pos, foodSpot); haveFood = true;
            } else haveFood = findSpot(world, h.pos, T.searchRadius, Spot::Food, foodSpot, foodDist);
        }
        if (spotOk(world, h.pos, Spot::Water)) { waterSpot = h.pos; waterDist = 0; haveWater = true; }
        else if (h.action == ActionType::Drink && spotOk(world, h.target, Spot::Water) &&
                 chebyshev(h.pos, h.target) <= T.searchRadius) {
            waterSpot = h.target; waterDist = chebyshev(h.pos, waterSpot); haveWater = true;
        } else haveWater = findSpot(world, h.pos, T.searchRadius, Spot::Water, waterSpot, waterDist);

        // ---- 2) one block per action: is it possible, and why would this human want it?
        Option opt[ACTION_COUNT];

        Option& idle = opt[(int)ActionType::Idle];
        idle.feasible = true;
        addLine(idle, "baseline", Curve::Linear, T.idleScore, 1);

        Option& rest = opt[(int)ActionType::Rest];
        rest.feasible = true;
        addLine(rest, "tiredness", Curve::Quad, 100 - h.energy, T.wRestTired);

        Option& eat = opt[(int)ActionType::Eat];
        eat.feasible = h.inv.food > 0;
        addLine(eat, "hunger", Curve::Quad, h.hunger, T.wEatHunger);

        // Forage cares about hunger that the food in the pack does NOT already cover.
        Option& forage = opt[(int)ActionType::Forage];
        forage.feasible = haveFood;
        addLine(forage, "unmet hunger", Curve::Quad, h.hunger - h.inv.food * T.eatRelief, T.wForageHunger);
        addLine(forage, "food nearby", Curve::Linear, 100 - T.nearFalloff * foodDist, T.wForageNear);
        addLine(forage, "laziness", Curve::Linear, h.laziness, -T.wForageLazy);   // AGAINST

        Option& drink = opt[(int)ActionType::Drink];
        drink.feasible = haveWater;
        addLine(drink, "thirst", Curve::Quad, h.thirst, T.wDrinkThirst);
        addLine(drink, "water nearby", Curve::Linear, 100 - T.nearFalloff * waterDist, T.wDrinkNear);

        int score[ACTION_COUNT];
        bool feasible[ACTION_COUNT];
        for (int a = 0; a < ACTION_COUNT; ++a) {
            feasible[a] = opt[a].feasible;
            score[a] = feasible[a] ? utility::scoreOf(opt[a].c, opt[a].count) : 0;
        }

        // ---- 3) choose (with persistence) and store the explanation
        const bool urgent = h.hunger > T.urgentNeed || h.thirst > T.urgentNeed ||
                            (100 - h.energy) > T.urgentNeed;
        const bool finished = actionFinished(h, T);
        const ActionType chosen = utility::choose(score, feasible, h.action, finished,
                                                  urgent, T.switchMargin);
        const bool wasRunning = h.action != ActionType::Idle && feasible[(int)h.action] && !finished;
        h.lastWhy.chosen = chosen;
        h.lastWhy.chosenScore = score[(int)chosen];
        utility::fillExplanation(opt[(int)chosen].c, opt[(int)chosen].count, h.lastWhy);
        utility::rankOthers(score, feasible, chosen, h.lastWhy.runnerUp, h.lastWhy.runnerUpScore);

        if (chosen != h.action) {
            ++stats_.actionSwitches;
            if (wasRunning) ++stats_.interrupts;          // persistence was overruled (margin or urgent need)
        }
        h.action = chosen;
        ++stats_.actionDays[(int)chosen];
        h.target = {-1, -1};
        if (chosen == ActionType::Forage) h.target = foodSpot;
        if (chosen == ActionType::Drink) h.target = waterSpot;

        // ---- 4) queue the intent
        Intent in;
        in.id = h.id;
        in.key = humansys::intentKey(ctx.tick, h.id);
        bool queue = false;
        TileCoord next{0, 0};
        switch (chosen) {
            case ActionType::Eat:   in.kind = IntentKind::Eat;  queue = true; break;
            case ActionType::Rest:  in.kind = IntentKind::Rest; queue = true; break;
            case ActionType::Drink:
                if (h.pos == waterSpot) { in.kind = IntentKind::Drink; queue = true; }
                else if (stepToward(world, h.pos, waterSpot, next)) { in.kind = IntentKind::Step; in.tile = next; queue = true; }
                break;
            case ActionType::Forage:
                if (h.pos == foodSpot) { in.kind = IntentKind::Take; in.tile = h.pos; queue = true; }
                else if (stepToward(world, h.pos, foodSpot, next)) { in.kind = IntentKind::Step; in.tile = next; queue = true; }
                break;
            default: break;                                  // Idle (and actions not built yet): nothing to do
        }
        if (queue) intents_.push_back(in);
    }
}

// Phase 3: apply the intents in hash-key order. Each one is rechecked: the world may have changed
// since the decision (another human emptied the tile first).
void HumanSystem::resolve(SimContext& ctx) {
    const HumanTuning& T = tune_.human;
    World& world = *ctx.worldObj;
    DynArray<Human>& humans = *ctx.humans;

    mergeSort<humansys::Intent>(intents_, humansys::intentLess, &sortStats_);

    for (size_t k = 0; k < intents_.size(); ++k) {
        const Intent& in = intents_[k];
        Human& h = humans[(size_t)in.id];
        if (!h.alive) continue;

        switch (in.kind) {
            case IntentKind::Step:
                if (world.passable(in.tile)) {
                    h.pos = in.tile;
                    ++stats_.steps;
                    h.setAttr(Attr::Energy, h.energy - T.exertionCost);
                }
                break;
            case IntentKind::Take: {
                int want = T.forageGoal - h.inv.food;
                if (want < 1) want = 1;
                int amount = forageYield(h, T);
                if (amount > want) amount = want;
                int got = world.takeResource(in.tile, Resource::Food, amount);   // really taken, never created
                if (got > 0) { h.inv.food += got; stats_.foodForaged += got; }
                else ++stats_.failedTakes;
                h.setAttr(Attr::Energy, h.energy - T.exertionCost);
                break;
            }
            case IntentKind::Eat:
                if (h.inv.food > 0) {
                    --h.inv.food;
                    ++stats_.foodEaten;
                    h.setAttr(Attr::Hunger, h.hunger - T.eatRelief);
                }
                break;
            case IntentKind::Drink:
                if (waterNextTo(world, h.pos)) {
                    h.setAttr(Attr::Thirst, h.thirst - T.drinkRelief);
                    ++stats_.drinks;
                }
                break;
            case IntentKind::Rest:
                h.setAttr(Attr::Energy, h.energy + T.restGain);
                break;
        }
    }
}

// Phase 4: derived numbers, damage, regeneration, death. Done LAST so a human who eats this tick
// is not killed by the hunger he just fixed.
void HumanSystem::endOfTick(SimContext& ctx) {
    const HumanTuning& T = tune_.human;
    DynArray<Human>& humans = *ctx.humans;
    History& history = *ctx.history;
    Metrics& metrics = *ctx.metrics;

    for (size_t i = 0; i < humans.size(); ++i) {
        Human& h = humans[i];
        if (!h.alive) continue;

        // wealth is not a mechanism: it is derived so P1's wealth index / Gini has something to read
        h.setAttr(Attr::Wealth, h.inv.food + 2 * h.inv.wood + 3 * h.inv.stone);

        if (h.hunger >= 100 || h.thirst >= 100)
            h.setAttr(Attr::Health, h.health - T.starveDamage);
        else if (h.hunger < T.regenBelow && h.thirst < T.regenBelow)
            h.setAttr(Attr::Health, h.health + T.healthRegenPerTick);

        if (h.health <= 0) {
            // ASSUMPTION: when both are at 100, thirst is blamed (it kills faster).
            DeathCause cause = (h.thirst >= 100) ? DeathCause::Thirst : DeathCause::Starvation;
            std::vector<EventId> causes;
            if (cause == DeathCause::Starvation && h.lastHungerEvent >= 0)
                causes.push_back(h.lastHungerEvent);  // explicit cause edge, never inferred
            history.record(EventType::Death, ctx.tick, {h.id}, h.pos, (int)cause, causes, EF_VERIFIED);
            h.alive = false;
            h.action = ActionType::Idle;
            h.target = {-1, -1};
            ++metrics.deaths;
        }
    }
}

} // namespace tge
