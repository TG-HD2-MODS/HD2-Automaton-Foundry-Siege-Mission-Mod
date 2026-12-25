#pragma once

/* The mission's objectives, moved on from our own code (Task 3: can the siege finish a mission by itself?). */

void siege_objectives_start(void);
void siege_objectives_stop(void);
/* Call every game update, on the game thread. In a test build SIEGE_TEST_KEY finishes the siege's objectives. */
void siege_objectives_tick(float dt);
/* 1 once every main objective was seen complete; until the next siege_objectives_start. Host only. */
int siege_objectives_won(void);
