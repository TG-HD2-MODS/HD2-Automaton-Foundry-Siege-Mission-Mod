#pragma once
#include <stdint.h>

/* Watches which mission is loaded. */
void siege_mission_init(void);
void siege_mission_tick(void);
/* 1 while the mission being played is the siege. */
int siege_active(void);
