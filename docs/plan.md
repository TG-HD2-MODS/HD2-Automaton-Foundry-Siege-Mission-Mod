# Planetary Siege Mission: Prototype Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build the Automaton-foundry siege mission as a HellForge code mod, prototype by prototype in risk order, solo first and never hard-locked to solo.

**Architecture:** One C mod (`siege`) built on HellForge's mod SDK. Siege logic runs through our own hooks, spawned and registered entities, squads and a host-authoritative state machine shared over the mod message channel. Difficulty-row values (timer, flags) are applied live only inside the siege and restored afterwards. Everything starts on level 10 behind one configurable switch.

**Tech Stack:** HellForge 0.6.0-nightly.20261207 or newer (manifest targets mod SDK 20, game build 25480438), C mod SDK (`hellforge_mod.h`), data specs (glTF models, animation JSON), the in-game editor (F8), Dev Spawner (HELLFORGE) for solo enemy tests. Nothing in this plan has been run; every task proves its own assumption.

**Spec:** [design.md](design.md) (approved by the owner on 2026-12-10). Read it with this plan.

## Global Constraints

- Never hard-locked to solo: per-player state, host checks through the SDK's `is_authority`, shared state over the mod message channel from the first task. Any solo-test toggle is a debug aid that defaults off.
- Development level 10, one switch (`SIEGE_CFG.trigger_level`), moved to level 11 later; values that live in a difficulty row are re-applied then (60-minute timer, flags).
- Hard mission timer 60 minutes (docs allow 1 to 75). Map size stays at its default (no large maps).
- Offered on every Automaton planet, on that planet's own terrain, sky and weather (owner, 2026-12-24). An unused Automaton mission row holds the siege and one operation per planet offers it, as its first mission; every other mission stays as the game made it. Cyberstan offers it through one of its Megafactories.
- Base map: an ordinary map with our fortress. The factory map becomes an option only if Pre-Release Build 2 shows that it loads on ordinary planets and the owner picks it.
- Approach has burning wire that explosions clear, always with a way round. Courtyard has furnace vents on a readable rhythm that burn Automatons too. Heat spreads from the core during the 90-second escape, slower than a moving player.
- War messages when a foundry appears and when it falls use HellForge's own screens (`ui_open`), so HD2-HEF is not needed.
- Gate: four charges, two on the hinge points and two on the lock points, each charge identical, each point marked, a charge attaches to marked points only; carrier death drops the charge for re-pickup; pod re-call cooldown about 3 minutes, unlimited uses, never more than four loose charges; pod callable only within a radius of the gate and never after the gate falls.
- Shield: one-way dome, blocks fire, artillery, orbitals and eagles from outside, passes fire from inside, pods and walking players pass; drops only when both generators are destroyed; generators far tougher than the Helldivers' relay (relay durability field is 4000).
- Mortars target only players outside the outer walls, per player, resuming if they leave again; they stop when the meltdown starts.
- Towers: four encampments, each tower's extra fire stops when that tower dies; only all four destroyed caps a flare to one drop ship and enables the reactor distress tell (which also still calls drops in the final hold).
- General: a Commissar copy (pistol, energy blade, grenade), no flare, Hulk-scale toughness, Devastator-style model, front armor zones, exposed head weak point; guards the terminal; drops the head; if the head is not deposited within 5 minutes of its death, the terminal unlocks anyway.
- Courtyard: fixed garrison plus waves, no player scaling, living enemies cap about 25 to 30 in the courtyard, waves in beats; heavies (Hulks, tanks) only a few in the courtyard, more at the inner wall and hold; Devastators allowed.
- Meltdown: medium blast about 150 m (core and courtyard), about 90 seconds to escape, then extraction outside the walls.
- Nightly dependency: record every nightly-only feature in `docs/nightly-dependencies.md` and read HellForge's release notes at the start of each session; report any change to a listed item to the owner before going on.
- Limits: entity map about 2,187 free rows; enemies are registered at game start only; a squad holds 32 enemies at most; every player needs the mod; only the host's rosters decide spawns.
- Complex Operations (CowboyBingus) may be consulted for code, nothing taken beyond what finishes this design.

## Review Focus

- A player disconnects or joins mid-siege: per-player state must not stick the mission, and shared state must survive.
- Squad wipe, timer expiry or abort mid-siege: the difficulty-row values must be restored and other missions must be untouched.
- A charge is destroyed or a carrier dies somewhere unreachable: the re-call must always recover the gate step.
- The general is killed by splash, falls out of the map, or its corpse despawns before the kill hook runs: the 5-minute fallback must still unlock the terminal.
- The mission is entered at a level or row other than the switch: the siege logic must stay off and nothing may change.
- Terminid, Illuminate and Super Earth planets, city operations, and other levels must have exactly the missions they have without the mod.
- A planet changes hands while its siege is on offer, or a joining player has a different war: nobody may load a different mission from the host.

---

## File Structure

Mod folder `mods/siege/` (created by HellForge's new-mod flow, then `git init`):

- `src/siege_main.c`: `hellforge_mod_init`, calls each module's `register` in order.
- `src/siege_cfg.h`: `SIEGE_CFG` constants (trigger level, mission row, radii, caps, times).
- `src/siege_log.h`: `SIEGE_LOG(tag, fmt, ...)` macro writing `SIEGE_<tag>` lines to the mod log.
- `src/siege_state.c/.h`: host-authoritative stage machine and counters, message-channel sync.
- `src/siege_offer.c`: put the siege on every Automaton planet, one operation each.
- `src/siege_hazards.c`: burning wire, furnace vents and the escape heat.
- `src/siege_mission.c`: recognise the siege mission, apply and restore live difficulty values.
- `src/siege_objectives.c`: objective completion and extraction control.
- `src/siege_fortress.c`: place walls, gate, generators, core from existing structures.
- `src/siege_shield.c`, `siege_generators.c`: dome and generators.
- `src/siege_mortar.c`: per-player target filter.
- `src/siege_general.c`: general entity, drop, fallback timer.
- `src/siege_squads.c`: garrison, waves, cap.
- `src/siege_charges.c`, `siege_gate.c`: charge pod stratagem, marked points, detonation.
- `src/siege_levers.c`, `siege_head.c`, `siege_towers.c`, `siege_hold.c`: remaining objectives.
- `hellforge-data.json`, `models/`, `animations/`: general model and animation resources.
- `docs/sdk-notes.md`, `docs/nightly-dependencies.md`, `docs/prototype-results.md`: what we learned.

Verification convention (all tasks): there are no unit-test tools for in-game behaviour, so each task adds a `SIEGE_<TAG>` log line when its check passes. Run: build with the launcher's Build now, press PLAY, perform the stated action, then `grep SIEGE_ <session log folder>/mod-*siege*.log`. Record pass or fail, with the build tested, in `docs/prototype-results.md`.

---

### Task 1: Skeleton, config, logging, state, host and message plumbing

**Files:**
- Create: `mods/siege/` via HellForge's new-mod flow; `src/siege_main.c`, `siege_cfg.h`, `siege_log.h`, `siege_state.c`, `siege_state.h`, `docs/sdk-notes.md`, `docs/nightly-dependencies.md`, `docs/prototype-results.md`

**Interfaces:**
- Produces: `bool siege_is_host(void);` (wraps the SDK `session` role); `typedef enum {SIEGE_APPROACH, SIEGE_GATE, SIEGE_COURTYARD, SIEGE_INNER, SIEGE_GENERAL, SIEGE_HOLD, SIEGE_MELTDOWN, SIEGE_EXTRACT} SiegeStage;` `SiegeStage siege_stage(void);` `void siege_set_stage(SiegeStage s);` (host only; broadcasts); `void siege_msg_send(uint32_t topic, const void* data, uint32_t size);` `void siege_msg_on(uint32_t topic, void (*fn)(uint32_t topic, const void* data, uint32_t size));` `uint32_t siege_towers_down(void);` `void siege_towers_set(uint32_t n);` and `SIEGE_LOG(tag, fmt, ...)`.

- [ ] **Step 1: Read `hellforge_mod.h` and the SDK reference for `is_authority`, `send`, `HF_ON_MESSAGE`, `share_set/share_get`, `log`; write the exact signatures into `docs/sdk-notes.md`.** Later tasks consume that file.
- [ ] **Step 2: Create the mod and `git init`; confirm `Build now` succeeds with an empty `hellforge_mod_init` that logs `SIEGE_BOOT`.** Run the game, expect `SIEGE_BOOT` in the log.
- [ ] **Step 3: Implement the state machine and message sync in `siege_state.c`.** Host calls `siege_set_stage`; clients update from the message. One message topic per stage change, topic ids in `siege_cfg.h`.
- [ ] **Step 4: Test (host-only run): `siege_set_stage(SIEGE_GATE)` then `siege_stage()` returns `SIEGE_GATE`; log `SIEGE_STATE_OK`.**
- [ ] **Step 5: Seed `docs/nightly-dependencies.md` with the build tested (0.5.0-nightly.20261122, SDK 20, game 25480438) and the nightly-only features expected so far (skinned meshes, `TriggerAnimationEvent`/`SetAnimationVariable`, BC7 textures).**
- [ ] **Step 6: Commit** `git add -A && git commit -m "feat: siege mod skeleton, state and message plumbing"`.

### Task 2: Offer the siege on every Automaton planet, recognise it, apply and restore live values (prototype 15)

**Files:**
- Create: `src/siege_offer.c`, `src/siege_mission.c`, `src/siege_mission.h`; Modify: `src/siege_cfg.h`, `src/siege_main.c`

**Interfaces:**
- Consumes: Task 1 state and logging.
- Produces: `bool siege_active(void);` true only when the loaded mission is the container row at `SIEGE_CFG.trigger_level`; `void siege_mission_register(const HfApi* hf, HfMod* mod);`.

- [x] **Step 1: Survey, folded into Pre-Release Build 1.** Log: the unused Automaton rows (2, 9, 11, 19, 20) and which are still free with HellForge's level 11 running; the map types in each Automaton planet's terrain data; and the operations and missions the game builds per planet at the trigger level. This confirms or corrects the finding that only Cyberstan has the factory map (type 5). Record it in `docs/prototype-results.md`.
- [x] **Step 1a: Fill the chosen row** from Launch ICBM's (row 0): normal kind, ordinary maps, the trigger level only. Every machine does this at start. Check that the row is still unused first, and log and stop if it is not.
- [x] **Step 1b: Offer it.** Hook `game + 0x11E5100`, after comparing the code there with the expected bytes. For an Automaton operation at the trigger level, answer with the siege's row for the first mission of the one operation chosen per planet, and call the game's function for everything else. Choose by the operation's place on the board, never by a local random number.
- [x] **Step 1c: Test the offer (passed 2026-12-24; level 9 and a city operation were not compared):** three Automaton planets with different ground each show exactly one siege at level 10 (`SIEGE_OFFER_OK`); their other missions, level 9, a city operation and a Terminid planet match the survey. Load the siege on each of the three and check that ground, sky and weather are the planet's own.
- [ ] **Step 1d: Test with a second machine** that the joining player gets the same mission. If not, send the host's choice over the message channel before going on.
- [x] **Step 1e: Cyberstan.** Dropped: the owner said it does not matter that Cyberstan has no siege (2026-12-24).
- [ ] **Step 1f: Does the factory map load on an ordinary planet?** Pre-Release Build 2 adds FACTORY MAP TEST, a copy of the factory mission's row, as the second mission of the siege's operation. Look at whether it loads, and whose ground and sky it has. Then the owner chooses the base map, and the entry goes away.
- [x] **Step 2: Implement `siege_active()` and register a mission-start handler that sets the stage to `SIEGE_APPROACH`; log `SIEGE_ACTIVE` on the container mission at level 10 and nothing elsewhere.**
- [x] **Step 3: The 60-minute timer.** Set in the running mission's own countdown on the host (`src/siege_timer.c`), not in a shared settings row, so there is nothing to restore. Checked in step 4.
- [ ] **Step 4: Test:** (a) container mission at level 10 logs `SIEGE_ACTIVE` and the timer reads 60:00; (b) another mission at level 10 logs nothing and its timer is stock; (c) abort the siege to the ship, then start the other mission: timer is stock again (log `SIEGE_RESTORE_OK`); (d) squad wipe mid-siege, same check; (e) the container mission at level 9 does nothing.
- [ ] **Step 5: Commit.**

### Task 3: Objective completion and extraction from our own code (prototype 10, go/no-go)

**Files:**
- Create: `src/siege_objectives.c`, `src/siege_objectives.h`

**Interfaces:**
- Consumes: Task 2 `siege_active()`.
- Produces: `bool siege_complete_objective(uint32_t objective_slot);` `bool siege_start_extraction(void);` each returns false if the game refuses; `docs/prototype-results.md` records the verdict.

- [ ] **Step 1: In the F8 editor and `mappings`, identify how the container mission's objectives are stored (the mission row and `SelectObjectives`); write the findings in `docs/sdk-notes.md`.**
- [ ] **Step 2 (first half in Pre-Release Build 2: F9 steps every main objective to its end, `src/siege_objectives.c`): Implement `siege_complete_objective` and `siege_start_extraction` by the mechanism found (a hook or a call on the named functions); gate them behind a debug key in a dev build.**
- [ ] **Step 3: Test:** the debug key completes the container mission's main objective and the HUD shows it done; the second key makes the extraction pelican arrive; log `SIEGE_OBJ_OK` and `SIEGE_EXTRACT_OK`.
- [ ] **Step 4: Decision gate.** If either fails after a time-box of one session, write "FAILED" in `docs/prototype-results.md`, stop, and report to the owner: the plan switches to the vanilla objective chain (charges and levers as set pieces, completion through the reskinned ICBM sequence), per the design's builder-check outcome.
- [ ] **Step 5: Commit.**

### Task 4: Co-op visibility of spawned entities (prototype 16)

**Files:**
- Create: `src/siege_netspawn.c`, `src/siege_netspawn.h`

**Interfaces:**
- Consumes: Task 1 plumbing.
- Produces: `uint32_t siege_spawn(HfRef entity, const float pos[3]);` host spawns and announces with topic `SIEGE_MSG_SPAWN`; `void siege_despawn(uint32_t id);` ids are mod ids, not game handles.

- [ ] **Step 1: Register a trivial test entity (an `own_all` copy of a networked prop) and spawn it on the host with `RequestEntitySpawn`, log `SIEGE_SPAWN_HOST`.**
- [ ] **Step 2: Announce it over the message channel; a joining client spawns its own copy at the received position and logs `SIEGE_SPAWN_CLIENT`.**
- [ ] **Step 3: Test with two HellForge players (or one machine plus a friend):** both see the entity, it moves or despawns in sync. If only the host sees it with the announce route, try the game's networked delivery (stratagem pod payload) instead and record which route works.
- [ ] **Step 4: Record the working route and its limits in `docs/sdk-notes.md`; all later spawn calls use `siege_spawn`.**
- [ ] **Step 5: Commit.**

### Task 5: Fortress layout from existing structures (prototype 14)

**Files:**
- Create: `src/siege_fortress.c`, `src/siege_fortress.h`

**Interfaces:**
- Consumes: Task 4 `siege_spawn`; Task 2 `siege_active()`.
- Produces: `typedef struct {float gate[3]; float core[3]; float gen[2][3]; float tower[4][3]; float outer_radius;} SiegeSite;` `const SiegeSite* siege_site(void);` filled when the mission starts.

- [ ] **Step 1: In the F8 editor, inspect the container mission's map and the city-strongholds and heavy-artillery flags of the level row; list which existing walled Automaton structures can serve as outer wall, gate, inner wall and core in `docs/prototype-results.md`.**
- [ ] **Step 2: Choose a placement strategy, trying these in order:** (a) the game's own Automaton stronghold from ordinary maps, placed at the mission's objective, with our gate, inner wall and core added; (b) copies of Halt Cyborg Production's map pieces marked as allowed on ordinary maps, the way HellForge does it for city strongholds; (c) Command Bunker, Gatekeeper, Cooling Tower, Bulk Fabricator, `kit_outerwall_gate` and wall pieces placed with `siege_spawn`. Time-box (b) to one session.
- [ ] **Step 3: Test:** at mission start the mod logs `SIEGE_SITE_OK` with all `SiegeSite` positions non-zero; a screenshot shows a walled enclosure with a gate and a core. Repeat on at least four Automaton planets with clearly different ground (for example arid, tundra, swamp and magma), checking that the walls sit on the ground and the gate can be reached.
- [ ] **Step 4: Commit.**

### Task 6: Shield dome and generators (prototypes 4 and 5)

**Files:**
- Create: `src/siege_shield.c`, `src/siege_generators.c`, `.h` for each

**Interfaces:**
- Consumes: Task 5 `siege_site()`, Task 4 spawn.
- Produces: `bool siege_shield_up(void);` `void siege_generator_destroyed(uint32_t index);` when index 0 and 1 are both destroyed the shield is removed and `siege_set_stage` is unaffected.

- [ ] **Step 1: Register `siege_generator` as an `own_all` copy of the FX-12 Shield Generator Relay with raised health and armor (a multiple of 4000) and a recolour via the data spec; log `SIEGE_GEN_REGISTERED`.**
- [ ] **Step 2: Register `siege_dome`, a copy of the relay's shield with a radius large enough that the dome edge lies well before the walls (`SIEGE_CFG.dome_radius`), recoloured; spawn it at the gate position.**
- [ ] **Step 3: Test one-way behaviour (solo, with a second dummy turret if needed):** a bullet from outside is stopped at the edge; a bullet fired from inside passes out; a thrown Orbital and Eagle strike called from outside bursts on the dome; a supply pod and a reinforce pod called near the gate land; a player walks in and out freely. Log `SIEGE_SHIELD_OK` for each case in `docs/prototype-results.md`.**
- [ ] **Step 4: Destroying both generators removes the dome (`SIEGE_SHIELD_DROPPED`) and an Orbital then works; destroying only one leaves it.**
- [ ] **Step 5: Test that damage to the dome itself cannot break it (fire an Orbital Railcannon from inside before the generators die; the dome remains).**
- [ ] **Step 6: Commit.**

### Task 7: Mortars target only players outside the walls (prototype 6)

**Files:**
- Create: `src/siege_mortar.c`, `.h`

**Interfaces:**
- Consumes: Task 5 `siege_site()->outer_radius`.
- Produces: `bool siege_player_outside(uint32_t player, const float pos[3]);` used by the mortar hook; `void siege_mortar_stop(void);` called at the meltdown start.

- [ ] **Step 1: Identify which function the Automaton mortars aim through (`ArtilleryAim`, `RollArtilleryShell`, `SolveBallisticAim`, `TurretUpdate`) by logging calls while a mortar fires; record in `docs/sdk-notes.md`.**
- [ ] **Step 2: Hook that function so a target inside the outer wall is rejected and the next candidate is tried; if none remain the mortar holds fire.**
- [ ] **Step 3: Test with three scenarios:** one player outside shelled, two inside not; all inside means silence; a player steps back out and is shelled again. Log `SIEGE_MORTAR_OK`. Verify the fire is per player, not a global on/off.
- [ ] **Step 4: Commit.**

### Task 8: The general as a Commissar copy (prototype 1)

**Files:**
- Create: `src/siege_general.c`, `.h`

**Interfaces:**
- Consumes: Task 4 spawn.
- Produces: `HfRef siege_general_entity(void);` `uint32_t siege_general_spawn(const float pos[3]);` and a kill callback `void siege_on_general_killed(const float pos[3]);`.

- [ ] **Step 1: Register `siege_general` as an `own_all` copy of the Commissar (find its entity id in `mappings`); raise health and armor toward Hulk values; log `SIEGE_GENERAL_REGISTERED`.**
- [ ] **Step 2: Remove the signal-flare call: find the record or ability that calls the bot drop on the copy and zero it; record where it lived in `docs/sdk-notes.md`.**
- [ ] **Step 3: Test with Dev Spawner (solo):** the copy spawns, fires its pistol, swings the energy blade, throws grenades, and calls no reinforcements for 2 minutes of combat (log `SIEGE_NOFLARE_OK`). It dies and `HF_ON_KILL` triggers `siege_on_general_killed`.**
- [ ] **Step 4: Commit.**

### Task 9: General model, armor zones and animations (prototypes 2 and 3)

**Files:**
- Create: `models/general.glb`, `animations/general.json`; Modify: `hellforge-data.json`, `src/siege_general.c`

**Interfaces:**
- Consumes: Task 8 entity.
- Produces: `bool siege_general_model_ok(void);` plus armor-zone and head-zone settings applied in `siege_general.c`.

- [ ] **Step 1: List the Commissar's joints with `HellForge.Cli unit-joints --install <installation> --unit <hash>`; save names and rest transforms in `docs/sdk-notes.md`.**
- [ ] **Step 2: Model a Devastator-style silhouette in Blender on exactly those joint names and rest transforms (skinned mesh, up to four weights per vertex); export `models/general.glb`; add the unit entry (`animationsFrom` the Commissar) to `hellforge-data.json`.**
- [ ] **Step 3: Apply armor zones (front plating high armor, back and legs medium) and a head zone sticking up as the weak point through the enemy damage-zone records; record the nightly features used in `docs/nightly-dependencies.md`.**
- [ ] **Step 4: Test (Dev Spawner):** the new model walks, aims and swings with borrowed animations (no build error naming a joint); shooting the front barely scratches it, a headshot hurts it, back and legs take more damage; log `SIEGE_MODEL_OK`. If a joint error blocks the build, fall back to a reskin of the Commissar's vanilla model and note it.**
- [ ] **Step 5: Try one custom clip (a signature pose) through `UnitCrossfadeAnimation`; record whether it resolves on an enemy unit.**
- [ ] **Step 6: Commit.**

### Task 10: Garrison, waves and the courtyard cap (prototype 13)

**Files:**
- Create: `src/siege_squads.c`, `.h`

**Interfaces:**
- Consumes: Task 5 site, Task 8 general, Task 1 stage.
- Produces: `void siege_waves_register(const HfApi* hf, HfMod* mod);` squads registered at start (`add_enemy`, `add_enemy_squad`, tags); `uint32_t siege_courtyard_alive(void);`

- [ ] **Step 1: At `hellforge_mod_init` register enemy rows and squads: a courtyard garrison (`HF_SQUAD_OUTPOST` or `HF_SQUAD_GUARD`), wave groups with beats, a heavy group (Hulk, War Strider, tank) of low weight; give each a director tag so they appear only in the siege.**
- [ ] **Step 2: Implement the courtyard cap with `alive_cap` and `DirectorSpawnAllowed` so no more than `SIEGE_CFG.courtyard_cap` (25 to 30) live there; waves released in beats with gaps.**
- [ ] **Step 3: Test:** at the gate fall, garrison squads sit at set positions; waves arrive in beats; the living count in the courtyard never exceeds the cap (log `SIEGE_CAP_OK` with the peak); a lone Hulk or War Strider appears in a later wave but no group of them.**
- [ ] **Step 4: Commit.**

### Task 11: Charge pod, marked points and gate detonation (prototype 8)

**Files:**
- Create: `src/siege_charges.c`, `src/siege_gate.c`, `.h` each

**Interfaces:**
- Consumes: Tasks 4, 5, 6.
- Produces: `uint32_t siege_charges_placed(void);` `bool siege_gate_down(void);` and a stage change to `SIEGE_COURTYARD` on detonation.

- [ ] **Step 1: Study the Hellbomb mission stratagem (`MissionHellbombBackpack`, stratagem 31, `DropoffHellbomb`, 42) in the F8 editor; record how it is gated to an objective and what the carry item is in `docs/sdk-notes.md`.**
- [ ] **Step 2: Register the charge pod stratagem (`add_stratagem`, payload a registered charge entity, hellpod) with a code of its own and a cooldown of about 180 s; gate calls with a hook on `ActivateStratagemBeacon` (refuse outside `SIEGE_CFG.charge_radius` of the gate or once the gate is down) and grey the card with `SetStratagemCardEnabled`.**
- [ ] **Step 3: Four identical charge items land two on each side of the pod; each carries as a backpack-style item and drops if the carrier dies; picking up works again.**
- [ ] **Step 4: Four marked points on the gate (two hinges, two locks) with a held-interact to attach; a point accepts only one charge and rejects other items.**
- [ ] **Step 5: With four charges attached, start a 15-second fuse with an alarm, then detonate: the gate is destroyed (swap to a destroyed version); the stage becomes `SIEGE_COURTYARD`. A re-call replaces unplaced loose charges, never exceeding four.**
- [ ] **Step 6: Test:** pod refuses at 2x the radius and after the gate falls; carrier killed over a pit, re-call recovers the step (log `SIEGE_CHARGE_RECALL_OK`); destroyed charge is recoverable; it all works with a second player holding two charges.
- [ ] **Step 7: Commit.**

### Task 12: Inner wall levers (prototype 7)

**Files:**
- Create: `src/siege_levers.c`, `.h`

**Interfaces:**
- Consumes: Tasks 4, 5.
- Produces: `bool siege_inner_open(void);` and the stage change to `SIEGE_GENERAL`.

- [ ] **Step 1: Use the existing generator-activation levers as placeholders; spawn two beside the inner door through `siege_spawn`; each reports pulled to the host.**
- [ ] **Step 2: When both are pulled in any order, wait a short delay and play a slow door-open animation (placeholder: the door entity swap with a timer); waves keep coming throughout.**
- [ ] **Step 3: Test:** one lever alone does nothing; both in either order open the door after the delay (log `SIEGE_LEVERS_OK`); waves continue while it opens.**
- [ ] **Step 4: Commit.**

### Task 13: Head drop, deposit and the 5-minute fallback (prototype 9)

**Files:**
- Create: `src/siege_head.c`, `.h`

**Interfaces:**
- Consumes: Task 8 `siege_on_general_killed`.
- Produces: `bool siege_terminal_unlocked(void);` unlock reasons logged as `SIEGE_UNLOCK_HEAD` or `SIEGE_UNLOCK_FALLBACK`.

- [ ] **Step 1: On the general's kill, the host spawns a head pickup (a reskinned copy of the Carry Data or hard drive pickup) at the death position through `siege_spawn`; start a 300-second timer.**
- [ ] **Step 2: Place the existing deposit crate beside the terminal; depositing or scanning the head unlocks the terminal (`SIEGE_UNLOCK_HEAD`).**
- [ ] **Step 3: If the timer expires first, or the deposit does not work, the terminal unlocks (`SIEGE_UNLOCK_FALLBACK`) and a HUD line says why.**
- [ ] **Step 4: Test:** (a) normal deposit; (b) kill the general by an Orbital splash that destroys the corpse: the fallback fires at 300 s; (c) general dies out of bounds: same; (d) deposit works for a second player.
- [ ] **Step 5: Commit.**

### Task 14: Towers, extra fire and the distress tell (prototype 12)

**Files:**
- Create: `src/siege_towers.c`, `.h`

**Interfaces:**
- Consumes: Task 1 `siege_towers_down/set`, Task 5 tower positions, Task 10 squads.
- Produces: `bool siege_all_towers_down(void);` the one-drop-ship cap and `bool siege_distress_visible(void);`.

- [ ] **Step 1: Four encampments each with a relay tower (a copy of the radar-style structure) and light defenders; while a tower lives its encampment adds extra fire; its destruction stops that fire.**
- [ ] **Step 2: Count destroyed towers on the host; when four are down, hook `DispatchReinforcement` and `PickReinforcementComposition` so a flare calls one drop ship only.**
- [ ] **Step 3: At the hold start, if all four are down, show the reactor distress beacon, alarm light and announcer line and allow drops; if any tower stands, show none.**
- [ ] **Step 4: Test:** three towers down changes nothing about drops; four caps a flare to one ship (log `SIEGE_FLARE_CAP_OK`); the tell appears only with four down; each tower's own extra fire stops when it dies.**
- [ ] **Step 5: Commit.**

### Task 15: Final hold, meltdown and extraction (prototype 11 and combined core sequence)

**Files:**
- Create: `src/siege_hold.c`, `.h`; Modify: `src/siege_objectives.c`

**Interfaces:**
- Consumes: Tasks 3, 13, 14.
- Produces: `void siege_hold_start(void);` `void siege_meltdown_start(void);` the stage changes `SIEGE_HOLD`, `SIEGE_MELTDOWN`, `SIEGE_EXTRACT`.

- [ ] **Step 1: Hold: when the terminal is unlocked, the squad uses the reskinned ICBM sequence (activate, wait windows) as the hold; waves become targeted: squads converge on the hold position with an assault-leaning mix (hook `PerceptionUpdate` or use `PickReinforcementComposition`), with a visible tell.**
- [ ] **Step 2: Meltdown: on success, `siege_meltdown_start` stops the mortars, plays an alarm, and after about 90 s spawns a medium explosion (about 150 m) over the core and courtyard.**
- [ ] **Step 3: Extraction: `siege_start_extraction` from Task 3 fires at the meltdown start so the pelican lands outside the walls; anyone inside the blast dies.**
- [ ] **Step 4: Test:** a full core run: hold succeeds, meltdown, escape in 90 s (log `SIEGE_MELTDOWN_OK`), extraction completes the mission (`SIEGE_DONE`); a player who stays inside dies; mortars silent during the escape.**
- [ ] **Step 5: If blast size is wrong, adjust `SIEGE_CFG.meltdown_radius` and `meltdown_seconds` and rerun.**
- [ ] **Step 6: Commit.**

### Task 15a: Burning wire, furnace vents and escape heat (owner's additions)

**Files:**
- Create: `src/siege_hazards.c`, `.h`; `src/siege_props.c`, `.h` (the models); `src/siege_trial.c`, `.h` (the F10 test key, goes when the fortress stands); `tools/make_models.py`; `tests/hazards_test.c`

**Interfaces:**
- Consumes: Task 5 site, Task 10 courtyard, Task 15 meltdown start.
- Produces: `siege_wire_add(from, to)` and `siege_vent_add(at)` for the site to call, and `void siege_heat_start(const float core[3]);` called by `siege_meltdown_start`. All three only need positions, so they work on either base map.

- [x] **Step 1: One shared "burn everything in this area" routine**, run by the host about four times a second with HellForge's `apply_status` (`HF_STATUS_FIRE`). It treats players and Automatons alike. Check whether the finder call it needs exists in the oldest HellForge version we support (`find_entities` needs SDK 22).
- [x] **Step 2: Burning wire.** Belts across the approach, each made of short sections. An explosion near a section removes it for everyone. Leave at least one open way round.
- [x] **Step 3: Furnace vents.** Four to six in the courtyard (starting guess), on a fixed rhythm with a warning before each burst. Look at the existing `hazard_vent_01` structure first.
- [x] **Step 4: Escape heat.** From the meltdown's start, a burning area grows from the core to the blast radius over the 90 seconds, slower than a walking player on the way out.
- [ ] **Step 5: Test:** wire burns, and a grenade opens a path for a second player too (`SIEGE_BURN`, `SIEGE_WIRE_CUT`); a vent kills an Automaton that a player lured over it (`SIEGE_BURN` a vent); a player who runs at once is never touched by the heat, and one who waits is (`SIEGE_HEAT`, `SIEGE_BURN` the heat).
- [x] **Step 6: Commit.**

### Task 15b: War messages (owner's addition, optional extra)

- [x] **Step 1: Look again for a way to show a war message with HellForge alone.** Found: `ui_open` with an overlay screen (SDK 19).
- [x] **Step 2: "Foundry found"** once per planet when the squad looks at a planet that offers the siege, and **"foundry destroyed"** when the siege is won. The host decides, and every player sees the same text.
- [ ] **Step 3: Test** in game, and with a second player.
- [x] **Step 4: Commit.**

### Task 16: Combined runs and performance (prototype 17 and combined prototypes)

**Files:**
- Modify: `docs/prototype-results.md`

**Interfaces:**
- Consumes: Tasks 1 to 15.

- [ ] **Step 1: Gate scene run:** shield, generators, gate points and mortars together; time the opening.
- [ ] **Step 2: Courtyard fight run:** garrison, waves, caps, Hulks and War Striders; capture frame rate and entity counts.
- [ ] **Step 3: Core sequence run, then a full solo run with the debug toggle off, playing through approach to extraction in about 25 to 40 minutes.**
- [ ] **Step 4: Check the entity map budget (about 2,187 free rows) and the director's spawner limits; record the numbers.**
- [ ] **Step 5: Run the Review Focus cases: disconnect and rejoin mid-siege, squad wipe, mission abort, the general killed out of bounds, and a non-siege mission at level 10; all must pass.**
- [ ] **Step 6: Commit and write a short summary of what works, what failed and what to change.**

### Task 17: Stretch, an operation of its own (prototype 18)

Task 2 already gives the siege its own mission entry. This task only adds a separate operation card for it, and can be dropped if Task 2 feels right in play.

**Files:**
- Create: `src/siege_board.c`, `.h`

**Interfaces:**
- Consumes: Task 2.
- Produces: `bool siege_board_install(void);` true if an operation-row copy appears on the war table.

- [ ] **Step 1: Read `CollectOperationsForDifficulty` (25 rows of 0x490 bytes, difficulty bounds at +0xC and +0x10) and HellForge's level-11 board code notes; copy one row, mark it as the siege in a free slot or a repurposed one.**
- [ ] **Step 2: Hook the collection function to include it at the trigger level; check the board generators (`GenerateCampaignPlanetMissions`, `GenerateRegionMissions`).**
- [ ] **Step 3: Test:** the siege shows as its own mission on the war table without displacing another; if it fails after a time-box, record "FAILED" and keep the container approach.**
- [ ] **Step 4: Commit.**

---

## Self-review notes

- Spec coverage: setting, flow, shield, generators, towers and reward, mortars, general (model, armor, no flare, drop, fallback), charges and pod, levers, courtyard split and cap, hold, meltdown and extraction, timer, level switch, nightly log, co-op rule, container approach and board stretch each have a task. The mission-flow step "approach" is covered by Tasks 5 to 7 and 10; the generator garrison by Task 10.
- Types: `SiegeStage`, `SiegeSite`, `siege_spawn`, `siege_active`, `siege_towers_down` are defined in Tasks 1, 2, 4, 5 and used with the same names later.
- Known gaps that the first tasks resolve: exact SDK signatures (Task 1 step 1), how objectives are stored (Task 3), co-op route (Task 4). No later task assumes they succeed; Task 3 and 4 carry go/no-go gates.
