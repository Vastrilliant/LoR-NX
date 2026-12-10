// Original mod by xPCIXx: https://www.nexusmods.com/libraryofruina/mods/13
#include "dm.h"
#include "hle_mods_gen.h"

void dm_mod_gate_run(uint64_t *regs, int param, void (*fn)(uint64_t *, int));

#define RVA_METADATA_INIT 0x3916C0u
#define RVA_SINGLETON_GET_INSTANCE 0x2D5CA30u
#define RVA_GIFT_XML_LIST_METHOD_REF 0x51D9278u
#define RVA_GIFT_INVENTORY_ADD_GIFT 0x20A80B0u

#define F_UNIT_GIFT_INVENTORY 0x58
#define F_GIFT_XML_LIST_LIST 0x10
#define F_XML_DATA_ID 0x10
#define F_LIST_ITEMS 0x10
#define F_LIST_SIZE 0x18
#define F_ARRAY_LENGTH 0x18
#define F_ARRAY_DATA 0x20

static uint8_t *s_main;
static int g_hits;

static uint8_t *main_base(void) {
    if (!s_main)
        for (int i = 0; i < g_nmod; i++)
            if (!strcmp(g_mod[i].name, "main") && !g_mod[i].nro) { s_main = g_mod[i].base; break; }
    return s_main;
}

#define FN(rva, ret, ...) ((ret (*)(__VA_ARGS__))(s_main + (rva)))

static void *field(void *self, uintptr_t off) { return self ? *(void *const *)((uintptr_t)self + off) : NULL; }
static int field_int(void *self, uintptr_t off) { return self ? *(const int *)((uintptr_t)self + off) : 0; }

static void add_gifts(uint64_t *r, int param) {
    (void)param;
    if (!main_base()) return;
    void *inventory = field((void *)r[19], F_UNIT_GIFT_INVENTORY);
    if (!inventory) return;
    void **method_slot = *(void ***)(s_main + RVA_GIFT_XML_LIST_METHOD_REF);
    FN(RVA_METADATA_INIT, void, void **)(method_slot);
    void *xml_list = FN(RVA_SINGLETON_GET_INSTANCE, void *, const void *)(*method_slot);
    void *list = field(xml_list, F_GIFT_XML_LIST_LIST);
    void *items = field(list, F_LIST_ITEMS);
    int size = field_int(list, F_LIST_SIZE);
    if (!items || size <= 0 || size > field_int(items, F_ARRAY_LENGTH)) return;
    for (int i = 0; i < size; i++) {
        void *gift = field(items, F_ARRAY_DATA + sizeof(void *) * (size_t)i);
        if (!gift) continue;
        FN(RVA_GIFT_INVENTORY_ADD_GIFT, void *, void *, int, const void *)(inventory, field_int(gift, F_XML_DATA_ID), NULL);
    }
    if (g_hits++ < 4) LOG("[mod free-battle-symbols] unit_load_post: %d symbols offered to unit %#llx", size, (unsigned long long)r[19]);
}

static int mod_enabled(void) {
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("DM_MOD_FREEBATTLESYMBOLS");
        on = v && v[0] == '1';
        LOG("[mod free-battle-symbols] %s (DM_MOD_FREEBATTLESYMBOLS=%s)", on ? "on" : "off", v ? v : "unset");
    }
    return on;
}

static void on_unit_load_post(uint64_t *r, int p) {
    if (!mod_enabled()) return;
    dm_mod_gate_run(r, p, add_gifts);
}

__attribute__((constructor)) static void mod_free_battle_symbols_attach(void) {
    gate_obs_set(MODGATE_FREE_BATTLE_SYMBOLS_UNIT_LOAD_POST, on_unit_load_post);
}
