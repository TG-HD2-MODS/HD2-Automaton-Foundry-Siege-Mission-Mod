/* Runs the offer against a made-up copy of the game's tables. Not part of the mod.
 * cc -std=gnu11 '-D__declspec(x)=' -I<HellForge>/native/mod-sdk -Isrc tests/offer_test.c src/siege_offer.c src/siege_mission.c src/siege_timer.c
 * src/siege_objectives.c src/siege_state.c src/siege_hazards.c src/siege_messages.c src/siege_trial.c src/siege_props.c -lm -o offer_test
 * Run it twice: ./offer_test and ./offer_test known */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "siege_cfg.h"
#include "siege_mission.h"
#include "siege_objectives.h"
#include "siege_offer.h"
#include "siege_state.h"
#include "siege_timer.h"

#define CHECK(x) do { if (!(x)) { printf("FAILED line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static uint8_t *game, *board, *exe;
static uint32_t role = HF_SESSION_SOLO, state;
static char logs[1 << 16];
static struct { uint64_t key; uint8_t v[64]; uint32_t n; } shared[512];
static uint32_t sharedCount;
typedef uintptr_t (*Select)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t*);
typedef uintptr_t (*Group)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
static Select chooser;
static Group grouper;
static HfListener started, ended;
static int code_ok = 1;

static void Log(HfMod* m, const char* f, ...) { va_list a; va_start(a, f); size_t n = strlen(logs); vsnprintf(logs + n, sizeof logs - n, f, a); strcat(logs, "\n"); va_end(a); }
static uintptr_t Base(const char* n, size_t* s) { if (s) *s = 0x3900000; return (uintptr_t)(n[0] == 'h' ? exe : game); }
static int Read(uintptr_t a, void* o, size_t n) { if (a < 0x10000) return 1; memcpy(o, (void*)a, n); return 0; }
static int Write(uintptr_t a, const void* d, size_t n) { memcpy((void*)a, d, n); return 0; }
static uintptr_t GameSelect(uintptr_t c, uintptr_t b, uintptr_t op, uintptr_t t, uintptr_t p, uintptr_t f, uintptr_t g, uintptr_t l, uintptr_t seed, uint32_t* rows)
{ rows[0] = 5; rows[1] = 24; ++*(uint32_t*)seed; return 2; }
static uintptr_t GameGroup(uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d, uintptr_t e, uintptr_t f) { return 7; }
static int Hook(HfMod* m, uintptr_t t, void* d, void** o)
{
    if (t == (uintptr_t)game + 0x11E5100) { chooser = (Select)d; *o = (void*)GameSelect; }
    else { grouper = (Group)d; *o = (void*)GameGroup; }
    return 0;
}
static int Code(uintptr_t a, const char* p) { return code_ok; }
static int key;
short GetAsyncKeyState(int k) { return k == SIEGE_TEST_KEY && key ? (short)0x8000 : 0; }
static int CodeBytes(uintptr_t a, void* o, size_t n) { memcpy(o, (void*)a, n); return 0; }
static uint32_t State(HfMod* m) { return state; }
static void Session(HfMod* m, HfSession* s) { s->role = role; }
static int ShareSet(HfMod* m, uint64_t k, const void* v, uint32_t n)
{ uint32_t i = 0; while (i < sharedCount && shared[i].key != k) i++; if (i == sharedCount) sharedCount++; shared[i].key = k; memcpy(shared[i].v, v, n); shared[i].n = n; return 0; }
static uint32_t ShareGet(HfMod* m, uint64_t k, void* v, uint32_t cap)
{ for (uint32_t i = 0; i < sharedCount; i++) if (shared[i].key == k) { memcpy(v, shared[i].v, shared[i].n); return shared[i].n; } return 0; }
static uint32_t AddText(HfMod* m, const char* k, const char* t) { return 0xABCD1234; }
static int Subscribe(HfMod* m, uint32_t kind, HfListener l, void* u, int32_t p)
{ if (kind == HF_ON_MISSION_START) started = l; if (kind == HF_ON_MISSION_END) ended = l; return 1; }

static uintptr_t NoFunction(HfMod* m, const char* n) { return 0; }
static void put(uint8_t* p, uint32_t v) { memcpy(p, &v, 4); }
static uint8_t* mission(int r) { return game + 0x3773420 + r * 0x380; }
static void row(int r, uint32_t id, int on, int lo, int hi)
{ put(mission(r), id); mission(r)[4] = on; mission(r)[8] = 3; put(mission(r) + 0xC, lo); put(mission(r) + 0x10, hi); mission(r)[0x34] = 1; }
static uint8_t* place(int i) { return board + 0xF7280 + i * 92; }
static void operation(uint8_t* o, int planet, int level, int tmpl, uint32_t seed)
{ memset(o, 0, 92); put(o + 8, 1000 + tmpl); put(o + 12, seed); o[16] = planet; o[17] = planet >> 8; o[32] = level; o[52] = 1; put(o + 56, tmpl); }
/* The first (or n-th) mission of an operation: the row the game would use. */
static int pick(uint8_t* o, int slot)
{
    uint32_t rows[162] = {0}, seed = 1, t; memcpy(&t, o + 56, 4); o[0x58] = slot;
    uintptr_t n = chooser(0, 0, (uintptr_t)o, (uintptr_t)game + 0x32FEF10 + t * 0x490, 0, 3, 0, o[32], (uintptr_t)&seed, rows);
    CHECK(seed == 2); /* the game's own choice ran exactly once */
    o[0x58] = 0;
    return n == 1 ? (int)rows[0] : -(int)n;
}

/* The game's step on, as the notes describe it: a step up, and after the last one done, which opens the main one. */
static uint8_t *g_local, *g_synced;
static void Advance(uintptr_t manager, uint32_t id)
{
    uint32_t i = id - 500, step, steps; memcpy(&step, g_synced + i * 0x64 + 0x18, 4); memcpy(&steps, g_local + i * 0x1078 + 0x1014, 4);
    CHECK(manager == *(uintptr_t*)(game + 0x3326DA0) && i < 2); /* never the optional one */
    put(g_synced + i * 0x64 + 0x18, ++step);
    if (step == steps) { put(g_synced + i * 0x64 + 0x20, 2); if (i == 1) put(g_synced + 0x20, 0); }
}

int main(int argc, char** argv)
{
    int know_code = argc > 1; /* with any argument: the objective code is as described */
    static HfApi api;
    game = calloc(1, 0x3900000); board = calloc(1, 0x200000); exe = calloc(1, 0x1A20000);
    api.size = sizeof api; api.version = 23; api.log = Log; api.module_base = Base; api.read = Read; api.write = Write; api.hook = Hook;
    api.code_matches = Code; api.game_state = State; api.session = Session; api.share_set = ShareSet; api.share_get = ShareGet;
    api.add_text = AddText; api.read_code = CodeBytes; api.subscribe = Subscribe; api.function = NoFunction;
    siege_hf = &api;
    HfMod* mod = (HfMod*)&(const HfApi*){&api}; siege_mod_handle = mod;
    *(uint8_t**)(game + 0x347CEE8) = board;
    row(0, 3364196457u, 1, 3, 11); mission(0)[0x40] = 77; put(mission(0) + 0x340, 55);
    row(1, 1318263386u, 1, 1, 11); mission(1)[0x40] = 66;
    row(2, 3937798007u, 0, 10, 11); row(9, 4230748549u, 1, 10, 11); /* someone else switched row 9 on */
    row(11, 290072547u, 0, 10, 11); row(19, 2133326523u, 0, 10, 11); row(20, 678579670u, 0, 10, 11);
    put(game + 0x32FEF10 + 9 * 0x490 + 0x38 + 8, 290072547u); /* and an operation lists row 11 */

    code_ok = 0; CHECK(siege_offer_install() == 1 && !chooser); /* other code: no hook */
    code_ok = 1; CHECK(siege_offer_install() == 0 && chooser && grouper);
    operation(place(27), 40, 10, 9, 111);
    siege_offer_tick(); CHECK(siege_offer_row() < 0 && pick(place(27), 0) == -2); /* before the game is up */
    state = HF_STATE_TITLE; siege_offer_tick();
    CHECK(siege_offer_row() == 19); /* 9 and 11 were taken */
    uint32_t v; memcpy(&v, mission(19), 4); CHECK(v == 2133326523u && mission(19)[4] == 1 && mission(19)[0x40] == 77);
    memcpy(&v, mission(19) + 0xC, 4); CHECK(v == 10); memcpy(&v, mission(19) + 0x10, 4); CHECK(v == 10);
    memcpy(&v, mission(19) + 0x340, 4); CHECK(v == 0xABCD1234); memcpy(&v, mission(0) + 0x340, 4); CHECK(v == 55);
    CHECK(siege_offer_factory_row() == 20 && mission(20)[0x40] == 66); /* the factory test takes the next free row */
    memcpy(&v, mission(20), 4); CHECK(v == 678579670u); CHECK(!mission(2)[4]);

    /* one operation of three, and only its first mission */
    for (int i = 0; i < 3; i++) { operation(place(24 + i), 40, 9, 9, 50 + i); operation(place(27 + i), 40, 10, 9, 111 + i); }
    CHECK(pick(place(27), 0) == 19 && pick(place(27), 1) == 20 && pick(place(27), 2) == -2);
    CHECK(pick(place(28), 0) == -2 && pick(place(28), 1) == -2 && pick(place(29), 0) == -2 && pick(place(24), 0) == -2 && pick(place(24), 1) == -2);
    CHECK(pick(place(27), 0) == 19); /* the same again */
    /* a commando operation first: the next ordinary one gets it */
    operation(place(27), 41, 10, 12, 5); operation(place(28), 41, 10, 8, 6); operation(place(29), 41, 10, 9, 7);
    CHECK(pick(place(27), 0) == -2 && pick(place(28), 0) == 19 && pick(place(29), 0) == -2);
    /* another planet's old rows don't count; Terminids, cities and Cyberstan get nothing */
    operation(place(27), 42, 10, 9, 5); operation(place(28), 43, 10, 9, 6);
    CHECK(pick(place(28), 0) == 19);
    int none[] = {0, 1, 2, 7, 10, 11, 12, 13, 14, 15, 24};
    for (unsigned i = 0; i < sizeof none / sizeof *none; i++) { operation(place(27), 44, 10, none[i], 9); CHECK(pick(place(27), 0) == -2); }

    /* the copy being played keeps the choice; another operation of the planet does not get it */
    uint8_t* active = board + 0x78E88;
    operation(active, 40, 10, 9, 111); CHECK(pick(active, 0) == 19 && pick(active, 1) == 20 && pick(active, 2) == -2);
    operation(active, 40, 10, 9, 112); CHECK(pick(active, 0) == -2);
    operation(active, 40, 10, 9, 111); pick(active, 0);
    for (int i = 0; i < 5; i++) siege_offer_tick();
    CHECK(sharedCount == 4); /* planets 40, 41, 43 and the active one */

    /* a joining machine follows the host's */
    role = HF_SESSION_JOINER;
    uint32_t host[4] = {60, 777, 10, 1009}; ShareSet(mod, SIEGE_KEY_ACTIVE, host, sizeof host);
    operation(active, 60, 10, 9, 777); CHECK(pick(active, 0) == 19);
    operation(active, 60, 10, 9, 778); CHECK(pick(active, 0) == -2);
    role = HF_SESSION_SOLO;

    /* the survey reads the types and changes nothing */
    static uint8_t context[64], content[64], groups[0x38 * 2], variants[0x11C * 8 + 0x960];
    float one = 1; *(uint8_t**)(context + 0x10) = content; *(uint8_t**)(content + 0x20) = groups; put(content + 0x28, 2);
    memcpy(groups + 0x10, &one, 4); *(uint8_t**)(groups + 0x30) = variants;
    memcpy(variants + 0x940, &one, 4); variants[0x958] = 1; memcpy(variants + 0x11C + 0x940, &one, 4); variants[0x11C + 0x958] = 5; variants[0x238 + 0x958] = 4;
    CHECK(grouper((uintptr_t)context, 0, 0, 0, 0, 0) == 7 && strstr(logs, "planet 60: normal 1 colony 0 city 0 hive 0 factory 1"));

    /* which mission loaded */
    static uint8_t manager[0x52000], level[0x3000], map[64], director[16];
    *(uint8_t**)(game + 0x3326D10) = manager; *(uint8_t**)(level + 0x2DE0) = map; map[0x1D] = 1;
    siege_mission_init(); CHECK(started && ended);
    HfStateEvent e = {0};
    started(mod, &e.info, NULL); siege_mission_tick(); CHECK(!siege_active()); /* no level yet: waits */
    *(uint8_t**)(manager + 0x650) = level; level[0xF9] = 10; level[0x10A] = 19;
    siege_mission_tick(); CHECK(siege_active() && strstr(logs, "SIEGE_LOADED"));

    /* the timer: nothing before the network range is wide, an hour after, again when the mission sets its own */
    float* left = (float*)(manager + 0x51948);
    for (int i = 0; i < 200; i++) siege_timer_tick(0.02f);
    put(manager + 0x67C, 1); *(uint8_t**)(manager + 0x6B0) = director; *left = 2400;
    for (int i = 0; i < 200; i++) siege_timer_tick(0.02f);
    CHECK(*left == 2400);
    static uint8_t config[64], fields[24 * 3]; static uint8_t* holder = config; float most = 2500;
    *(uint8_t***)(exe + 0x1A10268) = &holder; put(config + 0x10, 3); *(uint8_t**)(config + 0x18) = fields;
    put(fields + 24, 0x72A6AB0Eu); fields[24 + 0xC] = 2; memcpy(fields + 24 + 0x14, &most, 4);
    for (int i = 0; i < 200; i++) siege_timer_tick(0.02f);
    memcpy(&most, fields + 24 + 0x14, 4); CHECK(most == 4560 && *left == 3600 && strstr(logs, "SIEGE_TIMER_OK"));
    *left = 2400; for (int i = 0; i < 100; i++) siege_timer_tick(0.02f);
    CHECK(*left == 3600);
    for (int i = 0; i < 150 * 30; i++) { siege_timer_tick(1 / 30.0f); *left -= 1 / 30.0f; } /* it runs down, untouched */
    CHECK(*left > 3440 && *left < 3460);
    *left = 100; for (int i = 0; i < 200; i++) siege_timer_tick(0.02f);
    CHECK(*left == 100); /* and is left alone later */

    /* the objectives: the steps first, then the main one, which opens by itself */
    static uint8_t objectives[0x100], entities[0x30], local[0x1078 * 3], synced[0x64 * 3];
    static uint32_t ids[] = {500, 501, 502}, kinds[] = {0, 1, 3}, steps[] = {2, 3, 1};
    *(uint8_t**)(game + 0x3326DA0) = objectives; put(objectives + 0x24, 3); *(uint8_t**)(objectives + 0x50) = entities;
    *(uint8_t**)(objectives + 0x60) = local; *(uint8_t**)(objectives + 0x68) = synced;
    for (int i = 0; i < 3; i++) {
        put(entities + i * 16 + 8, ids[i]); put(local + i * 0x1078 + 0x1014, steps[i]); put(local + i * 0x1078 + 0x1038, kinds[i]);
        put(game + 0x32EF870 + (i + 1) * 0xA0, ids[i]);
    }
    put(synced + 0x20, 1); g_local = local; g_synced = synced;
    if (know_code) {
        uint8_t* code = game + 0x5D7CE0; void* to = (void*)Advance; int32_t rel = 0x5D7E40 - (0x5D7CE0 + 32 + 5);
        CHECK(!mprotect((void*)((uintptr_t)code & ~4095ul), 4096, PROT_READ | PROT_WRITE | PROT_EXEC));
        memcpy(code, "\x48\xB8", 2); memcpy(code + 2, &to, 8); memcpy(code + 10, "\xFF\xE0", 2); code[32] = 0xE8; memcpy(code + 33, &rel, 4);
        for (int i = 0; i < 400; i++) siege_objectives_tick(0.02f);
        key = 1; for (int i = 0; i < 400; i++) siege_objectives_tick(0.02f); key = 0;
        CHECK(strstr(logs, "SIEGE_OBJ_OK all 1 main objectives are complete after 5 steps"));
        CHECK(!strstr(logs, "SIEGE_WON"));
        ended(mod, &e.info, NULL);
        CHECK(strstr(logs, "SIEGE_WON"));
        puts(strstr(logs, "SIEGE_OBJ_CODE")); puts("ALL PASSED (known code)");
        return 0;
    }
    for (int i = 0; i < 400; i++) siege_objectives_tick(0.02f);
    CHECK(strstr(logs, "SIEGE_OBJECTIVE 3 of 3") && strstr(logs, "NOT as described"));
    key = 1; siege_objectives_tick(0.02f); key = 0; siege_objectives_tick(0.02f);
    CHECK(strstr(logs, "SIEGE_OBJ_WAIT") && !strstr(logs, "SIEGE_OBJ_STEP")); /* unknown code is never called */

    ended(mod, &e.info, NULL); CHECK(!siege_active() && !strstr(logs, "SIEGE_WON")); /* left without winning */
    *left = 2400; level[0x10A] = 0; started(mod, &e.info, NULL); siege_mission_tick(); CHECK(!siege_active() && strstr(logs, "SIEGE_OTHER_MISSION"));
    for (int i = 0; i < 500; i++) siege_timer_tick(0.02f);
    CHECK(*left == 2400 && strstr(logs, "SIEGE_TIMER_OTHER"));
    ended(mod, &e.info, NULL);
    level[0x10A] = 20; started(mod, &e.info, NULL); siege_mission_tick(); CHECK(!siege_active() && strstr(logs, "SIEGE_FACTORY_LOADED"));
    puts(logs); puts("ALL PASSED");
    return 0;
}
