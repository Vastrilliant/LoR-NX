// GameSpeedFPSFix (Library of Ruina): the clash state clock. RencounterStateTimer.Reset discards the time past the
// wait and Start begins the next state from zero, so every clash state lasts its wait plus up to a frame of overshoot.
// Keep the overshoot (bounded, as the PC mod's StateClock does) and hand it to the next Start through Tick.
#include "dm.h"
#include "hle_mods_gen.h"

#define K_TIMER_TICK 0x2A76530u

#define F_TIMER_IS_START 0x18
#define F_TIMER_WAITING_TIME 0x1C
#define F_TIMER_ELAPSED_TIME 0x20
#define MAX_CARRY 0.5f

#define FN(rva, ret, ...) ((ret (*)(__VA_ARGS__))(s_main + (rva)))

// Per-effect update timers (TimerCarry in the PC mod): `t += dt; if (t >= T) { t = 0; ... }` loses the overshoot
// past T. A gate before the zero store reads t, the next gate writes t - T back. reg = the register holding the
// object at both sites, field = the timer field, threshold_field = where T lives when it is not a constant.
typedef struct { int reg; uintptr_t field; uintptr_t threshold_field; float threshold; } timer_site_t;

static const timer_site_t k_timer_sites[] = {
    { 19, 0x58, 0, 1.5f },       // FarAreaEffect_EGO_BigBird_Darkness.Update (Lamp): _elapsedParticle
    { 19, 0x5c, 0x58, 0.0f },    // FarAreaEffect_EGO_Freischutz_5thBullet.Update: _elapsed vs +0x58
    { 19, 0x78, 0, 1.0f },       // FarAreaEffect_CryingChild_EyeLaser.Update: _elapsed
    { 19, 0x124, 0x120, 0.0f },  // KeterFinalMapManager.Update: _elapsedChangeColor vs +0x120
    { 19, 0xd8, 0, 1.0f },       // PorccubusMapManager.Update: _elapsedChangeDlgState
    { 19, 0x100, 0, 1.0f },      // ShyLookTodayFinalMapManager.Update: _elapsedUpdateFace
    { 19, 0xd8, 0, 0.5f },       // ShyLookTodayMapManager.Update: _elapsedUpdateFace
    { 19, 0x68, 0x60, 0.0f },    // FarAreaEffect_Mirae.Update: _elapsed vs +0x60
    { 19, 0x64, 0x58, 0.0f },    // FarAreaEffect_Pluto.Update, first phase: _elapsed vs +0x58
    { 19, 0x64, 0x5c, 0.0f },    // FarAreaEffect_Pluto.Update, second phase: _elapsed vs +0x5c
    { 19, 0x50, 0x48, 0.0f },    // FarAreaEffect_Pluto_2.Update: _elapsed vs +0x48
};

static float s_timer_carry;
static int s_timer_site = -1;

static uint8_t *s_main;
static int s_pending;
static float s_carry;

static uint8_t *main_base(void) {
    if (!s_main)
        for (int i = 0; i < g_nmod; i++)
            if (!strcmp(g_mod[i].name, "main") && !g_mod[i].nro) { s_main = g_mod[i].base; break; }
    return s_main;
}

static int mod_enabled(void) {
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("DM_MOD_GAMESPEEDFPSFIX");
        on = v && v[0] == '1';
        LOG("[mod game-speed-fps-fix] %s (DM_MOD_GAMESPEEDFPSFIX=%s)", on ? "on" : "off", v ? v : "unset");
    }
    return on;
}

static void on_timer_reset(uint64_t *r, int p) {
    (void)p;
    if (!mod_enabled() || !main_base()) return;
    void *timer = (void *)r[0];
    if (!timer || !*(const uint8_t *)((uintptr_t)timer + F_TIMER_IS_START)) { s_pending = 0; return; }
    float over = *(const float *)((uintptr_t)timer + F_TIMER_ELAPSED_TIME) - *(const float *)((uintptr_t)timer + F_TIMER_WAITING_TIME);
    if (over < 0.0f) { s_pending = 0; return; }
    s_carry = over > MAX_CARRY ? MAX_CARRY : over;
    s_pending = 1;
}

static void on_timer_start(uint64_t *r, int p) {
    (void)p;
    if (!mod_enabled() || !s_pending) return;
    float carry = s_carry;
    s_pending = 0;
    s_carry = 0.0f;
    if (carry > 0.0f) FN(K_TIMER_TICK, void, void *, float, const void *)((void *)r[0], carry, NULL);
}

static int timer_site(int p, const timer_site_t **out) {
    if ((unsigned)p >= sizeof k_timer_sites / sizeof k_timer_sites[0]) return 0;
    *out = &k_timer_sites[p];
    return 1;
}

static void on_timer_before(uint64_t *r, int p) {
    const timer_site_t *s;
    if (!mod_enabled() || !timer_site(p, &s) || !r[s->reg]) return;
    float threshold = s->threshold_field ? *(const float *)((uintptr_t)r[s->reg] + s->threshold_field) : s->threshold;
    float over = *(const float *)((uintptr_t)r[s->reg] + s->field) - threshold;
    if (over < 0.0f) over = 0.0f;
    if (over > threshold) over = threshold;
    s_timer_carry = over;
    s_timer_site = p;
}

static void on_timer_after(uint64_t *r, int p) {
    const timer_site_t *s;
    if (!mod_enabled() || s_timer_site != p || !timer_site(p, &s)) return;
    s_timer_site = -1;
    if (r[s->reg]) *(float *)((uintptr_t)r[s->reg] + s->field) = s_timer_carry;
}

__attribute__((constructor)) static void mod_game_speed_fps_fix_attach(void) {
    gate_obs_set(MODGATE_GAME_SPEED_FPS_FIX_TIMER_RESET, on_timer_reset);
    gate_obs_set(MODGATE_GAME_SPEED_FPS_FIX_TIMER_START, on_timer_start);
    gate_obs_set(MODGATE_GAME_SPEED_FPS_FIX_TIMER_BEFORE, on_timer_before);
    gate_obs_set(MODGATE_GAME_SPEED_FPS_FIX_TIMER_AFTER, on_timer_after);
}
