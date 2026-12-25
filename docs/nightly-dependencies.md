# Nightly dependency log

Build to target (owner-reported newest): **HellForge 0.6.0-nightly.20261207** (commit d118dd0, "untested", SDK 21 for new mod-maker features). Earlier build the docs were first read against: 0.5.0-nightly.20261122 (SDK 20). Game build 25480438. The manifest targets `"sdk": 20`.

Checked against the 20261207 release notes (2026-12-10):

| Feature we rely on | Used by | Status in 20261207 notes |
|---|---|---|
| Skinned glTF meshes, up to four weighted joints per vertex | Task 9, general's model | Still listed under "For mod makers" (#598) |
| `hf_fn_TriggerAnimationEvent`, `hf_fn_SetAnimationVariable`, unit state-machine calls | Task 9 custom clips | Still listed (#572) |
| BC7 textures | Task 9 textures | Still listed (#598) |
| `register_entity` copy of a type-less base | Tasks 8, 11 | Fixed: such a copy has no short id and no longer crashes co-op or in-hand spawn (#548) |
| Every mapped function resolves by name (limit 1,024, was 512) | Hook-by-name in Tasks 7, 11, 14 | Improved (#597, #604) |
| Level 11 countdown and the entity-delta table | Task 2 timer idea | Crash fixed (#574, #496, #518); we do not use level 11 yet |

Nothing we depend on was removed or changed incompatibly in these notes. Caveats: it is an untested development build, it can break installs, co-op needs every player on the same build, and it should be installed into its own folder, not over the installation used for playing.

Per owner request: check the release notes at the start of each session and report any change to the rows above before continuing.

## Check of 2026-12-23: commit 18de8c3 (nightly of 2026-12-21, SDK 23)

Compared with d118dd0 through HellForge's changelog and SDK headers: no mapped function was removed, and the mod compiles against both. Some enemy, ability and live-edit definitions moved to headers that `hellforge_mod.h` includes, so no source change is needed.

New and useful for this mod:

- `InteractableComponentData` and `InteractableMinigameComponentData` by name: prompts for the charges and the levers (Tasks 11 and 12).
- `find_entities`: living enemies within a radius, for the courtyard cap (Task 10). SDK 22.
- `play_effect` with `HF_EFFECT_SHARED`: effects that every machine plays (Tasks 6, 14 and 15). SDK 22.
- `add_text`: the siege's own name on the war table (Task 2). SDK 23. Without it the mission is named LAUNCH ICBM.
- `hf_on_animation`: a game event for each animation event (Task 9).

Used by Pre-Release Build 3 (Tasks 15a and 15b): `apply_status`, `spawn_projectile`, `load_package`, `ui_open` with an overlay screen, the shared table, the mod's own models and textures through `hellforge-data.json`, and the mapped calls that place a bare unit (`WorldSpawnUnit`, `UnitSetLocalPose`, `UpdateUnit`, `WorldQueueUnitsDestroy`).
