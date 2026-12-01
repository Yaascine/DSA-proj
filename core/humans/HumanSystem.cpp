// HumanSystem.cpp - needs update, Hunger event (with hysteresis), starvation/thirst death.
#include "core/humans/HumanSystem.h"
#include "core/sim/SimContext.h"
#include "core/humans/Human.h"
#include <vector>

namespace tge {

namespace {
int clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
}

void HumanSystem::onTick(SimContext& ctx) {
    DynArray<Human>& humans = *ctx.humans;
    History& history = *ctx.history;
    Metrics& metrics = *ctx.metrics;

    for (size_t i = 0; i < humans.size(); ++i) {      // ascending id (id == index)
        Human& h = humans[i];
        if (!h.alive) continue;                       // dead humans never act

        h.ageDays++;
        h.hunger = clamp100(h.hunger + tune_.hungerPerTick);
        h.thirst = clamp100(h.thirst + tune_.thirstPerTick);

        // One Hunger event per hunger episode: fires when hunger reaches hungerEventOn,
        // re-arms when it falls to hungerEventOff. Theft later cites lastHungerEvent as its cause.
        if (!h.hungerFlag && h.hunger >= tune_.hungerEventOn) {
            h.lastHungerEvent = history.record(EventType::Hunger, ctx.tick, {h.id}, h.pos,
                                               h.hunger, {}, EF_VERIFIED);
            h.hungerFlag = true;
        } else if (h.hungerFlag && h.hunger <= tune_.hungerEventOff) {
            h.hungerFlag = false;
        }

        // Only needs can hurt for now. Fire/flood/violence add their own damage and causes later.
        if (h.hunger >= 100 || h.thirst >= 100) h.health -= tune_.starveDamage;

        if (h.health <= 0) {
            h.health = 0;
            // ASSUMPTION: when both are at 100, thirst is blamed (it kills faster).
            DeathCause cause = (h.thirst >= 100) ? DeathCause::Thirst : DeathCause::Starvation;
            std::vector<EventId> causes;
            if (cause == DeathCause::Starvation && h.lastHungerEvent >= 0)
                causes.push_back(h.lastHungerEvent);  // explicit cause edge, never inferred
            history.record(EventType::Death, ctx.tick, {h.id}, h.pos, (int)cause, causes, EF_VERIFIED);
            h.alive = false;
            h.action = ActionType::Idle;
            ++metrics.deaths;
        }
    }
}

} // namespace tge