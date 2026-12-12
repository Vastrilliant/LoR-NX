// Deterministic Onrush (Library of Ruina): DiceCardSelfAbility_kali.OnEndBattle reuses the page (on a kill or a new
// stagger) against a random alive opponent, picked by RandomUtil.SelectOne. The gate just after that call replaces the
// pick with the enemy closest to death or stagger, so every reuse is deterministic.
#include "dm.h"
#include "hle_mods_gen.h"

#define F_UNIT_HP 0x74
#define F_UNIT_BREAK_DETAIL 0xB0
#define F_BREAK_GAUGE 0x18
#define F_BREAK_LIFE 0x1C
#define F_LIST_ITEMS 0x10
#define F_LIST_SIZE 0x18
#define F_ARRAY_DATA 0x20

static int mod_enabled(void) {
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("DM_MOD_DETERMINISTICONRUSH");
        on = v && v[0] == '1';
        LOG("[mod deterministic-onrush] %s (DM_MOD_DETERMINISTICONRUSH=%s)", on ? "on" : "off", v ? v : "unset");
    }
    return on;
}

// The enemy's HP against its remaining break gauge, the lower of the two (a broken enemy counts 0), so the chosen
// enemy is the one closest to dying or to being staggered.
static float target_score(void *unit) {
    float score = *(const float *)((uintptr_t)unit + F_UNIT_HP);
    void *brk = *(void **)((uintptr_t)unit + F_UNIT_BREAK_DETAIL);
    if (brk) {
        float gauge = *(const int *)((uintptr_t)brk + F_BREAK_LIFE) > 0 ? (float)*(const int *)((uintptr_t)brk + F_BREAK_GAUGE) : 0.0f;
        if (gauge < score) score = gauge;
    }
    return score;
}

// x0 = the random pick, x20 = the alive opponent list (List<BattleUnitModel>, still in x20 after the call): the
// callback writes the lowest-scoring enemy into x0 before the caller copies it.
static void on_kali_target(uint64_t *r, int p) {
    (void)p;
    if (!mod_enabled() || !r[20]) return;
    void *items = *(void **)((uintptr_t)r[20] + F_LIST_ITEMS);
    int n = *(const int *)((uintptr_t)r[20] + F_LIST_SIZE);
    if (!items) return;
    void *best = NULL;
    float best_score = 0.0f;
    for (int i = 0; i < n; i++) {
        void *u = *(void **)((uintptr_t)items + F_ARRAY_DATA + 8 * (size_t)i);
        if (!u) continue;
        float score = target_score(u);
        if (!best || score < best_score) { best = u; best_score = score; }
    }
    if (best) r[0] = (uint64_t)best;
}

__attribute__((constructor)) static void mod_deterministic_onrush_attach(void) {
    gate_obs_set(MODGATE_DETERMINISTIC_ONRUSH_TARGET, on_kali_target);
}
