#pragma once
#include <stdint.h>

/* The two war messages, in a banner of the game's own look on the ship. The host decides; every machine shows the same. */

void siege_messages_init(void);              /* from hellforge_mod_init */
void siege_messages_found(uint32_t planet);  /* any thread: the squad looks at a planet that offers the siege; once per planet */
void siege_messages_destroyed(void);         /* the siege was won; shown back on the ship */
void siege_messages_tick(float dt);
