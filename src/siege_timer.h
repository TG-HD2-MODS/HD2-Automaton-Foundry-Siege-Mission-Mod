#pragma once

/* The siege's own mission timer (SIEGE_SECONDS). Only the running mission's countdown is written, never the shared
 * mission data, so there is nothing to put back: the next mission starts its own countdown. */

/* A mission was recognised: watch its countdown. siege: it is the siege. */
void siege_timer_start(int siege);
void siege_timer_stop(void);
/* Call every game update, on the game thread. */
void siege_timer_tick(float dt);
