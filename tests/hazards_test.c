/* Runs the hazards and the war messages against a made-up world. Not part of the mod.
 * cc -std=gnu11 '-D__declspec(x)=' -I<HellForge>/native/mod-sdk -Isrc tests/hazards_test.c src/siege_hazards.c src/siege_messages.c
 * src/siege_trial.c src/siege_props.c src/siege_state.c -lm -o hazards_test */
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "siege_cfg.h"
#include "siege_hazards.h"
#include "siege_messages.h"
#include "siege_props.h"
#include "siege_state.h"
#include "siege_trial.h"

#define CHECK(x) do { if (!(x)) { printf("FAILED line %d: %s\n", __LINE__, #x); exit(1); } } while (0)
#define HELLDIVER 0x4D1C334D294DFA97ull

static char logs[1 << 18];
static uint32_t role = HF_SESSION_SOLO, state = HF_STATE_MISSION;
static int refuse; /* apply_status refuses, as while the host waits for a reinforcement */
static struct { uint64_t key; uint8_t v[64]; uint32_t n; } shared[512];
static uint32_t sharedCount;
static struct Being { float at[3]; uint32_t side; uint64_t type; int burns; } beings[64];
static uint32_t beingCount, applied, asked, statusCalls;
static HfListener exploded, messaged[2];
static int listeners;
static struct { uint32_t type; float at[3]; } blasts[4096];
static uint32_t blastCount;
static uint8_t explosions[8][152], projectiles[8][272], damages[8][76];
static uint32_t explosionCount, projectileCount, damageCount;
static uint32_t impact[8];
static HfEventCallback ready;
static uint8_t sent[64][256]; static uint32_t sentBytes[64], sentCount; static uint64_t sentTo[64];
static char uiText[2][256], uiVisible[32]; static uint32_t uiOpens, uiShows;
static int packagesIn, key, inSiege;
short GetAsyncKeyState(int k) { return k == SIEGE_TRIAL_KEY && key ? (short)0x8000 : 0; }
int siege_active(void) { return inSiege; }
static float land(float x, float y) { return 100 + x * 0.1f; } /* the ground climbs to the east */

static void Log(HfMod* m, const char* f, ...) { va_list a; va_start(a, f); size_t n = strlen(logs); vsnprintf(logs + n, sizeof logs - n - 2, f, a); strcat(logs, "\n"); va_end(a); }
static void Session(HfMod* m, HfSession* s) { s->role = role; }
static uint32_t State(HfMod* m) { return state; }
static int ShareSet(HfMod* m, uint64_t k, const void* v, uint32_t n)
{
    if (role == HF_SESSION_JOINER) return 1;
    CHECK(n <= 64);
    uint32_t i = 0; while (i < sharedCount && shared[i].key != k) i++;
    if (i == sharedCount) { if (!n) return 0; CHECK(sharedCount < 512); sharedCount++; }
    if (!n) { shared[i] = shared[--sharedCount]; return 0; }
    shared[i].key = k; memcpy(shared[i].v, v, n); shared[i].n = n; return 0;
}
static uint32_t ShareGet(HfMod* m, uint64_t k, void* v, uint32_t cap)
{ for (uint32_t i = 0; i < sharedCount; i++) if (shared[i].key == k) { memcpy(v, shared[i].v, shared[i].n < cap ? shared[i].n : cap); return shared[i].n; } return 0; }
static uint32_t Find(HfMod* m, const HfEntityQuery* q, HfFoundEntity* out, uint32_t cap)
{
    uint32_t n = 0;
    CHECK(q->size == sizeof *q && q->radius > 0 && state == HF_STATE_MISSION);
    asked++;
    for (uint32_t i = 0; i < beingCount && n < cap; i++) {
        float x = beings[i].at[0] - q->centre[0], y = beings[i].at[1] - q->centre[1], z = beings[i].at[2] - q->centre[2];
        if (sqrtf(x * x + y * y + z * z) > q->radius || !(beings[i].side & q->sides) || (q->resource && q->resource != beings[i].type)) continue;
        out[n] = (HfFoundEntity){.entity = i + 1, .resource = beings[i].type, .faction = beings[i].side == HF_FIND_FRIENDLY ? 1 : 4,
                                 .flags = beings[i].side == HF_FIND_FRIENDLY ? HF_FOUND_FRIENDLY : HF_FOUND_HOSTILE};
        memcpy(out[n++].position, beings[i].at, 12);
    }
    return n;
}
static int Status(HfMod* m, uint32_t e, uint32_t s, float b)
{ statusCalls++; CHECK(role != HF_SESSION_JOINER && s == HF_STATUS_FIRE && b > 0 && b <= 1000 && e && e <= beingCount); if (refuse) return 0; beings[e - 1].burns++; applied++; return HF_ACT_REQUESTED; }
static void Explode(uint32_t type, const float at[3])
{
    HfExplosionEvent e = {.type = type}; memcpy(e.position, at, 12);
    if (blastCount < 4096) { blasts[blastCount].type = type; memcpy(blasts[blastCount++].at, at, 12); }
    if (exploded) exploded(siege_mod_handle, &e.info, NULL);
}
static int Blast(HfMod* m, uint32_t type, const float at[3]) { CHECK(packagesIn); Explode(type, at); return HF_ACT_REQUESTED; }
static int Round(HfMod* m, uint32_t type, const float at[3], const float d[3])
{
    CHECK(packagesIn && type >= 351 && type < 351 + projectileCount && d[2] == -1);
    float g = land(at[0], at[1]), hit[3] = {at[0], at[1], g};
    if (at[2] > g) Explode(impact[type - 351], hit); /* one that starts under the ground never lands */
    return HF_ACT_REQUESTED;
}
static uint32_t AddDamage(HfMod* m, const HfDamage* d) { return 650 + damageCount++; }
static uint32_t AddExplosion(HfMod* m, const HfExplosion* e) { CHECK(e->damage >= 650 && e->base); return 423 + explosionCount++; }
static uint32_t AddProjectile(HfMod* m, const HfProjectile* p) { impact[projectileCount] = p->impact_explosion; CHECK(p->damage >= 650); return 351 + projectileCount++; }
static uintptr_t ExplosionRow(uint32_t t) { return (uintptr_t)explosions[t - 423]; }
static uintptr_t ProjectileRow(uint32_t t) { return (uintptr_t)projectiles[t - 351]; }
static uintptr_t DamageRow(uint32_t t) { return (uintptr_t)damages[t - 650]; }
static int Package(HfMod* m, uint64_t p) { return packagesIn ? HF_PACKAGE_RESIDENT : HF_PACKAGE_LOADING; }
static int Subscribe(HfMod* m, uint32_t kind, HfListener l, void* u, int32_t p)
{ if (kind == HF_ON_EXPLOSION) exploded = l; if (kind == HF_ON_MESSAGE) { CHECK(listeners < 2); messaged[listeners++] = l; } return 1; }
static int On(HfMod* m, HfEvent e, HfEventCallback c, void* u) { if (e == HF_EVENT_PROJECTILES_READY) ready = c; return 1; }
static int Send(HfMod* m, uint64_t to, const void* d, uint32_t n) { CHECK(sentCount < 64 && n <= 256); memcpy(sent[sentCount], d, n); sentTo[sentCount] = to; sentBytes[sentCount++] = n; return 0; }
static int UiOpen(HfMod* m, const char* x, uint32_t kind) { CHECK(x[0] == '<' && kind == HF_UI_OVERLAY); uiOpens++; return 5; }
static int UiSet(HfMod* m, int s, const char* el, const char* prop, const char* v)
{
    CHECK(s == 5);
    if (!strcmp(prop, "Visibility")) { snprintf(uiVisible, sizeof uiVisible, "%s", v); uiShows += !strcmp(v, "Visible"); }
    if (!strcmp(prop, "Text")) snprintf(uiText[strcmp(el, "SiegeTitle") != 0], 256, "%s", v);
    return 0;
}
static const char* LastLog(HfMod* m) { return "refused"; }

/* a made-up engine: units with a place */
static struct { uint32_t pad[2], handle; int alive; uint64_t name; float at[3], along[3]; } units[256];
static uint32_t unitCount; static int modelsIn, worldUp = 1;
static void* World(void) { return worldUp ? &units : NULL; }
static uint8_t Can(uint64_t type, uint64_t name) { CHECK(type == 0xE0A48D0BE9A7453Full && name); return (uint8_t)modelsIn; }
static void* SpawnUnit(void* w, const uint64_t* name, const uint64_t* n, const float* pose, uint32_t a, uint64_t b, uint8_t c, uint64_t d)
{ CHECK(modelsIn && w && unitCount < 255); uint32_t i = unitCount++; units[i].handle = i + 1; units[i].alive = 1; units[i].name = *name; memcpy(units[i].at, pose + 12, 12); memcpy(units[i].along, pose + 4, 12); return &units[i]; }
static void* FromHandle(uint32_t h) { return h && h <= unitCount && units[h - 1].alive ? &units[h - 1] : NULL; }
static void Pose(uint32_t h, int32_t node, const float* pose) { CHECK(FromHandle(h) && node == 0); memcpy(units[h - 1].at, pose + 9, 12); }
static void Update(void* w, void* u) { CHECK(u); }
static void Destroy(void* w, const uint32_t* h, uint32_t n) { CHECK(n == 1 && FromHandle(*h)); units[*h - 1].alive = 0; }
static uintptr_t Function(HfMod* m, const char* n)
{
    return (uintptr_t)(!strcmp(n, "MainWorld") ? (void*)World : !strcmp(n, "CanGetResource") ? (void*)Can : !strcmp(n, "WorldSpawnUnit") ? (void*)SpawnUnit : !strcmp(n, "UnitFromHandle") ? (void*)FromHandle
         : !strcmp(n, "UnitSetLocalPose") ? (void*)Pose : !strcmp(n, "UpdateUnit") ? (void*)Update : !strcmp(n, "WorldQueueUnitsDestroy") ? (void*)Destroy : NULL);
}
static uint64_t Hash(const char* s) { return s[strlen(s) - 1]; }
static int alive(uint64_t name) { int n = 0; for (uint32_t i = 0; i < unitCount; i++) n += units[i].alive && units[i].name == name; return n; }

static uint32_t being(float x, float y, uint32_t side, uint64_t type)
{ beings[beingCount] = (struct Being){{x, y, land(x, y)}, side, type, 0}; return beingCount++; }
static void run(float seconds) { for (int i = 0; i < (int)(seconds * 50 + 0.5f); i++) siege_hazards_tick(0.02f); }
static void clean(void) { siege_hazards_stop(); siege_hazards_start(); beingCount = blastCount = applied = asked = statusCalls = sentCount = 0; }
static void deliver(uint32_t n) { static HfMessageEvent e; e.from = 7; e.bytes = sentBytes[n]; memcpy(e.data, sent[n], sentBytes[n]); for (int i = 0; i < listeners; i++) messaged[i](siege_mod_handle, &e.info, NULL); }

static void wire_burns_whoever_stands_in_it(void)
{
    clean();
    CHECK(siege_wire_add((float[]){0, 0, 100}, (float[]){32, 0, 100}) == 8 && siege_wire_standing() == 8);
    uint32_t in = being(10, 0.5f, HF_FIND_FRIENDLY, HELLDIVER), bot = being(20, -0.5f, HF_FIND_HOSTILE, 9);
    uint32_t near = being(10, 3, HF_FIND_FRIENDLY, HELLDIVER), past = being(36, 0, HF_FIND_HOSTILE, 9), thing = being(12, 0, HF_FIND_NEUTRAL, 8);
    run(2);
    CHECK(beings[in].burns >= 4 && beings[bot].burns >= 4);
    CHECK(!beings[near].burns && !beings[past].burns && !beings[thing].burns);
    CHECK(asked <= 2 * 5); /* the search costs time: a few a second */
}
static void one_run_across_is_enough_to_burn(void)
{
    clean();
    siege_wire_add((float[]){0, 0, 100}, (float[]){32, 0, 100});
    for (int start = 0; start < 13; start++) { /* whenever the sprint starts */
        uint32_t who = being(10, -5, HF_FIND_FRIENDLY, HELLDIVER);
        run(start * 0.02f);
        while (beings[who].at[1] < 5) { beings[who].at[1] += 6 * 0.02f; run(0.02f); }
        CHECK(beings[who].burns >= 1);
        beings[who].at[1] = 50;
    }
}
static void fire_shows_along_the_wire_on_the_real_ground(void)
{
    clean();
    siege_wire_add((float[]){0, 0, 90}, (float[]){32, 0, 90}); /* the guess is 10 m too low */
    run(14);
    int seen[8] = {0};
    for (uint32_t i = 0; i < blastCount; i++) { CHECK(fabsf(blasts[i].at[2] - land(blasts[i].at[0], 0)) < 0.01f && fabsf(blasts[i].at[1]) < 1.5f); seen[(int)(blasts[i].at[0] / 4)]++; }
    for (int i = 0; i < 8; i++) CHECK(seen[i] >= 1);
    uint32_t in = being(30, 0, HF_FIND_FRIENDLY, HELLDIVER);
    run(1);
    CHECK(beings[in].burns >= 2);
    CHECK(blastCount < 15 * 8);
}
static void an_explosion_opens_one_path_and_our_own_fire_does_not(void)
{
    clean();
    siege_wire_add((float[]){0, 0, 100}, (float[]){32, 0, 100});
    run(20);
    CHECK(siege_wire_standing() == 8);
    Explode(HF_EXPLOSION_G10_INCENDIARY_DETONATION, (float[]){10, 40, 101}); /* far away */
    CHECK(siege_wire_standing() == 8);
    Explode(HF_EXPLOSION_G10_INCENDIARY_DETONATION, (float[]){10, 1, 101});
    CHECK(siege_wire_standing() < 8 && siege_wire_standing() >= 5);
    uint32_t in = being(10, 0, HF_FIND_FRIENDLY, HELLDIVER), still = being(30, 0, HF_FIND_FRIENDLY, HELLDIVER);
    blastCount = 0;
    run(20);
    CHECK(!beings[in].burns && beings[still].burns);
    for (uint32_t i = 0; i < blastCount; i++) CHECK(fabsf(blasts[i].at[0] - 10) > 1.5f); /* nothing lights the gap again */
    CHECK(strstr(logs, "SIEGE_WIRE_CUT"));
}
static void a_joined_player_can_open_the_wire(void)
{
    clean();
    siege_wire_add((float[]){0, 0, 100}, (float[]){32, 0, 100});
    run(1);
    role = HF_SESSION_JOINER;
    Explode(224, (float[]){10, 90, 101});
    CHECK(sentCount == 0); /* nothing to tell */
    Explode(224, (float[]){10, 1, 101});
    CHECK(sentCount == 1 && sentTo[0] == HF_TO_HOST);
    uint32_t before = applied; run(2); CHECK(applied == before); /* the host alone burns */
    role = HF_SESSION_HOST;
    deliver(0);
    CHECK(siege_wire_standing() < 8);
    sentBytes[0] = 5; int now = siege_wire_standing(); deliver(0); CHECK(siege_wire_standing() == now); /* a broken message */
    role = HF_SESSION_SOLO;
}
static void vents_warn_then_burn_then_rest(void)
{
    clean();
    CHECK(siege_vent_add((float[]){0, 0, 100}) == 1 && siege_vent_add((float[]){10, 0, 101}) == 1);
    uint32_t a = being(1, 1, HF_FIND_FRIENDLY, HELLDIVER), b = being(11, 0, HF_FIND_HOSTILE, 9), off = being(5, 0, HF_FIND_FRIENDLY, HELLDIVER);
    int both = 0, rests = 0, bursts = 0; float warned = -1, burning = 0;
    for (int i = 0; i < 40 * 50; i++) {
        int was = beings[a].burns, wasB = beings[b].burns; uint32_t from = blastCount;
        run(0.02f);
        for (uint32_t k = from; k < blastCount; k++) if (fabsf(blasts[k].at[0]) < 1 && warned < 0) warned = i * 0.02f;
        both += beings[a].burns > was && beings[b].burns > wasB;
        if (beings[a].burns > was) { if (!burning) { bursts++; CHECK(warned >= 0 && i * 0.02f - warned >= 1.4f); } burning = 1; rests = 0; }
        else if (burning && ++rests > 50) { burning = 0; warned = -1; }
    }
    CHECK(bursts >= 3 && beings[b].burns >= 3 && !both && !beings[off].burns); /* neighbours take turns, so there is a way through */
}
static void heat_never_catches_who_leaves_and_burns_who_stays(void)
{
    clean();
    uint32_t stay = being(1, 0, HF_FIND_FRIENDLY, HELLDIVER), bot = being(0, 40, HF_FIND_HOSTILE, 9), far = being(0, 160, HF_FIND_HOSTILE, 9);
    uint32_t leave = being(0, 0, HF_FIND_FRIENDLY, HELLDIVER), late = being(0, 0, HF_FIND_FRIENDLY, HELLDIVER);
    siege_heat_start((float[]){0, 0, 100});
    float last = 0;
    for (int i = 0; i < 95 * 50; i++) {
        float t = i * 0.02f;
        if (t > 3) beings[leave].at[0] -= 2.5f * 0.02f; /* a walk, not a sprint */
        if (t > 45) beings[late].at[0] -= 2.5f * 0.02f;
        run(0.02f);
        CHECK(siege_heat_radius() >= last && siege_heat_radius() <= SIEGE_HEAT_RADIUS);
        CHECK(siege_heat_radius() - last <= 2.0f * 0.02f + 0.01f);
        last = siege_heat_radius();
    }
    CHECK(fabsf(last - SIEGE_HEAT_RADIUS) < 0.1f);
    CHECK(!beings[leave].burns && beings[late].burns && beings[stay].burns > 30 && beings[bot].burns > 30 && !beings[far].burns);
    CHECK(blastCount > 100 && blastCount < 95 * 6);
    for (uint32_t i = 0; i < blastCount; i++) CHECK(hypotf(blasts[i].at[0], blasts[i].at[1]) <= SIEGE_HEAT_RADIUS + 0.1f);
}
static void nothing_floods_while_the_host_is_down(void)
{
    clean(); refuse = 1;
    siege_wire_add((float[]){0, 0, 100}, (float[]){32, 0, 100});
    for (int i = 0; i < 20; i++) being(10 + i * 0.5f, 0, HF_FIND_HOSTILE, 9);
    run(10); CHECK(statusCalls <= 12); /* each refusal is a line in the log */
    refuse = 0; run(3); CHECK(applied > 20);
}
static void it_waits_for_its_packages(void)
{
    clean(); packagesIn = 0; siege_wire_add((float[]){0, 0, 100}, (float[]){8, 0, 100}); siege_vent_add((float[]){0, 9, 100}); siege_heat_start((float[]){0, 0, 100});
    run(20); CHECK(blastCount == 0); packagesIn = 1; run(20); CHECK(blastCount > 0);
}
static void limits_and_the_end(void)
{
    clean();
    CHECK(siege_wire_add((float[]){0, 0, 100}, (float[]){1000, 0, 100}) <= 48);
    int full = siege_wire_standing(); CHECK(siege_wire_add((float[]){0, 9, 100}, (float[]){1000, 9, 100}) + full <= 48);
    CHECK(siege_wire_add((float[]){0, 0, 100}, (float[]){0, 0, 100}) == 0 && siege_wire_add((float[]){0, 0, NAN}, (float[]){9, 0, 100}) == 0);
    int vents = 0; for (int i = 0; i < 20; i++) vents += siege_vent_add((float[]){i, 0, 100});
    CHECK(vents == 6 && sharedCount > 0);
    siege_heat_start((float[]){0, 0, 100}); run(20);
    siege_hazards_stop(); siege_hazards_start(); being(1, 0, HF_FIND_HOSTILE, 9); blastCount = applied = 0; run(20);
    CHECK(sharedCount == 0 && !applied && !blastCount && siege_heat_radius() == 0 && siege_wire_standing() == 0);
}

static void draw(float seconds) { for (int i = 0; i < (int)(seconds * 50 + 0.5f); i++) siege_props_tick(0.02f); }
static void models_follow_the_shared_table_on_every_machine(void)
{
    clean();
    siege_wire_add((float[]){0, 0, 90}, (float[]){0, 32, 90}); siege_vent_add((float[]){20, 0, 102});
    draw(2); CHECK(unitCount == 0); /* the models are not loaded yet */
    modelsIn = 1; draw(2); CHECK(alive('e') == 8 && alive('t') == 1);
    CHECK(fabsf(units[0].along[1] - 1) < 0.001f && fabsf(units[0].at[1] - 2) < 0.001f);
    run(14); draw(2); CHECK(unitCount == 9 && fabsf(units[0].at[2] - 100) < 0.01f); /* moved down to the ground, not made again */
    role = HF_SESSION_JOINER; draw(2); CHECK(unitCount == 9); role = HF_SESSION_SOLO;
    Explode(224, (float[]){0, 18, 100}); draw(1);
    CHECK(alive('e') == siege_wire_standing() && alive('e') < 8 && alive('t') == 1);
    siege_props_stop(); CHECK(alive('e') == 0 && alive('t') == 0);
    siege_hazards_stop(); draw(2); CHECK(alive('e') + alive('t') == 0);
    siege_hazards_start(); siege_vent_add((float[]){20, 0, 102}); draw(1); CHECK(alive('t') == 1);
    worldUp = 0; siege_props_stop(); draw(1); worldUp = 1; /* the world went first */
}

static void press(void) { key = 1; siege_trial_tick(); siege_trial_tick(); key = 0; siege_trial_tick(); }
static void the_test_key_sets_everything_up_around_the_player(void)
{
    clean(); siege_trial_start();
    uint32_t me = being(500, -300, HF_FIND_FRIENDLY, HELLDIVER);
    press(); CHECK(siege_wire_standing() == 0); /* not outside the siege */
    inSiege = 1; press();
    CHECK(siege_wire_standing() >= 10 && sharedCount == (uint32_t)siege_wire_standing() + 4 && siege_heat_radius() == 0);
    run(30); CHECK(!beings[me].burns && blastCount > 20); /* never on top of the player */
    int stand = siege_wire_standing();
    press(); run(20); CHECK(siege_wire_standing() == stand && siege_heat_radius() > 10 && beings[me].burns);
    press(); inSiege = 0;
}

static void tell(float seconds) { for (int i = 0; i < (int)(seconds * 50 + 0.5f); i++) siege_messages_tick(0.02f); }
static void messages(void)
{
    sentCount = 0; state = HF_STATE_SHIP; role = HF_SESSION_HOST;
    tell(1); CHECK(uiOpens == 0);
    siege_messages_found(40); siege_messages_found(40); tell(0.1f); siege_messages_found(41); tell(0.1f); siege_messages_found(43); siege_messages_found(44); tell(0.1f);
    CHECK(uiOpens == 1 && uiShows == 1 && !strcmp(uiVisible, "Visible") && strstr(uiText[0], "FOUNDRY"));
    CHECK(sentCount == 4 && sentTo[0] == HF_TO_ALL);
    tell(60); CHECK(uiShows == 2 && !strcmp(uiVisible, "Collapsed"));
    siege_messages_found(40); tell(30); CHECK(uiShows == 2 && uiOpens == 1); /* once per planet */
    /* won: nothing in the mission, then once on the ship */
    state = HF_STATE_MISSION; siege_messages_destroyed(); tell(30); CHECK(uiShows == 2);
    state = HF_STATE_SHIP; tell(5); CHECK(uiShows == 3 && strstr(uiText[0], "DESTROYED"));
    tell(30); CHECK(!strcmp(uiVisible, "Collapsed"));
    /* leaving the ship takes a banner down */
    siege_messages_found(42); tell(3); CHECK(!strcmp(uiVisible, "Visible"));
    state = HF_STATE_PREPARE_MISSION; tell(0.1f); CHECK(!strcmp(uiVisible, "Collapsed")); state = HF_STATE_SHIP; tell(20);
    /* a joined machine shows the host's and none of its own */
    role = HF_SESSION_JOINER; uint32_t shows = uiShows, was = sentCount;
    siege_messages_found(99); tell(5); CHECK(uiShows == shows && sentCount == was);
    deliver(0); tell(5); CHECK(uiShows == shows + 1);
    sentBytes[1] = 3; deliver(1); tell(20); CHECK(uiShows == shows + 1);
    role = HF_SESSION_SOLO;
}

int main(void)
{
    static HfApi api;
    api.size = sizeof api; api.version = 23; api.log = Log; api.session = Session; api.game_state = State; api.share_set = ShareSet; api.share_get = ShareGet;
    api.find_entities = Find; api.apply_status = Status; api.spawn_explosion = Blast; api.spawn_projectile = Round; api.add_damage = AddDamage;
    api.add_explosion = AddExplosion; api.add_projectile = AddProjectile; api.explosion_row = ExplosionRow; api.projectile_row = ProjectileRow;
    api.damage_row = DamageRow; api.load_package = Package; api.subscribe = Subscribe; api.on = On; api.send = Send; api.ui_open = UiOpen; api.ui_set = UiSet;
    api.last_log = LastLog; api.function = Function; api.resource_hash = Hash;
    siege_hf = &api; HfMod* mod = (HfMod*)&(const HfApi*){&api}; siege_mod_handle = mod;
    memset(damages, 0x11, sizeof damages); memset(explosions, 0x11, sizeof explosions); memset(projectiles, 0x11, sizeof projectiles);
    siege_hazards_init(); siege_messages_init();
    CHECK(exploded && listeners == 2 && ready);
    ready(mod, HF_EVENT_PROJECTILES_READY, NULL);
    int harmless = 0;
    for (uint32_t i = 0; i < damageCount; i++) harmless += ((HfDamageInfo*)damages[i])->standard_damage == 0 && ((HfDamageInfo*)damages[i])->push_force == 0;
    CHECK(harmless >= 1);
    it_waits_for_its_packages();
    wire_burns_whoever_stands_in_it();
    one_run_across_is_enough_to_burn();
    fire_shows_along_the_wire_on_the_real_ground();
    an_explosion_opens_one_path_and_our_own_fire_does_not();
    a_joined_player_can_open_the_wire();
    vents_warn_then_burn_then_rest();
    heat_never_catches_who_leaves_and_burns_who_stays();
    nothing_floods_while_the_host_is_down();
    limits_and_the_end();
    the_test_key_sets_everything_up_around_the_player();
    models_follow_the_shared_table_on_every_machine();
    messages();
    puts("ALL PASSED");
    return 0;
}
