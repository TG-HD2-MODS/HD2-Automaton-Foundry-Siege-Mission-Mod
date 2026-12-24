#pragma once
#include <stdint.h>

/* Puts the siege on the war table: one operation per Automaton planet has it as its first mission. */

/* Call once the game's code is ready (HF_EVENT_GAME_LOADED). 0 when the hook is in. */
int siege_offer_install(void);
/* Call every game update, on the game thread. */
void siege_offer_tick(void);
/* The mission row that holds the siege, or -1 before it is written. */
int siege_offer_row(void);

/* The mission row of the factory map test entry (the same operation's second mission), or -1. */
int siege_offer_factory_row(void);
