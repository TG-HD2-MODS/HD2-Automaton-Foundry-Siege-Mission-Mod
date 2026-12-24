#pragma once
/* Shared constants for the siege mod. Values come from the approved design doc. */
#define SIEGE_BUILD "Pre-Release Build 1"
#define SIEGE_KEY_STAGE  1ull       /* share_set key: current SiegeStage (u32) */
#define SIEGE_KEY_TOWERS 2ull       /* share_set key: relay towers destroyed (u32) */
#define SIEGE_KEY_ACTIVE 3ull       /* share_set key: the SiegeOp the squad is on */
#define SIEGE_KEY_PLANET 0x1000ull  /* share_set key: this + planet = the SiegeOp that offers the siege there */
#define SIEGE_TRIGGER_LEVEL 10u     /* development level; moves to 11 later */
#define SIEGE_NAME "AUTOMATON FOUNDRY SIEGE"
