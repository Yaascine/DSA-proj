# P3 decisions log

Pinned baseline commit: 9d5dac7
Baseline stateHash (runner, DemoSystem, seed 42, 365 days, pop 80): 0xc2ca09c5c57d7731
stateHash after Human.h v1 (same command): 0x858ca1c559fadfd3
stateHash after Human.h v1.1 (same command): 0xc5f546c4b49c2ebb
Day 2 p3run stateHash (seed 42, 60 days, pop 80, demo_overrides, no ecology): 0x85392a45105b4c14
Day 3 p3run stateHash (seed 42, 60 days, pop 80, demo_overrides, P3Ecology + HumanSystem v1): 0x2852bcfe448e7f03

| Day | Decision / question | Owner | Status |
|---|---|---|---|
| 1 | sadness and female deleted (no mechanism) | P3 | done |
| 1 | No separate Fight action; violence is inside Revenge | P3 | done |
| 1 | Tuning constants nested in `Tuning` (HumanTuning), integers only | P1 | agreed; done Day 3 |
| 1 | DeathCause numbers match Narrator::deathCause | P3 | done; Thirst (7) needs narrator `case 7` (asked) |
| 1 | Humans only created via Simulation::birthHuman | P1 | agreed |
| 1 | Graph edge gets w2, w3 and findEdge | P1 | agreed; due before Day 4 |
| 1 | New EventTypes: Share, Revenge, Punish, Flee, LeaderDeposed, Affair | P1 | agreed; due before narrator lines |
| 1 | `ctx.commands` reference; PlantRumor/SetLeader move to P3 | P1 | agreed |
| 1 | D1 fifth RNG stream for humans | team | agreed (P1 implements). Until then Day 3 code uses NO randomness |
| 1 | D2 theft: decide reads state and queues intents, resolve sorted by mix(tick,id) | team | agreed; built in HumanSystem on Day 3 |
| 1 | D3 Farm: cut | P3 (P2 informed) | DONE Day 3: Farm, farming, creativity removed |
| 1 | D4 cold ignored in v1 | P3 (P2 informed) | settled |
| 1 | D5 food unit: integer, no spoilage, eatRelief 20 hunger per food (replaces "1 food = 1 person-day") | P3 (P2 informed) | settled |
| 1 | D6 Human stores only a target tile | P3 (P2 informed) | settled; used by Forage/Drink since Day 3 |
| 3 | `Human::setAttr` is the single clamp; deathCauseName in Human.h | P3 | done |
| 3 | EditAttribute in Simulation::applyOne should call `setAttr` (P1's file, not touched) | P1 | asked |
| 3 | Walking is part of Forage/Drink; ActionType::Move is not chosen by the engine in v1 | P3 | done (reserved for Work/Flee/Rescue travel) |
| 3 | Forage cares about UNMET hunger (hunger minus what the carried food would cover); Eat cares about hunger | P3 | done |
| 3 | Idle baseline 35 is above every zero-need score, so a human with no needs idles (tested) | P3 | done |
| 3 | A walker commits to a target tile (Human.target, saved and hashed); standing on a good tile beats the target | P3 | done |
| 3 | Death check moved to the END of the tick (eating on the last day saves you) | P3 | done |
| 3 | Wealth is derived from the inventory every tick | P3 | done |
| 3 | HumanQueries.h: the text function is `actionName`, not `toString` (doctest finds tge::toString(enum) by ADL and breaks) | P3 (P4 informed) | done |
| 3 | Explanation::runnerUpScore = -1 means "no runner-up" | P3 (P4 informed) | done |
| 3 | SpatialGrid not used yet (nothing needs neighbours before Steal/witnesses on Day 4) | P3 | deferred |
| 3 | Stats counters in HumanSystem are NOT saved/hashed (diagnostics only); a Metrics.foodEaten from P1 replaces the test counter | P1 | asked |
