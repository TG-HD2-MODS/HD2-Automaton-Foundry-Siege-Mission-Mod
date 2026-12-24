# Automaton Foundry Siege Mission (Pre-Release Build 2)

Pre-Release Build 2. Testing: a 60-minute timer in the siege only, finishing the mission from the mod's own code, and whether the factory map loads on ordinary planets.

A HellForge code mod for Helldivers 2: a siege on a walled Automaton war foundry. Cross the open ground under mortar fire, blow the gate with four charges, fight through the courtyard, kill the general, hold the core until it melts down, then get out. It is planned for every Automaton planet, on that planet's own ground.

**Status:** early work in progress. At level 10, one operation on every ordinary Automaton planet has a mission called AUTOMATON FOUNDRY SIEGE as its first mission (seen in game with Pre-Release Build 1). It is still a plain Launch ICBM on the planet's own ground. New in this build, not run in the game yet:

- The siege has a 60-minute timer. Other missions keep theirs.
- F9 finishes the siege's main objectives, for testing only.
- The same operation's second mission is FACTORY MAP TEST, which only checks whether the game's factory map loads on that planet. It goes away after the test.

There is no fortress, dome or general so far, and Cyberstan and city operations don't offer the siege.

## Install

1. Put this folder in your HellForge `mods` folder, so that `mods/planetary-siege/hellforge-mod.json` exists.
2. In the HellForge launcher, open the Mods page and turn on "Automaton Foundry Siege". HellForge builds it from `src/`.
3. Press PLAY and load to the ship.

To check that it works, open `mod-siege.planetary-siege.log` in the session's log folder. It should have `SIEGE_BOOT`, `SIEGE_STATE_OK`, `SIEGE_HOOK_OK` and two `SIEGE_ROW_OK` lines, then a `SIEGE_OFFER` line for each Automaton planet you open. HellForge's logs show your time zone, and some of its session files show your Windows user name in folder paths. Take both out before you post them in public.

Needs HellForge 0.6.0-nightly.20261221 or newer. Everyone in the lobby needs the mod.

## Build from a terminal

`tools/build.sh <HellForge source folder>` compiles the mod on Linux with the compiler and flags HellForge uses (Zig 0.17.0, set `ZIG` to its path). `tests/offer_test.c` checks the mission choice, the timer and the objective steps against made-up game tables; its first lines say how to run it.

## Documents

- [Design](docs/design.md): the approved mission.
- [Plan](docs/plan.md): the build steps, riskiest first.
- [Results](docs/prototype-results.md): what has been tested.
- [Mission internals](docs/mission-internals.md): how the game stores objectives, extraction and map pieces.
- [Nightly dependencies](docs/nightly-dependencies.md): HellForge features the mod relies on.
