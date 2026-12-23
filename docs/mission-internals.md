# Mission internals (leads for Tasks 2, 3, 5 and 17)

Facts for game build 25480438 from the public notes of [HD2-Mission-Port](https://github.com/cainiao524/HD2-Mission-Port), which report two old missions ported to this build and played from start to extraction. This mod has not checked any of them in game yet. That repository has no license, so only facts are recorded here and no code is copied. Offsets are from the base of `game.dll`.

## Objectives and extraction (Task 3)

- The objective manager is at `*(game + 0x3326DA0)`: objective count at +0x24, entity records at +0x50, local objectives at +0x60 (0x1078 bytes each), synced records at +0x68 (0x64 bytes each, current step at +0x18, state at +0x20).
- States: 0 active, 1 not yet active, 2 complete, 3 ended without completing. Categories: 0 main, 1 side.
- `0x5D7CE0(manager, id)` advances an objective by a step. After the last step it completes the objective through `0x5D7E40`.
- `0x4D7FC0(_, id)` activates an objective.
- Extraction is allowed when every main objective is in state 2 (`0x8F3370`). Side objectives and state 3 do not count.
- A side objective that is not complete can close a main objective at the mission's start (`0x5D3F4A`).

What it means here: the siege may not need a custom objective type. The first Task 3 test is to advance the container mission's main objective from our own code and see whether extraction opens.

## Missions (Tasks 2 and 17)

- The mission table is at `game + 0x3773420`: 162 rows of 0x380 bytes, with faction at +8, difficulty range at +0xC and +0x10, and type at +0x34.
- The operation table is at `game + 0x32FEF10`: 25 rows of 0x490 bytes, with the mission list at +0x38.
- 50 mission rows are not used by any operation. An unused Automaton row could hold the siege without replacing a mission.
- [HD2-Host-Operations](https://github.com/cainiao524/HD2-Host-Operations) lets a host pick a mission by id. Its notes say every player then needs the same mod.

## Map pieces (Task 5)

- The game builds a map from "stamps", which are pre-made level pieces. `GenerateMissionStampList` (`0xF8E530`) lists them for a mission, `GenerateObjectiveLocations` (`0xF8F1D0`) places objectives and `SpreadLocations` (`0xF7C310`) spreads them out.
- Stamps with a radius of 143 to 187 m did not fit and made the map regenerate without end. Registering them with a 49.7 m radius worked.
- A stamp template's difficulty mask at +0x60 has to allow level 10, or the mission does not load there.

What it means here: a fortress made of stamps is placed by the game's own generator, the same on every machine. That would avoid the co-op problem of entities that only the host sees. It needs a test.
