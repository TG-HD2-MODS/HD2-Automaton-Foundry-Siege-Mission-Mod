# Prototype results

| Task | Compiles | Run in game | Notes |
|---|---|---|---|
| 1. Skeleton, state, logging | Yes, 2026-12-23 | Not yet | Zig 0.17.0 with HellForge's flags, against the SDK headers of nightly 20261207 (SDK 21) and commit 18de8c3 (SDK 23) |
| 2. Offer the siege, steps 1 to 1c (Pre-Release Build 1) | Yes, 2026-12-24 | **Passed, 2026-12-24** | The owner found the siege on every Automaton planet they opened except Cyberstan, which doesn't matter to them, and not on a Terminid planet. Ground and sky matched the planet. The log shows offers on planets 113, 114, 116 and 159, all on template 9, and the siege loaded on row 9 at level 10 with map shape 0. All five unused rows were free. Not checked: level 9 and city operations side by side, and co-op |
| 2. Timer, step 3 (Pre-Release Build 2) | Yes, 2026-12-24 | Not yet | `tests/offer_test.c` passes: an hour in the siege, set again if the mission resets it, another mission keeps its own |
| 3. Objectives from our own code (Pre-Release Build 2) | Yes, 2026-12-24 | Not yet | `tests/offer_test.c known` passes with a stand-in for the game's function. The mod calls the game's function only if its code calls the completion function the notes describe |
| 5. Factory map on an ordinary planet (Pre-Release Build 2) | Yes, 2026-12-24 | Not yet | The FACTORY MAP TEST entry. See the survey ruling below |
| 15a. Wire, vents and heat (Pre-Release Build 3) | Yes, 2026-12-25 | Not yet | `tests/hazards_test.c` passes: the wire burns whoever crosses it at a run, an explosion opens a gap, vents warn at least 1.4 s ahead and neighbours take turns, a walking player who leaves within seconds is never caught by the heat. HellForge's own model builder accepts both models, and its `build-data` accepts the data file |
| 15b. War messages (Pre-Release Build 3) | Yes, 2026-12-25 | Not yet | Same test: once per planet, never in a mission, joined machines show the host's |

## Rulings

- `siege_is_host()` reads the session's role (`session`), not `is_authority`, which answers for one entity.
- The stage and the tower count live in the host's shared table, so late joiners get them. HellForge refuses `share_set` only on joined machines, so it should work solo.
- The siege goes to the first ordinary operation (template 8 or 9) at the trigger level on the planet's part of the war table. The operation being played is a copy kept elsewhere, so it is recognised by its planet, seed, level and settings id. The host shares these, and a joined machine follows them.
- An operation resumed after restarting the game is not recognised yet, so its first mission goes back to a normal one.
- The map type survey covers only planets whose missions the game generates, not every terrain in the game.
- `siege_msg_send` and `siege_msg_on` wait until Task 4, the first task that needs messages.
- **Survey, 2026-12-24: the factory map type is not only Cyberstan's.** Planets 113, 114, 116 and 159 (three different grounds) each list normal, colony, city and factory maps with a weight above zero; Cyberstan lists only factory. So the game's own check would accept a factory mission on them. It does not prove the map loads there: planets without a single city list the city type too, so the list looks like a shared one, and the factory map normally also gets settings from a Megafactory region, which only Cyberstan has.
- `modloader.log` had one Lua error (e24c4a02) nine seconds after the first offer. Its stack names only the game, its Lua library and Windows, not this mod or the two places it hooks, and it did not come back at the next three offers. Not ours as far as the log shows.
- Build 1 never logged `SIEGE_LANDED`. Build 2 logs every landing, to see whether HellForge's landing event comes at all.
- The timer is set in the running mission only (the HiveMind manager's countdown), so nothing shared has to be put back afterwards. The countdown's network range is widened once per session on every machine, because the host cuts the countdown to it. The mission card still says the old number of minutes.
- **Wire, vents and heat, 2026-12-25.** HellForge has no call that asks where the ground is, so the fires are rounds dropped from above: where the first one goes off gives a section's real height. The flames are the game's own ground fire (`fire_template` on our own copies of a blast that does no damage); the burning itself is `apply_status` from the host four times a second, so it doesn't depend on how long a flame lasts. `apply_status` needs the host's Helldiver alive, so nothing burns while the host waits for a reinforcement. Any explosion clears wire, the Automatons' too.
- To see in game: whether joined players see the flames, whether the models block movement (HellForge gives a model without a collision of its own a default body), how loud the relighting is (each section every 12 s), and whether the burning is too strong. The numbers are in `src/siege_cfg.h`.
- "Foundry found" shows when the game generates a planet's operations. If the game does that for many planets at once, only one message shows.
