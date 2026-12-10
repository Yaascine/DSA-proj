// PopulationGen.cpp - starting population: template + noise, land-only village, unique names, elders.
#include "core/humans/PopulationGen.h"
#include "core/common/Constants.h"
#include <string>

namespace tge {
namespace PopulationGen {

namespace {

// Neutral invented names. More humans than names => "Ada 2", "Bram 2", ...
const char* const NAME_POOL[] = {
    "Ada", "Bram", "Cora", "Dorn", "Edda", "Finn", "Greta", "Hale", "Iris", "Joran",
    "Kessa", "Liam", "Mira", "Nolan", "Opal", "Piers", "Quinn", "Rosa", "Sten", "Tessa",
    "Ulric", "Vera", "Wren", "Xan", "Yara", "Zev", "Anya", "Bo", "Cyrus", "Dalia",
    "Emil", "Freya", "Hana", "Ivo", "Juno", "Kael", "Lena", "Magnus", "Nia",
    "Alda", "Borin", "Calla", "Doran", "Elin", "Fargo", "Gwen", "Hollis", "Ines", "Jasper",
    "Kira", "Lorne", "Maren", "Nell", "Orla", "Pell", "Rhea", "Silas", "Tamsin", "Udo",
    "Vale", "Wynn", "Yorick", "Zora", "Arlo", "Brisa", "Cato", "Dara", "Esme", "Fenn",
    "Gale", "Hux", "Isla", "Jory", "Kemp", "Lyra", "Moss", "Neve", "Ottis", "Perrin"
};
const int NAME_POOL_SIZE = (int)(sizeof(NAME_POOL) / sizeof(NAME_POOL[0]));

int iabs(int v) { return v < 0 ? -v : v; }
int chebyshev(int dx, int dy) { int ax = iabs(dx), ay = iabs(dy); return ax > ay ? ax : ay; }

// strict = village-centre test (Grass or Forest); otherwise any spawnable land.
bool landOk(const World& w, TileCoord c, bool strict) {
    Terrain t = w.tile(c).terrain;
    bool terrainOk = strict ? (t == Terrain::Grass || t == Terrain::Forest) : isSpawnable(t);
    return terrainOk && w.passable(c);
}

// Scan rings outward from the map centre; first match in a fixed order wins (deterministic).
bool findCentre(const World& w, bool strict, TileCoord& out) {
    const int cx = w.width() / 2, cy = w.height() / 2;
    const int maxR = w.width() > w.height() ? w.width() : w.height();
    for (int r = 0; r <= maxR; ++r) {
        for (int y = cy - r; y <= cy + r; ++y) {
            for (int x = cx - r; x <= cx + r; ++x) {
                if (chebyshev(x - cx, y - cy) != r) continue;
                if (x < 0 || y < 0 || x >= w.width() || y >= w.height()) continue;
                TileCoord c{(int16_t)x, (int16_t)y};
                if (landOk(w, c, strict)) { out = c; return true; }
            }
        }
    }
    return false;
}

} // namespace

bool isSpawnable(Terrain t) {
    return t == Terrain::Grass || t == Terrain::Forest || t == Terrain::Beach ||
           t == Terrain::Hills || t == Terrain::Desert;
}

int populate(Simulation& sim, int count, const DynArray<Template>& templates, const Tuning& tune) {
    if (count <= 0 || templates.size() == 0) return 0;
    World& world = sim.world();
    Rng& rng = sim.rngPop();

    // 1) village centre, then every spawnable tile near it (grow the radius if too few tiles)
    TileCoord centre{0, 0};
    if (!findCentre(world, true, centre) && !findCentre(world, false, centre)) return 0;
    DynArray<TileCoord> cand;
    int radius = tune.human.popSpawnRadius;
    for (;;) {
        cand.clear();
        for (int y = centre.y - radius; y <= centre.y + radius; ++y)
            for (int x = centre.x - radius; x <= centre.x + radius; ++x) {
                if (x < 0 || y < 0 || x >= world.width() || y >= world.height()) continue;
                TileCoord c{(int16_t)x, (int16_t)y};
                if (landOk(world, c, false)) cand.push_back(c);
            }
        if ((int)cand.size() >= count / 2 || radius >= world.width()) break;
        radius += 4;
    }
    if (cand.size() == 0) return 0;

    // 2) unique names: shuffle the pool with the population stream (Fisher-Yates)
    DynArray<int> order;
    for (int i = 0; i < NAME_POOL_SIZE; ++i) order.push_back(i);
    for (int i = NAME_POOL_SIZE - 1; i > 0; --i) {
        int j = rng.range(0, i);
        int tmp = order[(size_t)i];
        order[(size_t)i] = order[(size_t)j];
        order[(size_t)j] = tmp;
    }

    // 3) create the humans
    const int birthsBefore = sim.metrics().births;
    DynArray<Human>& humans = sim.humans();
    for (int k = 0; k < count; ++k) {
        const Template& tpl = templates[(size_t)rng.range(0, (int)templates.size() - 1)];
        TileCoord pos = cand[(size_t)rng.range(0, (int)cand.size() - 1)];
        HumanId id = sim.birthHuman(pos);          // single id authority; id == index
        Human& h = humans[(size_t)id];

        std::string base = NAME_POOL[order[(size_t)(k % NAME_POOL_SIZE)]];
        int round = k / NAME_POOL_SIZE;
        h.name = (round == 0) ? base : base + " " + std::to_string(round + 1);

        // ages: mostly young adults, some middle-aged, a few elders
        int roll = rng.range(0, 99);
        int years;
        if (roll < 100 - tune.human.popMiddlePct - tune.human.popElderPct) years = rng.range(18, 35);
        else if (roll < 100 - tune.human.popElderPct)               years = rng.range(36, 55);
        else                                                  years = rng.range(60, 78);
        h.ageDays = years * TICKS_PER_YEAR + rng.range(0, TICKS_PER_YEAR - 1);

        // traits: template mean +- noise, clamped to 0..100
        for (int a = ATTR_FIRST_TRAIT; a <= ATTR_LAST_TRAIT; ++a)
            h.setAttr((Attr)a, tpl.mean[a] + rng.range(-tune.human.popNoise, tune.human.popNoise));

        // needs and state (every attribute goes through setAttr: the single clamp)
        h.setAttr(Attr::Hunger, rng.range(0, 30));
        h.setAttr(Attr::Thirst, rng.range(0, 30));
        h.setAttr(Attr::Health, 100);
        h.setAttr(Attr::Energy, rng.range(70, 100));
        h.setAttr(Attr::Stress, rng.range(0, 20));
        h.setAttr(Attr::Anger, rng.range(0, 15));
        h.setAttr(Attr::Loneliness, rng.range(0, 20));
        h.setAttr(Attr::RomanticDrive, rng.range(20, 80));
        h.inv.food = rng.range(0, 4);
        h.setAttr(Attr::Wealth, 0);                // HumanSystem derives wealth from the inventory
        h.setAttr(Attr::Happiness, 50);
        h.settlement = 0;                          // ASSUMPTION: one settlement
    }
    sim.metrics().births = birthsBefore;           // the starting population is not "births"
    return count;
}

} // namespace PopulationGen
} // namespace tge