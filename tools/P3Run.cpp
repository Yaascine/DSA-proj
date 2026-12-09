// P3Run.cpp - headless runner for the P3 systems (P3Ecology + HumanSystem + PopulationGen + overrides).
// Usage (from the repo root):
//   p3run [--seed N] [--days N] [--pop N] [--templates path] [--overrides path] [--regrow N] [--who ID]
//   --regrow N : food regrown per Grass/Forest tile per tick (default Tuning::foodRegrowthPerTick; 0 = famine)
//   --who ID   : human whose last decision is printed (default 0)
// Prints survivors, Hunger events, deaths by cause, what the humans did (action histogram), food
// accounting, our sort's counters, the stateHash (printed BEFORE narration, because narrating consumes the
// narration RNG stream, which is part of the hash), one Hunger line, one obituary, one explanation.
// Not part of the game; this is how P3 proves things work without the GUI and runs tuning loops.
#include "core/sim/Simulation.h"
#include "core/history/Narrator.h"
#include "core/humans/HumanSystem.h"
#include "core/humans/HumanQueries.h"
#include "core/humans/PopulationGen.h"
#include "core/humans/PopulationFile.h"
#include "core/humans/Templates.h"
#include "tools/P3Ecology.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <inttypes.h>
#include <string>

using namespace tge;

namespace {

long long tileFood(const World& w) {
    long long sum = 0;
    for (int y = 0; y < w.height(); ++y)
        for (int x = 0; x < w.width(); ++x)
            sum += w.tile({(int16_t)x, (int16_t)y}).stock[(int)Resource::Food];
    return sum;
}

long long packFood(const Simulation& sim) {
    long long sum = 0;
    for (size_t i = 0; i < sim.humans().size(); ++i) sum += sim.humans()[i].inv.food;
    return sum;
}

} // namespace

int main(int argc, char** argv) {
    uint64_t seed = 42;
    int days = 180, pop = 80, who = 0;
    int regrow = -1;                                  // -1 = use Tuning's default
    std::string templatesPath = "data/populations/templates.json";
    std::string overridesPath;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--seed") && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 10);
        else if (!std::strcmp(argv[i], "--days") && i + 1 < argc) days = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--pop") && i + 1 < argc) pop = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--who") && i + 1 < argc) who = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--regrow") && i + 1 < argc) regrow = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--templates") && i + 1 < argc) templatesPath = argv[++i];
        else if (!std::strcmp(argv[i], "--overrides") && i + 1 < argc) overridesPath = argv[++i];
    }

    std::string err;
    DynArray<Template> templates;
    if (!loadTemplatesFile(templatesPath, templates, err)) {
        std::printf("templates error: %s\n(run this from the repo root)\n", err.c_str());
        return 1;
    }

    Tuning tune;
    if (regrow >= 0) tune.foodRegrowthPerTick = regrow;
    Simulation sim(seed, 0);
    P3Ecology ecology(tune.foodRegrowthPerTick);      // registered FIRST: food regrows before humans act
    HumanSystem humanSystem(tune);
    sim.addSystem(&ecology);
    sim.addSystem(&humanSystem);
    if (PopulationGen::populate(sim, pop, templates, tune) == 0) {
        std::printf("could not create a population (no land?)\n");
        return 1;
    }
    if (!overridesPath.empty() && !PopulationFile::applyOverridesFile(sim, overridesPath, err)) {
        std::printf("overrides error: %s\n", err.c_str());
        return 1;
    }

    const long long foodAtStart = tileFood(sim.world()) + packFood(sim);
    sim.run(days);

    int byCause[8] = {0};
    int hungerEvents = 0;
    const auto& evs = sim.history().events();
    for (size_t i = 0; i < evs.size(); ++i) {
        if (evs[i].type == EventType::Hunger) ++hungerEvents;
        if (evs[i].type == EventType::Death && evs[i].param >= 0 && evs[i].param < 8)
            ++byCause[evs[i].param];
    }
    int alive = 0;
    for (size_t i = 0; i < sim.humans().size(); ++i) if (sim.humans()[i].alive) ++alive;

    std::printf("seed=%" PRIu64 " days=%d pop=%d regrow=%d\n", seed, days, pop, tune.foodRegrowthPerTick);
    std::printf("survivors: %d / %d\n", alive, pop);
    std::printf("hunger events: %d\n", hungerEvents);
    std::printf("deaths:");
    for (int c = 0; c < 8; ++c) std::printf(" %s=%d", deathCauseName((DeathCause)c), byCause[c]);
    std::printf("\n");

    const HumanSystem::Stats& st = humanSystem.stats();
    std::printf("human-days by action:");
    for (int a = 0; a < ACTION_COUNT; ++a)
        if (st.actionDays[a] > 0) std::printf(" %s=%lld", actionName((ActionType)a), st.actionDays[a]);
    std::printf("\n");
    const double humanDays = (double)pop * (double)days;
    std::printf("action changes: %lld (%.2f per human-day), of which a running action was interrupted: %lld\n",
                st.actionSwitches, humanDays > 0 ? (double)st.actionSwitches / humanDays : 0.0, st.interrupts);
    std::printf("steps=%lld drinks=%lld failedTakes=%lld\n", st.steps, st.drinks, st.failedTakes);

    const long long foodNow = tileFood(sim.world()) + packFood(sim);
    std::printf("food: start=%lld regrown=%lld eaten=%lld now=%lld (start+regrown-eaten=%lld) %s\n",
                foodAtStart, ecology.regrownTotal(), st.foodEaten, foodNow,
                foodAtStart + ecology.regrownTotal() - st.foodEaten,
                foodAtStart + ecology.regrownTotal() - st.foodEaten == foodNow ? "OK" : "MISMATCH");
    std::printf("our mergeSort on the intents: comparisons=%" PRIu64 " moves=%" PRIu64 "\n",
                humanSystem.sortStats().comparisons, humanSystem.sortStats().swaps);
    std::printf("stateHash: 0x%016" PRIx64 "\n", sim.stateHash());

    Narrator nar;
    for (size_t i = 0; i < evs.size(); ++i)
        if (evs[i].type == EventType::Hunger) {
            std::printf("\n%s\n", nar.narrate(evs[i], sim.history(), sim.humans(), sim.rngNarr()).c_str());
            break;
        }
    for (size_t i = 0; i < sim.humans().size(); ++i)
        if (!sim.humans()[i].alive) {
            std::printf("%s\n", nar.obituary(sim.humans()[i].id, sim.history(), sim.humans(), sim.rngNarr()).c_str());
            break;
        }

    if (who >= 0 && (size_t)who < sim.humans().size()) {
        const Human& h = sim.humans()[(size_t)who];
        std::printf("\n-- why did %s (id %d) do it? (last decision, day %d) --\n", h.name.c_str(), h.id, days);
        std::printf("state AFTER that day: %s, hunger %d, thirst %d, energy %d, food carried %d, at (%d,%d)\n",
                    h.alive ? "alive" : "dead", h.hunger, h.thirst, h.energy, h.inv.food, h.pos.x, h.pos.y);
        std::printf("(the inputs below are what he saw when he decided, before he acted)\n");
        std::printf("%s", explanationText(h).c_str());
    }
    return 0;
}
