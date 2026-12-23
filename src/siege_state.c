#include <stddef.h>
#include "siege_state.h"
#include "siege_cfg.h"

const HfApi* siege_hf;
HfMod* siege_mod_handle;

int siege_state_init(const HfApi* hf, HfMod* mod)
{
    siege_hf = hf;
    siege_mod_handle = mod;
    /* Fields are only ever added at the end, so having share_get means having session too. */
    int has_share = hf->size >= offsetof(HfApi, share_get) + sizeof hf->share_get;
    return has_share ? 0 : 1;
}

int siege_is_host(void)
{
    HfSession session = {0};
    siege_hf->session(siege_mod_handle, &session);
    return session.role != HF_SESSION_JOINER;
}

static uint32_t read_u32(uint64_t key, uint32_t fallback)
{
    uint32_t v = 0;
    if (siege_hf->share_get(siege_mod_handle, key, &v, sizeof v) == 0) return fallback;
    return v;
}

SiegeStage siege_stage(void) { return (SiegeStage)read_u32(SIEGE_KEY_STAGE, SIEGE_APPROACH); }

int siege_set_stage(SiegeStage stage)
{
    uint32_t v = (uint32_t)stage;
    return siege_hf->share_set(siege_mod_handle, SIEGE_KEY_STAGE, &v, sizeof v);
}

uint32_t siege_towers_down(void) { return read_u32(SIEGE_KEY_TOWERS, 0); }

int siege_towers_set(uint32_t destroyed)
{
    return siege_hf->share_set(siege_mod_handle, SIEGE_KEY_TOWERS, &destroyed, sizeof destroyed);
}
