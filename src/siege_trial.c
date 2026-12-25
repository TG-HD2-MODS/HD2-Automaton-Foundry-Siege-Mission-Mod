#include "siege_cfg.h"
#include "siege_hazards.h"
#include "siege_mission.h"
#include "siege_state.h"
#include "siege_trial.h"

#define HELLDIVER 0x4D1C334D294DFA97ull

__declspec(dllimport) short GetAsyncKeyState(int key);

static int g_presses, g_down;

/* This machine's Helldiver, or the first one there is. */
static int player(float out[3])
{
    HfFoundEntity found[8];
    HfEntityQuery q = {.size = sizeof q, .sides = HF_FIND_ANY, .radius = 20000.0f, .resource = HELLDIVER};
    uint32_t n = siege_hf->find_entities(siege_mod_handle, &q, found, 8), use = 0;
    for (uint32_t i = 0; i < n; i++) if (found[i].flags & HF_FOUND_AUTHORITY) { use = i; break; }
    for (int k = 0; n && k < 3; k++) out[k] = found[use].position[k];
    return n != 0;
}

static void wire_and_vents(const float p[3])
{
    /* Two belts to the north with their open ends on opposite sides, and four vents in a row to the south. */
    const float near_a[3] = {p[0] - 16, p[1] + 14, p[2]}, near_b[3] = {p[0] + 8, p[1] + 14, p[2]};
    const float far_a[3] = {p[0] - 8, p[1] + 22, p[2]}, far_b[3] = {p[0] + 16, p[1] + 22, p[2]};
    int sections = siege_wire_add(near_a, near_b) + siege_wire_add(far_a, far_b), vents = 0;
    for (int i = 0; i < 4; i++) {
        const float at[3] = {p[0] - 9 + 6 * (float)i, p[1] - 12, p[2]};
        vents += siege_vent_add(at);
    }
    SIEGE_LOG("TRIAL", "%d sections of wire and %d vents around %.1f %.1f %.1f", sections, vents, (double)p[0], (double)p[1], (double)p[2]);
}

void siege_trial_start(void) { g_presses = 0; g_down = 1; }

void siege_trial_tick(void)
{
    int down = (GetAsyncKeyState(SIEGE_TRIAL_KEY) & 0x8000) != 0, pressed = down && !g_down;
    float at[3];
    g_down = down;
    if (!pressed || g_presses >= 2 || !siege_active() || !siege_is_host()) return;
    if (!player(at)) { SIEGE_LOG("TRIAL", "no Helldiver found yet"); return; }
    if (g_presses++ == 0) wire_and_vents(at);
    else siege_heat_start(at);
}
