#include <stdatomic.h>
#include <stddef.h>
#include <string.h>
#include "siege_cfg.h"
#include "siege_messages.h"
#include "siege_state.h"

#define PLANETS 512u
#define SHOWN_FOR 8.0f
#define PAUSE 1.0f

enum { NOTHING, FOUND, DESTROYED };
static const char* const kTitle[] = {"", "AUTOMATON FOUNDRY FOUND", "AUTOMATON FOUNDRY DESTROYED"};
static const char* const kBody[] = {"", "The Automatons run a war foundry on this planet. Pick " SIEGE_NAME " at level 10 to bring it down.",
                                    "The foundry has fallen, and its war machines with it. Super Earth thanks you, Helldivers."};

static const char kScreen[] =
    "<Grid xmlns=\"http://schemas.microsoft.com/winfx/2006/xaml/presentation\" xmlns:x=\"http://schemas.microsoft.com/winfx/2006/xaml\">"
    "<Border x:Name=\"SiegeBanner\" Visibility=\"Collapsed\" HorizontalAlignment=\"Center\" VerticalAlignment=\"Top\" Margin=\"0,150,0,0\""
    " Width=\"760\" Background=\"#E0101214\" BorderThickness=\"0,4,0,0\" Padding=\"32,18,32,22\">"
    "<Border.BorderBrush><SolidColorBrush Color=\"{StaticResource BrandYellow}\"/></Border.BorderBrush>"
    "<StackPanel><TextBlock x:Name=\"SiegeTitle\" Style=\"{StaticResource Headerstyle}\" TextAlignment=\"Center\" Text=\"\"/>"
    "<TextBlock x:Name=\"SiegeBody\" Style=\"{StaticResource Body_Medium}\" TextAlignment=\"Center\" TextWrapping=\"Wrap\" Margin=\"0,8,0,0\" Text=\"\"/>"
    "</StackPanel></Border></Grid>";

#define WAR_MESSAGE 0x47534D53u /* "SMSG" */
typedef struct WarMessage { uint32_t tag, kind; } WarMessage;

static atomic_uchar g_asked[PLANETS]; /* 1 to be told, 2 told */
static atomic_int g_anyAsked;
static int g_found, g_destroyed;      /* waiting to be shown */
static int g_showing, g_screen, g_off;
static float g_left;

static int here(void)
{
    return !g_off && siege_hf->size >= offsetof(HfApi, ui_close) + sizeof siege_hf->ui_close;
}

static void wait_for(uint32_t kind)
{
    /* One of each at most: a squad that skims ten planets doesn't get ten banners in a row. */
    if (kind == FOUND) g_found = 1;
    if (kind == DESTROYED) g_destroyed = 1;
}

static void announce(uint32_t kind)
{
    WarMessage m = {WAR_MESSAGE, kind};
    HfSession session = {0};
    siege_hf->session(siege_mod_handle, &session);
    wait_for(kind);
    if (session.role == HF_SESSION_HOST) siege_hf->send(siege_mod_handle, HF_TO_ALL, &m, sizeof m);
}

void siege_messages_found(uint32_t planet)
{
    unsigned char never = 0;
    if (planet < PLANETS && atomic_compare_exchange_strong(&g_asked[planet], &never, 1)) atomic_store(&g_anyAsked, 1);
}

void siege_messages_destroyed(void) { if (siege_is_host()) announce(DESTROYED); }

static void on_message(HfMod* mod, const HfEventInfo* info, void* user)
{
    const HfMessageEvent* event = (const HfMessageEvent*)info;
    WarMessage m;
    if (event->bytes != sizeof m) return;
    memcpy(&m, event->data, sizeof m);
    if (m.tag == WAR_MESSAGE && !siege_is_host()) wait_for(m.kind);
}

void siege_messages_init(void) { siege_hf->subscribe(siege_mod_handle, HF_ON_MESSAGE, on_message, NULL, 0); }

static void set(const char* element, const char* property, const char* value) { siege_hf->ui_set(siege_mod_handle, g_screen, element, property, value); }

static void show(int kind)
{
    if (!g_screen) g_screen = siege_hf->ui_open(siege_mod_handle, kScreen, HF_UI_OVERLAY); /* one for the session: they are few */
    if (!g_screen) {
        g_off = 1;
        SIEGE_LOG("MESSAGE_FAIL", "no war messages: %s", siege_hf->last_log(siege_mod_handle));
        return;
    }
    set("SiegeTitle", "Text", kTitle[kind]);
    set("SiegeBody", "Text", kBody[kind]);
    set("SiegeBanner", "Visibility", "Visible");
    g_showing = kind;
    g_left = SHOWN_FOR;
    SIEGE_LOG("MESSAGE", "%s", kTitle[kind]);
}

static void hide(void)
{
    if (g_showing) set("SiegeBanner", "Visibility", "Collapsed");
    g_showing = NOTHING;
    g_left = PAUSE;
}

void siege_messages_tick(float dt)
{
    if (atomic_exchange(&g_anyAsked, 0)) {
        int host = siege_is_host();
        for (uint32_t p = 0; p < PLANETS; p++) {
            unsigned char asked = 1;
            /* A joined machine hears it from the host; its own planets stay free for when it hosts. */
            if (atomic_compare_exchange_strong(&g_asked[p], &asked, host ? 2 : 0) && host) announce(FOUND);
        }
    }
    if (!here()) return;
    if (siege_hf->game_state(siege_mod_handle) != HF_STATE_SHIP) {
        if (g_showing) hide();
        g_found = 0; /* the other one waits for the ship */
        return;
    }
    if ((g_left -= dt) > 0) return;
    if (g_showing) { hide(); return; }
    g_left = 0;
    if (g_destroyed) { g_destroyed = 0; show(DESTROYED); }
    else if (g_found) { g_found = 0; show(FOUND); }
}
