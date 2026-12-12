#include "dm.h"
#include "hle_mods_gen.h"
#include <math.h>

void dm_mod_gate_run(uint64_t *regs, int param, void (*fn)(uint64_t *, int));

#define K_BATTLEOBJMGR_GET_INSTANCE 0x28807A0u
#define K_BATTLEOBJMGR_INIT_UI 0x28848B0u
#define K_BATTLEOBJMGR_UNREGISTER 0x2885120u
#define K_BATTLEOBJMGR_GET_LIST 0x28853A0u
#define K_BATTLEOBJMGR_GET_ALIVE_LIST 0x2885570u
#define K_BATTLEOBJMGR_GET_UNIT_WITH_INDEX 0x2886E80u
#define K_OBJECT_NEW 0x335080u
#define K_UNIT_IS_DEAD 0x1EEEF80u
#define K_UNIT_GET_EMOTION_DETAIL 0x1EEFAA0u
#define K_UNIT_RECOVER_HP 0x1EFB8D0u
#define K_UNIT_RECOVER_BREAK_LIFE 0x1EF1DF0u
#define K_UNIT_SET_HP 0x1EEFAC0u
#define K_UNIT_GET_MAX_HP 0x1EEF9A0u
#define K_BREAK_RECOVER_BREAK 0x1B2F810u
#define K_SLOT_RECOVER_PLAY_POINT 0x1B2F010u
#define K_ALLY_DRAW_CARDS 0x1EF1750u
#define K_EMOTION_SET_LEVEL 0x1B40590u
#define K_STAGE_ADD_NEW_UNIT 0x1CFDD40u
#define K_PASSIVE_DESTROY 0x1E7A8A0u
#define K_UNIT_VIEW_CHANGE_SKIN 0x235CF10u
#define K_UNIT_LOSE_HP 0x1EFCC10u
#define K_PASSIVE_CRYING_ADD_CARD 0x270D400u
#define K_ALLY_ADD_NEW_CARD 0x1F01510u
#define K_ALLY_ADD_CARD_TO_DECK 0x1F01810u
#define K_ALLY_EXHAUST_CARDS 0x1EFFE10u
#define K_RANDOM_VALUE_FOR_PROB 0x1DB1A40u
#define K_STAGE_GET_CUR_FLOOR 0x1CFAFC0u
#define K_STAGE_SET_CUR_SEPHIRAH 0x1CFB320u
#define K_STAGE_GET_STAGE_MODEL 0x1CFB310u
#define K_STAGE_CREATE_LIBRARIAN 0x1D0B2D0u
#define K_STAGE_MODEL_GET_FLOOR 0x1D22240u
#define K_LIB_FLOOR_CTOR 0x1D20BF0u
#define K_LIB_FLOOR_INIT 0x1D1C6A0u
#define K_LIB_FLOOR_DEFEAT 0x1D20BD0u
#define K_LIB_FLOOR_UNIT_LIST 0x1D1E3A0u
#define K_LIB_FLOOR_SEPHIRAH 0x1D17E30u
#define K_LIB_FLOOR_SET_EMOTION 0x1D1E3B0u
#define K_UNIT_ON_WAVE_START 0x1EF1E20u
#define K_MAP_RESET 0x2448A40u
#define K_MAP_ENABLE 0x243F600u
#define K_SCENE_CLEAR_FLOOR_MAP 0x288DB50u
#define K_SCENE_HIDE_ALL_FLOOR_MAP 0x288DD20u
#define K_SCENE_INIT_FLOOR_MAP 0x288E130u
#define K_MAP_FILTER_START_EFFECT 0x2B482E0u
#define K_LIBRARY_GET_INSTANCE 0x28926E0u
#define K_LIBRARY_GET_OPENED 0x289C7C0u
#define K_LIBFLOOR_GET_UNITDATA 0x289A9A0u
#define K_UNITDATA_CTOR 0x1D1DBF0u
#define K_UNITBATTLEDATA_CTOR 0x1D1DE40u
#define K_UNITBATTLEDATA_INIT 0x1D1E090u
#define K_UNIT_SET_UNITDATA 0x1EF1210u
#define K_UNIT_ON_CREATED 0x1EF1C80u
#define K_CREATE_DEFAULT_UNIT 0x28849D0u
#define K_BATTLEOBJMGR_REGISTER 0x2884FF0u
#define K_GET_FORMATION_POSITION 0x1D1E580u
#define K_SET_MAP_INFO 0x1D21FB0u
#define K_GET_MAP_INFO 0x1D22080u
#define K_CHANGE_SEPHIRAH_MAP 0x288F620u
#define K_CHANGE_SPECIAL_MAP 0x288F120u
#define K_CREATE_INSTANCE_ETSM 0x2113D80u
#define K_CRYING_MAP_PROBE 0x243DAC0u
#define K_TC_ON_WAVE_START 0x1DA4EF0u
#define K_TC_ON_ROUND_START 0x1DA51A0u
#define K_TC_ON_ROUND_END_LAST 0x1DA50E0u
#define K_BS_CHANGE_BLACK_SILENCE 0x1E8CE10u
#define K_BS_CHANGE_FINAL_BINAH 0x1E8CF80u
#define K_PASSIVE_ON_CREATED 0x1E803F0u
#define K_PASSIVE_ON_UNIT_CREATED 0x1E7FB70u
#define K_PASSIVE_ON_WAVE_START 0x1E7F950u
#define K_FORMATION_CHANGE_POS 0x2893C20u
#define K_UNIT_RETURN_TO_FORMATION 0x211C0F0u
#define K_UNIT_VIEW_CHANGE_SCALE 0x235CD80u
#define K_UI_SET_CHARACTER 0x16F5C00u
#define K_HEX_RESET_MAP 0x211A7D0u
#define K_HEX_ON_ROUND_START 0x211A8A0u
#define K_CAM_RESET 0x2B40380u
#define K_RANDOM_RANGE 0x1DB1070u
#define K_RENCOUNTER_SET_NODELAY 0x2DC0F10u
#define K_SINGLETON_GET_INSTANCE 0x2D5CA30u
#define K_SINGLETONBEHAVIOR_GET_INSTANCE 0x2D5C5E0u
#define K_METADATA_INIT 0x3916C0u
#define K_STAGECONTROLLER_INSTANCE_SLOT 0x51C6C60u  // StageController method-info slot (same as enhanced-combat-page-view S_MI_STAGE)
#define K_UI_CHARACTER_RENDERER_SLOT 0x51C7AB8u
#define K_HEXAGONAL_MAP_SLOT 0x51E5688u
#define K_BATTLE_CAM_SLOT 0x51CC2C8u
#define K_BATTLE_MANAGER_UI_SLOT 0x51D93E8u
#define K_BATTLE_SCENE_ROOT_SLOT 0x51D93E0u
#define K_ASSEMBLY_INSTANCE_SLOT 0x51D9850u
#define K_BATTLE_SOUND_SLOT 0x51DF418u

#define F_UNIT_UNIT_DATA 0x40
#define F_UNIT_INDEX 0x48
#define F_UNIT_GRADE 0x18
#define F_UNITDATA_GRADE 0x3C
#define F_MAP_SIZE 0x1C
#define F_MAP_BGM 0x28
#define F_UNIT_VIEW 0x50
#define F_UNIT_FORMATION 0x98
#define F_UNIT_MOVE_DETAIL 0xA8
#define F_UNIT_BREAK_DETAIL 0xB0
#define F_UNIT_CARD_SLOT_DETAIL 0x100
#define F_UNIT_ALLY_CARD_DETAIL 0x110
#define F_UNIT_FORCE_RETREAT 0xD9
#define F_UNIT_PASSIVE_DETAIL 0x128
#define F_UNIT_DATA_UNIT 0x10
#define F_PASSIVE_DETAIL_LIST 0x18
#define F_PASSIVE_OWNER 0x20
#define F_PASSIVE_DICE_ADDER 0x40
#define F_KLASS_VTABLE 0xB0
#define F_KLASS_VTABLE_SIZE 0x12A
#define VTABLE_STRIDE 0x10
#define KLASS_COPY_SIZE 0x200
#define F_STAGE_ENEMY_MANAGER 0x50
#define F_STAGE_TYPE 0x18
#define F_PASSIVE_PATTERN_COUNT 0x40
#define F_LIST_ITEMS 0x10
#define F_LIST_SIZE 0x18
#define F_ARRAY_DATA 0x20
#define F_STRING_LENGTH 0x10
#define F_STRING_CHARS 0x14
#define F_BMU_TARGET_ARROW 0x40
#define F_ARROW_ALLY 0x70
#define F_ARROW_ENEMY 0x78
#define F_ARROW_PARRYING 0x80
#define F_ARROW_DATA 0x60
#define F_ARROW_DATA_SUBTARGETS 0x28
#define F_SCENE_MAP_LIST 0x18
#define F_SCENE_CURRENT_MAP 0x20
#define F_SCENE_MAP_FILTER 0x48
#define F_ETSM_CURRENT_PHASE 0x10
#define F_CRYING_MAP_STAGE_MANAGER 0x118

#define FACTION_ENEMY 0
#define FACTION_PLAYER 1
#define MAP_SIZE_L 2
#define LAST_WAVE 12
#define MAX_UNITS 128
#define STANDING_SLOTS 4
#define SEPHIRAH_KETER 10
#define DIRECTION_RIGHT 1
#define TC_PHASE_ONE_UNIT 1

#define FN(rva, ret, ...) ((ret (*)(__VA_ARGS__))(s_main + (rva)))

static const int k_phase1[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 1001, 1002, 1003, 1004 };
static const int k_phase2[] = { 10001, 10002, 10003, 10004, 10005, 10006, 11001, 11002, 11003, 11004, 11005, 11006 };
static const int k_phase3[] = { 20001, 20002, 20003, 20004, 20005, 20006, 20007, 20008, 20009, 20010, 21001, 21002, 21003, 21004, 21005, 21006, 21007, 21008, 21009, 21010, 21011, 21012, 21013 };
static const int k_phase4[] = { 30001, 30002, 30003, 30004, 30005, 30006, 30007, 30008, 30009, 30010, 30011, 30012, 30013, 30014, 30015, 30016, 30018, 30019, 30020, 30021, 30022, 30023, 30024, 30025, 30026, 30027, 30028, 31001, 31002, 31003, 31004 };
static const int k_phase5[] = { 40001, 40002, 40003, 40004, 40005, 40006, 40007, 40008, 40011, 40012, 40013, 40015, 40016, 40017, 40018, 40019, 40020, 40021, 40022, 40023, 40024, 40025, 40026, 42001, 42002, 42003, 42004, 42101, 42005, 42006, 42007, 42201, 42008, 41001, 41002, 43001, 43002, 43003, 43004 };
static const int k_phase6[] = { 50001, 50002, 50003, 50004, 50005, 50006, 50007, 50008, 50009, 50105, 50010, 50011, 50012, 50013, 50015, 50016, 50017, 51001, 51002, 50018, 50019, 50020, 50021, 50023, 50024, 50025, 50026, 50101, 50102, 50103, 43005 };
static const int k_phase7[] = { 50022, 50031, 50032, 50033, 50034, 50101, 50102, 50103, 50035, 50036, 50037, 50038, 50051, 50039, 50040 };
static const int k_phase8[] = { 60001, 60101, 60002, 60003, 60004 };
static const int k_phase9[] = { 1301011, 1301021, 1302011, 1302021, 1303011, 1303021, 1304011, 1304021, 1304031, 1305011, 1305021, 1305031, 1307011, 1307021, 1307031, 1307041, 1307051, 1308011, 1308021, 1306011, 1310011, 1309011, 1309021 };
static const int k_phase10[] = { 60005, 60006, 60007, 60107 };
static const int k_phase11[] = { 1408011, 1410011, 1409011, 1409021, 1405011, 1405021, 1405031, 1405041, 1407011, 1406011, 1403011, 1404011, 1401011, 1402011 };
static const int k_phase12[] = { 80001, 80002 };

static const struct { const int *ids; int count; } k_phases[] = {
    { k_phase1, (int)(sizeof k_phase1 / sizeof k_phase1[0]) },
    { k_phase2, (int)(sizeof k_phase2 / sizeof k_phase2[0]) },
    { k_phase3, (int)(sizeof k_phase3 / sizeof k_phase3[0]) },
    { k_phase4, (int)(sizeof k_phase4 / sizeof k_phase4[0]) },
    { k_phase5, (int)(sizeof k_phase5 / sizeof k_phase5[0]) },
    { k_phase6, (int)(sizeof k_phase6 / sizeof k_phase6[0]) },
    { k_phase7, (int)(sizeof k_phase7 / sizeof k_phase7[0]) },
    { k_phase8, (int)(sizeof k_phase8 / sizeof k_phase8[0]) },
    { k_phase9, (int)(sizeof k_phase9 / sizeof k_phase9[0]) },
    { k_phase10, (int)(sizeof k_phase10 / sizeof k_phase10[0]) },
    { k_phase11, (int)(sizeof k_phase11 / sizeof k_phase11[0]) },
    { k_phase12, (int)(sizeof k_phase12 / sizeof k_phase12[0]) }
};

static uint8_t *s_main;
static void *s_mgr;
static void *s_string_klass;
static int s_phase, s_finished, s_last_phase;
static void *s_unit_ids[MAX_UNITS];
static int s_unit_id_values[MAX_UNITS];
static int s_unit_id_count;
static int s_remains[MAX_UNITS];  // the remaining floors' SephirahType (their models are not kept: only these are read)
static int s_remains_count;
static int s_current_floor, s_angela;
static int s_crying_taken;

static uint8_t *main_base(void) {
    if (!s_main)
        for (int i = 0; i < g_nmod; i++)
            if (!strcmp(g_mod[i].name, "main") && !g_mod[i].nro) { s_main = g_mod[i].base; break; }
    return s_main;
}

static int mod_enabled(void) {
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("DM_MOD_FINNALBATTLE");
        on = v && v[0] == '1';
        LOG("[mod finnal-battle] %s (DM_MOD_FINNALBATTLE=%s)", on ? "on" : "off", v ? v : "unset");
    }
    return on;
}

static int setting(const char *name, int fallback) {
    const char *v = getenv(name);
    return v && v[0] ? atoi(v) : fallback;
}

static void *field(void *self, uintptr_t off) { return self ? *(void *const *)((uintptr_t)self + off) : NULL; }
static void field_set(void *self, uintptr_t off, void *val) { if (self) *(void **)((uintptr_t)self + off) = val; }
static int list_count(void *list) { return list ? *(const int *)((uintptr_t)list + F_LIST_SIZE) : 0; }
static void *list_get(void *list, int index) {
    void *items = field(list, F_LIST_ITEMS);
    if (!items || index < 0 || index >= list_count(list)) return NULL;
    return *(void *const *)((uintptr_t)items + F_ARRAY_DATA + sizeof(void *) * (size_t)index);
}

static int string_is(void *str, const char *want) {
    if (!str) return 0;
    int n = *(const int *)((uint8_t *)str + F_STRING_LENGTH);
    const uint16_t *chars = (const uint16_t *)((uint8_t *)str + F_STRING_CHARS);
    if ((size_t)n != strlen(want)) return 0;
    for (int i = 0; i < n; i++)
        if (chars[i] != (uint8_t)want[i]) return 0;
    return 1;
}

// A managed string of ASCII, from the class of an existing one (a game string held by the manager's name).
static void *make_string(const char *ascii) {
    if (!s_string_klass) return NULL;
    size_t n = strlen(ascii);
    void *str = FN(K_OBJECT_NEW, void *, const void *)(s_string_klass);
    if (!str) return NULL;
    *(int *)((uint8_t *)str + F_STRING_LENGTH) = (int)n;
    uint16_t *chars = (uint16_t *)((uint8_t *)str + F_STRING_CHARS);
    for (size_t i = 0; i < n; i++) chars[i] = (uint8_t)ascii[i];
    return str;
}

static void *singleton_with(uintptr_t slot_rva, uintptr_t getter_rva) {
    void **slot = *(void ***)(s_main + slot_rva);
    if (!slot) return NULL;
    if (!*slot) FN(K_METADATA_INIT, void, void *)(slot);
    void *method_info = *slot;
    if (!method_info) return NULL;
    return FN(getter_rva, void *, void *)(method_info);
}
static void *singleton(uintptr_t slot_rva) { return singleton_with(slot_rva, K_SINGLETON_GET_INSTANCE); }
static void *singleton_behavior(uintptr_t slot_rva) { return singleton_with(slot_rva, K_SINGLETONBEHAVIOR_GET_INSTANCE); }

static void *objects(void) { return FN(K_BATTLEOBJMGR_GET_INSTANCE, void *, const void *)(NULL); }

static int finnal_stage_active(void) {
    if (!s_mgr) return 0;
    void *stage = singleton(K_STAGECONTROLLER_INSTANCE_SLOT);
    return stage && field(stage, F_STAGE_ENEMY_MANAGER) == s_mgr;
}

static void *unit_list(void *bom, int faction, int alive) {
    return alive ? FN(K_BATTLEOBJMGR_GET_ALIVE_LIST, void *, void *, int, const void *)(bom, faction, NULL)
                 : FN(K_BATTLEOBJMGR_GET_LIST, void *, void *, int, const void *)(bom, faction, NULL);
}

static int snapshot(void *list, void **out, int cap) {
    int n = list_count(list);
    if (n > cap) n = cap;
    for (int i = 0; i < n; i++) out[i] = list_get(list, i);
    return n;
}

static void refill_librarian(void *unit) {
    FN(K_UNIT_RECOVER_HP, void, void *, int, const void *)(unit, 20, NULL);
    FN(K_BREAK_RECOVER_BREAK, void, void *, int, const void *)(field(unit, F_UNIT_BREAK_DETAIL), 20, NULL);
    FN(K_UNIT_RECOVER_BREAK_LIFE, void, void *, int, int, const void *)(unit, 1, 0, NULL);
    FN(K_SLOT_RECOVER_PLAY_POINT, int, void *, int, const void *)(field(unit, F_UNIT_CARD_SLOT_DETAIL), 4, NULL);
    FN(K_ALLY_DRAW_CARDS, void, void *, int, const void *)(field(unit, F_UNIT_ALLY_CARD_DETAIL), 2, NULL);
}

static void set_portrait(void *renderer, void *unit, int slot) {
    void *udata = field(field(unit, F_UNIT_UNIT_DATA), F_UNIT_DATA_UNIT);
    if (renderer && udata)
        FN(K_UI_SET_CHARACTER, void, void *, void *, int, int, int, const void *)(renderer, udata, slot, 1, 0, NULL);
}

// The target arrow pools are fixed (25 ally, 25 enemy, 30 parrying, built in Awake) while the target list has one entry
// per die plus its switchable sub-targets, so with many units ShowTargetLines runs off the end (the PC mod hides that
// with a Harmony finalizer). Log both sides until the overflow can be fixed without a managed exception handler.
static void log_arrow_state(void) {
    void *bmu = singleton_behavior(K_BATTLE_MANAGER_UI_SLOT);
    void *arrows = bmu ? field(bmu, F_BMU_TARGET_ARROW) : NULL;
    if (!arrows) return;
    void *data = field(arrows, F_ARROW_DATA);
    int n = list_count(data), need = 0;
    for (int i = 0; i < n; i++) {
        void *e = list_get(data, i);
        if (e) need += 1 + list_count(field(e, F_ARROW_DATA_SUBTARGETS));
    }
    LOG("[mod finnal-battle] target arrows: ally %d enemy %d parrying %d, data %d, need %d",
        list_count(field(arrows, F_ARROW_ALLY)), list_count(field(arrows, F_ARROW_ENEMY)), list_count(field(arrows, F_ARROW_PARRYING)), n, need);
}

static int enemy_height(int id) {
    if (id == 42001) return 330;
    if (id == 42101) return 270;
    if (id == 42201) return 210;
    return -1;
}

// A passive's class is recognized by one of its overridden methods in the vtable: [obj] is the class, [class+0xB0]
// its vtable, [class+0x12A] the slot count. A 16-byte slot holds the method info and the code pointer, in an order
// that differs between the vtable and the interface tables, so both words are matched against the code address.
static int passive_has_override(void *passive, uintptr_t rva) {
    void *klass = passive ? *(void **)passive : NULL;
    if (!klass) return 0;
    void *vt = *(void **)((uintptr_t)klass + F_KLASS_VTABLE);
    int n = *(const uint16_t *)((uintptr_t)klass + F_KLASS_VTABLE_SIZE);
    if (!vt) return 0;
    void *code = (void *)(s_main + rva);
    for (int i = 0; i < n; i++)
        for (int w = 0; w < 2; w++)
            if (*(void **)((uintptr_t)vt + VTABLE_STRIDE * (size_t)i + 8 * (size_t)w) == code) return 1;
    return 0;
}

// PassiveReplacer's null replacements: those vanilla passives are destroyed. A non-null replacement would need the
// Finnal class, which the Switch build cannot load, so the rest of the map is implemented as gates or neutralizations.
static const struct { uintptr_t probe; const char *id; } k_passive_removals[] = {
    { 0x290B5F0, "1410014" },  // PassiveAbility_1410014.OnRoundStart
    { 0x21A4990, "230013" },   // PassiveAbility_230013.OnRoundStart
};

// The neutralization framework: some Finnal passives replace a vanilla method with an empty one. The class of the
// passive instance is cloned (other instances of the vanilla class keep their behaviour) and the overridden vtable
// slot is pointed at the base class's entry, so the method runs as PassiveAbilityBase's. The clone is the copied class
// struct (its parent chain is the original's parent, as the copy keeps it) with its own vtable copy; [obj] is the
// class, [class+0xB0] the vtable, [class+0x12A] the slot count, 16 bytes a slot.
static int vtable_slot_of(void *klass, uintptr_t rva) {
    void *vt = *(void **)((uintptr_t)klass + F_KLASS_VTABLE);
    int n = *(const uint16_t *)((uintptr_t)klass + F_KLASS_VTABLE_SIZE);
    if (!vt) return -1;
    void *code = (void *)(s_main + rva);
    for (int i = 0; i < n; i++)
        for (int w = 0; w < 2; w++)
            if (*(void **)((uintptr_t)vt + VTABLE_STRIDE * (size_t)i + 8 * (size_t)w) == code) return i;
    return -1;
}

static int vtable_base_entry(int slot, uintptr_t base_rva, void *out) {
    void *code = (void *)(s_main + base_rva);
    void *units[MAX_UNITS];
    for (int faction = FACTION_ENEMY; faction <= FACTION_PLAYER; faction++) {
        int nu = snapshot(unit_list(objects(), faction, 0), units, MAX_UNITS);
        for (int u = 0; u < nu; u++) {
            if (!units[u]) continue;
            void *passives[MAX_UNITS];
            int np = snapshot(field(field(units[u], F_UNIT_PASSIVE_DETAIL), F_PASSIVE_DETAIL_LIST), passives, MAX_UNITS);
            for (int k = 0; k < np; k++) {
                void *klass = passives[k] ? *(void **)passives[k] : NULL;
                void *vt = klass ? *(void **)((uintptr_t)klass + F_KLASS_VTABLE) : NULL;
                int n = klass ? *(const uint16_t *)((uintptr_t)klass + F_KLASS_VTABLE_SIZE) : 0;
                if (!vt || slot >= n) continue;
                uint8_t *e = (uint8_t *)vt + VTABLE_STRIDE * (size_t)slot;
                if (*(void **)e == code || *(void **)(e + 8) == code) {
                    memcpy(out, e, VTABLE_STRIDE);
                    return 1;
                }
            }
        }
    }
    return 0;
}

static void *klass_clone_neutralized(void *klass, int slot, const void *base_entry) {
    void *vt = *(void **)((uintptr_t)klass + F_KLASS_VTABLE);
    int n = *(const uint16_t *)((uintptr_t)klass + F_KLASS_VTABLE_SIZE);
    void *clone = calloc(1, KLASS_COPY_SIZE);
    void *nvt = calloc((size_t)n, VTABLE_STRIDE);
    if (!clone || !nvt) return NULL;
    memcpy(clone, klass, KLASS_COPY_SIZE);
    memcpy(nvt, vt, (size_t)n * VTABLE_STRIDE);
    memcpy((uint8_t *)nvt + VTABLE_STRIDE * (size_t)slot, base_entry, VTABLE_STRIDE);
    *(void **)((uintptr_t)clone + F_KLASS_VTABLE) = nvt;
    return clone;
}

// The same clone with several slots redirected (the vtable is copied once).
static void *klass_clone_slots(void *klass, const int *slots, const void **entries, int n) {
    void *vt = *(void **)((uintptr_t)klass + F_KLASS_VTABLE);
    int count = *(const uint16_t *)((uintptr_t)klass + F_KLASS_VTABLE_SIZE);
    void *clone = calloc(1, KLASS_COPY_SIZE);
    void *nvt = calloc((size_t)count, VTABLE_STRIDE);
    if (!clone || !nvt) return NULL;
    memcpy(clone, klass, KLASS_COPY_SIZE);
    memcpy(nvt, vt, (size_t)count * VTABLE_STRIDE);
    for (int i = 0; i < n; i++) memcpy((uint8_t *)nvt + VTABLE_STRIDE * (size_t)slots[i], entries[i], VTABLE_STRIDE);
    *(void **)((uintptr_t)clone + F_KLASS_VTABLE) = nvt;
    return clone;
}

// An object's vtable entry at a slot, whatever method it holds.
static int vtable_entry_at(void *obj, int slot, void *out) {
    void *klass = obj ? *(void **)obj : NULL;
    void *vt = klass ? *(void **)((uintptr_t)klass + F_KLASS_VTABLE) : NULL;
    int n = klass ? *(const uint16_t *)((uintptr_t)klass + F_KLASS_VTABLE_SIZE) : 0;
    if (!vt || slot < 0 || slot >= n) return 0;
    memcpy(out, (uint8_t *)vt + VTABLE_STRIDE * (size_t)slot, VTABLE_STRIDE);
    return 1;
}

static void neutralize_passive(void *unit, uintptr_t probe, uintptr_t base, const char *id) {
    void *detail = field(unit, F_UNIT_PASSIVE_DETAIL);
    void *passives[MAX_UNITS];
    int n = snapshot(field(detail, F_PASSIVE_DETAIL_LIST), passives, MAX_UNITS);
    for (int k = 0; k < n; k++) {
        void *klass = passives[k] ? *(void **)passives[k] : NULL;
        int slot = klass ? vtable_slot_of(klass, probe) : -1;
        if (slot < 0) continue;
        uint8_t entry[VTABLE_STRIDE];
        if (!vtable_base_entry(slot, base, entry)) { LOG("[RED] [mod finnal-battle] no base entry for passive %s", id); return; }
        void *clone = klass_clone_neutralized(klass, slot, entry);
        if (!clone) { LOG("[RED] [mod finnal-battle] could not clone passive %s", id); return; }
        *(void **)passives[k] = clone;
        LOG("[mod finnal-battle] neutralized passive %s (slot %d)", id, slot);
        return;
    }
}

static const struct { uintptr_t probe, base; const char *id; } k_passive_neutralize[] = {
    { 0x28FA390, 0x1E8A940, "150037" },  // OnRoundStart
    { 0x21A7450, 0x1E8A940, "230124" },
    { 0x2905D00, 0x1E8A940, "1300001" },
    { 0x29017E0, 0x1E8A940, "151139" },
};

// The Crying Children's map drives its own stage manager; the PC mod swaps in its pseudo manager (a TheCrying
// subclass whose phase is the single-unit one and whose wave methods are empty). The Switch build cannot load that
// subclass, so a vanilla TheCrying instance is made through AssemblyManager, those three methods are neutralized
// against the base manager's vtable, and it takes the map's _stageManager field (which also keeps it alive).
static void crying_takeover(void) {
    if (s_crying_taken || !mod_enabled() || !main_base()) return;
    void *scene = singleton_behavior(K_BATTLE_SCENE_ROOT_SLOT);
    void *map = scene ? field(scene, F_SCENE_CURRENT_MAP) : NULL;
    void *mklass = map ? *(void **)map : NULL;
    if (!mklass || vtable_slot_of(mklass, K_CRYING_MAP_PROBE) < 0) return;
    void *am = singleton(K_ASSEMBLY_INSTANCE_SLOT);
    if (!am) return;
    void *name = make_string("EnemyTeamStageManager_TheCrying");
    void *mgr = name ? FN(K_CREATE_INSTANCE_ETSM, void *, void *, void *, const void *)(am, name, NULL) : NULL;
    void *klass = mgr ? *(void **)mgr : NULL;
    if (!klass || vtable_slot_of(klass, K_TC_ON_ROUND_START) < 0) {
        LOG("[RED] [mod finnal-battle] could not make the Crying stage manager");
        return;
    }
    const uintptr_t methods[] = { K_TC_ON_WAVE_START, K_TC_ON_ROUND_START, K_TC_ON_ROUND_END_LAST };
    int slots[3];
    const void *entries[3];
    uint8_t storage[3][VTABLE_STRIDE];
    for (int i = 0; i < 3; i++) {
        slots[i] = vtable_slot_of(klass, methods[i]);
        if (slots[i] < 0 || !vtable_entry_at(s_mgr, slots[i], storage[i])) {
            LOG("[RED] [mod finnal-battle] no base Crying entry %d", i);
            return;
        }
        entries[i] = storage[i];
    }
    void *clone = klass_clone_slots(klass, slots, entries, 3);
    if (!clone) return;
    *(void **)mgr = clone;
    *(int *)((uintptr_t)mgr + F_ETSM_CURRENT_PHASE) = TC_PHASE_ONE_UNIT;
    *(void **)((uintptr_t)map + F_CRYING_MAP_STAGE_MANAGER) = mgr;
    s_crying_taken = 1;
    LOG("[mod finnal-battle] Crying map manager taken over (phase %d)", TC_PHASE_ONE_UNIT);
}

static void remove_passive_by_probe(void *unit, uintptr_t probe, const char *name) {
    void *detail = field(unit, F_UNIT_PASSIVE_DETAIL);
    void *passives[MAX_UNITS];
    int n = snapshot(field(detail, F_PASSIVE_DETAIL_LIST), passives, MAX_UNITS);
    for (int k = 0; k < n; k++)
        if (passive_has_override(passives[k], probe)) {
            LOG("[mod finnal-battle] removing passive %s", name);
            FN(K_PASSIVE_DESTROY, void, void *, void *, const void *)(detail, passives[k], NULL);
            return;
        }
}

static void replace_passives(void *unit) {
    for (size_t j = 0; j < sizeof k_passive_removals / sizeof k_passive_removals[0]; j++)
        remove_passive_by_probe(unit, k_passive_removals[j].probe, k_passive_removals[j].id);
}

// CryingChildrenHandler.CryingChildrenEdit: the children's hands and decks get the Finnal cards; 42008 also gets the
// special deck, forced retreat and loses two passives. The mod's PassiveAbility_10001 has no counterpart here.
static void crying_edit(void *unit, int id) {
    void *cards = field(unit, F_UNIT_ALLY_CARD_DETAIL);
    if (!cards) return;
    if (id == 42008) {
        for (int i = 0; i < 7; i++) FN(K_ALLY_ADD_NEW_CARD, void, void *, int, int, const void *)(cards, 508008, 0, NULL);
        *(uint8_t *)((uintptr_t)unit + F_UNIT_FORCE_RETREAT) = 1;
        remove_passive_by_probe(unit, 0x270D560, "240228");
        remove_passive_by_probe(unit, 0x270D600, "240628");
        return;
    }
    FN(K_ALLY_ADD_NEW_CARD, void, void *, int, int, const void *)(cards, 508007, 0, NULL);
    for (int i = 0; i < 2; i++) {
        FN(K_ALLY_ADD_CARD_TO_DECK, void, void *, int, int, const void *)(cards, 508006, 0, NULL);
        FN(K_ALLY_ADD_CARD_TO_DECK, void, void *, int, int, const void *)(cards, 508007, 0, NULL);
    }
    FN(K_ALLY_ADD_CARD_TO_DECK, void, void *, int, int, const void *)(cards, 508007, 0, NULL);
}

// The spawned unit's id, for the gates that implement a passive's Finnal logic.
static void remember_unit_id(void *unit, int id) {
    if (s_unit_id_count < MAX_UNITS) {
        s_unit_ids[s_unit_id_count] = unit;
        s_unit_id_values[s_unit_id_count] = id;
        s_unit_id_count++;
    }
}

static int unit_id(void *unit) {
    for (int i = 0; i < s_unit_id_count; i++)
        if (s_unit_ids[i] == unit) return s_unit_id_values[i];
    return 0;
}

// EnemyTeamStageManager_UltimaAgain.OnWaveStart's floor list: every opened floor with units, its StageLibraryFloorModel initialized, the current floor left out
// (unless it is Keter), and the last floor inserted again at the front when the current one is not Keter.
static void floors_setup(void) {
    void *stage = singleton(K_STAGECONTROLLER_INSTANCE_SLOT);
    if (!stage) return;
    void *cur = FN(K_STAGE_GET_CUR_FLOOR, void *, void *, const void *)(stage, NULL);
    if (!cur) return;
    s_current_floor = FN(K_LIB_FLOOR_SEPHIRAH, int, void *, const void *)(cur, NULL);
    void *klass = *(void **)cur;
    void *stage_model = FN(K_STAGE_GET_STAGE_MODEL, void *, void *, const void *)(stage, NULL);
    void *lib = FN(K_LIBRARY_GET_INSTANCE, void *, const void *)(NULL);
    void *opened = lib ? FN(K_LIBRARY_GET_OPENED, void *, void *, const void *)(lib, NULL) : NULL;
    int n = list_count(opened);
    s_remains_count = 0;
    for (int i = 0; i < n && s_remains_count < MAX_UNITS; i++) {
        void *lf = list_get(opened, i);
        if (!lf) continue;
        void *units = FN(K_LIBFLOOR_GET_UNITDATA, void *, void *, const void *)(lf, NULL);
        if (list_count(units) <= 0) continue;
        void *m = klass ? FN(K_OBJECT_NEW, void *, const void *)(klass) : NULL;
        if (!m) continue;
        FN(K_LIB_FLOOR_CTOR, void, void *, const void *)(m, NULL);
        FN(K_LIB_FLOOR_INIT, void, void *, void *, void *, int, const void *)(m, stage_model, lf, 0, NULL);
        int seph = FN(K_LIB_FLOOR_SEPHIRAH, int, void *, const void *)(m, NULL);
        if (seph != s_current_floor || s_current_floor == SEPHIRAH_KETER) s_remains[s_remains_count++] = seph;
        else LOG("[mod finnal-battle] floor list skipping over %d", seph);
    }
    if (s_current_floor != SEPHIRAH_KETER && s_remains_count > 0) {
        int last = s_remains[s_remains_count - 1];
        for (int i = s_remains_count; i > 0; i--) s_remains[i] = s_remains[i - 1];
        s_remains[0] = last;
        s_remains_count++;
    }
    LOG("[mod finnal-battle] floors: current %d, %d remaining", s_current_floor, s_remains_count);
}

// EnemyTeamStageManager_UltimaAgain.MapChangeStart: the map-change filter effect.
static void map_change_start(void) {
    void *scene = singleton_behavior(K_BATTLE_SCENE_ROOT_SLOT);
    void *filter = scene ? field(scene, F_SCENE_MAP_FILTER) : NULL;
    if (filter) FN(K_MAP_FILTER_START_EFFECT, void, void *, int, int, const void *)(filter, DIRECTION_RIGHT, 1, NULL);
}

// Whether the current map is one of the active floor maps (BattleSceneRoot.mapList.Contains(currentMapObject)).
static int floor_map_active(void) {
    void *scene = singleton_behavior(K_BATTLE_SCENE_ROOT_SLOT);
    if (!scene) return 0;
    void *maps = field(scene, F_SCENE_MAP_LIST), *cur = field(scene, F_SCENE_CURRENT_MAP);
    int n = list_count(maps);
    for (int i = 0; i < n; i++) if (list_get(maps, i) == cur) return 1;
    return 0;
}

// EnemyTeamStageManager_UltimaAgain.MapChange: bring the new floor's map in, or hide it again when the floor was not on screen.
static void map_change(int active) {
    void *scene = singleton_behavior(K_BATTLE_SCENE_ROOT_SLOT);
    if (!scene) return;
    s_current_floor = s_angela ? SEPHIRAH_KETER : s_remains[0];
    void *maps = field(scene, F_SCENE_MAP_LIST);
    int n = list_count(maps);
    for (int i = 0; i < n; i++) {
        void *m = list_get(maps, i);
        if (m) FN(K_MAP_RESET, void, void *, const void *)(m, NULL);
    }
    void *saved = field(scene, F_SCENE_CURRENT_MAP);
    FN(K_SCENE_CLEAR_FLOOR_MAP, void, void *, const void *)(scene, NULL);
    FN(K_SCENE_HIDE_ALL_FLOOR_MAP, void, void *, const void *)(scene, NULL);
    FN(K_SCENE_INIT_FLOOR_MAP, void, void *, int, const void *)(scene, s_current_floor, NULL);
    void *stage = singleton(K_STAGECONTROLLER_INSTANCE_SLOT);
    void *stage_model = FN(K_STAGE_GET_STAGE_MODEL, void *, void *, const void *)(stage, NULL);
    void *floor = FN(K_STAGE_MODEL_GET_FLOOR, void *, void *, int, const void *)(stage_model, s_current_floor, NULL);
    if (floor) FN(K_LIB_FLOOR_SET_EMOTION, void, void *, const void *)(floor, NULL);
    if (!active && saved) {
        FN(K_MAP_ENABLE, void, void *, int, const void *)(saved, 0, NULL);
        field_set(scene, F_SCENE_CURRENT_MAP, saved);
    }
}

// CheckFloorFinnal's Angela branch: with the last floor left, the Keter floor's own unit (Angela) joins, from the
// StageModel's librarian data. Its ego cards are not handled yet.
static void angela_spawn(void *bom) {
    s_angela = 1;
    map_change_start();
    void *stage = singleton(K_STAGECONTROLLER_INSTANCE_SLOT);
    if (!stage) return;
    FN(K_STAGE_SET_CUR_SEPHIRAH, void, void *, int, const void *)(stage, SEPHIRAH_KETER, NULL);
    void *cur = FN(K_STAGE_GET_CUR_FLOOR, void *, void *, const void *)(stage, NULL);
    void *any = list_get(unit_list(bom, FACTION_PLAYER, 0), 0);
    void *bdata_klass = any ? *(void **)field(any, F_UNIT_UNIT_DATA) : NULL;
    void *data_klass = bdata_klass ? *(void **)field(field(any, F_UNIT_UNIT_DATA), F_UNIT_DATA_UNIT) : NULL;
    if (!cur || !bdata_klass || !data_klass) { LOG("[RED] [mod finnal-battle] could not build the Angela unit"); return; }
    void *data = FN(K_OBJECT_NEW, void *, const void *)(data_klass);
    FN(K_UNITDATA_CTOR, void, void *, int, int, int, const void *)(data, 9100501, SEPHIRAH_KETER, 1, NULL);
    void *unit = FN(K_CREATE_DEFAULT_UNIT, void *, int, const void *)(FACTION_PLAYER, NULL);
    if (!unit) return;
    *(int *)((uint8_t *)unit + F_UNIT_INDEX) = 0;
    *(int *)((uint8_t *)unit + F_UNIT_GRADE) = *(const int *)((uint8_t *)data + F_UNITDATA_GRADE);
    field_set(unit, F_UNIT_FORMATION, FN(K_GET_FORMATION_POSITION, void *, void *, int, const void *)(cur, 0, NULL));
    void *bdata = FN(K_OBJECT_NEW, void *, const void *)(bdata_klass);
    FN(K_UNITBATTLEDATA_CTOR, void, void *, void *, void *, const void *)(bdata, FN(K_STAGE_GET_STAGE_MODEL, void *, void *, const void *)(stage, NULL), data, NULL);
    FN(K_UNITBATTLEDATA_INIT, void, void *, const void *)(bdata, NULL);
    FN(K_UNIT_SET_UNITDATA, void, void *, void *, const void *)(unit, bdata, NULL);
    FN(K_UNIT_ON_CREATED, void, void *, const void *)(unit, NULL);
    FN(K_BATTLEOBJMGR_REGISTER, void, void *, void *, const void *)(bom, unit, NULL);
    void *passives = field(unit, F_UNIT_PASSIVE_DETAIL);
    FN(K_PASSIVE_ON_UNIT_CREATED, void, void *, const void *)(passives, NULL);
    FN(K_PASSIVE_ON_WAVE_START, void, void *, const void *)(passives, NULL);
    void *emotion = FN(K_UNIT_GET_EMOTION_DETAIL, void *, void *, const void *)(unit, NULL);
    FN(K_EMOTION_SET_LEVEL, void, void *, int, const void *)(emotion, 5, NULL);
    FN(K_SLOT_RECOVER_PLAY_POINT, int, void *, int, const void *)(field(unit, F_UNIT_CARD_SLOT_DETAIL), 5, NULL);
    FN(K_ALLY_DRAW_CARDS, void, void *, int, const void *)(field(unit, F_UNIT_ALLY_CARD_DETAIL), 4, NULL);
    set_portrait(singleton_behavior(K_UI_CHARACTER_RENDERER_SLOT), unit, 0);
    void *view = field(unit, F_UNIT_VIEW);
    void *scene = singleton_behavior(K_BATTLE_SCENE_ROOT_SLOT);
    void *map = scene ? field(scene, F_SCENE_CURRENT_MAP) : NULL;
    if (view) FN(K_UNIT_VIEW_CHANGE_SCALE, void, void *, int, const void *)(view, map ? *(const int *)((uintptr_t)map + F_MAP_SIZE) : MAP_SIZE_L, NULL);
    map_change(floor_map_active());
    FN(K_BATTLEOBJMGR_INIT_UI, void, void *, const void *)(bom, NULL);
    LOG("[mod finnal-battle] Angela unit in");
}

// EnemyTeamStageManager_UltimaAgain.CheckFloorFinnal: when no librarian is left, hand the battle to the next floor.
static void check_floor(void) {
    void *bom = objects();
    if (!bom || list_count(unit_list(bom, FACTION_PLAYER, 1)) > 0) return;
    if (s_remains_count <= 1) {
        if (!s_angela) angela_spawn(bom);
        return;
    }
    void *players[MAX_UNITS];
    int np = snapshot(unit_list(bom, FACTION_PLAYER, 0), players, MAX_UNITS);
    for (int i = 0; i < np; i++)
        if (players[i]) FN(K_BATTLEOBJMGR_UNREGISTER, void, void *, void *, const void *)(bom, players[i], NULL);
    LOG("[mod finnal-battle] floor transition: %d librarians down, %d floors left", np, s_remains_count);
    int map_active = floor_map_active();
    void *stage = singleton(K_STAGECONTROLLER_INSTANCE_SLOT);
    if (!stage) return;
    map_change_start();
    FN(K_STAGE_SET_CUR_SEPHIRAH, void, void *, int, const void *)(stage, s_remains[0], NULL);
    void *cur = FN(K_STAGE_GET_CUR_FLOOR, void *, void *, const void *)(stage, NULL);
    void *stage_model = FN(K_STAGE_GET_STAGE_MODEL, void *, void *, const void *)(stage, NULL);
    void *old = FN(K_STAGE_MODEL_GET_FLOOR, void *, void *, int, const void *)(stage_model, s_current_floor, NULL);
    if (old) FN(K_LIB_FLOOR_DEFEAT, void, void *, const void *)(old, NULL);
    void *units = cur ? FN(K_LIB_FLOOR_UNIT_LIST, void *, void *, const void *)(cur, NULL) : NULL;
    int un = list_count(units);
    void *renderer = singleton_behavior(K_UI_CHARACTER_RENDERER_SLOT);
    for (int i = 0; i < un; i++) {
        void *u = FN(K_STAGE_CREATE_LIBRARIAN, void *, void *, int, const void *)(stage, i, NULL);
        if (!u) continue;
        FN(K_UNIT_ON_WAVE_START, void, void *, const void *)(u, NULL);
        void *emotion = FN(K_UNIT_GET_EMOTION_DETAIL, void *, void *, const void *)(u, NULL);
        FN(K_EMOTION_SET_LEVEL, void, void *, int, const void *)(emotion, s_phase + 1 < 5 ? s_phase + 1 : 5, NULL);
        FN(K_SLOT_RECOVER_PLAY_POINT, int, void *, int, const void *)(field(u, F_UNIT_CARD_SLOT_DETAIL), 5, NULL);
        FN(K_ALLY_DRAW_CARDS, void, void *, int, const void *)(field(u, F_UNIT_ALLY_CARD_DETAIL), 6, NULL);
        set_portrait(renderer, u, i);
        void *view = field(u, F_UNIT_VIEW);
        if (view) FN(K_UNIT_VIEW_CHANGE_SCALE, void, void *, int, const void *)(view, MAP_SIZE_L, NULL);
    }
    map_change(map_active);
    for (int i = 1; i < s_remains_count; i++) s_remains[i - 1] = s_remains[i];
    s_remains_count--;
    FN(K_BATTLEOBJMGR_INIT_UI, void, void *, const void *)(bom, NULL);
    LOG("[mod finnal-battle] floor %d in, %d floors left", s_current_floor, s_remains_count);
}

// PassiveAbility_240028_Finnal.SetCards: the Crying Children's hand is replaced by the Finnal cards of their phase.
static void add_card(void *passive, int id) {
    FN(K_PASSIVE_CRYING_ADD_CARD, void, void *, int, const void *)(passive, id, NULL);
}

static void crying_cards_run(uint64_t *r, int p) {
    (void)p;
    void *passive = (void *)r[19];
    void *unit = field(passive, F_PASSIVE_OWNER);
    int id = unit_id(unit);
    if (!id) return;
    void *cards = field(unit, F_UNIT_ALLY_CARD_DETAIL);
    if (!cards) return;
    FN(K_ALLY_EXHAUST_CARDS, void, void *, const void *)(cards, NULL);
    int pick = FN(K_RANDOM_VALUE_FOR_PROB, float, const void *)(NULL) < 0.5f ? 1 : 0;
    if (id == 42001) {
        *(int *)((uintptr_t)passive + F_PASSIVE_DICE_ADDER) = 2;
        add_card(passive, 508003);
        add_card(passive, 508004);
        add_card(passive, pick ? 508003 : 508004);
    } else if (id == 42101) {
        *(int *)((uintptr_t)passive + F_PASSIVE_DICE_ADDER) = 3;
        add_card(passive, 508002);
        add_card(passive, 508003);
        add_card(passive, 508004);
        add_card(passive, 508005);
    } else {
        *(int *)((uintptr_t)passive + F_PASSIVE_DICE_ADDER) = 4;
        add_card(passive, 508001);
        add_card(passive, 508002);
        add_card(passive, 508002);
        add_card(passive, pick ? 508003 : 508004);
        add_card(passive, 508005);
    }
    LOG("[mod finnal-battle] crying children %d: Finnal card set", id);
}

static void on_crying_cards(uint64_t *r, int p) {
    if (!finnal_stage_active()) return;
    dm_mod_gate_run(r, p, crying_cards_run);
}

// Enemies past the fifth share index 0's FormationPosition, so each needs its own copy before PosShuffle can move it.
static void clone_formation(void *unit) {
    void *src = field(unit, F_UNIT_FORMATION);
    if (!src) return;
    void *klass = *(void **)src;
    if (!klass) return;
    void *dst = FN(K_OBJECT_NEW, void *, const void *)(klass);
    if (!dst) { LOG("[RED] [mod finnal-battle] could not clone a formation position"); return; }
    memcpy((uint8_t *)dst + 0x10, (uint8_t *)src + 0x10, 0x20);
    field_set(unit, F_UNIT_FORMATION, dst);
}

static void change_formation_pos(void *formation, int x, int y) {
    uint64_t packed = (uint64_t)(uint32_t)x | ((uint64_t)(uint32_t)y << 32);
    FN(K_FORMATION_CHANGE_POS, void, void *, uint64_t)(formation, packed);
}

// EnemyTeamStageManager_UltimaAgain.PosShuffle
static void pos_shuffle(int phase, int scatter) {
    void *units[MAX_UNITS];
    int n = snapshot(unit_list(objects(), FACTION_ENEMY, 1), units, MAX_UNITS);
    if (n <= 0) return;
    int grid = !scatter && phase != 7 && phase != 9 && phase != 11;

    if (grid) {
        if (n <= 1) {
            for (int i = 0; i < n; i++) {
                void *f = field(units[i], F_UNIT_FORMATION);
                if (f) change_formation_pos(f, 11, 0);
            }
            return;
        }
        // Spread the whole wave over the field: the square grid that maximizes the smallest
        // distance for n points, x over 1..24 and y over 12..-12, odd rows shifted half a step.
        int cols = (int)ceilf(sqrtf((float)n));
        if (cols > n) cols = n;
        int rows = (n + cols - 1) / cols;
        float xstep = cols > 1 ? 23.0f / (float)(cols - 1) : 0.0f;
        for (int i = 0; i < n; i++) {
            int c = i % cols, rr = i / cols;
            float x = cols > 1 ? 1.0f + (float)c * xstep : 12.0f;
            if ((rr & 1) && cols > 1) x += xstep / 2.0f;
            int y = rows > 1 ? (int)lroundf(12.0f - (float)rr * 24.0f / (float)(rows - 1)) : 0;
            int px = (int)lroundf(x);
            if (px > 24) px = 24;
            void *f = field(units[i], F_UNIT_FORMATION);
            if (f) change_formation_pos(f, px, y);
        }
        LOG("[mod finnal-battle] PosShuffle grid: %d enemies (%dx%d)", n, cols, rows);
        return;
    }

    int xs[MAX_UNITS], ys[MAX_UNITS];
    int cur = 0, loop = 0, maxit = 65536 * n, min_dist = 16;
    while (cur < n && loop < maxit) {
        int xp = FN(K_RANDOM_RANGE, int, int, int)(1, 26);
        int yp = FN(K_RANDOM_RANGE, int, int, int)(-12, 12);
        if (cur == 0) { xs[0] = xp; ys[0] = yp; cur++; continue; }
        int ok = 1;
        for (int i = 0; i < cur; i++) {
            float dx = (float)(xs[i] - xp), dy = (float)(ys[i] - yp);
            if (sqrtf(dx * dx + dy * dy) < (float)min_dist) { ok = 0; break; }
        }
        if (ok) { xs[cur] = xp; ys[cur] = yp; cur++; }
        loop++;
        if (loop == 8192 || loop == 16384 || loop == 32768) min_dist /= 2;
    }
    while (cur < n) {
        xs[cur] = FN(K_RANDOM_RANGE, int, int, int)(1, 26);
        ys[cur] = FN(K_RANDOM_RANGE, int, int, int)(-12, 12);
        cur++;
    }
    for (int i = 0; i < n; i++) {
        void *f = field(units[i], F_UNIT_FORMATION);
        if (f) change_formation_pos(f, xs[i], ys[i]);
    }
    LOG("[mod finnal-battle] PosShuffle scatter: %d enemies", n);
}

static void spawn_phase(void *bom, int phase) {
    void *stage = singleton(K_STAGECONTROLLER_INSTANCE_SLOT);
    if (!stage) { LOG("[RED] [mod finnal-battle] could not resolve StageController"); return; }
    s_unit_id_count = 0;
    int pluto_off = setting("DM_MOD_FINNAL_PLUTOOFF", 0);
    int slot = 0, benched = 0, spawned = 0;
    for (int k = 0; k < k_phases[phase - 1].count; k++) {
        int id = k_phases[phase - 1].ids[k];
        if (phase == 9 && pluto_off && (id == 1309011 || id == 1309021)) continue;
        FN(K_STAGE_ADD_NEW_UNIT, void *, void *, int, int, int, int, const void *)(stage, FACTION_ENEMY, id, slot, enemy_height(id), NULL);
        void *unit = FN(K_BATTLEOBJMGR_GET_UNIT_WITH_INDEX, void *, void *, int, int, const void *)(bom, FACTION_ENEMY, slot, NULL);
        if (!unit) { LOG("[RED] [mod finnal-battle] no unit at index %d after adding enemy %d", slot, id); continue; }
        void *passives = field(unit, F_UNIT_PASSIVE_DETAIL);
        replace_passives(unit);
        for (size_t j = 0; j < sizeof k_passive_neutralize / sizeof k_passive_neutralize[0]; j++)
            neutralize_passive(unit, k_passive_neutralize[j].probe, k_passive_neutralize[j].base, k_passive_neutralize[j].id);
        FN(K_PASSIVE_ON_CREATED, void, void *, const void *)(passives, NULL);
        FN(K_PASSIVE_ON_UNIT_CREATED, void, void *, const void *)(passives, NULL);
        FN(K_PASSIVE_ON_WAVE_START, void, void *, const void *)(passives, NULL);
        void *emotion = FN(K_UNIT_GET_EMOTION_DETAIL, void *, void *, const void *)(unit, NULL);
        FN(K_EMOTION_SET_LEVEL, void, void *, int, const void *)(emotion, phase + 1 < 5 ? phase + 1 : 5, NULL);
        FN(K_SLOT_RECOVER_PLAY_POINT, int, void *, int, const void *)(field(unit, F_UNIT_CARD_SLOT_DETAIL), 5, NULL);
        FN(K_ALLY_DRAW_CARDS, void, void *, int, const void *)(field(unit, F_UNIT_ALLY_CARD_DETAIL), 4, NULL);
        if (id == 42101 || id == 42201) {
            void *skin = make_string(id == 42101 ? "TheCryingChildren_Damaged_1" : "TheCryingChildren_Damaged_2");
            void *view = field(unit, F_UNIT_VIEW);
            if (skin && view) FN(K_UNIT_VIEW_CHANGE_SKIN, void, void *, void *, const void *)(view, skin, NULL);
            FN(K_UNIT_LOSE_HP, void, void *, int, const void *)(unit, 60, NULL);
        }
        if (id == 42005 || id == 42006 || id == 42007 || id == 42008) crying_edit(unit, id);
        spawned++;
        if (slot == STANDING_SLOTS && !benched) {
            benched = 1;
            void *first = FN(K_BATTLEOBJMGR_GET_UNIT_WITH_INDEX, void *, void *, int, int, const void *)(bom, FACTION_ENEMY, 1, NULL);
            if (first) *(int *)((uint8_t *)first + F_UNIT_INDEX) = 0;
            slot = 1;
        } else if (benched) *(int *)((uint8_t *)unit + F_UNIT_INDEX) = 0;
        else slot++;
        clone_formation(unit);
        remember_unit_id(unit, id);
    }
    LOG("[mod finnal-battle] wave %d: %d of %d enemies added", phase, spawned, k_phases[phase - 1].count);
}

// CheckPhaseFinnal's post-shuffle pass: scale each enemy, map the first five to indices 0-4 / portraits 5-9 (the rest
// to index 0 / portrait 5), and blink them onto their shuffled cells.
static void layout_phase(int phase) {
    pos_shuffle(phase, setting("DM_MOD_FINNAL_SCATTER", 0));
    void *bom = objects();
    void *renderer = singleton_behavior(K_UI_CHARACTER_RENDERER_SLOT);
    if (!renderer) LOG("[RED] [mod finnal-battle] could not resolve UICharacterRenderer");
    void *list = unit_list(bom, FACTION_ENEMY, 0);
    int n = list_count(list), standing = 0;
    for (int k = 0; k < n; k++) {
        void *unit = list_get(list, k);
        if (!unit) continue;
        void *view = field(unit, F_UNIT_VIEW);
        if (view) FN(K_UNIT_VIEW_CHANGE_SCALE, void, void *, int, const void *)(view, MAP_SIZE_L, NULL);
        if (standing <= STANDING_SLOTS) {
            *(int *)((uint8_t *)unit + F_UNIT_INDEX) = standing;
            set_portrait(renderer, unit, standing + 5);
            standing++;
        } else {
            *(int *)((uint8_t *)unit + F_UNIT_INDEX) = 0;
            set_portrait(renderer, unit, 5);
        }
        void *move = field(unit, F_UNIT_MOVE_DETAIL);
        if (move) FN(K_UNIT_RETURN_TO_FORMATION, void, void *, int, const void *)(move, 1, NULL);
    }
    LOG("[mod finnal-battle] arranged %d enemies", n);
    log_arrow_state();
}

// EnemyTeamStageManager_UltimaAgain.CleanUp, run at every round end: drop the dead (or park them at the last standing
// index from phase 7 on), refresh the standing indices and portraits, reshuffle, and rebuild the hex map, camera and
// battle UI for the next round.
static void cleanup_layout(void *bom, int phase) {
    int pseudo = phase >= 7;
    void *renderer = singleton_behavior(K_UI_CHARACTER_RENDERER_SLOT);
    void *units[MAX_UNITS];
    int n = snapshot(unit_list(bom, FACTION_ENEMY, 0), units, MAX_UNITS);
    int standing = 0, removed = 0, parked = 0;
    for (int k = 0; k < n; k++) {
        void *u = units[k];
        if (!u) continue;
        if (FN(K_UNIT_IS_DEAD, int, void *, const void *)(u, NULL) & 1) {
            if (pseudo) {
                *(int *)((uint8_t *)u + F_UNIT_INDEX) = STANDING_SLOTS;
                parked++;
            } else {
                FN(K_BATTLEOBJMGR_UNREGISTER, void, void *, void *, const void *)(bom, u, NULL);
                removed++;
            }
        } else if (standing < STANDING_SLOTS || (!pseudo && standing == STANDING_SLOTS)) {
            *(int *)((uint8_t *)u + F_UNIT_INDEX) = standing;
            set_portrait(renderer, u, standing + 5);
            standing++;
        } else {
            *(int *)((uint8_t *)u + F_UNIT_INDEX) = 0;
            set_portrait(renderer, u, 5);
        }
    }
    pos_shuffle(phase, setting("DM_MOD_FINNAL_SCATTER", 0));
    void *map = singleton_behavior(K_HEXAGONAL_MAP_SLOT);
    if (map) {
        FN(K_HEX_RESET_MAP, void, void *, const void *)(map, NULL);
        FN(K_HEX_ON_ROUND_START, void, void *, const void *)(map, NULL);
    }
    void *cam = singleton_behavior(K_BATTLE_CAM_SLOT);
    if (cam) FN(K_CAM_RESET, void, void *, const void *)(cam, NULL);
    FN(K_BATTLEOBJMGR_INIT_UI, void, void *, const void *)(bom, NULL);
    LOG("[mod finnal-battle] round cleanup: %d dead (%d removed, %d parked), %d standing", removed + parked, removed, parked, standing);
    log_arrow_state();
}

static void round_end_run(uint64_t *r, int param) {
    (void)r; (void)param;
    if (!main_base()) return;
    void *bom = objects();
    if (!bom) return;
    check_floor();
    if (s_phase == 5) crying_takeover();
    cleanup_layout(bom, s_phase);
    if (list_count(unit_list(bom, FACTION_ENEMY, 1)) > 0) return;
    s_phase++;
    LOG("[mod finnal-battle] starting wave %d", s_phase);
    if (s_phase > LAST_WAVE) {
        s_finished = 1;
        LOG("[mod finnal-battle] the last wave is cleared, the stage can finish");
        return;
    }
    void *players[MAX_UNITS];
    int np = snapshot(unit_list(bom, FACTION_PLAYER, 1), players, MAX_UNITS);
    for (int i = 0; i < np; i++)
        if (players[i]) refill_librarian(players[i]);
    spawn_phase(bom, s_phase);
    layout_phase(s_phase);
    FN(K_BATTLEOBJMGR_INIT_UI, void, void *, const void *)(bom, NULL);
    LOG("[mod finnal-battle] wave %d ready: %d enemies, %d librarians", s_phase, list_count(unit_list(bom, FACTION_ENEMY, 1)), np);
}

static void on_manager_created(uint64_t *r, int p) {
    (void)p;
    if (!mod_enabled() || !main_base()) return;
    if (!string_is((void *)r[19], "UltimaAgain")) return;
    s_mgr = (void *)r[21];
    s_string_klass = *(void **)r[19];
    s_phase = 0;
    s_finished = 0;
    LOG("[mod finnal-battle] stage manager %p created for UltimaAgain", s_mgr);
}

static void wave_start_run(uint64_t *r, int p) {
    (void)r; (void)p;
    floors_setup();
}

static void on_wave_start(uint64_t *r, int p) {
    if (!s_mgr || (void *)r[0] != s_mgr) return;
    s_phase = 0;
    s_finished = 0;
    s_angela = 0;
    s_last_phase = 0;
    s_crying_taken = 0;
    LOG("[mod finnal-battle] battle start: ChildImmobilizeNerf=%d ScatterMode=%d PlutoOff=%d DiceSpeedUp=%d HeadMode=%d XiaoNullStart=%d XiaoNullCooldown=%d",
        setting("DM_MOD_FINNAL_CHILDNERF", 0), setting("DM_MOD_FINNAL_SCATTER", 0), setting("DM_MOD_FINNAL_PLUTOOFF", 0), setting("DM_MOD_FINNAL_DICESPEEDUP", 1),
        setting("DM_MOD_FINNAL_HEADMODE", 0), setting("DM_MOD_FINNAL_XIAONULLSTART", 0), setting("DM_MOD_FINNAL_XIAONULLCOOLDOWN", 1));
    dm_mod_gate_run(r, p, wave_start_run);
}

static void on_round_end_last(uint64_t *r, int p) {
    if (!s_mgr || (void *)r[0] != s_mgr) return;
    dm_mod_gate_run(r, p, round_end_run);
}

static void on_is_stage_finishable(uint64_t *r, int p) {
    (void)p;
    if (!s_mgr || (void *)r[0] != s_mgr) return;
    r[0] = (uint64_t)s_finished;
}

static void on_emotion_coin_slot(uint64_t *r, int enemy) {
    if (!s_mgr) return;
    int array = enemy ? 22 : 23, index = enemy ? 26 : 20;
    uint32_t size = *(const uint32_t *)((uintptr_t)r[array] + F_LIST_SIZE);
    if (size && (uint32_t)r[index] >= size) r[index] = size - 1;
}

// Dice Speed Up: the PC mod's Harmony postfix on RencounterManager.StartRencounter (SetNodelay(true)). The gate sits
// right after StartRencounter overwrites _bNoDelay, and only in the Finnal stage, which StageController still names.
static void rencounter_start_run(uint64_t *r, int p) {
    (void)p;
    FN(K_RENCOUNTER_SET_NODELAY, void, void *, int, const void *)((void *)r[19], 1, NULL);
}

static void on_rencounter_start(uint64_t *r, int p) {
    if (!s_mgr || !main_base()) return;
    if (!setting("DM_MOD_FINNAL_DICESPEEDUP", 1)) return;
    void *stage = singleton(K_STAGECONTROLLER_INSTANCE_SLOT);
    if (!stage || field(stage, F_STAGE_ENEMY_MANAGER) != s_mgr) return;
    dm_mod_gate_run(r, p, rencounter_start_run);
}

// Xiao's powernull (PassiveAbility_150238): the vanilla countdown already does the work, so the settings only replace
// its numbers, as the Finnal passives do: at OnWaveStart's ret (param 0, x0 = the passive) the start, and right after
// the post-powernull store (param 1, x19 = the passive) the cooldown. -1 means never.
static void on_xiao_powernull(uint64_t *r, int p) {
    if (!finnal_stage_active()) return;
    int n = p == 0 ? setting("DM_MOD_FINNAL_XIAONULLSTART", 0) : setting("DM_MOD_FINNAL_XIAONULLCOOLDOWN", 1);
    *(int *)((uintptr_t)(p == 0 ? r[0] : r[19]) + F_PASSIVE_PATTERN_COUNT) = n < 0 ? 0x7FFFFFFF : n + 1;
}

// Hardmode Head: the Finnal passives replace the Head's and Claw's round-start draw and light with 8 and 12; the host
// changes the argument of the vanilla calls (param even: draw, odd: light).
static void on_head_regen(uint64_t *r, int p) {
    if (!finnal_stage_active() || setting("DM_MOD_FINNAL_HEADMODE", 0) < 2) return;
    r[1] = (p & 1) ? 12 : 8;
}

// The Head's and Claw's wave start sets the owner's HP back to its maximum (the vanilla method's own tail call only
// turns the stat numbers off): x19 = the passive.
static void head_wave_run(uint64_t *r, int p) {
    (void)p;
    void *owner = field((void *)r[19], F_PASSIVE_OWNER);
    if (!owner) return;
    FN(K_UNIT_SET_HP, void, void *, int, const void *)(owner, FN(K_UNIT_GET_MAX_HP, int, void *, const void *)(owner, NULL), NULL);
}

static void on_head_wave(uint64_t *r, int p) {
    if (!finnal_stage_active()) return;
    dm_mod_gate_run(r, p, head_wave_run);
}

// The map override passives' Finnal versions empty the write that shifts the wave's emotion total bonus
// (emotionTotalBonus = ±emotionTotalCoinNumber): at the store, the value register is set back to the field's
// current value, so the store rewrites it unchanged. x8 holds the team at every site.
static const int k_map_bonus_regs[] = { 9, 9, 9, 9, 10 };  // 150036, 150037, 230124, 1300001, 151139

static void on_map_bonus(uint64_t *r, int p) {
    if (!finnal_stage_active() || (unsigned)p >= sizeof k_map_bonus_regs / sizeof k_map_bonus_regs[0] || !r[8]) return;
    r[k_map_bonus_regs[p]] = (uint32_t)*(const int *)((uintptr_t)r[8] + 0x40);
}

static int any_enemy_has_passive(uintptr_t probe) {
    void *units[MAX_UNITS];
    int n = snapshot(unit_list(objects(), FACTION_ENEMY, 1), units, MAX_UNITS);
    for (int i = 0; i < n; i++) {
        void *passives[MAX_UNITS];
        int np = units[i] ? snapshot(field(field(units[i], F_UNIT_PASSIVE_DETAIL), F_PASSIVE_DETAIL_LIST), passives, MAX_UNITS) : 0;
        for (int k = 0; k < np; k++)
            if (passives[k] && passive_has_override(passives[k], probe)) return 1;
    }
    return 0;
}

// The manager's phase-5 targeting overrides (the base methods return false; the gates are on their ret and set x0):
// param 0 BlockEnemyAggroChange and 1 HideEnemyTarget while a Crying child with 240428 is on the field, 2
// IsHideDiceAbilityInfo with 240328.
static void on_manager_target(uint64_t *r, int p) {
    if (!s_mgr || !main_base() || s_phase != 5) return;
    if (any_enemy_has_passive(p == 2 ? 0x270D5A0 : 0x270D5C0)) r[0] = 1;
}

// EnemyTeamStageManager_UltimaAgain.PhaseMapCheck, the map part (its dialogs, themes and map-manager swaps are not
// ported): each phase sets the stage's map info and some bring that map in. 6 and 8 fall through to the default.
static void phase_map_check(int phase) {
    if (s_last_phase == phase) return;
    s_last_phase = phase;
    void *stage = singleton(K_STAGECONTROLLER_INSTANCE_SLOT);
    if (!stage) return;
    void *model = FN(K_STAGE_GET_STAGE_MODEL, void *, void *, const void *)(stage, NULL);
    void *scene = singleton_behavior(K_BATTLE_SCENE_ROOT_SLOT);
    if (!model) return;
    if (phase != 10 && phase != 12) *(int *)((uint8_t *)stage + F_STAGE_TYPE) = 0;  // StageType.Invitation
    int map = -1, special = 0, sephirah = 0;
    switch (phase) {
        case 4: map = 0; break;
        case 5: map = 1; special = 1; break;
        case 7: map = 2; special = 1; break;
        case 9: sephirah = 1; break;
        case 10: map = 4; special = 1; break;
        case 11: map = 5; break;
        case 12: case 13: sephirah = 1; break;
        default: break;
    }
    FN(K_SET_MAP_INFO, void, void *, int, const void *)(model, map, NULL);
    if (special && scene) {
        void *name = FN(K_GET_MAP_INFO, void *, void *, const void *)(model, NULL);
        int ok = name ? FN(K_CHANGE_SPECIAL_MAP, int, void *, void *, int, int, const void *)(scene, name, 1, 1, NULL) : -1;
        void *cur = field(scene, F_SCENE_CURRENT_MAP);
        LOG("[mod finnal-battle] phase %d special map %d ok=%d current %p bgm %d", phase, map, ok, cur, cur ? list_count(field(cur, F_MAP_BGM)) : 0);
    } else if (sephirah && scene) {
        FN(K_CHANGE_SEPHIRAH_MAP, void, void *, int, int, const void *)(scene, s_current_floor, 1, NULL);
    }
    if (phase == 10 || phase == 12 || phase == 13) {
        *(int *)((uint8_t *)stage + F_STAGE_TYPE) = 1;  // StageType.Creature
        void *sound = singleton_behavior(K_BATTLE_SOUND_SLOT);
        if (sound && phase == 10) FN(K_BS_CHANGE_BLACK_SILENCE, void, void *, const void *)(sound, NULL);
        else if (sound) FN(K_BS_CHANGE_FINAL_BINAH, void, void *, int, const void *)(sound, 0, NULL);
    }
    if (phase == 5) crying_takeover();
    LOG("[mod finnal-battle] phase %d map %d", phase, map);
}

static void round_start_run(uint64_t *r, int p) {
    (void)r; (void)p;
    phase_map_check(s_phase);
}

static void on_round_start(uint64_t *r, int p) {
    if (!s_mgr || (void *)r[0] != s_mgr) return;
    dm_mod_gate_run(r, p, round_start_run);
}

__attribute__((constructor)) static void mod_finnal_battle_attach(void) {
    gate_obs_set(MODGATE_FINNAL_BATTLE_MANAGER_CREATED, on_manager_created);
    gate_obs_set(MODGATE_FINNAL_BATTLE_WAVE_START, on_wave_start);
    gate_obs_set(MODGATE_FINNAL_BATTLE_ROUND_START, on_round_start);
    gate_obs_set(MODGATE_FINNAL_BATTLE_ROUND_END_LAST, on_round_end_last);
    gate_obs_set(MODGATE_FINNAL_BATTLE_IS_STAGE_FINISHABLE, on_is_stage_finishable);
    gate_obs_set(MODGATE_FINNAL_BATTLE_EMOTION_COIN_SLOT, on_emotion_coin_slot);
    gate_obs_set(MODGATE_FINNAL_BATTLE_RENCOUNTER_START, on_rencounter_start);
    gate_obs_set(MODGATE_FINNAL_BATTLE_XIAO_POWERNULL, on_xiao_powernull);
    gate_obs_set(MODGATE_FINNAL_BATTLE_HEAD_REGEN, on_head_regen);
    gate_obs_set(MODGATE_FINNAL_BATTLE_HEAD_WAVE, on_head_wave);
    gate_obs_set(MODGATE_FINNAL_BATTLE_CRYING_CARDS, on_crying_cards);
    gate_obs_set(MODGATE_FINNAL_BATTLE_MAP_BONUS, on_map_bonus);
    gate_obs_set(MODGATE_FINNAL_BATTLE_MANAGER_TARGET, on_manager_target);
}
