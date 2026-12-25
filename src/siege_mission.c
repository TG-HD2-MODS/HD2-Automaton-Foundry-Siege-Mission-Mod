#include "siege_cfg.h"
#include "siege_hazards.h"
#include "siege_messages.h"
#include "siege_mission.h"
#include "siege_objectives.h"
#include "siege_offer.h"
#include "siege_props.h"
#include "siege_state.h"
#include "siege_timer.h"
#include "siege_trial.h"

/* game.dll, build 25480438: the mission manager, its level, and in the level the mission's difficulty and row. */
#define MISSION_MANAGER 0x3326D10u
#define MANAGER_LEVEL   0x650u
#define LEVEL_DIFFICULTY 0xF9u
#define LEVEL_ROW       0x10Au
#define LEVEL_MAP       0x2DE0u

static int g_waiting, g_active;
static uint32_t g_ticks;

int siege_active(void) { return g_active; }

static void on_start(HfMod* mod, const HfStateEvent* event, void* user) { g_waiting = 1; g_ticks = 0; }

static void on_end(HfMod* mod, const HfStateEvent* event, void* user)
{
    if (g_active) SIEGE_LOG("ENDED", "left the siege mission");
    if (g_active && siege_objectives_won()) {
        SIEGE_LOG("WON", "the main objectives were complete");
        siege_messages_destroyed();
    }
    siege_timer_stop();
    siege_objectives_stop();
    if (g_active) siege_props_stop();
    siege_hazards_stop();
    g_waiting = g_active = 0;
}

static void on_player(HfMod* mod, const HfPlayerEvent* event, void* user)
{
    SIEGE_LOG("LANDED", "a player is on the ground: this machine's %u, in the siege %d", event->local, g_active);
}

void siege_mission_init(void)
{
    hf_on_mission_start(siege_mod_handle, on_start, NULL, 0);
    hf_on_mission_end(siege_mod_handle, on_end, NULL, 0);
    hf_on_player_spawn(siege_mod_handle, on_player, NULL, 0);
}

void siege_mission_tick(void)
{
    if (!g_waiting) return;
    uintptr_t game = siege_hf->module_base("game.dll", NULL), manager = 0, level = 0, map = 0;
    uint16_t row = 0xFFFF;
    uint8_t difficulty = 0, shape = 0xFF;
    int ok = game && siege_hf->read(game + MISSION_MANAGER, &manager, sizeof manager) == 0 && manager &&
             siege_hf->read(manager + MANAGER_LEVEL, &level, sizeof level) == 0 && level &&
             siege_hf->read(level + LEVEL_DIFFICULTY, &difficulty, 1) == 0 && siege_hf->read(level + LEVEL_ROW, &row, 2) == 0;
    if (!ok) {
        if (++g_ticks < 1800) return; /* the level may come a little after the event */
        SIEGE_LOG("MISSION_UNKNOWN", "a mission started, but its row could not be read");
        g_waiting = 0;
        return;
    }
    if (siege_hf->read(level + LEVEL_MAP, &map, sizeof map) == 0 && map) siege_hf->read(map + 0x1D, &shape, 1);
    g_waiting = 0;
    g_active = siege_offer_row() >= 0 && row == (uint32_t)siege_offer_row() && difficulty == SIEGE_TRIGGER_LEVEL;
    if (g_active) SIEGE_LOG("LOADED", "the siege mission loaded: row %u, level %u, map shape %u", row, difficulty, shape);
    else if (siege_offer_factory_row() >= 0 && row == (uint32_t)siege_offer_factory_row())
        SIEGE_LOG("FACTORY_LOADED", "the factory map test loaded: row %u, level %u, map shape %u (2 is a factory or city map)", row, difficulty, shape);
    else SIEGE_LOG("OTHER_MISSION", "another mission loaded: row %u, level %u, map shape %u", row, difficulty, shape);
    siege_timer_start(g_active);
    if (g_active) {
        siege_objectives_start();
        siege_hazards_start();
        siege_trial_start();
    }
    if (g_active && siege_is_host()) siege_set_stage(SIEGE_APPROACH);
}
