#include <math.h>
#include <stddef.h>
#include <string.h>
#include "siege_cfg.h"
#include "siege_hazards.h"
#include "siege_state.h"

#define HELLDIVER 0x4D1C334D294DFA97ull /* the entity type of a player's body */

/* The rows ours are copied from, and the packages that hold what they show. */
#define FIRE_BOMB   69u  /* the G-13's blast, which the Hulk Firebomber's bombs share */
#define HULK_VENT   40u  /* a Hulk's vent burst */
#define FLAME_BLAST 190u /* a flame sentry's end */
#define FALLING_BOMB 141u /* the Eagle's napalm bomb: a round known to come down where it is dropped */
static const uint64_t kPackages[] = {0xB2D139F78A2E2120ull, 0x3752BFA96CAD0109ull, 0xDE456F55554ABB56ull};
#define PACKAGES (sizeof kPackages / sizeof *kPackages)

#define PASS 0.25f             /* seconds between looks at who stands where: each one costs time */
#define SECTION_LENGTH 4.0f
#define WIRE_HALF_WIDTH 1.2f
#define WIRE_HEIGHT 2.5f
#define WIRE_CUT 3.0f          /* an explosion this close removes a section */
#define WIRE_CUT_HEIGHT 4.0f
#define RELIGHT 12.0f          /* how long the game's own ground fire lasts isn't known */
#define VENT_CYCLE 9.0f        /* rest, warning, burst; every other vent half a cycle later, so one of two neighbours is always safe */
#define VENT_WARNING 5.0f
#define VENT_BURST 7.0f
#define VENT_REST 8.5f
#define VENT_RADIUS 2.5f
#define HEAT_FALL 60.0f        /* the heat's fires come down from this far above the core */
#define HEAT_HEIGHT 60.0f      /* it burns this far above and below the core */

static SiegeSection g_wire[SIEGE_SECTIONS];
static struct { float due; int tries, known; } g_light[SIEGE_SECTIONS]; /* when it is lit again; how high above the guess it was tried from */
static int g_sections, g_vents, g_on, g_ready, g_loaded, g_saidBurn;
static SiegeVent g_vent[SIEGE_VENTS];
static int g_vented[SIEGE_VENTS];    /* what its cycle has shown so far */
static float g_clock, g_pass, g_hold, g_askPackages;
static int g_heat, g_heatFires, g_heatSaid;
static float g_core[3], g_heatClock, g_heatPass;

static uint32_t g_harmless, g_burstDamage;
static uint32_t g_fire, g_heatFire, g_warning, g_burst; /* explosions */
static uint32_t g_fireRound, g_heatRound;

/* ---- the rows ------------------------------------------------------------------------------------------------------ */

static uint32_t explosion(const char* name, uint32_t base, uint32_t damage, float inner, float outer, float shockwave)
{
    HfExplosion e = {.size = sizeof e, .base = base, .name = name, .damage = damage, .inner_radius = inner, .outer_radius = outer, .shockwave_radius = shockwave};
    return siege_hf->add_explosion(siege_mod_handle, &e);
}

static uint32_t falling(const char* name, uint32_t impact)
{
    HfProjectile p = {.size = sizeof p, .base = FALLING_BOMB, .name = name, .damage = g_harmless, .impact_explosion = impact, .expiry_explosion = impact};
    return siege_hf->add_projectile(siege_mod_handle, &p);
}

static void damage_is(uint32_t id, int32_t amount)
{
    HfDamageInfo* d = (HfDamageInfo*)siege_hf->damage_row(id);
    if (!d) { g_ready = 0; return; }
    d->standard_damage = d->durable_damage = amount;
    d->demolition = d->stagger = d->push_force = 0;
    d->status_1_type = d->status_2_type = d->status_3_type = d->status_4_type = 0; /* the burning is ours */
    d->status_1_strength = d->status_2_strength = d->status_3_strength = d->status_4_strength = 0;
}

static void leaves_fire(const char* name, uint32_t type, uint32_t fire)
{
    HfExplosionSettings* e = (HfExplosionSettings*)siege_hf->explosion_row(type);
    if (!e) { g_ready = 0; return; }
    uint32_t was = e->fire_template, sound = 0;
    uint64_t effect = 0;
    memcpy(&effect, (uint8_t*)e + 0x38, 8);
    memcpy(&sound, (uint8_t*)e + 0x40, 4);
    e->fire_template = fire;
    e->shrapnel_count = 0;
    SIEGE_LOG("FIRE_ROW", "%s: explosion %u leaves fire %u (its base %u), effect %016llx, sound %08x", name, type, fire, was,
              (unsigned long long)effect, sound);
}

static void falls(uint32_t type)
{
    HfProjectileSettings* p = (HfProjectileSettings*)siege_hf->projectile_row(type);
    if (!p) { g_ready = 0; return; }
    p->pellet_count = 1;
    p->velocity = 60.0f;
    p->gravity = 1.0f;
    p->lifetime = 4.0f;
    p->lifetime_variance = 0;
    p->expiry_explosion = 0; /* a round that finds no ground lights nothing */
    p->arming_distance = 0;
    p->ricochets = 0;
}

static void on_rows(HfMod* mod, HfEvent event, void* user)
{
    if (!g_fireRound || !g_heatRound || !g_warning || !g_burst) return;
    g_ready = 1;
    damage_is(g_harmless, 0);
    damage_is(g_burstDamage, 40);
    leaves_fire("wire", g_fire, 2);
    leaves_fire("heat", g_heatFire, 3);
    leaves_fire("vent warning", g_warning, 0);
    leaves_fire("vent burst", g_burst, 2);
    falls(g_fireRound);
    falls(g_heatRound);
    if (!g_ready) SIEGE_LOG("FIRE_FAIL", "the fire's rows could not be read; no wire, vents or heat");
}

/* ---- geometry ------------------------------------------------------------------------------------------------------ */

static float flat(const float a[3], const float b[3]) { return hypotf(a[0] - b[0], a[1] - b[1]); }
static int finite3(const float p[3]) { return isfinite(p[0]) && isfinite(p[1]) && isfinite(p[2]); }

/* How far p is from a section, seen from above. */
static float off_wire(const SiegeSection* s, const float p[3])
{
    float dx = s->b[0] - s->a[0], dy = s->b[1] - s->a[1], length = dx * dx + dy * dy;
    float t = length > 0 ? ((p[0] - s->a[0]) * dx + (p[1] - s->a[1]) * dy) / length : 0;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    return hypotf(p[0] - (s->a[0] + dx * t), p[1] - (s->a[1] + dy * t));
}

static int in_reach(const SiegeSection* s, const float p[3], float side, float height)
{
    return s->standing && off_wire(s, p) <= side && fabsf(p[2] - (s->a[2] + s->b[2]) / 2) <= height;
}

/* ---- wire ---------------------------------------------------------------------------------------------------------- */

static void share_section(int i) { siege_hf->share_set(siege_mod_handle, SIEGE_KEY_WIRE + (uint64_t)i, &g_wire[i], sizeof g_wire[i]); }

int siege_wire_add(const float from[3], const float to[3])
{
    if (!g_on || !siege_is_host() || !finite3(from) || !finite3(to) || flat(from, to) < 1.0f) return 0;
    int count = (int)ceilf(flat(from, to) / SECTION_LENGTH - 0.01f), added = 0;
    for (int i = 0; i < count && g_sections < SIEGE_SECTIONS; i++, added++) {
        SiegeSection s = {.standing = 1};
        for (int k = 0; k < 3; k++) {
            s.a[k] = from[k] + (to[k] - from[k]) * (float)i / (float)count;
            s.b[k] = from[k] + (to[k] - from[k]) * (float)(i + 1) / (float)count;
        }
        g_wire[g_sections] = s;
        memset(&g_light[g_sections], 0, sizeof g_light[0]);
        share_section(g_sections++);
    }
    if (added < count) SIEGE_LOG("WIRE_FULL", "only %d of a belt's %d sections fit", added, count);
    return added;
}

int siege_wire_standing(void)
{
    int n = 0;
    for (int i = 0; i < g_sections; i++) n += g_wire[i].standing != 0;
    return n;
}

static void cut(const float at[3], uint32_t type)
{
    int gone = 0;
    for (int i = 0; i < g_sections; i++) {
        if (!in_reach(&g_wire[i], at, WIRE_CUT, WIRE_CUT_HEIGHT)) continue;
        g_wire[i].standing = 0;
        share_section(i);
        gone++;
    }
    if (gone) SIEGE_LOG("WIRE_CUT", "explosion %u cleared %d sections; %d stand", type, gone, siege_wire_standing());
}

/* Where the wire's fire came down is where the ground is. */
static void landed(const float at[3])
{
    for (int i = 0; i < g_sections; i++) {
        SiegeSection* s = &g_wire[i];
        if (!s->standing || off_wire(s, at) > 0.5f) continue;
        float off = at[2] - (s->a[2] + s->b[2]) / 2;
        if (!g_light[i].known) SIEGE_LOG("WIRE_LIT", "section %d burns; the ground was %.1f m off the guess", i, (double)off);
        g_light[i].known = 1;
        g_light[i].tries = 0;
        if (fabsf(off) < 0.1f) return;
        s->a[2] += off;
        s->b[2] += off;
        share_section(i);
        return;
    }
}

static void light_wire(void)
{
    int lit = 0;
    for (int i = 0; i < g_sections && lit < 2; i++) {
        const SiegeSection* s = &g_wire[i];
        if (!s->standing || g_clock < g_light[i].due) continue;
        /* Too low a start would be under the ground, so an unknown height is tried from higher and higher. */
        float above = g_light[i].known ? 3.0f + 3.0f * (float)g_light[i].tries : 30.0f * (float)(1 + g_light[i].tries % 4);
        const float from[3] = {(s->a[0] + s->b[0]) / 2, (s->a[1] + s->b[1]) / 2, (s->a[2] + s->b[2]) / 2 + above}, down[3] = {0, 0, -1};
        siege_hf->spawn_projectile(siege_mod_handle, g_fireRound, from, down);
        g_light[i].tries++;
        g_light[i].due = g_clock + (g_light[i].known ? RELIGHT : 3.0f);
        lit++;
    }
}

/* ---- burning ------------------------------------------------------------------------------------------------------- */

/* 0: the game won't set anyone on fire now. It says so in the log every time, so everything waits a second. */
static int burn(const HfFoundEntity* who, float buildup, const char* what, int bit)
{
    if (!siege_hf->apply_status(siege_mod_handle, who->entity, HF_STATUS_FIRE, buildup)) { g_hold = 1.0f; return 0; }
    int player = who->resource == HELLDIVER;
    if (!(g_saidBurn >> (bit + player) & 1)) {
        g_saidBurn |= 1 << (bit + player);
        SIEGE_LOG("BURN", "%s sets %s on fire (type %016llx)", what, player ? "a Helldiver" : "something else", (unsigned long long)who->resource);
    }
    return 1;
}

static uint32_t find(const float centre[3], float radius, uint64_t type, HfFoundEntity* out, uint32_t most)
{
    HfEntityQuery q = {.size = sizeof q, .sides = HF_FIND_HOSTILE | HF_FIND_FRIENDLY, .centre = {centre[0], centre[1], centre[2]},
                       .radius = radius, .resource = type, .flags = HF_FIND_NO_DOWNED};
    return siege_hf->find_entities(siege_mod_handle, &q, out, most);
}

/* A ball around everything there is to search. */
typedef struct Ball { float low[3], high[3]; int any; } Ball;
static void include(Ball* b, const float p[3])
{
    for (int k = 0; k < 3; k++) {
        if (!b->any || p[k] < b->low[k]) b->low[k] = p[k];
        if (!b->any || p[k] > b->high[k]) b->high[k] = p[k];
    }
    b->any = 1;
}

static uint32_t find_in(const Ball* b, float more, HfFoundEntity* out, uint32_t most)
{
    if (!b->any) return 0;
    float centre[3], half = 0;
    for (int k = 0; k < 3; k++) {
        centre[k] = (b->low[k] + b->high[k]) / 2;
        half += (b->high[k] - centre[k]) * (b->high[k] - centre[k]);
    }
    return find(centre, sqrtf(half) + more, 0, out, most);
}

static HfFoundEntity g_found[192];

static void burn_in_wire(void)
{
    Ball ball = {0};
    for (int i = 0; i < g_sections; i++) if (g_wire[i].standing) { include(&ball, g_wire[i].a); include(&ball, g_wire[i].b); }
    uint32_t n = find_in(&ball, WIRE_HEIGHT + 1, g_found, 192);
    for (uint32_t k = 0; k < n; k++)
        for (int i = 0; i < g_sections; i++)
            if (in_reach(&g_wire[i], g_found[k].position, WIRE_HALF_WIDTH, WIRE_HEIGHT)) {
                if (!burn(&g_found[k], SIEGE_WIRE_BURN, "the wire", 0)) return;
                break;
            }
}

/* ---- vents --------------------------------------------------------------------------------------------------------- */

int siege_vent_add(const float at[3])
{
    if (!g_on || !siege_is_host() || g_vents == SIEGE_VENTS || !finite3(at)) return 0;
    memcpy(g_vent[g_vents].at, at, sizeof g_vent[0].at);
    g_vented[g_vents] = 0;
    siege_hf->share_set(siege_mod_handle, SIEGE_KEY_VENT + (uint64_t)g_vents, &g_vent[g_vents], sizeof g_vent[0]);
    g_vents++;
    return 1;
}

static float vent_time(int i) { return fmodf(g_clock + (i & 1 ? VENT_CYCLE / 2 : 0), VENT_CYCLE); }
static int bursting(int i) { float t = vent_time(i); return t >= VENT_BURST && t < VENT_REST; }

/* Three puffs, then two bursts of flame. */
static void show_vents(void)
{
    static const struct { float at; int burst; } kShow[] = {{VENT_WARNING, 0}, {VENT_WARNING + 0.7f, 0}, {VENT_WARNING + 1.4f, 0}, {VENT_BURST, 1}, {VENT_BURST + 0.75f, 1}};
    for (int i = 0; i < g_vents; i++) {
        float t = vent_time(i);
        if (t < VENT_WARNING) { g_vented[i] = 0; continue; }
        int due = g_vented[i];
        if (due >= 5 || t < kShow[due].at) continue;
        while (due + 1 < 5 && t >= kShow[due + 1].at) due++; /* a slow frame drops one rather than show it late */
        siege_hf->spawn_explosion(siege_mod_handle, kShow[due].burst ? g_burst : g_warning, g_vent[i].at);
        g_vented[i] = due + 1;
    }
}

static void burn_over_vents(void)
{
    Ball ball = {0};
    for (int i = 0; i < g_vents; i++) if (bursting(i)) include(&ball, g_vent[i].at);
    uint32_t n = find_in(&ball, VENT_RADIUS + 1, g_found, 192);
    for (uint32_t k = 0; k < n; k++)
        for (int i = 0; i < g_vents; i++)
            if (bursting(i) && flat(g_found[k].position, g_vent[i].at) <= VENT_RADIUS && fabsf(g_found[k].position[2] - g_vent[i].at[2]) <= 3.0f) {
                if (!burn(&g_found[k], SIEGE_VENT_BURN, "a vent", 2)) return;
                break;
            }
}

/* ---- heat ---------------------------------------------------------------------------------------------------------- */

void siege_heat_start(const float core[3])
{
    if (!g_on || g_heat || !siege_is_host() || !finite3(core)) return;
    memcpy(g_core, core, sizeof g_core);
    g_heat = 1;
    g_heatClock = g_heatPass = 0;
    g_heatFires = g_heatSaid = 0;
    SIEGE_LOG("HEAT", "heat spreads from the core: %.0f m within %.0f s, starting in %.0f s", (double)SIEGE_HEAT_RADIUS, (double)SIEGE_HEAT_SECONDS, (double)SIEGE_HEAT_DELAY);
}

float siege_heat_radius(void)
{
    if (!g_heat || g_heatClock <= SIEGE_HEAT_DELAY) return 0;
    float r = SIEGE_HEAT_RADIUS * (g_heatClock - SIEGE_HEAT_DELAY) / (SIEGE_HEAT_SECONDS - SIEGE_HEAT_DELAY);
    return r < SIEGE_HEAT_RADIUS ? r : SIEGE_HEAT_RADIUS;
}

/* Fires by turns at the edge, where players see it come, and anywhere inside. */
static void light_heat(void)
{
    float r = siege_heat_radius(), turn = (float)g_heatFires * 2.3999632f, part = fmodf((float)g_heatFires * 0.6180340f, 1.0f);
    if (r < 1) return;
    float out = r * (g_heatFires & 1 ? sqrtf(part) : 0.98f);
    const float from[3] = {g_core[0] + cosf(turn) * out, g_core[1] + sinf(turn) * out, g_core[2] + HEAT_FALL}, down[3] = {0, 0, -1};
    siege_hf->spawn_projectile(siege_mod_handle, g_heatRound, from, down);
    g_heatFires++;
}

static void burn_in_heat(void)
{
    float r = siege_heat_radius();
    if (r <= 0) return;
    /* Players first: a full list of enemies near the core must not leave them out. */
    for (int all = 0; all < 2; all++) {
        uint32_t n = find(g_core, hypotf(r, HEAT_HEIGHT), all ? 0 : HELLDIVER, g_found, 192);
        for (uint32_t k = 0; k < n; k++) {
            const HfFoundEntity* who = &g_found[k];
            if ((all && who->resource == HELLDIVER) || flat(who->position, g_core) >= r || fabsf(who->position[2] - g_core[2]) > HEAT_HEIGHT) continue;
            if (!burn(who, SIEGE_HEAT_BURN, "the heat", 4)) return;
        }
    }
}

/* ---- explosions ---------------------------------------------------------------------------------------------------- */

#define CUT_MESSAGE 0x54554353u /* "SCUT" */
typedef struct CutMessage { uint32_t tag, type; float at[3]; } CutMessage;

static void on_explosion(HfMod* mod, const HfExplosionEvent* e, void* user)
{
    if (!g_on || !g_ready || e->type == g_heatFire || e->type == g_warning || e->type == g_burst) return;
    if (siege_is_host()) {
        if (e->type == g_fire) landed(e->position);
        else cut(e->position, e->type);
        return;
    }
    if (e->type == g_fire) return;
    /* A joined machine's own grenades may only be known there, so it tells the host. */
    for (uint32_t i = 0; i < SIEGE_SECTIONS; i++) {
        SiegeSection s;
        if (siege_hf->share_get(siege_mod_handle, SIEGE_KEY_WIRE + i, &s, sizeof s) != sizeof s) return;
        if (!in_reach(&s, e->position, WIRE_CUT, WIRE_CUT_HEIGHT)) continue;
        CutMessage m = {CUT_MESSAGE, e->type, {e->position[0], e->position[1], e->position[2]}};
        siege_hf->send(siege_mod_handle, HF_TO_HOST, &m, sizeof m);
        return;
    }
}

static void on_message(HfMod* mod, const HfEventInfo* info, void* user)
{
    const HfMessageEvent* e = (const HfMessageEvent*)info;
    CutMessage m;
    if (e->bytes != sizeof m) return;
    memcpy(&m, e->data, sizeof m);
    if (m.tag == CUT_MESSAGE && g_on && siege_is_host() && finite3(m.at)) cut(m.at, m.type);
}

/* ---- running ------------------------------------------------------------------------------------------------------- */

void siege_hazards_init(void)
{
    if (siege_hf->size < offsetof(HfApi, find_entities) + sizeof siege_hf->find_entities) {
        SIEGE_LOG("FIRE_FAIL", "this HellForge build is too old for the wire, vents and heat");
        return;
    }
    HfDamage none = {sizeof none, 340u, "tg/siege/harmless", 1.0f}, burst = {sizeof burst, 356u, "tg/siege/vent_burst", 1.0f};
    g_harmless = siege_hf->add_damage(siege_mod_handle, &none);
    g_burstDamage = siege_hf->add_damage(siege_mod_handle, &burst);
    if (g_harmless && g_burstDamage) {
        g_fire = explosion("tg/siege/wire_fire", FIRE_BOMB, g_harmless, 0.1f, 0.1f, 0.1f);
        g_heatFire = explosion("tg/siege/heat_fire", FIRE_BOMB, g_harmless, 0.1f, 0.1f, 0.1f);
        g_warning = explosion("tg/siege/vent_warning", HULK_VENT, g_harmless, 0.1f, 0.1f, 0.1f);
        g_burst = explosion("tg/siege/vent_burst", FLAME_BLAST, g_burstDamage, 1.5f, VENT_RADIUS, 3.0f);
        g_fireRound = g_fire ? falling("tg/siege/wire_fire_round", g_fire) : 0;
        g_heatRound = g_heatFire ? falling("tg/siege/heat_fire_round", g_heatFire) : 0;
    }
    if (!g_fireRound || !g_heatRound || !g_warning || !g_burst)
        SIEGE_LOG("FIRE_FAIL", "the fire's rows were not added (%s); no wire, vents or heat", siege_hf->last_log(siege_mod_handle));
    siege_hf->on(siege_mod_handle, HF_EVENT_PROJECTILES_READY, on_rows, NULL);
    hf_on_explosion(siege_mod_handle, on_explosion, NULL, 0);
    siege_hf->subscribe(siege_mod_handle, HF_ON_MESSAGE, on_message, NULL, 0);
}

void siege_hazards_start(void) { g_on = 1; }

void siege_hazards_stop(void)
{
    if (siege_is_host()) {
        for (int i = 0; i < g_sections; i++) siege_hf->share_set(siege_mod_handle, SIEGE_KEY_WIRE + (uint64_t)i, NULL, 0);
        for (int i = 0; i < g_vents; i++) siege_hf->share_set(siege_mod_handle, SIEGE_KEY_VENT + (uint64_t)i, NULL, 0);
    }
    g_on = g_sections = g_vents = g_heat = g_saidBurn = 0;
    g_clock = g_pass = g_hold = g_askPackages = 0;
}

/* Every machine holds what the fire looks like; without it nothing burns, so no one burns in a fire they can't see. */
static int loaded(float dt)
{
    if (g_loaded || (g_askPackages -= dt) > 0) return g_loaded;
    g_askPackages = 1;
    size_t in = 0;
    for (size_t i = 0; i < PACKAGES; i++) in += siege_hf->load_package(siege_mod_handle, kPackages[i]) == HF_PACKAGE_RESIDENT;
    g_loaded = in == PACKAGES;
    if (g_loaded) SIEGE_LOG("FIRE_LOADED", "the fire's effects are loaded");
    return g_loaded;
}

void siege_hazards_tick(float dt)
{
    if (!g_on || !g_ready || !loaded(dt) || !siege_is_host()) return;
    g_clock += dt;
    if (g_heat) {
        g_heatClock += dt;
        int step = (int)(g_heatClock / 15);
        if (step > g_heatSaid) { g_heatSaid = step; SIEGE_LOG("HEAT", "%d s after the meltdown the heat reaches %.0f m", step * 15, (double)siege_heat_radius()); }
    }
    if ((g_hold -= dt) > 0) return;
    show_vents();
    if ((g_pass -= dt) > 0) return;
    g_pass = PASS;
    light_wire();
    burn_in_wire();
    if (g_hold <= 0) burn_over_vents();
    if (g_heat) light_heat();
    if (g_heat && g_hold <= 0 && g_heatClock >= g_heatPass) { g_heatPass = g_heatClock + 1; burn_in_heat(); }
}
