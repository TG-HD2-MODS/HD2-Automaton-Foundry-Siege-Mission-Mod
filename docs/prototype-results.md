# Prototype results

| Task | Compiles | Run in game | Notes |
|---|---|---|---|
| 1. Skeleton, state, logging | Yes, 2026-12-23 | Not yet | Zig 0.17.0 with HellForge's flags, against the SDK headers of nightly 20261207 (SDK 21) and commit 18de8c3 (SDK 23) |

## Rulings

- `siege_is_host()` reads the session's role (`session`), not `is_authority`, which answers for one entity.
- The stage and the tower count live in the host's shared table, so late joiners get them. HellForge refuses `share_set` only on joined machines, so it should work solo.
- `siege_msg_send` and `siege_msg_on` wait until Task 4, the first task that needs messages.
