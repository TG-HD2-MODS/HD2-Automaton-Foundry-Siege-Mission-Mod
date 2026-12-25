# Planetary Siege Mission: Design

Status: approved 2026-12-10, updated 2026-12-24 (every Automaton planet, and four additions). The build follows [the plan](plan.md); results are in [prototype-results.md](prototype-results.md).

## Intent and why

A new content mission for Helldivers 2: a fortress siege that plays like a small raid. The aim is a mission with its own identity, built around pressure, a hard opening, and a big final stand. It sits alongside the frigate mod as a second content piece. The frigate itself is not part of this mission.

## Goals

- A memorable multi-phase mission: approach, breach, courtyard push, final hold, extract.
- Meaningful optional choices that change how the mission plays (shield, towers).
- A one-way shield that creates a distinctive approach: you take fire and cannot return it.
- Escalating enemy pressure that rewards good movement, cover use and teamwork.

## Non-goals

- No frigate involvement.
- No new enemy faction. The mission uses the Automatons already in the game.
- No persistent campaign layer or progression.
- No new weapons, armor or stratagems (may follow later).

## Anti-goals (failures even if it technically works)

- The opening feels unwinnable or like pure punishment because the squad cannot fight back.
- Either optional objective is so obviously correct (or useless) that players stop deciding.
- The final hold is a damage sponge with no variety.

## Setting (confirmed)

Automaton war foundry, a walled fortress. Turrets, artillery and shield generators fit the design, and the base game already has the art and audio vocabulary.

## Where it is offered (owner, 2026-12-24)

The siege is offered on **every Automaton planet**, not only Cyberstan, and each siege is fought on that planet's own ground, under its own sky and weather. "Automaton planet" means any planet the Automatons hold in the war being played, so it follows the "All planets open" war too.

- **Map:** an ordinary map with our own fortress on it, unless the factory map turns out to load on ordinary planets and the owner picks it (see "Factory maps and other planets").
- **How often:** at the siege's level, one operation per Automaton planet has the siege as its first mission. The planet's other operations, and that operation's other missions, stay as the game made them.
- **Its own mission entry:** the siege uses a mission row that the game leaves unused, so no normal mission is removed from the pool.
- **Cyberstan:** no siege there. The owner said that does not matter (2026-12-24).

This replaces the earlier decision that the siege takes over an existing mission type.

## Accepted additions (owner, 2026-12-24)

All four are built in Pre-Release Build 3 and untested in the game.

1. **Burning wire on the approach.** Belts of wire that burn anyone who walks through. An explosion clears a path, so the squad can go around, pay in health, or spend grenades and rockets. There is always a slower way round without explosives.
2. **Furnace vents in the courtyard.** Vents that fire on a steady rhythm with a visible and audible warning. They burn the Automatons as well as the squad, so luring a wave over them pays off.
3. **Spreading heat during the escape.** In the 90 seconds after the meltdown starts, heat spreads outward from the core and burns whoever falls behind. It must always be slower than a player who keeps moving, and it stays inside the blast area.
4. **War messages.** One message when a foundry appears on a planet and one when it falls. The first shows once per planet when the squad looks at it, so that many planets don't all announce at once. The mod must work without these messages.

Burn damage needs only HellForge's own `apply_status`. The war messages are a banner of our own through HellForge's `ui_open`, in the game's style, so HD2-HEF is not needed for them.

## Layout

From outside to inside:

1. **Open approach ground** with natural cover (rock outcrops, trenches, craters) so squads can leapfrog forward.
2. **Four outer encampments** around the approach, outside the dome (see Towers).
3. **Shield dome**, large enough that it extends well past the walls. The artillery covers the approach before the squad even reaches the dome edge.
4. **Walls and the gate.** The gate is the only way in and is the mandatory charge objective.
5. **Two shield generators** inside the outer walls and inside the dome, close to the gate.
6. **Courtyard** with garrison squads and defenses.
7. **Inner wall** with a sealed inner gate, which must be breached to reach the core.
8. **Core chamber**, where the final objective is held.

## Mission flow

1. **Approach.** The squad crosses open ground under fire from the walls, the artillery and the encampments. The dome blocks fire and stratagems that cross its edge from outside, so the squad cannot return fire from the open ground outside the dome. Once the squad walks inside the dome, small arms work normally against the walls, garrison and generators; only stratagems (orbitals and eagles) stay blocked until both generators fall. The dome edge sits well before the walls so the artillery gets its stretch of free fire as the squad closes in.
2. **Gate charges (mandatory).** Plant and arm charges on the gate hinges, then defend them until they detonate. The gate falls.
3. **Inside the outer walls.** The two generators sit close to the entrance. Destroying them is optional (see Shield). The mortars no longer target anyone inside the walls (see Enemy behaviors).
4. **Courtyard push.** Garrison squads react to the alarm and waves continue. With the mortars silent, the fight here is closer and more direct. **Decided (owner): a fixed garrison plus waves.** The garrison is the standing defense of the courtyard: squads at set positions, turrets and the guards of the generators, placed as outpost or guard squads (our `add_enemy_squad`, untested). The waves are the escalating counterattacks on top of it, stepping up when the gate falls and as the squad advances toward the inner wall, and they keep coming through the lever breach. My starting proposal for the mix: infantry and light walkers in the courtyard, with the heavier units (Hulks, tanks) held back for the inner wall and the final hold; numbers to tune in playtests. **Owner confirmed this split**, with Devastators allowed in the courtyard, and asks for a small number of Hulks and War Striders in the courtyard as well, so it is not too easy. (`HF_ENTITY_WAR_STRIDER` and `HF_ENTITY_HULK` exist in HellForge's entity list; the number and timing are playtest values, for example a lone Hulk or War Strider appearing in a later courtyard wave, never a full group.)
5. **Inner wall breach (mandatory).** Pull the two levers on either side of the inner door, in any order. After a very short delay the door opens with a slow, impactful animation, like an airlock release, and the squad enters the core.
6. **Final hold (mandatory).** In the core, the squad starts the final objective (meltdown, upload or self-destruct) and holds a defined zone against heavy waves until it completes. A boss or heavy spawns near the end.
7. **Extract.**

## The shield

- **From outside:** blocks all fire and artillery, including the squad's own gunfire, grenades, and orbital and eagle stratagems. Stratagems visibly hit the dome and burst harmlessly on it.
- **From inside:** enemy gunfire and shells pass out through the dome. This applies to helldivers inside the dome as well as outside it, so the squad is under fire at all times.
- **Movement:** helldivers can walk through the dome freely, like the existing shields in the game.
- **Radius:** large enough that the artillery stays effective as the squad approaches the walls.
- **Generators:** two of them, inside the outer walls and the dome, close to the gate. Destroying both drops the shield, after which orbitals and eagles work normally for the rest of the mission, including the final hold. This is optional.
- **Only the generators drop it (decided):** the dome cannot be broken by damage, however much firepower hits it. It goes down only when both generators are destroyed.
- **Generator strength (decided):** the generators must read as strong and heavily built, not like the flimsy shield generator relays the Helldivers deploy. They are the squad's real fight inside the walls. Design handles: much more health and heavy armor than the relay (the relay's durability field is 4000, so ours is a multiple of that, tuned in playtests), armor zones that need anti-tank or sustained fire, a large, imposing Automaton-industrial look and size, a visible damage progression (sparks, venting, plating falling off) so progress is readable, and a garrison guarding each. Built as `own_all` copies of the relay structure so editing them never touches the vanilla relay. Untested: how far a copied structure's health and armor can be raised and whether our own larger model works on it.

The result is that the hardest part of the mission is the opening: reaching the gate and arming the charges with no stratagem support. Dropping the shield afterward is a choice about spending time and risk on the generators to get stratagems back.

## The reinforcement towers

- **Four lightly defended encampments** outside the dome, each with a radar-tower-style relay that passes Automaton communications to call for reinforcements.
- They are an **optional side objective**.
- While active, they provide **extra fire** on the squad, adding to the pressure on the approach.
- Destroying them stops reinforcement drop ships and removes their extra fire, which makes the main objectives easier.
- Because they sit outside the dome, the squad can hit them with stratagems (the dome does not cover them).
- **Reward (owner, revised):** only destroying **all four** towers has an effect; destroying some changes nothing. With all four destroyed, drop ships are not eradicated: a flare can call in **only one drop ship** (instead of the usual larger response).
- Note: the line above ("Destroying them stops reinforcement drop ships") is superseded by this reward. The reactor's distress signal in the final hold is a separate source and still works (only shown when all four are down; see the tower bypass tell).
- Tooling idea (untested): `DispatchReinforcement` and `PickReinforcementComposition` are hookable, so while the destroyed-tower count is four, a flare-triggered request can be capped to a single drop ship (for example a one-ship composition, or limiting the call to one active drop ship per flare). Open: how the game ties a flare to the number of ships it sends, which the prototype must read from those functions.

## Enemy behaviors (always on)

- **Escalating wave counterattacks:** scouts, then a main force, then heavies.
- **Garrison squads** inside the walls that react to the alarm.
- **Siege artillery and mortars** that shell the squad's position and fire in telegraphed volleys with a warning marker. They only target helldivers outside the outer walls, since the Automatons would not shell their own position. Someone who steps back outside becomes a target again. Other defenses (turrets, garrison, waves) keep going.
- **Reinforcement drop ships**, which stop when the towers are destroyed.
- **Commander or boss** near the end of the final hold.

## Approaches considered

For how the three breach-type objectives combine:

1. **Linked chain** (towers, then generators, then gate): simplest to build, but it forces an order and made the optional objectives mandatory.
2. **Parallel:** flexible, but harder to balance and tends to let squads skip the sensible order.
3. **Mandatory gate only, with generators and towers optional** (chosen). It gives the cleanest decision structure and makes the shield a real trade-off.

For the shield rule: a one-way shield that blocks inbound fire and stratagems, with enemy fire passing out, was chosen over a two-way shield because it creates the gauntlet-style approach that the design is built around.

## Open items for tuning in playtests

- **Inner wall breach (decided):** two levers, one on each side of the inner door, that give the feel of an airlock release. They are pulled like the levers on the existing generator-activation sub-objective, and those levers serve as a placeholder asset for now. Both levers must be pulled, in any order. The door then opens after a very short delay, with a slow, impactful opening animation. The waves keep coming throughout, including during the door animation.
- **Mortar targeting (decided):** the mortars only target helldivers who are outside the outer walls. Anyone inside the walls is not targeted, and they never stop firing at people who are still outside, so a squad split 3 outside and 1 inside still gets shelled on the outside. This is per-player, not a global on/off switch. Still open: the technical question of how to define "outside the walls" (a trigger volume covering the interior) and whether the mortar targeting logic can be filtered by position with the tooling in use. I have not verified this.
- Balance of the opening: telegraphed artillery volleys, fire accuracy falling off at range, how much cover, and how far the generators sit from the gate.
- Final hold length (suggested 3 to 5 minutes) and wave escalation.
- How much the towers reduce pressure when destroyed.
- Whether the final objective also takes damage that can fail it.

## Tooling feasibility (HellForge, checked against its public docs, not run)

Tooling: HellForge 0.5.0-beta, a C mod SDK on an offline copy of game build 25480438. Co-op is with other HellForge players only, so anti-cheat is not an issue. I read its docs and its list of named game functions. I have not run any hook, so every "plausible" below is untested.

| Feature | Verdict | Basis |
|---|---|---|
| Stratagems blocked by the shield | Plausible | `RequestExplosion`, `RequestExplosionAt`, `ProcessExplosion`, `ActivateStratagemBeacon`, `EagleStrike` and `OrbitalAbilityUpdate` are hookable by name. A detour can drop a stratagem strike whose position is inside the dome. The visible burst on the dome would be a separate spawned explosion or effect. |
| Blocking gunfire and artillery from outside | Plausible, harder | `ProjectileFire`, `ProjectileKick`, `ApplyDamage` and `ConsumeDamageEvent` are hookable. The simplest rule is to zero damage when the attacker is outside the dome and the victim is inside. Stopping the projectile visibly at the dome edge is more work. |
| Mortars target only people outside the walls | Plausible | `PickEnemy`, `PerceptionUpdate` and `TurretUpdate` are hookable, and `IsValidTarget` can be called. Which function the Automaton mortars actually use is unconfirmed. The inside test is a simple position check. |
| Gate charges, inner-wall levers and final hold | Biggest risk | The SDK docs list "missions and objectives" and "enemies and spawns" as research gaps with no mappings. Custom objectives, mission rows and stamps are on the roadmap but not built. `SelectObjectives` is call-only. These objectives would have to be built from hooks, spawned entities and event logic. |
| Fortress map, walls and dome | Unknown | Level generation has some mappings and a capacity API, but I found no documented way to add a hand-built map layout. This needs an asset-side answer. |

**Shield approach (proposed):** reuse the game's existing shield mechanic instead of writing the blocking from scratch. The FX-12 Shield Generator Relay has a shield component with radius, durability and recharge fields, which community tooling has edited in game. For this mission, copy it into a new structure type (so the players' own relays are not changed), enlarge the radius, make it enemy-owned, make it effectively unbreakable by damage, and remove it when both generators are destroyed. Recolor it to the Automaton red. Settled: the game's relay shield already behaves the way this design needs (the community wiki says projectiles can be freely shot outward from inside, and a player outside cannot shoot through it). You confirmed that it stops orbital and eagle strikes, and that ownership does not matter, so no explosion hooks and no team change are needed. Still untested: how large the radius can go before it breaks or hurts performance, and keeping the shield from breaking under fire. The radius is built once when the shield is created, so it has to be set before the shield spawns. The encampments sit outside the dome, so their fire at squads inside the dome would be blocked too, which is acceptable.

**Workarounds to try for the open risks (all untested):**
- Objectives: use an existing mission as a container (so the game still handles start, extraction and mission end), and run the charges, levers and final hold as our own logic in a per-frame hook with spawned entities and our own HUD. Pieces: levers and charges are copies of existing entities (`register_entity`, with `own_all`); the gate falls via a spawned explosion plus removing the gate entity; the final hold is a timer plus a zone check, with waves from the spawn and reinforcement hooks; co-op state (lever pulled, timer) goes through HellForge's mod message channel and shared table, with the host in charge. Completing the container mission's objective from our code is the one step with no documented path (mission objectives are an unmapped research gap), so it is the first thing to prototype.
- Precedent: the HellForge code mod "Complex Operations" already builds custom operations with up to 30 objectives and three missions on one map, so custom objective flow is possible on this build. Its author is CowboyBingus. Scope decision: only take what finishes this mission's ideas, nothing from the large-map or eight-player parts. I read `src/xl/co_objectives.c` and part of `src/xl/co_unlock.c`. Both are tied to its multi-mission, large-map layout and read the game's memory at fixed offsets, so there is little to lift as code. No new objective type is created there: it composes lists from the game's existing objective definitions (153 rows) and mission rows (32 entries each, each tagged main, step, major or optional), and it holds a main objective back until its mission's steps are done. The useful idea is that the game already has "steps that must finish before a main objective". For this mission that could mean: gate charges and levers as steps, final hold as the main objective. Not yet confirmed: whether our own spawned entities can act as those steps.
- Map: do not build a new level. Place the walls, gate, generators and core from existing Automaton structures on an existing map, using the spawn hooks. The difficulty settings also have a "city strongholds" flag, which may already give a walled Automaton structure worth inspecting in the F8 editor.
- Mortars: if the target-picking hooks do not cover the mortars, the game's artillery functions (`RollArtilleryShell`, `ArtilleryAim`, `SolveBallisticAim`) are mapped as call-only, and HellForge documents hooking an unmapped function by byte pattern, so the filter can still be done at the cost of some reverse engineering.

Enemy spawning and reinforcement are hookable (`DirectorSpawnAllowed`, `DispatchReinforcement`, `PickReinforcementComposition`, `SpawnSquad`), which supports the waves and the towers cutting off drop ships.

## What other HellForge mods show (searched, not run)

- I found no HellForge mod that adds a brand-new objective type. The closest are mods that change which existing objectives a mission has (the Mission Difficulty Biome Editor and Complex Operations) and mods that only read objectives (Objective Tracker, Mission Debrief).
- A community mod reported in HellForge issue 639 spawns its own entity (a turret) at a weapon's impact, using the entity-spawn function, triggers it from the explosion event, and removes it after 60 seconds. That is the same pattern our charges, gate and levers need, so it is evidence those pieces work, in solo play.
- The same report says an entity spawned this way exists only on the machine that spawned it. In co-op, other players would not see our spawned levers, charges or gate. The reporter asked for a networked spawn; I have not found whether it exists yet. This is a real risk for co-op.
- Mitigation to test: prefer entities the game itself places and networks (for example the existing generator-activation levers) over our own spawned entities, and where we must spawn our own, have the host spawn them and announce them to joiners through HellForge's mod message channel.

## Reusing the game's objectives (catalog check)

HellForge's catalog of vanilla content lists objectives and Automaton structures as entities (names and ids only, no rules). Decision: the final hold is built on an existing objective, placed where the game places it, with the fortress built around that spot. Random objective location is fine, as in normal missions.

Candidates for the final hold (start it, then defend while it progresses): ESTABLISH COMMUNICATION UPLINK, UPLOAD DATA VIA LOCAL RELAY, UPLOAD ESCAPE POD DATA, LAUNCH ICBM. The lever source for the inner door: REACTIVATE POWER GENERATOR. Fortress pieces that exist as entities: Command Bunker, Gatekeeper, Heavy Fusion Cannon, Bulk Fabricator, Gunship Fabricator, Cooling Tower, Relay Tower, Stratagem Jammer Terminal, Automaton Mortar Emplacement, MORTAR EMPLACEMENT, plus the FX-12 Shield Generator Relay. What each objective does in play is from general game knowledge, not from HellForge's docs, and still needs checking in game. Core meltdown is a restyle (text and effects) of whichever objective is chosen.

### Two candidates for the final hold (from the community wiki, not HellForge's docs)

- **Halt Cyborg Production (Automaton, Megafactory-only, Challenging and up):** flood hydrogen pipes (valves), destroy a cooling tower, then in the Cyborg Assembly Unit: bypass a terminal, send hydrogen to the power core, tighten exhaust clamps, unlock the control chamber, adjust valves to overload the engine, force-start from the terminal, then run: a huge explosion follows 30 seconds later. Best theme match for a meltdown, but the catalog lists only its explosion, not an assembly-unit entity, and it is tied to Megafactory maps. Not confirmed that it can appear on a normal map.
- **Launch ICBM, reskinned as a core meltdown (any faction, Medium and up):** retrieve launch codes, reactivate a power generator (terminal, fuses, calibration, a transformer lever), start fuel pumps (valves, higher difficulties), then launch: activate terminal, log in, input code, disengage 4 hatch locks by hand, open hatch, 60-second raise, lock coordinates, 30-second fueling, 10-second countdown, launch. The 60-second and 30-second waits are built-in hold windows.
- Current lean: ICBM structure with a meltdown reskin, borrowing the hydrogen-valve and force-start flavor from Halt Cyborg Production. Pending the project owner's decision.
- Proposed changes to the ICBM steps (project owner's idea, feasibility unverified): replace "Retrieve Launch Codes" with finding a powered Automaton head, and replace the code-entry step with depositing the head in a drop box or scanning it, since Automatons would not use a typed code; drop the "Reactivate Power Generator" sub-objective. Fallbacks if the interaction cannot be changed: reskin the disk pickup as the head and keep the terminal step, retitled as a scan. The catalog also lists KEYCARD and a "Cyborg Carry Data" stratagem, which suggest existing carry-an-item mechanics worth inspecting first.
- Project owner's addition: place one of the game's existing item capsules (as seen in the Destroy Air Base Control Tower objective, where the HUD step reads "Collect the SSSD hard drive") next to the terminal, as the deposit or scan point that grants access. Clarified by the project owner with a second screenshot: the glowing capsule is the item pickup, and the deposit box is the small metal crate with a yellow light on top, next to the door in the same scene. So both props exist: capsule for finding the head, crate as the deposit or scan point by the terminal. How the crate accepts an item still needs checking in game. The catalog lists COLLECT ENCRYPTED HARD DRIVE and DESTROY AIR BASE CONTROL TOWER as entities to inspect. Placing the capsule as a prop looks easy; making the terminal wait for it is the unverified part.

### The general (project owner's idea, feasibility partly unverified)

If the powered head comes from a killed Automaton, it is a custom enemy: a general who guards the core terminal and the deposit crate. Killing the general yields the head, which is deposited or scanned to unlock the terminal. This can double as the mission's boss.

- HellForge's in-game editor already maps enemy and structure stats, damage zones, attacks and spawn rosters (about 38,800 rows). Update: the mod SDK (version 17 onward) documents `add_enemy` (adds an enemy to the spawn director's rosters), `add_enemy_swap` (a replacement rule, e.g. "this elite sometimes spawns as the general") and `add_enemy_squad`, all called from `hellforge_mod_init`. I have not read the `HfEnemy` / `HfEnemySwap` field lists yet, so what an added enemy can change (stats, model, attacks) is unconfirmed.
- **Plausibility check of a fully new enemy (docs read, nothing run).** HellForge's "New enemies" how-to (`docs/modding/enemies.md`, SDK 17, PR 338) says any entity can be an enemy's unit, built from a vanilla copy or "from parts" (component by component, no base). `add_enemy` takes spawn group (a group of the mod's own or a vanilla one), weight per difficulty, cost, budget weight, alive cap, size class, tags and packages. `add_enemy_squad` supports patrol, outpost garrison, reinforcement, guard (placed at a mission's guard positions, none shipped by the game), straggler and others. `add_enemy_swap` replaces one enemy with another. Example mod: `examples/mods/alpha-scavenger`. Own model: glTF data mod, `physics` and `animationsFrom` borrow a game unit's collision, bones and state machine (our joints must match that unit's names and rest poses). Limits found: skinned meshes only recently (nightly) and animations of our own are weapon-oriented ("a mesh of your own is rigid on the unit's first joint"); a parts-built entity needs a combination of networked components that some vanilla entity has; behaviours are limited to HellForge's two Pelican-based ones, so brand-new AI is not available (a new enemy borrows an existing enemy's behavior and attack records); enemies added at game start only; every player needs the mod; host rosters decide spawns.
- **Owner accepted that scope (own roster entry, model, stats; borrowed AI) and asked to look for ways to add different animations.** Routes found in the docs (none tested):
  1. *Data-spec `animations` resource*: our own bones, clips and state machine under our own unit name. Documented for weapons; events it listens for are the weapon's (`fire`, `reload`). Unknowns: whether the enemy's state machine sends events we can hook our clips to, and the limit that "a mesh of your own is rigid on the unit's first joint, so its animations move nothing yet" (the nightly adds skinned meshes, which may lift this).
  2. *Code-driven clips*: the SDK exposes `UnitCrossfadeAnimation` (hook or call: crossfade a unit's animation player to a named animation, with layer, blend time and loop), `UnitAnimationSetVariable`, and in the nightly `TriggerAnimationEvent` / `SetAnimationVariable`. A mod could play our special clips on the general at chosen moments (a roar, a slam windup, a shield-up pose) while borrowed AI keeps driving locomotion. Unverified: whether a custom clip name resolves on an enemy unit and layers cleanly over the base state machine.
  3. *Joint matching*: `animationsFrom` accepts a game unit's clips when our model has the same joints (names and rest poses). Safe baseline: model the general on a vanilla Automaton's skeleton so all borrowed locomotion and attack animations work, then add custom clips on top via route 1 or 2. `HellForge.Cli unit-joints` lists a unit's joints.
  - Reasonable expectation: borrowed locomotion and attacks with some custom clips layered on is plausible; fully new locomotion or attack choreography driven by new AI is not.
- **Owner's concept for the general (no intro or boss fight needed):** an enemy that stays in a certain area and is a real challenge. Hulk-sized, reminiscent of a Devastator, head poking out more (a clearer weak point), a shield and a laser sword (a bigger version of what the grunts carry), tankier, with smoother, more refined animations. Mapping to what the tooling offers (all untested):
  - *Stays in an area*: a garrison/guard squad (`HF_SQUAD_OUTPOST` or `HF_SQUAD_GUARD`) of its own group, placed at the terminal. Needs a borrowed `Behavior` record so it takes a garrison place; the "guard" kind is described by the docs as placed at a mission's guard positions, where the game ships none, so this is a prototype question.
  - *Hulk size, tanky*: base entity a Hulk (networked), `own_all` copy, own health and armor values via the stat records the editor maps.
  - *Devastator look, head poking out*: our own glTF model (needs a skeleton that matches the base's joints to reuse its animations) with a head damage zone placed on the exposed head as the weak point.
  - *Shield*: the Devastator's frame shield is a ballistic shield; for us this is high-armor damage zones on the front of the model (damage zones are mapped), not a separate shield system.
  - *Laser sword*: a melee attack record borrowed from an existing melee enemy with our own visuals and damage; attack records are tied to the base's nodes and animations, so the sword swing animation is the main risk. Which vanilla enemy the owner means by "grunts" with laser swords is not yet pinned down.
  - *Smoother animations*: custom clips layered via the animation routes above; borrowed clips are the fallback.
- **Owner: the sword (and gun) come from the Commissar.** Per the community wiki (not HellForge docs): the Commissar is a unique Automaton squad leader with a pistol, an energy blade on a bladed arm for close range, and grenades against targets in cover. It also fires a signal flare that calls a bot drop (reinforcements), is vulnerable to headshots and grenades, and has no backpack. The general would use the same gun and sword, bigger. Implications (untested):
  - Base entity a Commissar copy: its attack, melee and grenade records, humanoid skeleton and animations carry over, so the gun-and-sword moveset is borrowed rather than invented. The Hulk supplies only the health and armor values and the size.
  - Scaling a humanoid Commissar up to Hulk size is the open question: reusing its animations needs the same joint names and rest transforms (models doc), so a larger model may need a scaled skeleton the tooling does not obviously support. Fallback: keep Commissar-size proportions and make it tough through stats, or find a unit-scale field in the Commissar's unit record.
  - Bonus: if its flare/bot-drop behavior comes with the borrowed records, the general calls reinforcements in its area, which fits the siege design. Unverified; can be disabled if it does not suit.
  - The head poking out becomes the headshot weak point (Commissar already dies to headshots); the shield is front armor zones.
- **Owner decisions after that:** no signal flare (no reinforcement calls from the general). Different model: reminiscent of the existing Devastator body, with the Commissar's weaponry (pistol and energy blade, grenade), the front armor zones, and the head sticking up like the Commissar's (headshot weak point). Consequences (untested):
  - The model is new art (glTF), so the joint-matching rule decides everything: to reuse a vanilla enemy's animations, our model must have that unit's joint names and rest poses.
  - My call (owner can override): base on the Commissar's skeleton and records, because the pistol, blade and grenade animations come with it; give the model a bulkier Devastator-style silhouette on top of those joints. The alternative base is the Devastator (bulky skeleton, shield behavior) with Commissar weapon records, which then lacks a sword swing animation, so we would have to author custom clips.
  - Prototype order: (1) a Commissar copy with our own stats and no flare, spawned with Dev Spawner in solo; (2) swap in the Devastator-style model on the Commissar joints; (3) front armor zones and exposed-head weak point; (4) spawn group and guard placement at the terminal.
  - Flare removal: find which record or ability calls the bot drop on the Commissar copy and zero or remove it. Unverified where it lives.
- **Final hold boss (owner):** heavier waves only for now, no second general. **The general must drop the head** that is deposited or scanned for the drop-point objective. Mechanism (untested): HellForge fires `HF_ON_KILL` (from `KillDispatch`, hookable); our mod filters for the general's entity, then spawns the head pickup at the death position. The catalog lists a `CarryData` component/ability and "Cyborg Carry Data", and the objective-style pickups (hard drive, keycard, black box, launch codes), so a carryable head is likely a reskinned copy of one of those entities. Open: which of them can be spawned by a mod and carried and deposited by the existing deposit crate; co-op visibility (a spawned entity without a network id exists only on the host's machine; issue 639), so the host must spawn it and the deposit result be shared through the mod message channel. Fallback: the kill itself unlocks the terminal and the head is cosmetic. The general must not be killable by anything that removes the corpse before the hook runs (check despawn rules).
- **Owner decisions:** the fallback (killing the general directly unlocks the terminal) is accepted, to be used if depositing the head in a receptacle does not work. The final hold's waves are "a visibly more targeted effort by the Automatons to attack the Helldivers at the final hold": the enemy should clearly converge on the hold point rather than roam. Tooling ideas (untested): `add_enemy_squad` of our own with `HF_SQUAD_ENCOUNTER` / patrol kinds gated by a director tag so they only appear during the hold; hook `PerceptionUpdate` or `PickReinforcementComposition` / `DispatchReinforcement` to point squads at the players' position and lean the mix toward assault units; a visible tell (drop ships landing around the hold, a warning on the HUD) so the targeting reads clearly to the player. Which of these the engine allows is a prototype question.
- **Extraction (owner):** when the final hold objective succeeds (the meltdown and explosion), extraction is the next step. Uses the game's existing extraction flow. Open: extraction point placement relative to the core so the explosion does not trap the squad; the vanilla meltdown has a delay before the blast, which gives time to leave; whether the mission's extraction can be triggered from our own logic is unverified (objective completion is unmapped).
- **Tower bypass tell (owner):** if drop ships still arrive at the final hold after the relay towers are destroyed, there must be a visible tell that the reactor core is sending the distress signal itself, bypassing the towers. My recommendation is to go for it: otherwise a team that cleared all four encampments has an easier hold with no counter, and an in-fiction core distress call keeps the finale tense. Tell: a beacon or flare column rising from the core, a pulsing alarm light on the hold structure, and an Automaton announcer line, shown only once the hold has started **and only if the relay towers were destroyed** (owner's rule; with the towers intact, drops are understood to come through them and no tell is shown). Decided by the owner: the tell shows only if **all four** towers are destroyed; if any tower survives, no tell and the surviving tower is understood to relay the drops. Needs a host-side count of destroyed towers (a single shared number is enough), checked when the hold starts. The towers' value stays real because destroying them still stops drops everywhere else and during the approach.
- **Verdict:** a "new" enemy in the sense of its own roster entry, own spawn group, own name, own model, borrowed skeleton/animations/AI and tuned stats and attacks is plausible. A new enemy with brand-new behavior or custom animations is not supported by the documented tooling.
- Owner's direction: a unique reskinned enemy with beefier stats, or a fully new enemy if possible. Order of attack: (1) reskinned, re-statted copy of an existing Automaton elite (lowest risk, `register_entity` copy with own stats and own model via glTF data mod); (2) a new enemy with its own attacks and behavior only if the enemy API allows it. Not tested.
- Caveat from issue 548: `register_entity` copies of a base with no network type can crash in-hand spawns and co-op, so the base elite must be a networked one. The prototype checks this first.
- Dev Spawner (HELLFORGE) spawns a chosen enemy in solo (F11), which gives us a way to test the general in a solo prototype without playing a whole mission.
- Enemies are run by the host in co-op, so the general itself needs no per-player handling. The head pickup would be a spawned item (the co-op visibility risk noted above).
- Simpler variant: killing the general directly unlocks the terminal (set by the kill hook, shared through the mod message channel), with the head as a visual only.

## Mission length and difficulty (owner suggested building on HellForge's built-in Difficulty 11)

Proposed length (estimates, tune in playtests): about 25 minutes on the mandatory path, about 40 with every optional objective, with a **60-minute hard mission timer (owner decision)**. The docs allow 1 to 75 minutes for the timer, so 60 fits. The longer timer leaves room for the optional generators and towers without making them feel like a trap; the 25 and 40 minute figures remain playtest estimates.

What the docs say about Difficulty 11 (`add_difficulty`, SDK 5, `docs/modding/content.md`, example `examples/mods/hell-forge`; not run):
- Level 11 is a copy of level 10 (Super Helldive) with changes: `mission_minutes` (1 to 75; the stock level uses 72, 0 keeps the mission's own countdown), `encounter_points` and `guardforce_points` (spawn budgets of patrols/drops/breaches and of guards), `spawner_cooldown`, `optional_objectives` (0 to 32) and `major_objectives` (0 to 8, together at most 18), `outpost_scale` (0 to 8), `patrol_frequency` and `patrol_cap` (up to 4 each), `mission_stratagem` (a stratagem every player gets), and flags including `HF_DIFFICULTY_CITY_STRONGHOLDS`, `_CITY_ICBM`, `_HEAVY_ARTILLERY`, `_RADAR`, `_NO_BLITZ`. `map_scale` goes up to 2, but we keep it at the default per the scope decision (no large maps).
- Useful for us: the 45-minute timer, a larger guard budget for the fortress garrison, and the city-stronghold, city-ICBM and heavy-artillery flags, which may already give walled Automaton structures, an ICBM objective and artillery worth inspecting in the F8 editor.
- Caveats: only one mod can add level 11, and HellForge ships its stock level-11 mod (`hell-forge`) installed; the docs say to replace `mods/hell-forge` with a modified copy rather than add a second one. So our version would replace the stock Difficulty 11 for anyone who installs it, and friends must run the same mod to join. Also, difficulty settings apply to every mission at that level, not to one mission type, so the siege cannot be "one mission among others" this way; either the level is dedicated to the siege (all level-11 missions become the siege) or the siege rides on the mission rows another way. Players pick level 11 on the war table once they hold Super Helldive's unlock.

**Owner decision: the siege is a mission type available at Difficulty 11 only, and level 11 should stay as it is for other missions.** Is that possible? Not through `add_difficulty` alone (it is per level). Plausible routes, untested:
1. *Keep level 11 stock, apply siege values live.* The settings row is reachable (`difficulty_row(11)`, `set_live`, `get_live`; the generated field tables tag each field with when it applies, e.g. "mission" or "now"). On mission start, if the loaded mission is our siege, the mod sets timer, spawn budgets and flags for that mission, and restores the stock values when the mission ends or the squad returns to the ship. Risks: mission-start-only fields may be read before our event fires; stock values must be restored reliably (including after a crash or disconnect); in co-op the host's values decide.
2. *Per-system tweaks instead of settings.* Do the siege-specific changes through our own hooks (director budgets via `EnemyDirectorTick` / `DirectorSpawnAllowed`, our squads with director tags, the timer via `freeze_mission_timer`) and leave the difficulty row alone. Slower to build, but nothing leaks to other missions.
3. *Identifying "the siege mission".* HellForge has no custom mission registry yet (planned), so the siege reuses an existing mission row as a container (decided earlier), and our mod must recognize that row at level 11 to switch the siege logic on. How the mod reads the current mission and its difficulty at load is an open prototype question.
**Decided (owner agrees with my recommendation):** route 2 for everything that can be done through hooks and squads, plus route 1 only for what must be a settings value (the timer, the stronghold and artillery flags). Both are checked in the solo prototype. Which existing mission row the siege replaces at level 11 is left to the prototype: inspect the mission rows and the stronghold/ICBM flags in the F8 editor and pick an Automaton mission whose structures suit a walled fortress.

## Gate charges: delivery (owner-shaped, untested)

Fiction fix: the gate has no built-in bomb sockets. The charge points are the gate's own structural weak spots (hinge housings and locking bolts), and the Helldivers bring the charges.
- **Squad carries the charges (owner).** They arrive by an objective-style stratagem that calls down a pod with the charges (2, 3 or 4 for symmetry; my pick is 4: one per hinge and one per lock, so each of four players carries one). The owner notes that supply pods already pass through shields in the base game, so the dome should let this pod in. Unverified for our dome copy; the dome must exempt pods (it blocks fire, artillery, orbitals and eagles, not deliveries).
- **Location gating (owner).** The stratagem can only be called while the player is within a set radius of the gate. It becomes unavailable when they leave that radius, and permanently once the gate is destroyed.
- **Build ideas:** `add_stratagem` with a `payload` entity (a registered charge crate delivered by the support hellpod, as the blue-sentry example does), a code of its own, `uses` capped and a long cooldown. Hook `ActivateStratagemBeacon` (hookable) to refuse a call whose beacon lies outside the radius, and call `SetStratagemCardEnabled` to grey the card while the player is outside or after the gate falls (issue 647 reports that call only changes the card's state, which is exactly what we want). Granting it: the level-wide `mission_stratagem` setting would give it to every mission at level 11, so for the siege alone we grant it from our own mission logic, or players equip it in their loadout; open.
- **Owner decisions:** if a carrier dies, the charge drops and can be picked up again (no loss). For the activation, the owner suggests reusing the system of the Hellbomb mission stratagem from the gunship factory objective, without the hellbomb itself (prefer the existing system; if my hook-based route is better, use that). What the catalog shows (names only, not behavior): the game has mission-specific hellbomb stratagems (`MissionHellbombBackpack`, the "B-100 Portable Hellbomb", stratagem 31; `DropoffHellbomb`, 42; `HellbombBackpack`, 120) and a "mission stratagems" group, and the B-100 is a backpack carried to its target. That makes the existing mechanism a good fit: a mission-provided stratagem that is only usable near the objective and delivers a carried backpack-style item that drops if its carrier dies. My recommendation: build on that system, with the charges as reskinned backpack items whose detonation is replaced by our attach-to-gate logic, and keep the hook route (`ActivateStratagemBeacon`, `SetStratagemCardEnabled`) as the fallback. Unverified: how the vanilla stratagem gates itself by proximity and whether a mod can reuse it for a different item; how a mod replaces the backpack's behavior (`B100_PORTABLE_HELLBOMB_BEHAVIOR`) and its blast; carrier drop-on-death.
- **Count and layout (owner):** four charges, laid out two on each side of the hellpod when it lands, so the squad picks them up from around the pod. Gate points to match for symmetry: two hinge housings and two locking bolts (left pair and right pair). Decided (owner): charges are matched to specific critical points on the gate, and those points must be made apparent (clearly readable marking and structure, such as visible hinges). Planned future extra: because the hinges are real structural points, a gate-falls-inward animation can be added later if the tooling allows it; for now the gate can simply blow open or be replaced by a destroyed version. My reading: the four points are fixed and clearly marked (two hinges, two locking bolts), each charge is identical, and a charge only attaches to a marked point, never to bare wall; a matched point that already holds a charge does not take another. Unverified: how a mod places four marked interaction points on an existing gate structure, and whether the structure can be swapped for a fallen version.
- **Re-call (owner):** if charges are lost, the squad can call the pod again, with a cooldown. My starting values: unlimited uses, cooldown about 3 minutes (tune in playtests), still limited to the gate radius and to while the gate stands. Rule so charges do not pile up: a new pod's charges replace the old pod's unplaced charges, so there are never more than four loose charges on the map; charges already placed on points stay placed.
- **Lost-head fallback (owner):** if the head has not been deposited or scanned within **5 minutes** of the general's death (or the receptacle does not work), killing the general counts as unlocking the terminal and the terminal unlocks automatically. This must be stated in the mod's description for a possible release, so players know the head is the intended route and the timer is a safety net, not a shortcut.
- **Meltdown size and escape time (owner, provisional):** a medium blast covering the core and the courtyard (about 150 m), with about 90 seconds to get clear, then extraction outside the walls. The owner is happy to revisit the size later if it plays badly (a larger blast and longer escape, or a smaller one, are the alternatives). Estimates, not measured. Unverified: the largest blast the game can produce through `spawn_explosion` or an explosion row, and whether the squad is safe outside the walls.
- **Squad size (owner):** fixed garrison and wave numbers, no scaling with player count. The mission should be a challenge but must not overcrowd the courtyard into "a mosh pit of random garble". Design consequences: a hard cap on living enemies in the courtyard at once (starting guess about 25 to 30, tune in playtests), waves released in distinct beats with gaps so the squad can reset, a readable mix (a few types per wave, not everything at once), and units that die or are cleared make room for the next beat instead of stacking. Tooling hooks (untested): `alive_cap`, `budget` and `cost` per enemy and squad in `add_enemy` / `add_enemy_squad`, plus the director's gates (`EnemyLimits`: patrol, roaming and spawn gates) and `DirectorSpawnAllowed`. Note for the solo prototype: fixed numbers are tuned for a full squad, so solo testing may need a temporary solo toggle; this is a test aid only, not a design change.
- **Release notes to carry into the description (owner request):** list the fallback above, the charge re-call cooldown, and that the siege is a level-11-only mission type.
- **Risks:** a pod-delivered custom crate is a spawned entity (co-op visibility, issue 639), though pods are a game-networked delivery, which may help; each charge must be carryable and placeable at a gate point; losing a carrier needs a rule (drop and re-pick-up, or a limited re-call).

## Builder check outcomes

A fresh reader asked seven questions. Sorted:

**Answered already (now stated in the doc):**
- Return fire: the no-return-fire stretch is only the open ground outside the dome edge (native one-way shield behavior). Inside the dome the squad shoots normally; only stratagems stay blocked until both generators fall (see Mission flow, step 1).

**Settled as calls, mark for the owner to check:**
- **Degraded mission if our code cannot complete objectives or trigger extraction:** prototype 10 runs first among the mechanics. If it fails, the plan becomes "build around the vanilla objective chain": the charges and levers become set pieces that gate nothing, the mission completes through the reskinned ICBM sequence, and I report this to the owner before building further.
- **The siege replaces one existing mission type at level 11:** superseded on 2026-12-24. It now has an entry of its own and one operation per Automaton planet (see "Where it is offered").
- **Tower effects:** each tower's extra fire stops when that tower is destroyed (gradual relief on the approach); the flare cap of one drop ship and the final-hold tell need all four. This keeps the side objective from being all-or-nothing.
- **Mortars during escape and extraction:** the mortars stop once the meltdown starts, since the fortress is about to go up; extraction outside the walls is then clear of shelling.

**Owner's to answer (open):**
1. ~~Is co-op a hard requirement?~~ **Answered (owner): solo-first is fine for building and testing, but the mission is designed for co-op and must work in co-op before it is feasible or released.** So solo prototypes come first, the co-op visibility prototype (16) runs right after the first solo mechanics, and nothing that cannot be networked ships as the final design; a solo-only workaround is only a stepping stone. **Owner's rule: the design and code must never be hard-locked to solo.** No code path may assume a single player (use per-player state, host/authority checks via `is_authority`, and the mod message channel for shared state from the start), and any solo-test toggle is a debug aid that defaults off.
2. ~~May the mod depend on the nightly?~~ **Answered (owner): yes, the nightly build is fine, but if a newer build removes or changes anything this mod relies on, tell the owner so we can work around it.** Process: keep a dependency log of every nightly-only feature the design uses (so far: skinned meshes with weighted joints for the general's model; the animation-event and animation-variable calls `TriggerAnimationEvent` / `SetAnimationVariable`; BC7 textures; SDK 20 and later fields), record the build tested against (owner-reported newest is HellForge 0.6.0-nightly.20261207, commit d118dd0; I checked its release notes on 2026-12-10 and none of the features below was removed or changed incompatibly; the docs I first read described 0.5.0-nightly.20261122, SDK 20; game build 25480438), and check HellForge's release notes and changelog at the start of each prototype or build session, reporting any change to those items before continuing. The fallback if skinned meshes ever go away or break: a reskin of the Commissar's vanilla model.

## Prototype list (owner: prototype anything and everything worth testing, alone or together)

Individual: (1) Commissar copy with own stats and no flare, spawned via Dev Spawner; (2) general model and animations on the Commissar's joints, plus custom clips via crossfade; (3) front armor zones and exposed-head weak point; (4) enlarged copied shield: one-way, blocks orbitals and eagles, lets pods through; (5) heavy generators from a copied relay; (6) mortar position filter, per player; (7) held-interact points and levers triggering steps; (8) charge pod stratagem: radius gating, carry, drop on death, re-call and cooldown; (9) head drop on kill, deposit, and the 5-minute fallback; (10) objective completion and extraction control from our own code; (11) medium meltdown blast size; (12) tower effects: per-tower fire, flare cap at four of four, distress tell; (13) spawn placement: garrison and guard squads, courtyard cap, wave beats; (14) fortress layout from existing structures; (15) level-11 hook: recognize the siege mission, 60-minute timer without leaking into other missions; (16) co-op visibility of spawned items; (17) performance with the huge shield radius and entity counts.
Combined: gate scene (shield, generators, gate points, mortars); courtyard fight (garrison, caps, waves, Hulks and War Striders); core sequence (general, head, terminal, meltdown, extraction); full solo run with a solo-test toggle.
Order by risk: objective completion (10), co-op visibility (16) and fortress layout (14) first, since a failure there changes the design.

## Which difficulty the siege runs on during development (owner question, untested)

- `add_difficulty` can only add level 11, and only one mod can add it, so there is no way to add a separate "level 12" or a second custom level. A separate difficulty for the siege would in practice mean our own replacement of the stock level 11, which is what we decided against.
- My recommendation for prototyping: make the rule that switches the siege on a single configurable condition ("this mission row at difficulty N"), and start with an existing difficulty (any, or level 10) so prototypes do not depend on level 11 at all. Because the siege logic runs through our own hooks and squads (route 2), it does not care about the level. Moving to level 11 later is then a one-line change of that condition, plus applying the few setting values (60-minute timer, flags) through the live settings route.
- **Decided (owner): start development on level 10.** The switch condition is a single setting, moved to level 11 later.
- Transferable: the hook-based logic, squads, objectives, general, shield and charges. Not carried over automatically: values that live in a difficulty row (timer, spawn budgets, flags), which are re-applied for level 11.

## Could we code our own way to add a custom mission to the mission pool? (owner question, docs read, untested)

- No supported API: the SDK has no `add_mission` or `add_objective`; custom mission and objective registries are on its roadmap, not built.
- Building blocks that exist: the war table's mission board is generated by `GenerateCampaignPlanetMissions` (slots 0..29, 3 per level) and `GenerateRegionMissions` (slots 30..109), both **call only** (the docs mark them so, and HellForge's own level-11 board calls them); `CollectOperationsForDifficulty` (hookable) returns the 25 operation-settings rows (0x490 bytes each, with lowest and highest difficulty at +0xC and +0x10) that allow a level; `SelectObjectives` (call only) picks a mission's objectives from its mission row; HellForge's "two missions in one" feature already runs a second mission's objective selection. So a hand-rolled route is plausible through hooking `CollectOperationsForDifficulty` and the board generators and writing our own mission row into game memory, the way Complex Operations does it with fixed offsets.
- Costs and risks: undocumented layouts (rows have a fixed count of 25, so a new row may need free space or an existing row repurposed), unmapped mission and objective definitions, breakage on any game or HellForge update, and the work goes beyond the SDK. It would also make the siege a real, selectable mission without displacing one at level 11.
- Plan: keep the decided container approach (reuse an existing row) for the prototypes, and add a stretch prototype (18) that tries to inject a copy of an operation row so the siege has its own entry on the war table. If it works, the container approach is replaced by it; if not, nothing is lost.

## Factory maps and other planets

**In game, 2026-12-24: the factory map type is not only Cyberstan's.** All four ordinary Automaton planets the owner opened list it, so the game's own check would accept a factory mission there. Whether the map then loads, and with whose ground and sky, is what the FACTORY MAP TEST entry in Pre-Release Build 2 finds out. The owner chooses the base map after that.

**What was read before that test, and is corrected by it: the factory map looked tied to Cyberstan.**

- The game accepts a mission on a planet only if that planet's terrain data has a map of a type the mission allows. The factory is type 5.
- A list of this build's terrains made by another mod marks only the Cyberstan ones as Megafactory. That is a label, not a check of every terrain's map types, so it is strong evidence and not proof. Task 2 reads the map types in the running game to settle it.
- In the war data, each of Cyberstan's eight Megafactories has settings that no other planet's region uses.
- A mod can lend a planet Cyberstan's terrain for one mission, and another mod does this kind of swap. The planet then looks like Cyberstan, which is not what the owner asked for.
- Copying only the factory map type into another planet's terrain data might keep that planet's look. Nobody we know of has done it, and missing ground layers or a crash are likely risks. Not planned.

**Chosen base until then: an ordinary map on the planet's own terrain.** The fortress is made in this order of preference:

1. The game's own Automaton fortress, which it already places on ordinary maps as a stronghold, extended with our gate, inner wall and core.
2. Factory pieces brought over as map pieces. HellForge does the same kind of thing for level 11: it copies strongholds and Launch ICBM pieces and marks the copies as allowed on city maps. Marking copies of Halt Cyborg Production's pieces as allowed on ordinary maps is the same idea in another direction. Whether they fit the ground and load their models there is unknown.
3. Factory parts spawned by our mod, if co-op can show them to everyone (`kit_outerwall_gate`, assembly terminals, clamps, crank, energy core).

**The objective chain:** Launch ICBM's steps, restyled as the core meltdown, as in the approved design. It is an ordinary-map mission that already runs on Automaton planets. Halt Cyborg Production is at most a source of factory pieces for the look (route 2); the siege does not depend on it.

## Offering it without crowding out normal missions

- The game fills each operation's missions one at a time. A hook at `game + 0x11E5100` can answer for one of them with the siege's row and leave the rest alone.
- The hook acts only when the operation is the Automatons', the level is the siege's, the mission is the operation's first, and the operation is the one chosen for that planet.
- The first mission is always of the normal kind, and so is the siege, so the operation's mix of mission kinds stays the same.
- The chosen operation has to come out the same on every machine, so the choice uses only values that every machine has (the planet and the operation's place on the board), never a local random number.
- An unused Automaton row holds the siege. Rows 2, 9, 11, 19 and 20 are normal-kind, switched off, used by no operation and set for levels 10 and 11. Row 50 is taken by HellForge's level 11. HellForge already fills unused rows this way for its city Launch ICBM missions.
- City operations are left alone in the first version.
- Unknown: whether a joining player's game asks the same function for the host's operation. Task 2 checks it with two machines.

## Open technical questions

- How to implement the three objectives (gate charges, levers, final hold) without a custom-objective API.
- Whether spawned entities can be shown to every player in co-op.
- How to get a fortress layout into a mission.
- Which hook the Automaton mortars actually go through.

## Left to the builder

Exact numbers (wave sizes, timings, HP), map dimensions, art and audio, and the final objective's name and theme.

## Point of interest editor (checked 2026-12-23)

HellForge's own source has no point of interest editor in the nightly of 2026-12-21 (commit 18de8c3). The F8 editor edits values (weapons, enemies, stats), and its roadmap lists missions as still to do. If the owner's editor is a separate mod or tool, its name is needed to judge it for Task 5.

A better-documented route for Task 5 is the game's own map pieces ("stamps"): see [mission-internals.md](mission-internals.md).
