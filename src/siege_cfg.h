#pragma once
/* Shared constants for the siege mod. Values come from the approved design doc. */
#define SIEGE_BUILD "Pre-Release Build 3"
#define SIEGE_KEY_STAGE  1ull       /* share_set key: current SiegeStage (u32) */
#define SIEGE_KEY_TOWERS 2ull       /* share_set key: relay towers destroyed (u32) */
#define SIEGE_KEY_ACTIVE 3ull       /* share_set key: the SiegeOp the squad is on */
#define SIEGE_KEY_PLANET 0x1000ull  /* share_set key: this + planet = the SiegeOp that offers the siege there */
#define SIEGE_KEY_WIRE   0x2000ull  /* share_set keys: this + n = a section of burning wire */
#define SIEGE_KEY_VENT   0x2100ull  /* share_set keys: this + n = a furnace vent */
#define SIEGE_TRIGGER_LEVEL 10u     /* development level; moves to 11 later */
#define SIEGE_NAME "AUTOMATON FOUNDRY SIEGE"
#define SIEGE_SECONDS 3600.0f       /* the siege's mission timer */
#define SIEGE_FACTORY_NAME "FACTORY MAP TEST" /* test entry: does the factory map load on an ordinary planet? */
#define SIEGE_TEST_KEY 0x78         /* F9: test builds finish the main objectives from our code */
#define SIEGE_TRIAL_KEY 0x79        /* F10: test builds put wire and vents around the player, then start the heat */
/* First guesses, to tune in play. Buildup: 100 is as much as a full hit of the game's own fire. */
#define SIEGE_WIRE_BURN 100.0f      /* each quarter second in the wire */
#define SIEGE_VENT_BURN 150.0f      /* each quarter second over a burst */
#define SIEGE_HEAT_BURN 100.0f      /* each second in the heat */
#define SIEGE_HEAT_DELAY 10.0f      /* seconds from the meltdown until the heat leaves the core */
#define SIEGE_HEAT_SECONDS 90.0f    /* seconds from the meltdown until it has reached... */
#define SIEGE_HEAT_RADIUS 150.0f    /* ... the edge of the blast area */
