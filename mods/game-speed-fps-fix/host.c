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

__attribute__((constructor)) static void mod_game_speed_fps_fix_attach(void) {
    gate_obs_set(MODGATE_GAME_SPEED_FPS_FIX_TIMER_RESET, on_timer_reset);
    gate_obs_set(MODGATE_GAME_SPEED_FPS_FIX_TIMER_START, on_timer_start);
}
