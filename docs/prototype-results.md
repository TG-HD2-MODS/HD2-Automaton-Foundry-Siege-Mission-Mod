# Prototype results

| Task | Compiles | Run in game | Notes |
|---|---|---|---|
| 1. Skeleton, state, logging | Yes, 2026-12-23 | Not yet | Zig 0.17.0 with HellForge's flags, against the SDK headers of nightly 20261207 (SDK 21) and commit 18de8c3 (SDK 23) |
| 2. Offer the siege, steps 1 to 1b (Pre-Release Build 1) | Yes, 2026-12-24 | Not yet | SDK 23 headers. `tests/offer_test.c` passes: one operation per planet, first mission only, no other faction, city or level; the played copy and a joined machine follow the same choice |

## Rulings

- `siege_is_host()` reads the session's role (`session`), not `is_authority`, which answers for one entity.
- The stage and the tower count live in the host's shared table, so late joiners get them. HellForge refuses `share_set` only on joined machines, so it should work solo.
- The siege goes to the first ordinary operation (template 8 or 9) at the trigger level on the planet's part of the war table. The operation being played is a copy kept elsewhere, so it is recognised by its planet, seed, level and settings id. The host shares these, and a joined machine follows them.
- An operation resumed after restarting the game is not recognised yet, so its first mission goes back to a normal one.
- The map type survey covers only planets whose missions the game generates, not every terrain in the game.
- `siege_msg_send` and `siege_msg_on` wait until Task 4, the first task that needs messages.
