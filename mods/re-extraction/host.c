// Mod "re-extraction": qzwxecrv's Re-Extraction (Steam Workshop 2748648361), as host callbacks on observation gates.
// The PC mod is one Harmony prefix on LevelUpUI.OnClickHide: with Ctrl held, a click on the pick UI's Hide button re-rolls the emotion coins of every alive player unit and calls
//   StageController.Instance.GetCurrentStageFloorModel().StartPickEmotionCard() again, so the Abnormality Pages offered are drawn anew. Here the key is the mods' special button (mods/README.md): R3, or Alt in Touchscreen Mode:
//   update_pre  LevelUpUI.Update entry (x0 = the LevelUpUI, once a frame while the UI is active): on a new press of R3 or Alt (dm_mod_keys / dm_mod_special, every input source: physical controller, touch pad, keyboard, Touchscreen Mode's Alt key)
//               while the Abnormality Page pick is showing and nothing is picked yet, re-roll and start the pick again
//   pick_pre    StageLibraryFloorModel.StartPickEmotionCard entry (x0 = the floor model): remembered, to start the pick again from update_pre
// Before the pick starts again, the pick screen's background loop (LevelUpUI._loopSound) is released and cleared: the game only releases it on a pick or on hiding, so a re-roll used to leave the old loop playing for about a minute.
// The re-roll is the PC mod's: for each alive unit of the player's faction with n coins in emotionDetail.totalEmotionCoins, a random number from 1 to n of them become positive and the rest negative.
// The PC mod fills the list with two shared coin objects; here the coins already in the list change their type in place (EmotionCoin._coinType), so nothing is allocated on the managed heap.
// Off by default: DM_MOD_REEXTRACTION=1 turns the callbacks on (the launcher's Mods > Re-Extraction switch, or env.txt). The gates are always in the code and pass through while it is off.
#include "dm.h"
#include "dm_input.h"
#include "hle_mods_gen.h"
#include <math.h>

void dm_mod_gate_run(uint64_t *regs, int param, void (*fn)(uint64_t *, int));

#define K_LEVELUPUI_GET_ISENABLED 0x1E1CD30u       // LevelUpUI.get_IsEnabled
#define K_STAGELIBFLOOR_START_PICK_EMOTION_CARD 0x1D209E0u
#define K_BATTLEOBJMGR_GET_INSTANCE 0x28807A0u     // BattleObjectManager.get_instance
#define K_BATTLEOBJMGR_GET_ALIVE_LIST_FACTION 0x2885570u
#define K_BATTLEUNIT_GET_EMOTIONDETAIL 0x1EEFAA0u  // BattleUnitModel.get_emotionDetail
#define K_BATTLEEFFECTSOUND_RELEASE 0x1E8B5D0u     // BattleEffectSound.Release
#define K_INPUT_GET_MOUSE_POSITION 0x3530A20u      // UnityEngine.Input.get_mousePosition
#define K_INPUT_GET_MOUSE_BUTTON 0x3530660u        // UnityEngine.Input.GetMouseButton
#define K_TRANSFORM_GET_PARENT 0x19BC440u          // UnityEngine.Transform.get_parent
#define K_TRANSFORM_TRANSFORM_POINT 0x19BF340u     // UnityEngine.Transform.TransformPoint
#define K_CANVAS_GET_WORLD_CAMERA 0x34FF780u       // UnityEngine.Canvas.get_worldCamera
#define K_WORLD_TO_SCREEN 0x34FDEE0u               // UnityEngine.RectTransformUtility.WorldToScreenPoint
#define K_RECTTRANSFORM_GET_RECT 0x19BA1B0u        // UnityEngine.RectTransform.get_rect

#define FACTION_PLAYER 1                           // Faction: Enemy 0, Player 1
#define F_LEVELUPUI_LOOP_SOUND 0x130               // LevelUpUI._loopSound (BattleEffectSound): the pick screen's background loop
#define F_LEVELUPUI_SELECTED_CARD 0x158            // LevelUpUI.selectedCard (bool): a page has been picked
#define F_LEVELUPUI_IS_EGO 0x159                   // LevelUpUI._isEgo (bool): the EGO pick, not the Abnormality Page pick
#define F_LEVELUPUI_CANVAS 0x138                   // LevelUpUI._canvas (the pick UI's canvas, for its scale factor)
#define F_LEVELUPUI_BAR_CONTENT 0x178              // LevelUpUI.rect_BarContent (RectTransform): the emotion bar's content
#define F_EMOTIONDETAIL_TOTAL_COINS 0x18           // BattleUnitEmotionDetail.totalEmotionCoins (List<EmotionCoin>)
#define F_COIN_TYPE 0x10                           // EmotionCoin._coinType: Positive 0, Negative 1
#define F_LIST_ITEMS 0x10
#define F_LIST_SIZE 0x18
#define F_ARRAY_DATA 0x20
#define COIN_POSITIVE 0
#define COIN_NEGATIVE 1

typedef struct { float x, y, z; } dm_vec3_t;    // UnityEngine.Vector3 (an HFA: s0-s2)
typedef struct { float x, y; } dm_vec2_t;       // UnityEngine.Vector2 (an HFA: s0-s1)
typedef struct { float x, y, w, h; } dm_rect_t;  // UnityEngine.Rect (an HFA: s0-s3)
typedef struct { uint32_t id; float x, y; } dm_touch_t;   // front.h dm_touch: normalized [0,1), origin top left
int dm_touchscreen_mode(void);
int dm_touch_get(dm_touch_t *out, int max);
#define K_TMP_SET_TEXT 0x20690D0u                 // TMPro.TMP_Text.set_text
#define K_INT_TO_STRING 0x2CEB9B0u                 // System.Int32.ToString (its this is a pointer to the value)
#define K_RECT_SET_ANCHORED_POSITION 0x19BA690u    // UnityEngine.RectTransform.set_anchoredPosition
#define K_SCREEN_GET_WIDTH 0x17F6530u              // UnityEngine.Screen.get_width
#define K_SCREEN_GET_HEIGHT 0x17F6570u             // UnityEngine.Screen.get_height
#define F_LEVELUPUI_POS_TEXT 0x180
#define F_LEVELUPUI_NEG_TEXT 0x188
#define F_LEVELUPUI_BAR_TRAVEL 400.0f              // the bar content's y = (0.5 - positive ratio) * 400, as LevelUpUI lays it out
#define BAR_HIT_MARGIN 70.0f                      // screen pixels a press may miss the thin bar track by (a fingertip is ~40-60 wide)

static uint8_t *s_main;
static void *s_floor;        // the StageLibraryFloorModel of the last StartPickEmotionCard
static int s_r3_down;        // the special button (R3, or Alt in Touchscreen Mode) as the last update_pre saw it
static uint64_t s_rng;
static int g_hits[3];
static int first_hits(int which) { return g_hits[which]++ < 4; }

// main's image start, so main + RVA is the game function
static uint8_t *main_base(void) {
    if (!s_main)
        for (int i = 0; i < g_nmod; i++)
            if (!strcmp(g_mod[i].name, "main") && !g_mod[i].nro) { s_main = g_mod[i].base; break; }
    return s_main;
}

#define FN(rva, ret, ...) ((ret (*)(__VA_ARGS__))(s_main + (rva)))

static void *field(void *self, uintptr_t off) { return self ? *(void *const *)((uintptr_t)self + off) : NULL; }
static int field_int(void *self, uintptr_t off) { return self ? *(const int *)((uintptr_t)self + off) : 0; }
static int field_bool(void *self, uintptr_t off) { return self ? *(const uint8_t *)((uintptr_t)self + off) != 0 : 0; }
static int list_count(void *list) { return field_int(list, F_LIST_SIZE); }
static void *list_get(void *list, int index) {
    void *items = field(list, F_LIST_ITEMS);
    if (!items || index < 0 || index >= list_count(list)) return NULL;
    return *(void *const *)((uintptr_t)items + F_ARRAY_DATA + sizeof(void *) * (size_t)index);
}

static uint32_t rnd(uint32_t n) {   // xorshift64*, seeded from the clock at the first use
    if (!s_rng) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); s_rng = ((uint64_t)ts.tv_sec << 30) ^ (uint64_t)ts.tv_nsec ^ 0x9E3779B97F4A7C15ull; }
    s_rng ^= s_rng >> 12; s_rng ^= s_rng << 25; s_rng ^= s_rng >> 27;
    return (uint32_t)(((s_rng * 0x2545F4914F6CDD1Dull) >> 32) % n);
}

// How many of a unit's coins are positive: the first ones, the rest negative
static void set_coin_split(void *coins, int positives) {
    int count = list_count(coins);
    if (positives < 0) positives = 0;
    if (positives > count) positives = count;
    for (int k = 0; k < count; k++) {
        void *coin = list_get(coins, k);
        if (coin) *(int *)((uintptr_t)coin + F_COIN_TYPE) = k < positives ? COIN_POSITIVE : COIN_NEGATIVE;
    }
}

// The PC mod's loop: positives = 1 + Random.Next(0, count), the first ones of the list; the rest negative
static int reroll_coins(void) {
    void *manager = FN(K_BATTLEOBJMGR_GET_INSTANCE, void *, const void *)(NULL);
    if (!manager) return 0;
    void *units = FN(K_BATTLEOBJMGR_GET_ALIVE_LIST_FACTION, void *, void *, int, const void *)(manager, FACTION_PLAYER, NULL);
    int n = list_count(units), changed = 0;
    for (int i = 0; i < n; i++) {
        void *unit = list_get(units, i);
        if (!unit) continue;
        void *detail = FN(K_BATTLEUNIT_GET_EMOTIONDETAIL, void *, void *, const void *)(unit, NULL);
        void *coins = field(detail, F_EMOTIONDETAIL_TOTAL_COINS);
        int count = list_count(coins);
        if (count <= 0) continue;
        set_coin_split(coins, 1 + (int)rnd((uint32_t)count));
        changed++;
    }
    return changed;
}

// Adjustable emotion bar: while the pick is open, dragging on the emotion bar sets how many of each unit's coins are
// positive (up: Awakening pages) or negative (down: Breakdown pages), and releasing starts the pick again. It replaces
// the R3 / Alt re-roll while its sub-setting is on.
static int s_bar_drag;
static float s_bar_start_y, s_bar_value;

static int adjustable_bar(void) {
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("DM_MOD_REEXTRACTION_ADJUSTABLEBAR");
        int want = v && v[0] == '1';
        on = want && dm_touchscreen_mode();
        LOG("[mod re-extraction] adjustable emotion bar %s (setting %s, touchscreen %s)", on ? "on" : "off", want ? "on" : "off", dm_touchscreen_mode() ? "on" : "off");
    }
    return on;
}

// The emotion bar track (rect_BarContent's parent) as a screen rectangle: the track's local rect corners are taken to
// world space and projected through the canvas camera (RectTransformUtility.WorldToScreenPoint, the canvas's own
// projection - the canvas is not necessarily an overlay one, where world units would already be pixels).
static int bar_rect(void *ui, float *left, float *bottom, float *right, float *top, int log) {
    void *canvas = field(ui, F_LEVELUPUI_CANVAS);
    void *content = field(ui, F_LEVELUPUI_BAR_CONTENT);
    if (!canvas || !content) {
        if (log) LOG("[mod re-extraction] bar: canvas %p content %p", canvas, content);
        return 0;
    }
    void *track = FN(K_TRANSFORM_GET_PARENT, void *, void *, const void *)(content, NULL);
    if (!track) {
        if (log) LOG("[mod re-extraction] bar: content %p has no parent", content);
        return 0;
    }
    dm_rect_t rc = FN(K_RECTTRANSFORM_GET_RECT, dm_rect_t, void *, const void *)(track, NULL);
    void *cam = FN(K_CANVAS_GET_WORLD_CAMERA, void *, void *, const void *)(canvas, NULL);
    dm_vec3_t lo = FN(K_TRANSFORM_TRANSFORM_POINT, dm_vec3_t, void *, dm_vec3_t, const void *)(track, (dm_vec3_t){ rc.x, rc.y, 0.0f }, NULL);
    dm_vec3_t hi = FN(K_TRANSFORM_TRANSFORM_POINT, dm_vec3_t, void *, dm_vec3_t, const void *)(track, (dm_vec3_t){ rc.x + rc.w, rc.y + rc.h, 0.0f }, NULL);
    dm_vec2_t a = FN(K_WORLD_TO_SCREEN, dm_vec2_t, void *, dm_vec3_t, const void *)(cam, lo, NULL);
    dm_vec2_t b = FN(K_WORLD_TO_SCREEN, dm_vec2_t, void *, dm_vec3_t, const void *)(cam, hi, NULL);
    *left = fminf(a.x, b.x);
    *right = fmaxf(a.x, b.x);
    *bottom = fminf(a.y, b.y);
    *top = fmaxf(a.y, b.y);
    if (log) LOG("[mod re-extraction] bar: track %p rect (%.1f,%.1f,%.1f,%.1f) cam %p screen %.0f..%.0f %.0f..%.0f", track, rc.x, rc.y, rc.w, rc.h, cam, *left, *right, *bottom, *top);
    return *right > *left && *top > *bottom;
}

static void bar_apply(void *ui, float value) {
    void *manager = FN(K_BATTLEOBJMGR_GET_INSTANCE, void *, const void *)(NULL);
    int units = 0;
    if (manager) {
        void *list = FN(K_BATTLEOBJMGR_GET_ALIVE_LIST_FACTION, void *, void *, int, const void *)(manager, FACTION_PLAYER, NULL);
        int n = list_count(list);
        for (int i = 0; i < n; i++) {
            void *unit = list_get(list, i);
            void *detail = unit ? FN(K_BATTLEUNIT_GET_EMOTIONDETAIL, void *, void *, const void *)(unit, NULL) : NULL;
            void *coins = field(detail, F_EMOTIONDETAIL_TOTAL_COINS);
            int count = list_count(coins);
            if (count <= 0) continue;
            set_coin_split(coins, (int)lroundf((float)count * (0.5f + value * 0.5f)));
            units++;
        }
    }
    void *loop = field(ui, F_LEVELUPUI_LOOP_SOUND);
    if (loop) {
        FN(K_BATTLEEFFECTSOUND_RELEASE, void, void *, const void *)(loop, NULL);
        *(void **)((uintptr_t)ui + F_LEVELUPUI_LOOP_SOUND) = NULL;
    }
    FN(K_STAGELIBFLOOR_START_PICK_EMOTION_CARD, void, void *, const void *)(s_floor, NULL);
    LOG("[mod re-extraction] bar %.2f: coins of %d unit(s) balanced, pick started again", value, units);
}

// System.Int32.ToString makes the managed string (its this is the address of the value), so nothing is formatted here
static void set_label(void *text, int value) {
    if (!text) return;
    void *str = FN(K_INT_TO_STRING, void *, void *, const void *)(&value, NULL);
    if (str) FN(K_TMP_SET_TEXT, void, void *, void *, const void *)(text, str, NULL);
}

// The bar as the drag has it now: the content's y from the positive ratio (as LevelUpUI lays it out) and both numbers
static void bar_show(void *ui, float value) {
    float ratio = 0.5f + value * 0.5f;
    void *content = field(ui, F_LEVELUPUI_BAR_CONTENT);
    if (content) {
        dm_vec2_t pos = { 0.0f, (0.5f - ratio) * F_LEVELUPUI_BAR_TRAVEL };
        FN(K_RECT_SET_ANCHORED_POSITION, void, void *, dm_vec2_t, const void *)(content, pos, NULL);
    }
    int pct = (int)lroundf(ratio * 100.0f);
    set_label(field(ui, F_LEVELUPUI_POS_TEXT), pct);
    set_label(field(ui, F_LEVELUPUI_NEG_TEXT), 100 - pct);
}

// The pointer and whether it is held: the first finger while a touch is down (normalized, converted to screen pixels),
// else the mouse.
static int pointer(float *x, float *y, int *touches) {
    dm_touch_t t[4];
    int n = dm_touch_get(t, 4);
    if (touches) *touches = n;
    if (n > 0) {
        float w = FN(K_SCREEN_GET_WIDTH, int, const void *)(NULL);
        float h = FN(K_SCREEN_GET_HEIGHT, int, const void *)(NULL);
        *x = t[0].x * w;
        *y = (1.0f - t[0].y) * h;   // a touch comes from the top, the screen's y from the bottom
        return 1;
    }
    dm_vec3_t mouse = FN(K_INPUT_GET_MOUSE_POSITION, dm_vec3_t, const void *)(NULL);
    *x = mouse.x; *y = mouse.y;
    return FN(K_INPUT_GET_MOUSE_BUTTON, int, int, const void *)(0, NULL) & 1;
}

// Once a frame while the pick UI updates: a press inside the emotion bar starts a drag, its vertical travel (half the
// bar's height = all Awakening or all Breakdown) sets the balance shown on the bar, and the release applies it.
static void bar_run(uint64_t *r, int p) {
    (void)p;
    if (!main_base() || !s_floor) return;
    void *ui = (void *)r[0];
    if (!ui) return;
    if (!(FN(K_LEVELUPUI_GET_ISENABLED, int, void *, const void *)(ui, NULL) & 1)) return;
    if (field_bool(ui, F_LEVELUPUI_SELECTED_CARD) || field_bool(ui, F_LEVELUPUI_IS_EGO)) return;
    static int frames, probes;
    frames++;
    int probe = probes < 40 && (frames < 5 || frames % 30 == 0);
    float left, bottom, right, top;
    int rect_ok = bar_rect(ui, &left, &bottom, &right, &top, probe);
    float x, y;
    int touches = 0;
    int held = pointer(&x, &y, &touches);
    if (probe) { LOG("[mod re-extraction] bar probe %d: rect ok %d %.0f..%.0f %.0f..%.0f pointer (%.0f,%.0f) held %d touches %d", probes, rect_ok, left, right, bottom, top, x, y, held, touches); probes++; }
    if (!rect_ok) return;
    if (!s_bar_drag) {
        // a finger is much wider than the bar's thin track: accept a press around it
        if (!held || x < left - BAR_HIT_MARGIN || x > right + BAR_HIT_MARGIN || y < bottom - BAR_HIT_MARGIN || y > top + BAR_HIT_MARGIN) return;
        s_bar_drag = 1;
        s_bar_start_y = y;
        s_bar_value = 0.0f;
        LOG("[mod re-extraction] bar drag starts at (%.0f,%.0f), bar x %.0f..%.0f y %.0f..%.0f", x, y, left, right, bottom, top);
        return;
    }
    float half = (top - bottom) * 0.5f;
    if (half > 0.0f) {
        // the game draws the bar content at (0.5 - positive ratio) * 400, so a positive ratio is lower on screen:
        // the drag is taken the same way (down = more Awakening) for the bar to follow the finger
        s_bar_value = (s_bar_start_y - y) / half;
        if (s_bar_value > 1.0f) s_bar_value = 1.0f;
        if (s_bar_value < -1.0f) s_bar_value = -1.0f;
    }
    bar_show(ui, s_bar_value);
    if (!held) {
        s_bar_drag = 0;
        bar_apply(ui, s_bar_value);
    }
}

static void update_run(uint64_t *r, int param) {
    (void)param;
    if (!main_base()) return;
    void *ui = (void *)r[0];
    if (!ui || !s_floor) return;
    if (!(FN(K_LEVELUPUI_GET_ISENABLED, int, void *, const void *)(ui, NULL) & 1)) return;   // the pick UI is not showing
    if (field_bool(ui, F_LEVELUPUI_SELECTED_CARD) || field_bool(ui, F_LEVELUPUI_IS_EGO)) return;   // a page is already picked, or it is the EGO pick
    // The game releases _loopSound when a page is picked (OnSelectPassive) or the UI hides; starting the pick again makes a new loop and overwrites the field, so the old loop would play on with nobody left to stop it. Release it first and clear the field
    void *loop = field(ui, F_LEVELUPUI_LOOP_SOUND);
    if (loop) {
        FN(K_BATTLEEFFECTSOUND_RELEASE, void, void *, const void *)(loop, NULL);
        *(void **)((uintptr_t)ui + F_LEVELUPUI_LOOP_SOUND) = NULL;
    }
    int units = reroll_coins();
    FN(K_STAGELIBFLOOR_START_PICK_EMOTION_CARD, void, void *, const void *)(s_floor, NULL);
    if (first_hits(0)) LOG("[mod re-extraction] R3 / Alt: coins of %d unit(s) re-rolled, pick %#llx started again", units, (unsigned long long)(uintptr_t)s_floor);
}

// Read once, at the first gate hit: the launcher's choices are in the environment by then, but not yet when constructors run
static int mod_enabled(void) {
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("DM_MOD_REEXTRACTION");
        on = v && v[0] == '1';
        LOG("[mod re-extraction] %s (DM_MOD_REEXTRACTION=%s)", on ? "on" : "off", v ? v : "unset");
    }
    return on;
}

// A frame's work is only the key read: the game's functions run (dm_mod_gate_run) on a new press of the special button alone.
// With the adjustable emotion bar on, every frame runs the bar drag instead, and the special button re-roll is off.
static void on_update_pre(uint64_t *r, int p) {
    if (!mod_enabled()) return;
    if (adjustable_bar()) { dm_mod_gate_run(r, p, bar_run); return; }
    int down = (dm_mod_keys() & dm_mod_special()) != 0;
    int pressed = down && !s_r3_down;
    s_r3_down = down;
    if (pressed) dm_mod_gate_run(r, p, update_run);
}
static void on_pick_pre(uint64_t *r, int p) {
    (void)p;
    if (!mod_enabled()) return;
    s_floor = (void *)r[0];
    if (first_hits(1)) LOG("[mod re-extraction] pick_pre: floor model %#llx", (unsigned long long)r[0]);
}

__attribute__((constructor)) static void mod_re_extraction_attach(void) {
    gate_obs_set(MODGATE_RE_EXTRACTION_UPDATE_PRE, on_update_pre);
    gate_obs_set(MODGATE_RE_EXTRACTION_PICK_PRE, on_pick_pre);
}
