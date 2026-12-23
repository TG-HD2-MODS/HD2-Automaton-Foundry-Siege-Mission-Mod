#include "siege_state.h"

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

HF_MOD_EXPORT int hellforge_mod_init(const HfApi* hf, HfMod* mod)
{
    if (siege_state_init(hf, mod) != 0) {
        hf->log(mod, "SIEGE_BOOT_FAIL this HellForge build has no shared table (share_set/share_get)");
        return 1;
    }
    SIEGE_LOG("BOOT", "siege mod loaded, SDK %u", (unsigned)hf->version);
    hf->on(mod, HF_EVENT_GAME_LOADED, OnLoaded, NULL);
    return 0;
}
