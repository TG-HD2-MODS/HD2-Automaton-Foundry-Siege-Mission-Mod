# Automaton Foundry Siege Mission (Pre-Release Build 3)

Pre-Release Build 3. Testing: burning wire, furnace vents, the heat of the escape and the war messages, on top of what Pre-Release Build 2 tests (the 60-minute timer, finishing the mission from the mod's own code, and whether the factory map loads on ordinary planets).

A HellForge code mod for Helldivers 2: a siege on a walled Automaton war foundry. Cross the open ground under mortar fire, blow the gate with four charges, fight through the courtyard, kill the general, hold the core until it melts down, then get out. It is planned for every Automaton planet, on that planet's own ground.

**Status:** early work in progress. At level 10, one operation on every ordinary Automaton planet has a mission called AUTOMATON FOUNDRY SIEGE as its first mission (seen in game with Pre-Release Build 1). It is still a plain Launch ICBM on the planet's own ground. Not run in the game yet:

- The siege has a 60-minute timer. Other missions keep theirs.
- F9 finishes the siege's main objectives, for testing only.
- The same operation's second mission is FACTORY MAP TEST, which only checks whether the game's factory map loads on that planet. It goes away after the test.

New in this build, checked outside the game only:

- **Burning wire.** Belts of short sections burn anyone in them, Helldivers and Automatons alike. An explosion close to a section removes it for everyone.
- **Furnace vents.** They puff three times over two seconds, then burst into flame for a second and a half. Neighbouring vents take turns.
- **Spreading heat.** It leaves the core 10 seconds after the meltdown and reaches the edge of the blast area, 150 m out, at 90 seconds. That is under 2 m a second.
- **War messages** on the ship: one when a foundry is found on a planet, once per planet, and one after a siege is won. They need no other mod.
- There is no fortress to put these in yet, so in the siege **F10** sets up two belts of wire north of you and four vents south of you, and a second F10 starts the heat where you stand. For testing only.

![The wire and vent models, with a person-sized stand-in](docs/hazard-models.png)

There is no fortress, dome or general so far, and Cyberstan and city operations don't offer the siege.

## Install

1. Put this folder in your HellForge `mods` folder, so that `mods/planetary-siege/hellforge-mod.json` exists.
2. In the HellForge launcher, open the Mods page and turn on "Automaton Foundry Siege". HellForge builds it from `src/`.
3. Press PLAY and load to the ship.

To check that it works, open `mod-siege.planetary-siege.log` in the session's log folder. It should have `SIEGE_BOOT`, `SIEGE_STATE_OK`, `SIEGE_HOOK_OK` and two `SIEGE_ROW_OK` lines, then a `SIEGE_OFFER` line for each Automaton planet you open. HellForge's logs show your time zone, and some of its session files show your Windows user name in folder paths. Take both out before you post them in public.

Needs HellForge 0.6.0-nightly.20261221 or newer. Everyone in the lobby needs the mod.

## Build from a terminal

`tools/build.sh <HellForge source folder>` compiles the mod on Linux with the compiler and flags HellForge uses (Zig 0.17.0, set `ZIG` to its path). `tests/offer_test.c` checks the mission choice, the timer and the objective steps against made-up game tables; its first lines say how to run it. `tests/hazards_test.c` does the same for the wire, vents, heat, models and messages. `tools/make_models.py` writes the models and their textures.

## Documents

- [Design](docs/design.md): the approved mission.
- [Plan](docs/plan.md): the build steps, riskiest first.
- [Results](docs/prototype-results.md): what has been tested.
- [Mission internals](docs/mission-internals.md): how the game stores objectives, extraction and map pieces.
- [Nightly dependencies](docs/nightly-dependencies.md): HellForge features the mod relies on.
