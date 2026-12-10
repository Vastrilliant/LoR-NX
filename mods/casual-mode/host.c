// Casual Mod Cards by TrojanSP3 (Steam Workshop 2886354360)
#include "dm.h"
#include "hle_mods_gen.h"

void dm_mod_gate_run(uint64_t *regs, int param, void (*fn)(uint64_t *, int));

#define K_MODCONTENTMANAGER_INIT_MOD_INFOS 0x1B0D090u
#define K_MODCONTENTMANAGER_SET_ACTIVE_CONTENTS 0x1B0E000u
#define K_SINGLETON_GET_INSTANCE 0x2D5CA30u
#define K_METADATA_INIT 0x3916C0u
#define K_MODCONTENTMANAGER_INSTANCE_SLOT 0x51D95F0u

#define F_MANAGER_ALL_MODS 0x18
#define F_LIST_SIZE 0x18

static void *s_manager;
static int s_activated;

static uint8_t *main_base(void) {
    for (int i = 0; i < g_nmod; i++)
        if (!strcmp(g_mod[i].name, "main") && !g_mod[i].nro) return g_mod[i].base;
    return NULL;
}

static int mod_enabled(void) {
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("DM_MOD_CASUALMODE");
        on = v && v[0] == '1';
        LOG("[mod casual-mode] %s (DM_MOD_CASUALMODE=%s)", on ? "on" : "off", v ? v : "unset");
    }
    return on;
}

static void *resolve_manager(uint8_t *base) {
    void **slot = *(void ***)(base + K_MODCONTENTMANAGER_INSTANCE_SLOT);
    if (!slot) return NULL;
    if (!*slot) ((void (*)(void *))(base + K_METADATA_INIT))(slot);
    void *method_info = *slot;
    if (!method_info) return NULL;
    return ((void *(*)(void *))(base + K_SINGLETON_GET_INSTANCE))(method_info);
}

static void activate_run(uint64_t *r, int param) {
    (void)r;
    (void)param;
    uint8_t *base = main_base();
    if (!base) {
        LOG("[RED] [mod casual-mode] main module not found");
        return;
    }
    if (!s_manager) {
        s_manager = resolve_manager(base);
        if (!s_manager) {
            LOG("[RED] [mod casual-mode] could not resolve ModContentManager");
            return;
        }
        LOG("[mod casual-mode] the game skipped InitModInfos, calling it on ModContentManager %p", s_manager);
        ((void (*)(void *, const void *))(base + K_MODCONTENTMANAGER_INIT_MOD_INFOS))(s_manager, NULL);
    }
    void *mods = *(void **)((uint8_t *)s_manager + F_MANAGER_ALL_MODS);
    int count = mods ? *(const int *)((uint8_t *)mods + F_LIST_SIZE) : 0;
    if (count <= 0) {
        LOG("[RED] [mod casual-mode] the game found no mods under Data/Mods");
        return;
    }
    ((void (*)(void *, void *, const void *))(base + K_MODCONTENTMANAGER_SET_ACTIVE_CONTENTS))(s_manager, mods, NULL);
    s_activated = 1;
    LOG("[mod casual-mode] activated %d mod(s)", count);
}

static void on_mod_infos_pre(uint64_t *r, int p) {
    (void)p;
    if (mod_enabled()) s_manager = (void *)r[0];
}

static void on_entry_loaded_pre(uint64_t *r, int p) {
    if (!mod_enabled() || s_activated) return;
    dm_mod_gate_run(r, p, activate_run);
}

__attribute__((constructor)) static void mod_casual_mode_attach(void) {
    gate_obs_set(MODGATE_CASUAL_MODE_MOD_INFOS_PRE, on_mod_infos_pre);
    gate_obs_set(MODGATE_CASUAL_MODE_ENTRY_LOADED_PRE, on_entry_loaded_pre);
}
