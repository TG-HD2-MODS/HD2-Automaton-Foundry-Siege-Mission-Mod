#include <string.h>
#include "siege_cfg.h"
#include "siege_state.h"
#include "siege_timer.h"

/* game.dll, build 25480438: the HiveMind manager and its one countdown (HellForge's HfHiveMindManager). */
#define HIVEMIND_MANAGER 0x3326D10u
#define TIMER_COUNT      0x67Cu
#define TIMER_DIRECTOR   0x6B0u
#define COUNTDOWN_LEFT   0x51948u
#define COUNTDOWN_EXPIRED 0x5194Cu

/* helldivers2.exe: the engine's network configuration. The host cuts the countdown to its network field's range every
 * frame, 2500 s in the game, so the range has to grow on every machine before the siege can have an hour. */
#define NETWORK_CONFIG  0x1A10268u
#define COUNTDOWN_FIELD 0x72A6AB0Eu
#define FIELD_SIZE      24u
#define GAME_RANGE      2500.0f
/* As wide as HellForge's level 11 can ask for (75 minutes and one more), so this mod never leaves it too little. */
#define WIDE_RANGE      4560.0f

static int g_watch, g_siege, g_wrote, g_said, g_widened;
static float g_seconds, g_nextLook, g_nextWiden; /* since the mission loaded; the next look at the timer; until the next look at the range */

static int peek(uintptr_t at, void* out, size_t size) { return siege_hf->read(at, out, size) == 0; }

/* 1 once the countdown's network field can carry the siege's hour. */
static int widen(void)
{
    static uintptr_t field;
    uintptr_t exe = siege_hf->module_base("helldivers2.exe", NULL), holder = 0, config = 0, rows = 0;
    uint8_t def[FIELD_SIZE];
    uint32_t count = 0, name = 0;
    float most = 0;
    if (!exe || !peek(exe + NETWORK_CONFIG, &holder, sizeof holder) || !holder || !peek(holder, &config, sizeof config) || !config ||
        !peek(config + 0x10, &count, 4) || !peek(config + 0x18, &rows, sizeof rows) || !rows || !count || count > 8192) return 0;
    if (field < rows || field >= rows + (uintptr_t)count * FIELD_SIZE) field = 0; /* the configuration was loaded again */
    for (uint32_t i = 0; i < count && !field; i++) {
        if (!peek(rows + (uintptr_t)i * FIELD_SIZE, def, sizeof def)) return 0;
        memcpy(&name, def, 4);
        if (name == COUNTDOWN_FIELD && def[0xC] == 2) field = rows + (uintptr_t)i * FIELD_SIZE;
    }
    if (!field || !peek(field, def, sizeof def)) return 0;
    memcpy(&name, def, 4);
    memcpy(&most, def + 0x14, 4);
    if (name != COUNTDOWN_FIELD || def[0xC] != 2) { field = 0; return 0; }
    if (most >= SIEGE_SECONDS + 60.0f) return 1;
    if (most < GAME_RANGE) return 0;
    float wide = WIDE_RANGE, step = wide / 131072.0f;
    if (siege_hf->write(field + 0x14, &wide, 4) || siege_hf->write(field + 8, &step, 4)) return 0;
    SIEGE_LOG("TIMER_RANGE", "the countdown's network range goes from %.0f to %.0f s", (double)most, (double)wide);
    return 1;
}

/* The running mission's countdown, or 0 while it has none. */
static uintptr_t countdown(float* left)
{
    uintptr_t game = siege_hf->module_base("game.dll", NULL), manager = 0, director = 0;
    uint32_t timers = 0;
    uint8_t expired = 1;
    if (!game || !peek(game + HIVEMIND_MANAGER, &manager, sizeof manager) || !manager || !peek(manager + TIMER_COUNT, &timers, 4) ||
        timers != 1 || !peek(manager + TIMER_DIRECTOR, &director, sizeof director) || !director ||
        !peek(manager + COUNTDOWN_EXPIRED, &expired, 1) || expired || !peek(manager + COUNTDOWN_LEFT, left, 4) ||
        !(*left > 60.0f && *left <= WIDE_RANGE)) return 0;
    return manager + COUNTDOWN_LEFT;
}

void siege_timer_start(int siege)
{
    g_watch = 1;
    g_siege = siege;
    g_wrote = g_said = 0;
    g_seconds = 0;
    g_nextLook = 1;
}

void siege_timer_stop(void)
{
    if (g_watch && g_siege && !g_said) SIEGE_LOG("TIMER_FAIL", "the siege ended before its timer was seen at an hour (written %d times)", g_wrote);
    g_watch = 0;
}

void siege_timer_tick(float dt)
{
    if ((g_nextWiden -= dt) <= 0) { g_widened = widen(); g_nextWiden = 2; }
    if (!g_watch || (g_seconds += dt) < g_nextLook) return;
    g_nextLook = g_seconds + 1;
    float left = 0, hour = SIEGE_SECONDS;
    uintptr_t at = countdown(&left);
    if (!at) return;
    if (!g_siege) { /* another mission must have its own countdown again */
        if (g_seconds >= 5) { SIEGE_LOG("TIMER_OTHER", "another mission's timer: %.0f s left", (double)left); g_watch = 0; }
        return;
    }
    if (!siege_is_host()) { SIEGE_LOG("TIMER_JOINED", "the host's timer: %.0f s left", (double)left); g_said = 1; g_watch = 0; return; }
    /* The mission may set its countdown up again while it loads, so it is watched for two minutes. */
    if (left > hour - g_seconds - 30.0f) {
        if (g_wrote && !g_said) { SIEGE_LOG("TIMER_OK", "the siege's timer holds at %.0f s", (double)left); g_said = 1; }
        if (g_seconds > 120) g_watch = 0;
        return;
    }
    if (!g_widened || g_wrote >= 8) return;
    if (siege_hf->write(at, &hour, 4)) return;
    g_wrote++;
    g_said = 0;
    SIEGE_LOG("TIMER_SET", "the mission's own timer had %.0f s left; now %.0f s", (double)left, (double)hour);
}
