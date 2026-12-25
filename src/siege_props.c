#include <math.h>
#include <string.h>
#include "siege_cfg.h"
#include "siege_hazards.h"
#include "siege_props.h"
#include "siege_state.h"

#define UNIT_TYPE 0xE0A48D0BE9A7453Full
#define MODEL_PACKAGE 0xDBD9381F9EA9788Full /* the models are built into this one's archives (hellforge-data.json) */

typedef struct Prop { uint32_t unit; float at[3]; } Prop;
static Prop g_wire[SIEGE_SECTIONS], g_vent[SIEGE_VENTS];
static float g_next;
static int g_said;

typedef struct Engine
{
    void* world;
    HfFn_CanGetResource can;
    HfFn_WorldSpawnUnit spawn;
    HfFn_UnitFromHandle unit;
    HfFn_UnitSetLocalPose pose;
    HfFn_UpdateUnit update;
    HfFn_WorldQueueUnitsDestroy destroy;
} Engine;

static int engine(Engine* e)
{
    HfMod* mod = siege_mod_handle;
    HfFn_MainWorld world = hf_fn_MainWorld(mod);
    e->world = world ? world() : NULL;
    e->can = hf_fn_CanGetResource(mod);
    e->spawn = hf_fn_WorldSpawnUnit(mod);
    e->unit = hf_fn_UnitFromHandle(mod);
    e->pose = hf_fn_UnitSetLocalPose(mod);
    e->update = hf_fn_UpdateUnit(mod);
    e->destroy = hf_fn_WorldQueueUnitsDestroy(mod);
    return e->world && e->can && e->spawn && e->unit && e->pose && e->update && e->destroy;
}

static void take(const Engine* e, Prop* p)
{
    if (p->unit && e->unit(p->unit)) e->destroy(e->world, &p->unit, 1);
    p->unit = 0;
}

/* Stands a model at a place, its +Y along a direction: made once, then only moved. */
static void stand(const Engine* e, Prop* p, uint64_t name, const float at[3], const float along[3])
{
    float length = sqrtf(along[0] * along[0] + along[1] * along[1] + along[2] * along[2]), flat = hypotf(along[0], along[1]);
    if (p->unit && !e->unit(p->unit)) p->unit = 0; /* the engine took it */
    if (p->unit && !memcmp(p->at, at, sizeof p->at)) return;
    if (flat < 0.01f) return;
    const float f[3] = {along[0] / length, along[1] / length, along[2] / length}, r[3] = {along[1] / flat, -along[0] / flat, 0};
    const float u[3] = {r[1] * f[2], -r[0] * f[2], r[0] * f[1] - r[1] * f[0]};
    if (p->unit) { /* a local pose: rotation, position, size */
        const float pose[16] = {r[0], r[1], r[2], f[0], f[1], f[2], u[0], u[1], u[2], at[0], at[1], at[2], 1, 1, 1, 0};
        e->pose(p->unit, 0, pose);
        e->update(e->world, e->unit(p->unit));
    } else { /* a 4 x 4 matrix */
        const float pose[16] = {r[0], r[1], r[2], 0, f[0], f[1], f[2], 0, u[0], u[1], u[2], 0, at[0], at[1], at[2], 1};
        const uint64_t none = 0;
        uint8_t* unit = e->spawn(e->world, &name, &none, pose, 0, 0, 1, 0);
        if (!unit) return;
        memcpy(&p->unit, unit + 8, 4);
        if (!g_said) SIEGE_LOG("MODEL", "the first model stands: unit %u at %.1f %.1f %.1f", p->unit, (double)at[0], (double)at[1], (double)at[2]);
        g_said = 1;
    }
    memcpy(p->at, at, sizeof p->at);
}

void siege_props_tick(float dt)
{
    static int package;
    if ((g_next -= dt) > 0) return;
    g_next = 0.5f;
    if (package != HF_PACKAGE_RESIDENT && (package = siege_hf->load_package(siege_mod_handle, MODEL_PACKAGE)) != HF_PACKAGE_RESIDENT) return;
    Engine e;
    if (!engine(&e)) return;
    const uint64_t wire = siege_hf->resource_hash("tg/siege/hazard/wire"), vent = siege_hf->resource_hash("tg/siege/hazard/vent");
    if (!(e.can(UNIT_TYPE, wire) & 0xFF) || !(e.can(UNIT_TYPE, vent) & 0xFF)) return;
    for (uint32_t i = 0; i < SIEGE_SECTIONS; i++) {
        SiegeSection s;
        if (siege_hf->share_get(siege_mod_handle, SIEGE_KEY_WIRE + i, &s, sizeof s) != sizeof s || !s.standing) { take(&e, &g_wire[i]); continue; }
        const float at[3] = {(s.a[0] + s.b[0]) / 2, (s.a[1] + s.b[1]) / 2, (s.a[2] + s.b[2]) / 2};
        const float along[3] = {s.b[0] - s.a[0], s.b[1] - s.a[1], s.b[2] - s.a[2]};
        stand(&e, &g_wire[i], wire, at, along);
    }
    for (uint32_t i = 0; i < SIEGE_VENTS; i++) {
        static const float north[3] = {0, 1, 0};
        SiegeVent v;
        if (siege_hf->share_get(siege_mod_handle, SIEGE_KEY_VENT + i, &v, sizeof v) != sizeof v) take(&e, &g_vent[i]);
        else stand(&e, &g_vent[i], vent, v.at, north);
    }
}

void siege_props_stop(void)
{
    Engine e;
    if (engine(&e)) {
        for (uint32_t i = 0; i < SIEGE_SECTIONS; i++) take(&e, &g_wire[i]);
        for (uint32_t i = 0; i < SIEGE_VENTS; i++) take(&e, &g_vent[i]);
    }
    memset(g_wire, 0, sizeof g_wire); /* or the world went, and they with it */
    memset(g_vent, 0, sizeof g_vent);
    g_next = 0;
    g_said = 0;
}
