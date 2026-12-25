#include <stddef.h>
#include <string.h>
#include "siege_cfg.h"
#include "siege_mission.h"
#include "siege_objectives.h"
#include "siege_state.h"

/* game.dll, build 25480438 (docs/mission-internals.md, from another mod's notes). */
#define OBJECTIVE_MANAGER 0x3326DA0u
#define OBJECTIVE_COUNT   0x24u
#define ENTITY_RECORDS    0x50u  /* {u64 entity hash, u32 objective id, u32 unit} each */
#define LOCAL_RECORDS     0x60u
#define LOCAL_SIZE        0x1078u
#define LOCAL_STEPS       0x1014u
#define LOCAL_CLASS       0x1038u
#define SYNCED_RECORDS    0x68u
#define SYNCED_SIZE       0x64u
#define SYNCED_STEP       0x18u
#define SYNCED_STATE      0x20u
#define ADVANCE           0x5D7CE0u /* (manager, objective id): on to the next step, or done after the last */
#define COMPLETE          0x5D7E40u /* which ADVANCE calls after the last step */
#define DEFINITIONS       0x32EF870u
#define DEFINITION_ROWS   153u
#define DEFINITION_SIZE   0xA0u

#define MOST 48u
enum { ACTIVE, WAITING, DONE, CLOSED };
typedef struct Objective { uint32_t id, step, steps, state, kind; } Objective;

__declspec(dllimport) short GetAsyncKeyState(int key);

static int g_proved, g_listed, g_running, g_calls, g_same, g_down, g_won;
static float g_seconds, g_nextLook, g_nextStep, g_nextWon; /* since the mission loaded */

static int peek(uintptr_t at, void* out, size_t size) { return siege_hf->read(at, out, size) == 0; }

static int defined(uintptr_t game, uint32_t id)
{
    uint32_t at = 0;
    for (uint32_t d = 1; id && d < DEFINITION_ROWS; d++)
        if (peek(game + DEFINITIONS + d * DEFINITION_SIZE, &at, 4) && at == id) return 1;
    return 0;
}

/* The function is the one the notes describe: it calls COMPLETE. */
static int prove(uintptr_t game)
{
    uint8_t code[COMPLETE - ADVANCE];
    if (g_proved) return g_proved;
    g_proved = -1;
    if (siege_hf->size < offsetof(HfApi, read_code) + sizeof siege_hf->read_code ||
        siege_hf->read_code(game + ADVANCE, code, sizeof code)) {
        SIEGE_LOG("OBJ_FAIL", "the objective code could not be read");
        return g_proved;
    }
    for (uint32_t i = 0; i + 5 <= sizeof code; i++) {
        int32_t to;
        memcpy(&to, code + i + 1, 4);
        if ((code[i] == 0xE8 || code[i] == 0xE9) && ADVANCE + i + 5 + (uint32_t)to == COMPLETE) g_proved = 1;
    }
    char hex[24 * 2 + 1] = "";
    for (uint32_t i = 0; i < 24; i++) {
        hex[i * 2] = "0123456789abcdef"[code[i] >> 4];
        hex[i * 2 + 1] = "0123456789abcdef"[code[i] & 15];
    }
    SIEGE_LOG("OBJ_CODE", "the objective step code is %s: %s", g_proved > 0 ? "as described" : "NOT as described, so it is never called", hex);
    return g_proved;
}

/* The mission's objectives; 0 when there are none or they don't read as described. */
static uint32_t list(uintptr_t game, uintptr_t* manager, Objective* out)
{
    uint32_t count = 0;
    uintptr_t entities = 0, local = 0, synced = 0;
    if (!peek(game + OBJECTIVE_MANAGER, manager, sizeof *manager) || !*manager || !peek(*manager + OBJECTIVE_COUNT, &count, 4) || !count ||
        count > MOST || !peek(*manager + ENTITY_RECORDS, &entities, sizeof entities) || !entities ||
        !peek(*manager + LOCAL_RECORDS, &local, sizeof local) || !local || !peek(*manager + SYNCED_RECORDS, &synced, sizeof synced) || !synced)
        return 0;
    for (uint32_t i = 0; i < count; i++) {
        Objective* o = &out[i];
        if (!peek(entities + i * 0x10u + 8, &o->id, 4) || !peek(local + (uintptr_t)i * LOCAL_SIZE + LOCAL_STEPS, &o->steps, 4) ||
            !peek(local + (uintptr_t)i * LOCAL_SIZE + LOCAL_CLASS, &o->kind, 4) ||
            !peek(synced + i * SYNCED_SIZE + SYNCED_STEP, &o->step, 4) || !peek(synced + i * SYNCED_SIZE + SYNCED_STATE, &o->state, 4) ||
            !defined(game, o->id) || o->state > CLOSED || o->kind > 8 || o->steps > 8) return 0;
    }
    return count;
}

/* What to move on next: the main objectives' own steps first, then the main ones. -1 when nothing is left. */
static int next(const Objective* o, uint32_t count)
{
    for (uint32_t kind = 2; kind-- > 0;)
        for (uint32_t i = 0; i < count; i++) if (o[i].kind == kind && o[i].state < DONE) return (int)i;
    return -1;
}

static void stop(void) { g_running = 0; }

static void step(uintptr_t game)
{
    static Objective before[MOST], after[MOST];
    uintptr_t manager = 0;
    uint32_t count = list(game, &manager, before), mains = 0, done = 0;
    int i = next(before, count);
    if (!count) { SIEGE_LOG("OBJ_FAIL", "the objectives can't be read any more"); stop(); return; }
    if (i < 0) {
        for (uint32_t k = 0; k < count; k++) if (before[k].kind == 0) { mains++; done += before[k].state == DONE; }
        if (mains && done == mains) SIEGE_LOG("OBJ_OK", "all %u main objectives are complete after %d steps from our code: extraction should be open", mains, g_calls);
        else SIEGE_LOG("OBJ_FAIL", "nothing is left to do, but only %u of %u main objectives are complete", done, mains);
        stop();
        return;
    }
    /* A main objective waits for its steps: give the game five seconds to open it by itself. */
    if (before[i].state == WAITING && g_same < 10) { g_same++; return; }
    if (g_calls >= 60 || g_same >= 14) { SIEGE_LOG("OBJ_FAIL", "objective %u does not move on (step %u of %u, state %u)", before[i].id, before[i].step, before[i].steps, before[i].state); stop(); return; }
    ((void (*)(uintptr_t, uint32_t))(game + ADVANCE))(manager, before[i].id);
    g_calls++;
    if (list(game, &manager, after) != count) return;
    int moved = after[i].step != before[i].step || after[i].state != before[i].state;
    g_same = moved ? 0 : g_same + 1;
    SIEGE_LOG("OBJ_STEP", "objective %u (class %u): step %u -> %u of %u, state %u -> %u", before[i].id, before[i].kind, before[i].step,
              after[i].step, before[i].steps, before[i].state, after[i].state);
}

int siege_objectives_won(void) { return g_won; }

static void look_for_win(uintptr_t game)
{
    static Objective o[MOST];
    uintptr_t manager = 0;
    uint32_t count = list(game, &manager, o), mains = 0, done = 0;
    for (uint32_t i = 0; i < count; i++) if (o[i].kind == 0) { mains++; done += o[i].state == DONE; }
    g_won = mains && done == mains;
}

void siege_objectives_start(void) { g_seconds = g_nextStep = g_nextWon = 0; g_won = 0; g_nextLook = 5; g_listed = g_running = g_calls = g_same = 0; g_down = 1; }
void siege_objectives_stop(void) { stop(); }

void siege_objectives_tick(float dt)
{
    if (!siege_active() || !siege_is_host()) return;
    uintptr_t game = siege_hf->module_base("game.dll", NULL);
    g_seconds += dt;
    if (!game) return;
    if (!g_listed && g_seconds >= g_nextLook) {
        g_nextLook = g_seconds + 5;
        static Objective o[MOST];
        uintptr_t manager = 0;
        uint32_t count = list(game, &manager, o);
        if (count || g_seconds >= 60) g_listed = 1;
        if (!count && g_listed) SIEGE_LOG("OBJ_FAIL", "the objectives don't read as described; the test key does nothing");
        for (uint32_t i = 0; i < count; i++)
            SIEGE_LOG("OBJECTIVE", "%u of %u: id %u class %u step %u of %u state %u", i + 1, count, o[i].id, o[i].kind, o[i].step, o[i].steps, o[i].state);
        if (count) prove(game);
    }
    if (g_listed && !g_won && g_seconds >= g_nextWon) { g_nextWon = g_seconds + 1; look_for_win(game); }
    int down = (GetAsyncKeyState(SIEGE_TEST_KEY) & 0x8000) != 0, pressed = down && !g_down;
    g_down = down;
    if (pressed && !g_running) {
        SIEGE_LOG("OBJ_KEY", "test key pressed");
        if (g_listed && prove(game) > 0) { g_running = 1; g_calls = g_same = 0; }
        else SIEGE_LOG("OBJ_WAIT", "not ready: the objectives have not been read yet, or their code is not as described");
    }
    if (g_running && g_seconds >= g_nextStep) { g_nextStep = g_seconds + 0.5f; step(game); }
}
