\# Attribute registry (P3)



Rule: every attribute must change somewhere AND be read by a mechanism. If not, delete it.

Ranges are 0..100 unless noted. "Status" says what is still undecided.



| Attribute | Changes when | Read by | Status |

|---|---|---|---|

| hunger | +rate per day, falls when eating | Eat urgency, Steal pressure, health loss, Hunger event | active |

| thirst | +rate per day, falls when drinking | Drink urgency, health loss | active |

| health | damage from starvation/thirst/fire/flood/violence | death check | active |

| energy | falls with work, rises with rest | Rest urgency, work speed | active |

| stress | famine, fire, flood, being robbed, scandal | decision noise, aggression | active |

| greed | slow drift from success/scarcity | Steal, Hoard, Embezzle (+), Share (-) | active |

| empathy | slow drift from kindness/trauma | Share, Rescue (+), Steal (-) | active |

| aggression | anger events | Revenge | active (Fight is not a separate action; violence happens inside Revenge) |

| honesty | slow drift | lying in gossip, Steal/Embezzle (-) | active |

| ambition | success/failure | leader election, Work | active |

| jealousy | partner near others, rival success | gossip about rival, infidelity reaction | active (partly romance) |

| loyalty | shared hardship | Share with kin/partner, Revenge for kin | active |

| laziness | slow drift | Work vs Rest | active |

| sociability | slow drift | Socialize, gossip frequency | active |

| intelligence | fixed (inherits) | lie detection, ledger audits | active |

| creativity | fixed | labour-saving discovery (Farm only) | PENDING D3: deleted if Farm is cut |

| foraging | grows with practice | Forage yield | active |

| farming | grows with practice | Farm yield | PENDING D3: deleted if Farm is cut |

| fighting | grows with practice | Revenge outcome | active |

| anger | events | action utilities (Revenge) | active |

| loneliness | falls when socializing | Socialize utility | active |

| romanticDrive | age-based | Court eligibility | cuttable (romance is cut first) |

| wealth | P1 legacy | wealth index / Gini | keep (P1 metrics) |

| happiness | P1 legacy | nothing yet | candidate for deletion |



Deleted (no mechanism): sadness, female.



Death cause numbers (must match Narrator::deathCause):

0 starvation, 1 old age, 2 fire, 3 flood, 4 sickness, 5 violence (narrator says "a feud"), 6 exposure, 7 thirst (needs "case 7" in the narrator).

