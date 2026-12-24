# Automaton Foundry Siege Mission

A HellForge code mod for Helldivers 2: a siege on a walled Automaton war foundry. Cross the open ground under mortar fire, blow the gate with four charges, fight through the courtyard, kill the general, hold the core until it melts down, then get out. It is planned for every Automaton planet, on that planet's own ground.

**Status:** early work in progress. Task 1 of 17 (shared state and logging) is written and compiles. It has not been run in the game yet, and there is no siege to play so far.

## Install

1. Put this folder in your HellForge `mods` folder, so that `mods/planetary-siege/hellforge-mod.json` exists.
2. In the HellForge launcher, open the Mods page and turn on "Planetary Siege". HellForge builds it from `src/`.
3. Press PLAY and load to the ship.

To check that it works, open `mod-siege.planetary-siege.log` in the session's log folder. It should have a `SIEGE_BOOT` line, then `SIEGE_STATE_OK`. HellForge's logs show your time zone, and some of its session files show your Windows user name in folder paths. Take both out before you post them in public.

Needs HellForge 0.6.0-nightly.20261207 or newer. Everyone in the lobby needs the mod.

## Build from a terminal

`tools/build.sh <HellForge source folder>` compiles the mod on Linux with the compiler and flags HellForge uses (Zig 0.17.0, set `ZIG` to its path).

## Documents

- [Design](docs/design.md): the approved mission.
- [Plan](docs/plan.md): the build steps, riskiest first.
- [Results](docs/prototype-results.md): what has been tested.
- [Mission internals](docs/mission-internals.md): how the game stores objectives, extraction and map pieces.
- [Nightly dependencies](docs/nightly-dependencies.md): HellForge features the mod relies on.
