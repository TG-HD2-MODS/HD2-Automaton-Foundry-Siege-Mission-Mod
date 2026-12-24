#include <stdatomic.h>
#include <stddef.h>
#include <string.h>
#include "siege_cfg.h"
#include "siege_offer.h"
#include "siege_state.h"

/* Offsets in game.dll, game build 25480438 (docs/mission-internals.md). The code is compared before each hook. */
#define BOARD_POINTER      0x347CEE8u
#define SELECT_MISSIONS    0x11E5100u
#define SELECT_MAP_GROUP   0x1758D40u
#define MISSIONS           0x3773420u
#define MISSION_ROWS       162u
#define MISSION_SIZE       0x380u
#define TEMPLATES          0x32FEF10u
#define TEMPLATE_ROWS      25u
#define TEMPLATE_SIZE      0x490u
#define BOARD_OPERATIONS   0xF7280u  /* the selected planet's operations */
#define OPERATIONS         110u
#define OPERATION_SIZE     92u

#define AUTOMATONS 3u
#define ICBM_ROW 0u
#define ICBM_ID 3364196457u
#define KIND_NORMAL 1u

/* Mission rows the game ships switched off and lists in no operation, best first. Row 50 is HellForge's. */
static const struct { uint32_t row, id; } kFreeRows[] = {
    {9, 4230748549u}, {11, 290072547u}, {19, 2133326523u}, {20, 678579670u}, {2, 3937798007u}};

/* What identifies an operation wherever the game keeps a copy of it. */
typedef struct SiegeOp { uint32_t planet, seed, level, settings; } SiegeOp;

typedef uintptr_t (*SelectMissionsFn)(uintptr_t container, uintptr_t board, uintptr_t operation, uintptr_t template_row,
                                      uintptr_t a5, uintptr_t a6, uintptr_t a7, uintptr_t level, uintptr_t seed, uint32_t* rows);
typedef uintptr_t (*SelectMapGroupFn)(uintptr_t context, uintptr_t types, uintptr_t count, uintptr_t seed, uintptr_t a5, uintptr_t a6);

static uintptr_t g_game;
static SelectMissionsFn g_select;
static SelectMapGroupFn g_mapGroup;
static _Atomic int g_row = -1;
static int g_rowTried;

/* The hooks may run on any of the game's threads. Never held while calling the game or HellForge. */
static atomic_flag g_lock = ATOMIC_FLAG_INIT;
static void lock(void) { while (atomic_flag_test_and_set_explicit(&g_lock, memory_order_acquire)) { } }
static void unlock(void) { atomic_flag_clear_explicit(&g_lock, memory_order_release); }

/* Operations that got the siege, newest last (a ring), and what the host still has to share. */
#define REMEMBERED 1024u
static SiegeOp g_ops[REMEMBERED];
static uint32_t g_opCount;
#define TO_SHARE 64u
static struct { uint64_t key; SiegeOp op; } g_share[TO_SHARE];
static uint32_t g_shareCount;
static SiegeOp g_active;

#define PLANETS 512u
static uint8_t g_planetLogged[PLANETS], g_typesLogged[PLANETS];
static _Atomic int g_strangers, g_playedLogged;
static _Thread_local uint32_t t_planet = PLANETS; /* the planet whose missions this thread is generating */

static uint32_t u32(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
static int same(const SiegeOp* a, const SiegeOp* b) { return memcmp(a, b, sizeof *a) == 0; }
static int peek(uintptr_t at, void* out, size_t size) { return siege_hf->read(at, out, size) == 0; }

int siege_offer_row(void) { return atomic_load(&g_row); }

/* ---- the siege's own mission row ---------------------------------------------------------------------------------- */

static int listed(uint32_t id)
{
    uint8_t list[32 * 8];
    for (uint32_t t = 0; t < TEMPLATE_ROWS; t++) {
        if (!peek(g_game + TEMPLATES + t * TEMPLATE_SIZE + 0x38, list, sizeof list)) return 1;
        for (uint32_t i = 0; i < 32; i++) if (u32(list + i * 8) == id) return 1;
    }
    return 0;
}

/* Fills an unused row with a copy of Launch ICBM's, for the trigger level only. The row keeps its own id. */
static void write_row(void)
{
    static uint8_t icbm[MISSION_SIZE], made[MISSION_SIZE], back[MISSION_SIZE];
    int chosen = -1;
    if (!peek(g_game + MISSIONS + ICBM_ROW * MISSION_SIZE, icbm, sizeof icbm) || u32(icbm) != ICBM_ID || !icbm[4] ||
        icbm[8] != AUTOMATONS || icbm[0x34] != KIND_NORMAL) {
        SIEGE_LOG("ROW_FAIL", "Launch ICBM is not in mission row %u as expected; the siege stays off", ICBM_ROW);
        return;
    }
    for (uint32_t i = 0; i < sizeof kFreeRows / sizeof *kFreeRows; i++) {
        uint8_t head[0x38];
        int ok = peek(g_game + MISSIONS + kFreeRows[i].row * MISSION_SIZE, head, sizeof head);
        int used = !ok || listed(kFreeRows[i].id);
        int free_row = ok && u32(head) == kFreeRows[i].id && !head[4] && head[8] == AUTOMATONS && !used;
        SIEGE_LOG("SURVEY_ROW", "row %u id %u on %u kind %u levels %u-%u listed %d: %s", kFreeRows[i].row, ok ? u32(head) : 0u,
                  ok ? head[4] : 0u, ok ? head[0x34] : 0u, ok ? u32(head + 0xC) : 0u, ok ? u32(head + 0x10) : 0u, used,
                  free_row ? "free" : "in use");
        if (free_row && chosen < 0) chosen = (int)i;
    }
    if (chosen < 0) {
        SIEGE_LOG("ROW_FAIL", "no free mission row; the siege stays off");
        return;
    }
    uint32_t row = kFreeRows[chosen].row, id = kFreeRows[chosen].id, level = SIEGE_TRIGGER_LEVEL, name = 0;
    memcpy(made, icbm, sizeof made);
    memcpy(made, &id, 4);
    memcpy(made + 0xC, &level, 4);
    memcpy(made + 0x10, &level, 4);
    if (siege_hf->size >= offsetof(HfApi, add_text) + sizeof siege_hf->add_text)
        name = siege_hf->add_text(siege_mod_handle, "siege_name", SIEGE_NAME);
    if (name) memcpy(made + 0x340, &name, 4);
    uintptr_t at = g_game + MISSIONS + row * MISSION_SIZE;
    if (siege_hf->write(at, made, sizeof made) || !peek(at, back, sizeof back) || memcmp(back, made, sizeof made)) {
        SIEGE_LOG("ROW_FAIL", "mission row %u could not be written; the siege stays off", row);
        return;
    }
    atomic_store(&g_row, (int)row);
    SIEGE_LOG("ROW_OK", "mission row %u (id %u) holds the siege, level %u, %s", row, id, level,
              name ? "with its own name" : "named LAUNCH ICBM (no add_text)");
}

/* ---- which operation gets it -------------------------------------------------------------------------------------- */

static int ordinary(uint32_t template_index) { return template_index == 8 || template_index == 9; } /* defend, peacekeeping */

static SiegeOp op_of(const uint8_t* row)
{
    SiegeOp op = {(uint32_t)row[16] | (uint32_t)row[17] << 8, u32(row + 12), row[32], u32(row + 8)};
    return op;
}

/* The operation's place among the planet's on the war table, or -1 for a copy kept elsewhere (the one being played). */
static int board_place(uintptr_t operation)
{
    uintptr_t board = 0;
    if (!peek(g_game + BOARD_POINTER, &board, sizeof board) || !board) return -1;
    uintptr_t first = board + BOARD_OPERATIONS;
    if (operation < first || operation >= first + OPERATIONS * OPERATION_SIZE || (operation - first) % OPERATION_SIZE) return -1;
    return (int)((operation - first) / OPERATION_SIZE);
}

/* Whether an earlier operation of the board already qualifies for the same planet. */
static int earlier_qualifies(uintptr_t operation, int place, uint32_t planet)
{
    uint8_t row[OPERATION_SIZE];
    uintptr_t first = operation - (uintptr_t)place * OPERATION_SIZE;
    for (int i = 0; i < place; i++)
        if (peek(first + (uintptr_t)i * OPERATION_SIZE, row, sizeof row) && row[52] && op_of(row).planet == planet &&
            row[32] == SIEGE_TRIGGER_LEVEL && ordinary(u32(row + 56))) return 1;
    return 0;
}

static void queue_share(uint64_t key, const SiegeOp* op) /* locked */
{
    for (uint32_t i = 0; i < g_shareCount; i++) if (g_share[i].key == key) { g_share[i].op = *op; return; }
    if (g_shareCount < TO_SHARE) { g_share[g_shareCount].key = key; g_share[g_shareCount++].op = *op; }
}

static void remember(const SiegeOp* op)
{
    lock();
    uint32_t held = g_opCount < REMEMBERED ? g_opCount : REMEMBERED, i = 0;
    while (i < held && !same(&g_ops[i], op)) i++;
    if (i == held) g_ops[g_opCount++ % REMEMBERED] = *op;
    queue_share(SIEGE_KEY_PLANET + op->planet, op);
    unlock();
}

/* A copy of an operation this machine, or the host, gave the siege. */
static int remembered(const SiegeOp* op)
{
    int found = 0;
    lock();
    uint32_t held = g_opCount < REMEMBERED ? g_opCount : REMEMBERED;
    for (uint32_t i = 0; i < held && !found; i++) found = same(&g_ops[i], op);
    if (found && !same(&g_active, op)) { g_active = *op; queue_share(SIEGE_KEY_ACTIVE, op); }
    unlock();
    if (found || siege_is_host()) return found;
    SiegeOp host;
    return (siege_hf->share_get(siege_mod_handle, SIEGE_KEY_ACTIVE, &host, sizeof host) == sizeof host && same(&host, op)) ||
           (siege_hf->share_get(siege_mod_handle, SIEGE_KEY_PLANET + op->planet, &host, sizeof host) == sizeof host && same(&host, op));
}

static uintptr_t select_missions(uintptr_t container, uintptr_t board, uintptr_t operation, uintptr_t template_row,
                                 uintptr_t a5, uintptr_t a6, uintptr_t a7, uintptr_t level, uintptr_t seed, uint32_t* rows)
{
    /* The game's own choice always runs first: it moves the seed on, so the other missions stay as they were. */
    uintptr_t count = g_select(container, board, operation, template_row, a5, a6, a7, level, seed, rows);
    uint8_t row[OPERATION_SIZE];
    if (!operation || !peek(operation, row, sizeof row)) return count;
    SiegeOp op = op_of(row);
    t_planet = op.planet;
    int siege = atomic_load(&g_row);
    uintptr_t template_index = (template_row - (g_game + TEMPLATES)) / TEMPLATE_SIZE;
    if (siege < 0 || !rows || !(uint32_t)count || (uint32_t)count > MISSION_ROWS || row[0x58] != 0 ||
        op.level != SIEGE_TRIGGER_LEVEL || !ordinary((uint32_t)template_index) || op.planet >= PLANETS) return count;

    int place = board_place(operation);
    if (place >= 0) {
        if (earlier_qualifies(operation, place, op.planet)) return count;
        remember(&op);
    } else if (!remembered(&op)) {
        if (atomic_fetch_add(&g_strangers, 1) < 12)
            SIEGE_LOG("OTHER_OP", "planet %u level %u template %u: an operation off the war table without the siege",
                      op.planet, op.level, (unsigned)template_index);
        return count;
    }
    uint32_t was = rows[0];
    rows[0] = (uint32_t)siege;
    lock();
    int log = place >= 0 && !g_planetLogged[op.planet];
    if (place >= 0) g_planetLogged[op.planet] = 1;
    unlock();
    if (place < 0) log = atomic_fetch_add(&g_playedLogged, 1) < 12;
    if (log)
        SIEGE_LOG("OFFER", "planet %u level %u template %u %s %d: first mission is the siege (was row %u, %u candidates)", op.planet,
                  op.level, (unsigned)template_index, place < 0 ? "chosen operation" : "board place", place, was, (unsigned)count);
    return 1;
}

/* ---- survey: the map types each planet's terrain has --------------------------------------------------------------- */

static uintptr_t select_map_group(uintptr_t context, uintptr_t types, uintptr_t count, uintptr_t seed, uintptr_t a5, uintptr_t a6)
{
    uint32_t planet = t_planet;
    int fresh = 0;
    if (planet < PLANETS) { lock(); fresh = !g_typesLogged[planet]; g_typesLogged[planet] = 1; unlock(); }
    if (fresh) {
        uintptr_t content = 0, groups = 0;
        uint32_t n = 0, found = 0;
        if (context && peek(context + 0x10, &content, sizeof content) && content && peek(content + 0x20, &groups, sizeof groups) &&
            groups && peek(content + 0x28, &n, sizeof n) && n <= 256) {
            for (uint32_t g = 0; g < n; g++) {
                uintptr_t variants = 0;
                float weight = 0;
                if (!peek(groups + g * 0x38u + 0x10, &weight, 4) || !(weight > 0) ||
                    !peek(groups + g * 0x38u + 0x30, &variants, sizeof variants) || !variants) continue;
                for (uint32_t v = 0; v < 8; v++) {
                    uint8_t type = 0;
                    if (peek(variants + v * 0x11Cu + 0x940, &weight, 4) && weight > 0 && peek(variants + v * 0x11Cu + 0x958, &type, 1) &&
                        type < 32) found |= 1u << type;
                }
            }
            SIEGE_LOG("SURVEY_MAPS", "planet %u: normal %u colony %u city %u hive %u factory %u (%u groups, mask %x)", planet,
                      found >> 1 & 1, found >> 2 & 1, found >> 3 & 1, found >> 4 & 1, found >> 5 & 1, n, found);
        } else SIEGE_LOG("SURVEY_MAPS", "planet %u: its terrain data could not be read", planet);
    }
    return g_mapGroup(context, types, count, seed, a5, a6);
}

/* ---- setup --------------------------------------------------------------------------------------------------------- */

int siege_offer_install(void)
{
    size_t size = 0;
    if (siege_hf->size < offsetof(HfApi, code_matches) + sizeof siege_hf->code_matches) return 1;
    g_game = siege_hf->module_base("game.dll", &size);
    if (!g_game || size < MISSIONS + MISSION_ROWS * MISSION_SIZE ||
        !siege_hf->code_matches(g_game + SELECT_MISSIONS, "40 53 55 56 57 41 54 41 55 41 56 41 57 48 81 EC C8 00 00 00") ||
        !siege_hf->code_matches(g_game + 0x11E5219u, "0F B6 43 58")) {
        SIEGE_LOG("HOOK_FAIL", "the game's mission choice is not the code this build expects; the siege stays off");
        return 1;
    }
    if (siege_hf->hook(siege_mod_handle, g_game + SELECT_MISSIONS, (void*)select_missions, (void**)&g_select)) {
        SIEGE_LOG("HOOK_FAIL", "the mission choice could not be hooked; the siege stays off");
        return 1;
    }
    int survey = siege_hf->code_matches(g_game + SELECT_MAP_GROUP, "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57") &&
                 siege_hf->hook(siege_mod_handle, g_game + SELECT_MAP_GROUP, (void*)select_map_group, (void**)&g_mapGroup) == 0;
    SIEGE_LOG("HOOK_OK", "mission choice hooked; map type survey %s", survey ? "on" : "off");
    return 0;
}

void siege_offer_tick(void)
{
    /* Not earlier: HellForge's level 11 sets up its own mission rows while the game loads, and must not see this one. */
    if (g_game && !g_rowTried && siege_hf->game_state(siege_mod_handle) != HF_STATE_NONE) {
        g_rowTried = 1;
        write_row();
    }
    for (int i = 0; i < 4; i++) { /* a few a frame */
        uint64_t key = 0;
        SiegeOp op = {0};
        lock();
        if (g_shareCount) { key = g_share[--g_shareCount].key; op = g_share[g_shareCount].op; }
        unlock();
        if (!key) break;
        if (siege_is_host()) siege_hf->share_set(siege_mod_handle, key, &op, sizeof op);
    }
}
