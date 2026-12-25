#include <stddef.h>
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

/* Task 1 self-test: once the game has loaded, write a stage and a tower count and read them back. */
static void OnLoaded(HfMod* mod, HfEvent event, void* user)
{
    (void)mod; (void)event; (void)user;
    if (!siege_is_host()) {
        SIEGE_LOG("STATE_JOINED", "joined machine: stage=%d towers=%u", (int)siege_stage(), (unsigned)siege_towers_down());
        return;
    }
    int a = siege_set_stage(SIEGE_GATE);
    int b = siege_towers_set(3);
    if (a == 0 && b == 0 && siege_stage() == SIEGE_GATE && siege_towers_down() == 3)
        SIEGE_LOG("STATE_OK", "stage and tower count round-trip through the shared table");
    else
        SIEGE_LOG("STATE_FAIL", "set_stage=%d towers_set=%d stage=%d towers=%u",
                  a, b, (int)siege_stage(), (unsigned)siege_towers_down());
    siege_set_stage(SIEGE_APPROACH);
    siege_towers_set(0);
}

static void OnGameLoaded(HfMod* mod, HfEvent event, void* user)
{
    OnLoaded(mod, event, user);
    int off = siege_offer_install();
    if (siege_hf->size >= offsetof(HfApi, set_status) + sizeof siege_hf->set_status)
        siege_hf->set_status(mod, off ? SIEGE_BUILD ": off, this game or HellForge build is not supported"
                                      : SIEGE_BUILD ": the siege is offered on Automaton planets at level 10");
}

static void OnGameUpdate(HfMod* mod, float dt, void* user)
{
    siege_offer_tick();
    siege_mission_tick();
    siege_timer_tick(dt);
    siege_objectives_tick(dt);
    siege_trial_tick();
    siege_hazards_tick(dt);
    if (siege_active()) siege_props_tick(dt);
    siege_messages_tick(dt);
}

HF_MOD_EXPORT int hellforge_mod_init(const HfApi* hf, HfMod* mod)
{
    if (siege_state_init(hf, mod) != 0) {
        hf->log(mod, "SIEGE_BOOT_FAIL this HellForge build has no shared table (share_set/share_get)");
        return 1;
    }
    SIEGE_LOG("BOOT", SIEGE_BUILD " loaded, SDK %u", (unsigned)hf->version);
    siege_mission_init();
    siege_hazards_init();
    siege_messages_init();
    hf->on(mod, HF_EVENT_GAME_LOADED, OnGameLoaded, NULL);
    if (!hf->on_game_thread(mod, OnGameUpdate, NULL)) SIEGE_LOG("BOOT_FAIL", "no game thread callback; the siege stays off");
    return 0;
}
