// PopulationGenTest.cpp - Human v1 contract, templates, PopulationGen v0, save/load of P3 fields.
#include "doctest.h"
#include <cstdint>
#include <fstream>
#include <set>
#include <string>
#include "core/common/Constants.h"
#include "core/common/Tuning.h"
#include "core/history/History.h"
#include "core/history/Narrator.h"
#include "core/humans/Human.h"
#include "core/humans/PopulationGen.h"
#include "core/humans/Templates.h"
#include "core/persistence/SaveLoad.h"
#include "core/sim/Simulation.h"
#include "tools/DemoSystem.h"

namespace {

const char* TINY_JSON = R"JSON({
  "schemaVersion": 1,
  "templates": [
    {"name": "a", "greed": 10, "empathy": 90},
    {"name": "b", "greed": 90, "empathy": 10, "honesty": 5},
    {"name": "c"}
  ]
})JSON";

bool loadTiny(tge::DynArray<tge::Template>& out) {
    std::string err;
    return tge::parseTemplates(TINY_JSON, out, err);
}

std::uint64_t hashOf(const tge::Human& h) {
    tge::Fnv f;
    h.hashInto(f);
    return f.h;
}

std::string obituaryFor(tge::DeathCause cause) {
    tge::History h;
    h.record(tge::EventType::Birth, 0, {0}, {1, 1}, 0, {}, tge::EF_VERIFIED);
    h.record(tge::EventType::Death, 100, {0}, {1, 1}, (int)cause, {}, tge::EF_VERIFIED);
    tge::DynArray<tge::Human> hs;
    tge::Human a;
    a.id = 0; a.name = "Ada"; a.alive = false;
    hs.push_back(a);
    tge::Narrator nar;
    tge::Rng narr(7);
    return nar.obituary(0, h, hs, narr);
}

} // namespace

TEST_CASE("Every Attr maps to a distinct Human field") {
    tge::Human h;
    std::set<const int*> seen;
    for (int a = 0; a < tge::ATTR_COUNT; ++a) {
        const int* p = h.attr((tge::Attr)a);
        REQUIRE(p != nullptr);
        CHECK(seen.insert(p).second);
        CHECK(std::string(tge::attrName((tge::Attr)a)).size() > 0);
    }
    CHECK(h.attr(tge::Attr::COUNT) == nullptr);
    // P1's original EditAttribute selectors 0..3 must keep their meaning.
    CHECK(h.attr((tge::Attr)0) == &h.hunger);
    CHECK(h.attr((tge::Attr)1) == &h.health);
    CHECK(h.attr((tge::Attr)2) == &h.wealth);
    CHECK(h.attr((tge::Attr)3) == &h.happiness);
}

TEST_CASE("DeathCause values match the Narrator's cause table") {
    CHECK(obituaryFor(tge::DeathCause::Starvation).find("Cause of death: starvation") != std::string::npos);
    CHECK(obituaryFor(tge::DeathCause::OldAge).find("Cause of death: old age") != std::string::npos);
    CHECK(obituaryFor(tge::DeathCause::Fire).find("Cause of death: fire") != std::string::npos);
    CHECK(obituaryFor(tge::DeathCause::Flood).find("Cause of death: flood") != std::string::npos);
}

TEST_CASE("Human hash covers the P3 fields and ignores lastWhy") {
    tge::Human a;
    a.id = 3;
    CHECK(hashOf(a) == hashOf(a));
    { tge::Human b = a; b.greed = 51;               CHECK(hashOf(a) != hashOf(b)); }
    { tge::Human b = a; b.thirst = 1;               CHECK(hashOf(a) != hashOf(b)); }
    { tge::Human b = a; b.inv.food = 1;             CHECK(hashOf(a) != hashOf(b)); }
    { tge::Human b = a; b.partner = 5;              CHECK(hashOf(a) != hashOf(b)); }
    { tge::Human b = a; b.hungerFlag = true;        CHECK(hashOf(a) != hashOf(b)); }
    { tge::Human b = a; b.action = tge::ActionType::Steal; CHECK(hashOf(a) != hashOf(b)); }
    { tge::Human b = a; b.memoryCount = 1; b.memory[0].salience = 9; CHECK(hashOf(a) != hashOf(b)); }
    { tge::Human b = a; b.lastWhy.chosenScore = 99; CHECK(hashOf(a) == hashOf(b)); }
}

TEST_CASE("parseTemplates reads traits and defaults missing ones to 50") {
    tge::DynArray<tge::Template> t;
    REQUIRE(loadTiny(t));
    REQUIRE(t.size() == 3);
    CHECK(t[0].name == "a");
    CHECK(t[0].mean[(int)tge::Attr::Greed] == 10);
    CHECK(t[0].mean[(int)tge::Attr::Empathy] == 90);
    CHECK(t[0].mean[(int)tge::Attr::Honesty] == 50);
    CHECK(t[1].mean[(int)tge::Attr::Honesty] == 5);
    CHECK(t[2].mean[(int)tge::Attr::Greed] == 50);
}

TEST_CASE("parseTemplates rejects bad input") {
    tge::DynArray<tge::Template> t;
    std::string err;
    CHECK_FALSE(tge::parseTemplates("not json", t, err));
    CHECK_FALSE(tge::parseTemplates("{\"templates\": []}", t, err));
    CHECK_FALSE(tge::parseTemplates("{\"templates\": [{\"greed\": 5}]}", t, err));
    CHECK_FALSE(tge::parseTemplates("{\"templates\": [{\"name\": \"x\", \"greed\": 150}]}", t, err));
    CHECK_FALSE(tge::parseTemplates("{\"templates\": [{\"name\": \"x\", \"greed\": \"high\"}]}", t, err));
    CHECK(t.size() == 0);
}

TEST_CASE("PopulationGen is deterministic per seed") {
    tge::DynArray<tge::Template> t;
    REQUIRE(loadTiny(t));
    tge::Tuning tune;
    tge::Simulation a(42, 0), b(42, 0), c(43, 0);
    REQUIRE(tge::PopulationGen::populate(a, 80, t, tune) == 80);
    REQUIRE(tge::PopulationGen::populate(b, 80, t, tune) == 80);
    REQUIRE(tge::PopulationGen::populate(c, 80, t, tune) == 80);
    CHECK(a.stateHash() == b.stateHash());
    CHECK(a.stateHash() != c.stateHash());
}

TEST_CASE("PopulationGen output is valid") {
    tge::DynArray<tge::Template> t;
    REQUIRE(loadTiny(t));
    tge::Tuning tune;
    tge::Simulation sim(42, 0);
    const int births0 = sim.metrics().births;
    REQUIRE(tge::PopulationGen::populate(sim, 80, t, tune) == 80);
    CHECK(sim.metrics().births == births0);

    const auto& hs = sim.humans();
    REQUIRE(hs.size() == 80);
    std::set<std::string> names;
    for (size_t i = 0; i < hs.size(); ++i) {
        const tge::Human& h = hs[i];
        CHECK((size_t)h.id == i);
        CHECK(names.insert(h.name).second);
        CHECK(h.alive);
        CHECK(h.ageDays >= 18 * tge::TICKS_PER_YEAR);
        CHECK(tge::PopulationGen::isSpawnable(sim.world().tile(h.pos).terrain));
        for (int a = 0; a < tge::ATTR_COUNT; ++a) {
            if (a == (int)tge::Attr::Wealth) continue;
            int v = *h.attr((tge::Attr)a);
            CHECK(v >= 0);
            CHECK(v <= 100);
        }
        // every trait must be within the noise of ONE template (the one that was chosen)
        bool nearSome = false;
        for (size_t k = 0; k < t.size() && !nearSome; ++k) {
            bool ok = true;
            for (int a = tge::ATTR_FIRST_TRAIT; a <= tge::ATTR_LAST_TRAIT; ++a) {
                int d = *h.attr((tge::Attr)a) - t[k].mean[a];
                if (d < 0) d = -d;
                if (d > tune.popNoise) ok = false;
            }
            nearSome = ok;
        }
        CHECK(nearSome);
    }
}

TEST_CASE("Save/load keeps the P3 fields and the sim stays in step afterwards") {
    tge::DynArray<tge::Template> t;
    REQUIRE(loadTiny(t));
    tge::Tuning tune;
    tge::Simulation sim(7, 0);
    tge::DemoSystem d;
    sim.addSystem(&d);
    REQUIRE(tge::PopulationGen::populate(sim, 40, t, tune) == 40);

    // exercise every new save path on one human
    tge::Human& h = sim.humans()[3];
    h.partner = 4;
    h.parent[0] = 1;
    h.parent[1] = 2;
    h.hungerFlag = true;
    h.lastHungerEvent = 0;
    h.target = tge::TileCoord{5, 6};
    h.memoryCount = 1;
    h.memory[0].event = 0;
    h.memory[0].tick = 5;
    h.memory[0].other = 2;
    h.memory[0].salience = 70;
    h.memory[0].valence = -40;
    h.memory[0].confidence = 90;

    sim.run(60);
    std::string json = tge::SaveLoad::toJson(sim);

    tge::Simulation back(7, 0);
    tge::DemoSystem d2;
    back.addSystem(&d2);
    REQUIRE(tge::SaveLoad::fromJson(back, json));
    CHECK(back.stateHash() == sim.stateHash());

    sim.run(30);
    back.run(30);
    CHECK(back.stateHash() == sim.stateHash());
}

TEST_CASE("data/populations/templates.json parses and has 10 archetypes") {
    const char* candidates[] = {
        "data/populations/templates.json",
        "../data/populations/templates.json",
        "../../data/populations/templates.json",
        "../../../data/populations/templates.json"
    };
    for (const char* p : candidates) {
        std::ifstream probe(p);
        if (!probe) continue;
        tge::DynArray<tge::Template> t;
        std::string err;
        INFO(err);
        REQUIRE(tge::loadTemplatesFile(p, t, err));
        CHECK(t.size() == 10);
        return;
    }
    WARN_MESSAGE(false, "templates.json not found from this working directory; run the tests from the repo root");
}