// P3Run.cpp - headless runner for the P3 systems (HumanSystem + PopulationGen + overrides).
// Usage (from the repo root): p3run [--seed N] [--days N] [--pop N] [--templates path] [--overrides path]
// Prints survivors, Hunger events, deaths by cause and the stateHash (hash printed BEFORE narration,
// because narrating consumes the narration RNG stream, which is part of the hash).
// Not part of the game; this is how P3 proves things work without the GUI and later runs tuning loops.
#include "core/sim/Simulation.h"
#include "core/history/Narrator.h"
#include "core/humans/HumanSystem.h"
#include "core/humans/PopulationGen.h"
#include "core/humans/PopulationFile.h"
#include "core/humans/Templates.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <inttypes.h>
#include <string>

using namespace tge;

int main(int argc, char** argv) {
    uint64_t seed = 42;
    int days = 180, pop = 80;
    std::string templatesPath = "data/populations/templates.json";
    std::string overridesPath;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--seed") && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 10);
        else if (!std::strcmp(argv[i], "--days") && i + 1 < argc) days = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--pop") && i + 1 < argc) pop = std::atoi(argv[++i]);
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
    Simulation sim(seed, 0);
    HumanSystem humanSystem(tune);
    sim.addSystem(&humanSystem);
    if (PopulationGen::populate(sim, pop, templates, tune) == 0) {
        std::printf("could not create a population (no land?)\n");
        return 1;
    }
    if (!overridesPath.empty() && !PopulationFile::applyOverridesFile(sim, overridesPath, err)) {
        std::printf("overrides error: %s\n", err.c_str());
        return 1;
    }

    sim.run(days);

    static const char* const CAUSE[8] = {"starvation", "old age", "fire", "flood",
                                         "sickness", "violence", "exposure", "thirst"};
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

    std::printf("seed=%" PRIu64 " days=%d pop=%d\n", seed, days, pop);
    std::printf("survivors: %d / %d\n", alive, pop);
    std::printf("hunger events: %d\n", hungerEvents);
    std::printf("deaths:");
    for (int c = 0; c < 8; ++c) std::printf(" %s=%d", CAUSE[c], byCause[c]);
    std::printf("\n");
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
    return 0;
}