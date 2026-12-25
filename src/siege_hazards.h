#pragma once
#include <stdint.h>

/* Burning wire, furnace vents and the heat of the escape. The host decides who burns, players and enemies alike; the wire and
 * vents stand in the shared table, so joined machines know them too. */

void siege_hazards_init(void);  /* from hellforge_mod_init: the fire's explosions and the rounds that light it */
void siege_hazards_start(void); /* on every machine, as the siege loads */
void siege_hazards_stop(void);  /* everything goes out */
void siege_hazards_tick(float dt);

/* All host only. Positions are the game's, z up; a height that is a guess is corrected where the first fire lands. */
int siege_wire_add(const float from[3], const float to[3]); /* a belt of short sections: how many were added */
int siege_vent_add(const float at[3]);                      /* 1 added */
void siege_heat_start(const float core[3]);

int siege_wire_standing(void);
float siege_heat_radius(void);

/* The shared table's rows (SIEGE_KEY_WIRE + n, SIEGE_KEY_VENT + n), which any machine may read. */
#define SIEGE_SECTIONS 48
#define SIEGE_VENTS 6
typedef struct SiegeSection { float a[3], b[3]; uint32_t standing; } SiegeSection;
typedef struct SiegeVent { float at[3]; } SiegeVent;
