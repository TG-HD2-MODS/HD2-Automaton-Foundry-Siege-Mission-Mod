#pragma once
#include <stdint.h>
#include "hellforge_mod.h"

typedef enum {
    SIEGE_APPROACH, SIEGE_GATE, SIEGE_COURTYARD, SIEGE_INNER,
    SIEGE_GENERAL, SIEGE_HOLD, SIEGE_MELTDOWN, SIEGE_EXTRACT
} SiegeStage;

extern const HfApi* siege_hf;
extern HfMod* siege_mod_handle;

/* Logs "SIEGE_<tag> <message>" to the mod's own log. */
#define SIEGE_LOG(tag, ...) siege_hf->log(siege_mod_handle, "SIEGE_" tag " " __VA_ARGS__)

/* Returns 0 when the shared table is available, 1 when this HellForge build lacks it. */
int siege_state_init(const HfApi* hf, HfMod* mod);

/* 1 when this machine runs the mission for the squad: solo, or the lobby's host. 0 on a joined machine. */
int siege_is_host(void);

/* The stage and tower count live in the host-set shared table, so every machine and every
 * late joiner reads the same value. The set calls succeed on the host only (solo is the host). */
SiegeStage siege_stage(void);
int siege_set_stage(SiegeStage stage);      /* 0 ok */
uint32_t siege_towers_down(void);
int siege_towers_set(uint32_t destroyed);   /* 0 ok */
