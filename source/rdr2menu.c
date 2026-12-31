/* ============================================================================
   rdr2menu.c  —  RDR2 PS4 mod menu "rdr2menu"  (CUSA08519 / CUSA03041, 1.32)

   ONE file: plugin entry + hash-native resolver + every page + per-frame apply.
   Install: put in src/, DELETE src/main.c, Makefile TARGET := rdr2menu.prx
   Build  : make docker   ->  dist/rdr2menu.prx
   ============================================================================ */
#include <GoldHEN/Common.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "offsets.h"
#include "natives.h"
#include "ui.h"
#include "features.h"
#include "config.h"

/* ==========================================================================
   0. plugin entry  (was src/main.c)
   ========================================================================== */
#ifndef attr_public
#define attr_public __attribute__((visibility("default")))
#endif

attr_public const char *g_pluginName    = "rdr2menu";
attr_public const char *g_pluginDesc    = "rdr2 mod menu";
attr_public const char *g_pluginAuth    = "ricardoofnl";
attr_public uint32_t    g_pluginVersion = 0x00000100;

uint64_t g_base = 0;

static void rdr2_apply(uint64_t base);
static void rdr2_root(void);
static void ini_load(void);
static void rdr2_scan(void);

static Detour   g_detour;
static int      g_hooked = 0;
static unsigned g_lastFrame = 0;

typedef void (*get_player_ped_t)(NativeCtx *);

static void hk_tick(NativeCtx *ctx) {
    Detour_Stub(&g_detour, get_player_ped_t, ctx);
    unsigned f = (unsigned)nat_call(g_base, OFF_GET_FRAME_COUNT, 0, 0);
    if (f == g_lastFrame) return;
    g_lastFrame = f;

    ui_toggle_open_with_r1_o();
    if (ui_is_open()) ui_tick();
    features_apply_all(g_base);
    rdr2_apply(g_base);
}

int32_t module_start(size_t argc, const void *args) {
    (void)argc; (void)args;
    struct proc_info pi;
    if (sys_sdk_proc_info(&pi) != 0) return 0;
    if (strcmp(pi.titleid, GAME_TITLEID) != 0 &&
        strcmp(pi.titleid, GAME_TITLEID_US) != 0) return 0;
    if (strcmp(pi.version, GAME_VERSION) != 0 &&
        strcmp(pi.version, "0" GAME_VERSION) != 0) return 0;
    if (pi.base_address == 0) return 0;

    g_base = pi.base_address;
    ui_set_root(rdr2_root);
    config_load();
    ini_load();
    rdr2_scan();          /* one pass, wanted hashes only */

    Detour_Construct(&g_detour, DetourMode_x64);
    Detour_DetourFunction(&g_detour, g_base + OFF_GET_PLAYER_PED, (void *)hk_tick);
    g_hooked = 1;
    return 0;
}

int32_t module_stop(size_t argc, const void *args) {
    (void)argc; (void)args;
    if (g_hooked) {
        Detour_RestoreFunction(&g_detour);
        Detour_Destroy(&g_detour);
        g_hooked = 0;
    }
    return 0;
}

/* ==========================================================================
   1. hash-native resolver (wanted-list, one eboot pass, cached)
   ========================================================================== */
#define H_REQUEST_MODEL                 0xFA28FE3A6246FC30ULL
#define H_HAS_MODEL_LOADED              0x1283B8B89DD5D1B6ULL
#define H_SET_MODEL_AS_NO_LONGER_NEEDED 0x4AD96EF928BD4F9AULL
#define H_CREATE_PED                    0xD49F9B0955C367DEULL
#define H_DELETE_PED                    0xCC0EF140F99365C5ULL
#define H_CREATE_VEHICLE                0xAF35D0D2583051B0ULL
#define H_DELETE_VEHICLE                0xE20A909D8C4A70F8ULL
#define H_SET_VEHICLE_ON_GROUND         0x7263332501E07F52ULL
#define H_SET_ENTITY_HEADING            0xCF2B9C0645C4651BULL
#define H_GET_ENTITY_HEADING            0xC230DD956E2F5507ULL
#define H_SET_PLAYER_MODEL              0xED40380076A31506ULL
#define H_GET_ENTITY_MODEL              0xDA76A9F39210D365ULL
#define H_GET_OFFSET_WORLD_COORDS       0x1899F328B0E12848ULL
#define H_SET_PED_CAN_RAGDOLL           0xB128377056A54E2AULL
#define H_SET_PED_FLEE_ATTRIBUTES       0x70A2D1137C8ED7C9ULL
#define H_SET_PED_COMBAT_ATTRIBUTES     0x9F7794730795E019ULL
#define H_SET_PED_INTO_VEHICLE          0xF75B0D629E1C063DULL
#define H_SET_ENTITY_AS_MISSION_ENTITY  0xDC19C288082E586EULL
#define H_DISPLAY_HUD                   0xD63FE3AF9FB3D53FULL
#define H_DELETE_ALL_TRAINS             0xA3120A1385F17FF7ULL
#define H_SET_TRAIN_SPEED               0xDFBA6BBFF7CCAFBBULL
#define H_SET_TRAIN_CRUISE_SPEED        0x01021EB2E96B793CULL
#define H_GET_WAYPOINT_COORDS           0x29B30D07C3F7873BULL

static const uint64_t WANT[] = {
    H_REQUEST_MODEL, H_HAS_MODEL_LOADED, H_SET_MODEL_AS_NO_LONGER_NEEDED,
    H_CREATE_PED, H_DELETE_PED, H_CREATE_VEHICLE, H_DELETE_VEHICLE,
    H_SET_VEHICLE_ON_GROUND, H_SET_ENTITY_HEADING, H_GET_ENTITY_HEADING,
    H_SET_PLAYER_MODEL, H_GET_ENTITY_MODEL, H_GET_OFFSET_WORLD_COORDS,
    H_SET_PED_CAN_RAGDOLL, H_SET_PED_FLEE_ATTRIBUTES, H_SET_PED_COMBAT_ATTRIBUTES,
    H_SET_PED_INTO_VEHICLE, H_SET_ENTITY_AS_MISSION_ENTITY, H_DISPLAY_HUD,
    H_DELETE_ALL_TRAINS, H_SET_TRAIN_SPEED, H_SET_TRAIN_CRUISE_SPEED,
    H_GET_WAYPOINT_COORDS,
};
#define NWANT ((int)(sizeof WANT / sizeof WANT[0]))

static struct { uint64_t h; void *p; } s_nat[NWANT + 2];
static int      s_natn;
static int      s_scanned;
static uint8_t *s_img;
static uintptr_t s_end;

static int in_img(uintptr_t p) {
    return s_img && s_end && p >= (uintptr_t)s_img && p + 8 <= s_end;
}

static void rdr2_scan(void) {
    s_scanned = 1; s_natn = 0;
    s_img = (uint8_t *)(uintptr_t)g_base; s_end = 0;
    if (!s_img) return;
    /* only ever scan a real ELF image; anything else -> no hash natives, no wild reads */
    if (!(s_img[0] == 0x7f && s_img[1] == 'E' && s_img[2] == 'L' && s_img[3] == 'F')) return;

    uint64_t phoff = 0, end = 0; uint16_t phent = 0, phnum = 0;
    memcpy(&phoff, s_img + 0x20, 8);
    memcpy(&phent, s_img + 0x36, 2);
    memcpy(&phnum, s_img + 0x38, 2);
    if (phent < 0x38 || phnum == 0 || phnum > 64) return;
    for (uint16_t i = 0; i < phnum; i++) {
        const uint8_t *ph = s_img + phoff + (size_t)i * phent;
        uint32_t type; uint64_t va, ms;
        memcpy(&type, ph, 4); memcpy(&va, ph + 0x10, 8); memcpy(&ms, ph + 0x28, 8);
        if (type == 1 && va + ms > end) end = va + ms;
    }
    if (end < 0x1000) return;
    size_t len = (size_t)end;
    s_end = (uintptr_t)s_img + len;

    for (size_t i = 0; i + 21 < len && s_natn < NWANT; i++) {
        if (s_img[i] != 0x48 || s_img[i + 1] != 0xB9) continue;
        if (s_img[i + 10] != 0x48 || s_img[i + 11] != 0x8D || s_img[i + 12] != 0x15) continue;
        uint64_t h; memcpy(&h, s_img + i + 2, 8);
        int want = 0;
        for (int k = 0; k < NWANT; k++) if (WANT[k] == h) { want = 1; break; }
        if (!want) continue;
        int dup = 0;
        for (int k = 0; k < s_natn; k++) if (s_nat[k].h == h) { dup = 1; break; }
        if (dup) continue;
        int32_t d; memcpy(&d, s_img + i + 13, 4);
        uint8_t *t = s_img + i + 17 + d;
        if (!in_img((uintptr_t)t)) continue;
        uint64_t q; memcpy(&q, t, 8);
        if (in_img((uintptr_t)q)) t = (uint8_t *)(uintptr_t)q;   /* slot -> handler */
        s_nat[s_natn].h = h; s_nat[s_natn].p = t; s_natn++;
    }
}

static void *nat_find(uint64_t h) {
    if (!s_scanned) rdr2_scan();
    for (int i = 0; i < s_natn; i++) if (s_nat[i].h == h) return s_nat[i].p;
    return 0;
}
static int nat_ok(uint64_t h) { return nat_find(h) != 0; }

static uint64_t nh(uint64_t h, const uint64_t *a, uint32_t n) {
    void *p = nat_find(h);
    if (!p) return 0;
    uint64_t ret = 0, buf[16];
    memset(buf, 0, sizeof buf);
    for (uint32_t i = 0; i < n && i < 16; i++) buf[i] = a[i];
    NativeCtx ctx = {0};
    ctx.ret = &ret; ctx.argc = n; ctx.args = buf;
    ((native_fn)p)(&ctx);
    return ret;
}
#define NH1(h,a)                 nh((h), (uint64_t[]){(a)}, 1)
#define NH2(h,a,b)               nh((h), (uint64_t[]){(a),(b)}, 2)
#define NH3(h,a,b,c)             nh((h), (uint64_t[]){(a),(b),(c)}, 3)
#define NH9(h,a,b,c,d,e,f,g,i,j) nh((h), (uint64_t[]){(a),(b),(c),(d),(e),(f),(g),(i),(j)}, 9)

/* ==========================================================================
   2. state + /data/GoldHEN/rdr2menu.ini
   ========================================================================== */
typedef struct {
    int no_ragdoll, anti_lasso, cores, overcores, hide_hud, drunk,
        noclip, noclip_speed,
        inv_clip, fire_bullets, lightning_bullets,
        flaming_hooves, horse_clean, horse_cores,
        spawn_dead, tame_spawn, mount_on_spawn, inv_veh, auto_wp;
} TState;
static TState T;

static struct { const char *k; int *p; } TKV[] = {
    {"no_ragdoll", &T.no_ragdoll}, {"anti_lasso", &T.anti_lasso},
    {"cores", &T.cores}, {"overcores", &T.overcores}, {"hide_hud", &T.hide_hud},
    {"drunk", &T.drunk}, {"noclip", &T.noclip}, {"noclip_speed", &T.noclip_speed},
    {"inv_clip", &T.inv_clip}, {"fire_bullets", &T.fire_bullets},
    {"lightning_bullets", &T.lightning_bullets}, {"flaming_hooves", &T.flaming_hooves},
    {"horse_clean", &T.horse_clean}, {"horse_cores", &T.horse_cores},
    {"spawn_dead", &T.spawn_dead}, {"tame_spawn", &T.tame_spawn},
    {"mount_on_spawn", &T.mount_on_spawn}, {"inv_veh", &T.inv_veh},
    {"auto_wp", &T.auto_wp},
};
#define INI_PATH "/data/GoldHEN/rdr2menu.ini"

static void ini_save(void) {
    FILE *f = fopen(INI_PATH, "w");
    if (!f) { ui_notify("save failed (no write access)"); return; }
    for (unsigned i = 0; i < sizeof TKV / sizeof TKV[0]; i++)
        fprintf(f, "%s=%d\n", TKV[i].k, *TKV[i].p);
    fclose(f);
    ui_notify("rdr2menu settings saved");
}
static void ini_load(void) {
    if (T.noclip_speed < 1) T.noclip_speed = 3;
    FILE *f = fopen(INI_PATH, "r");
    if (!f) return;
    char ln[128], k[64]; int v;
    while (fgets(ln, sizeof ln, f)) {
        if (sscanf(ln, "%63[^=]=%d", k, &v) != 2) continue;
        for (unsigned i = 0; i < sizeof TKV / sizeof TKV[0]; i++)
            if (!strcmp(k, TKV[i].k)) *TKV[i].p = v;
    }
    fclose(f);
    if (T.noclip_speed < 1)  T.noclip_speed = 1;
    if (T.noclip_speed > 10) T.noclip_speed = 10;
}
static void ini_del(void) { remove(INI_PATH); ui_notify("rdr2menu config deleted"); }

/* ==========================================================================
   3. helpers
   ========================================================================== */
static inline uint64_t fx(float f) { union { float f; uint32_t u; } x; x.f = f; return (uint64_t)x.u; }
static inline float    uf(uint64_t r) { union { float f; uint32_t u; } x; x.u = (uint32_t)r; return x.f; }
typedef struct { float x; uint32_t a; float y; uint32_t b; float z; uint32_t c; } SV3;

static float t_sin(float deg) { float r = deg * 0.01745329252f, q = r * r;
    return r * (1.0f - q / 6.0f + q * q / 120.0f - q * q * q / 5040.0f); }
static float t_cos(float deg) { float r = deg * 0.01745329252f, q = r * r;
    return 1.0f - q / 2.0f + q * q / 24.0f - q * q * q / 720.0f; }

static int t_player(void) { return (int)nat_call(g_base, OFF_PLAYER_ID, 0, 0); }
static int t_ped(void) {
    int p = (int)nat_call(g_base, OFF_PLAYER_PED_ID, 0, 0);
    if (!p) p = (int)nat_call(g_base, OFF_GET_PLAYER_PED, (uint64_t[]){0xFF}, 1);
    return p;
}
static uint32_t j32(const char *s) {
    uint32_t h = 0;
    for (; *s; s++) { uint8_t c = (uint8_t)*s; if (c >= 'A' && c <= 'Z') c += 32;
        h += c; h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}
static int t_exists(int e) {
    return e && (int)nat_call(g_base, OFF_DOES_ENTITY_EXIST, (uint64_t[]){(uint32_t)e}, 1);
}
static void t_setpos(uint32_t e, float x, float y, float z) {
    nat_call(g_base, OFF_SET_ENTITY_COORDS,
             (uint64_t[]){e, fx(x), fx(y), fx(z), 0, 0, 0, 0}, 8);
}
static float t_heading(int e) { return e ? uf(NH1(H_GET_ENTITY_HEADING, (uint32_t)e)) : 0.0f; }

/* vector call: works whether the native fills ctx->ret (return-by-value) or
   writes through a trailing pointer arg - the same 24-byte buffer is given to both */
static void t_call_vec(uint64_t off, SV3 *out, uint64_t a0, uint64_t a1) {
    uint64_t buf[16]; memset(buf, 0, sizeof buf);
    buf[0] = a0; buf[1] = a1;
    buf[2] = (uint64_t)(uintptr_t)out; buf[3] = (uint64_t)(uintptr_t)out;
    NativeCtx ctx = {0};
    ctx.ret = out; ctx.argc = 4; ctx.args = buf;
    ((native_fn)(g_base + off))(&ctx);
}
static SV3 t_pos(int e) {
    SV3 o; memset(&o, 0, sizeof o);
    if (e) t_call_vec(OFF_GET_ENTITY_COORDS, &o, (uint32_t)e, 1u);
    return o;
}
/* offset from entity; falls back to local math if the hash native didn't resolve */
static SV3 t_offs(int e, float ox, float oy, float oz) {
    SV3 o; memset(&o, 0, sizeof o);
    if (!e) return o;
    void *p = nat_find(H_GET_OFFSET_WORLD_COORDS);
    if (p) {
        uint64_t buf[16]; memset(buf, 0, sizeof buf);
        buf[0] = (uint32_t)e; buf[1] = fx(ox); buf[2] = fx(oy); buf[3] = fx(oz);
        buf[4] = (uint64_t)(uintptr_t)&o;
        NativeCtx ctx = {0};
        ctx.ret = &o; ctx.argc = 5; ctx.args = buf;
        ((native_fn)p)(&ctx);
    }
    if (o.x == 0.0f && o.y == 0.0f && o.z == 0.0f) {
        SV3 b = t_pos(e); float hd = t_heading(e);
        float s = t_sin(hd), c = t_cos(hd);
        o.x = b.x + ox * c - oy * s;
        o.y = b.y + ox * s + oy * c;
        o.z = b.z + oz;
    }
    return o;
}
static void t_explode(uint32_t ent, float x, float y, float z, int type, float rad) {
    nat_call(g_base, OFF_ADD_OWNED_EXPLOSION,
             (uint64_t[]){ent, fx(x), fx(y), fx(z), (uint32_t)type, fx(rad), 1, 0, fx(1.0f)}, 9);
}

/* non-blocking model load: request, re-check, count presses, never spin */
static int t_model_h(uint32_t h) {
    static uint32_t last_h = 0; static int tries = 0;
    if (!nat_ok(H_REQUEST_MODEL) || !nat_ok(H_HAS_MODEL_LOADED)) {
        ui_notify("native missing: model loader"); return 0;
    }
    if (h != last_h) { last_h = h; tries = 0; }
    if ((int)NH1(H_HAS_MODEL_LOADED, h)) { tries = 0; return 1; }
    if (tries >= 8) { tries = 0; ui_notify("model not found - pick another"); return 0; }
    NH2(H_REQUEST_MODEL, h, 1);
    tries++;
    if ((int)NH1(H_HAS_MODEL_LOADED, h)) { tries = 0; return 1; }
    ui_notify("streaming model - press again");
    return 0;
}
static int t_model(const char *name, uint32_t *out) {
    *out = j32(name);
    return t_model_h(*out);
}

static int s_last = 0, s_last_veh = 0;

static int t_spawn(const char *model, int isveh, float fwd, int dead, int tame) {
    int ped = t_ped(); if (!ped) return 0;
    uint32_t h;
    if (!t_model(model, &h)) return 0;
    SV3 p = t_offs(ped, 0.0f, fwd, 0.0f);
    float hd = t_heading(ped);
    int e;
    if (isveh) {
        if (!nat_ok(H_CREATE_VEHICLE)) { ui_notify("native missing: CREATE_VEHICLE"); return 0; }
        e = (int)NH9(H_CREATE_VEHICLE, h, fx(p.x), fx(p.y), fx(p.z), fx(hd), 0, 0, 0, 0);
    } else {
        if (!nat_ok(H_CREATE_PED)) { ui_notify("native missing: CREATE_PED"); return 0; }
        e = (int)NH9(H_CREATE_PED, h, fx(p.x), fx(p.y), fx(p.z), fx(hd), 0, 0, 0, 0);
    }
    if (!e || !t_exists(e)) { ui_notify("spawn failed"); return 0; }
    nh(H_SET_ENTITY_AS_MISSION_ENTITY, (uint64_t[]){(uint32_t)e, 1, 1}, 3);
    if (isveh) {
        nh(H_SET_VEHICLE_ON_GROUND, (uint64_t[]){(uint32_t)e, 0}, 2);
        if (T.mount_on_spawn) {
            int ped2 = t_ped();
            if (ped2) nh(H_SET_PED_INTO_VEHICLE,
                         (uint64_t[]){(uint32_t)ped2, (uint32_t)e, 0xFFFFFFFFu}, 3);
        }
    } else {
        if (tame) {
            nh(H_SET_PED_FLEE_ATTRIBUTES,   (uint64_t[]){(uint32_t)e, 0xFFFFFFFFu, 0}, 3);
            nh(H_SET_PED_COMBAT_ATTRIBUTES, (uint64_t[]){(uint32_t)e, 46, 0}, 3);
        }
        if (dead) nat_call(g_base, OFF_SET_ENTITY_HEALTH, (uint64_t[]){(uint32_t)e, 0u, 0u}, 3);
    }
    s_last = e; s_last_veh = isveh;
    ui_notify(model);
    return e;
}
static void t_del_last(void) {
    if (!s_last) { ui_notify("nothing spawned"); return; }
    if (t_exists(s_last)) {
        if (s_last_veh) {
            if (nat_ok(H_DELETE_VEHICLE)) NH1(H_DELETE_VEHICLE, (uint32_t)s_last);
            else ui_notify("native missing: DELETE_VEHICLE");
        } else {
            if (nat_ok(H_DELETE_PED)) NH1(H_DELETE_PED, (uint32_t)s_last);
            else ui_notify("native missing: DELETE_PED");
        }
    }
    s_last = 0; ui_notify("deleted");
}
static int t_horse(void) {
    int ped = t_ped(), m = 0, pl = t_player();
    if (ped && (int)nat_call(g_base, OFF_IS_PED_ON_MOUNT, (uint64_t[]){(uint32_t)ped}, 1))
        m = (int)nat_call(g_base, OFF_GET_MOUNT, (uint64_t[]){(uint32_t)ped}, 1);
    if (!m && pl) m = (int)nat_call(g_base, OFF__GET_SADDLE_HORSE_FOR_PLAYER, (uint64_t[]){(uint32_t)pl}, 1);
    if (!m && pl) m = (int)nat_call(g_base, OFF__GET_LAST_MOUNT, (uint64_t[]){(uint32_t)pl}, 1);
    if (!t_exists(m)) m = 0;
    return m;
}
static int t_waypoint(float *o) {
    SV3 w; memset(&w, 0, sizeof w);
    if (!nat_ok(H_GET_WAYPOINT_COORDS)) return 0;
    uint64_t buf[16]; memset(buf, 0, sizeof buf);
    buf[0] = (uint64_t)(uintptr_t)&w; buf[1] = (uint64_t)(uintptr_t)&w;
    NativeCtx ctx = {0}; ctx.ret = &w; ctx.argc = 2; ctx.args = buf;
    ((native_fn)nat_find(H_GET_WAYPOINT_COORDS))(&ctx);
    if (w.x == 0.0f && w.y == 0.0f) return 0;
    o[0] = w.x; o[1] = w.y; o[2] = w.z;
    return 1;
}

/* ==========================================================================
   4. data tables  (label + model always same length -> compile check)
   ========================================================================== */
#define NTAB(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define PAIR_OK(lbl, mdl) typedef char chk_##mdl[((sizeof(lbl)/sizeof((lbl)[0])) == (sizeof(mdl)/sizeof((mdl)[0]))) ? 1 : -1]

static const char *const PRESET_LBL[] = {"Story: Arthur","Story: John","Online: Male","Online: Female"};
static const char *const PRESET_MDL[] = {"player_zero","player_three","mp_male","mp_female"};
PAIR_OK(PRESET_LBL, PRESET_MDL);

static const char *const PED_LIST[] = {
  "A_F_M_ARMCHOLERACORPSE_01","A_F_M_ARMTOWNFOLK_01","A_F_M_ArmTownfolk_02","A_F_M_AsbTownfolk_01",
  "A_F_M_BTCObeseWomen_01","A_F_M_BiVFancyTravellers_01","A_F_M_BlWTownfolk_01","A_F_M_BlWTownfolk_02",
  "A_F_M_BlWUpperClass_01","A_F_M_BtcHillbilly_01","A_F_M_BynFancyTravellers_01","A_F_M_FAMILYTRAVELERS_COOL_01",
  "A_F_M_FAMILYTRAVELERS_WARM_01","A_F_M_GaMHighSociety_01","A_F_M_GriFancyTravellers_01","A_F_M_GuaTownfolk_01",
  "A_F_M_HtlFancyTravellers_01","A_F_M_LOWERTRAINPASSENGERS_01","A_F_M_LagTownfolk_01","A_F_M_LowerSDTownfolk_01",
  "A_F_M_LowerSDTownfolk_02","A_F_M_LowerSDTownfolk_03","A_F_M_MIDDLETRAINPASSENGERS_01","A_F_M_MiddleSDTownfolk_01",
  "A_F_M_MiddleSDTownfolk_02","A_F_M_MiddleSDTownfolk_03","A_F_M_NbxSlums_01","A_F_M_NbxUpperClass_01",
  "A_F_M_NbxWhore_01","A_F_M_ROUGHTRAVELLERS_01","A_F_M_RhdProstitute_01","A_F_M_RhdTownfolk_01",
  "A_F_M_RhdTownfolk_02","A_F_M_RhdUpperClass_01","A_F_M_RkrFancyTravellers_01","A_F_M_SDChinatown_01",
  "A_F_M_SDFancyWhore_01","A_F_M_SDObeseWomen_01","A_F_M_SDSERVERSFORMAL_01","A_F_M_SDSlums_02",
  "A_F_M_SKPPRISONONLINE_01","A_F_M_SclFancyTravellers_01","A_F_M_StrTownfolk_01","A_F_M_TumTownfolk_01",
  "A_F_M_TumTownfolk_02","A_F_M_UPPERTRAINPASSENGERS_01","A_F_M_UniCorpse_01","A_F_M_ValProstitute_01",
  "A_F_M_ValTownfolk_01","A_F_M_VhtProstitute_01","A_F_M_VhtTownfolk_01","A_F_M_WapTownfolk_01",
  "A_F_O_BlWUpperClass_01","A_F_O_BtcHillbilly_01","A_F_O_GuaTownfolk_01","A_F_O_LagTownfolk_01",
  "A_F_O_SDChinatown_01","A_F_O_SDUpperClass_01","A_F_O_WAPTOWNFOLK_01","A_M_M_ARMCHOLERACORPSE_01",
  "A_M_M_ARMDEPUTYRESIDENT_01","A_M_M_ARMTOWNFOLK_01","A_M_M_ASBBOATCREW_01","A_M_M_ASBDEPUTYRESIDENT_01",
  "A_M_M_ASBMINER_02","A_M_M_ASBMINER_03","A_M_M_ASBTOWNFOLK_01_LABORER","A_M_M_AsbMiner_01",
  "A_M_M_AsbTownfolk_01","A_M_M_BLWObeseMen_01","A_M_M_BTCObeseMen_01","A_M_M_BiVFancyDRIVERS_01",
  "A_M_M_BiVFancyTravellers_01","A_M_M_BiVRoughTravellers_01","A_M_M_BiVWorker_01","A_M_M_BlWForeman_01",
  "A_M_M_BlWLaborer_01","A_M_M_BlWLaborer_02","A_M_M_BlWTownfolk_01","A_M_M_BlWUpperClass_01",
  "A_M_M_BtcHillbilly_01","A_M_M_BynFancyDRIVERS_01","A_M_M_BynFancyTravellers_01","A_M_M_BynRoughTravellers_01",
  "A_M_M_BynSurvivalist_01","A_M_M_CARDGAMEPLAYERS_01","A_M_M_CHELONIAN_01","A_M_M_DELIVERYTRAVELERS_COOL_01",
  "A_M_M_DOMINOESPLAYERS_01","A_M_M_EmRFarmHand_01","A_M_M_FAMILYTRAVELERS_COOL_01","A_M_M_FAMILYTRAVELERS_WARM_01",
  "A_M_M_FARMTRAVELERS_COOL_01","A_M_M_FARMTRAVELERS_WARM_01","A_M_M_FOREMAN","A_M_M_FiveFingerFilletPlayers_01",
  "A_M_M_GRIFANCYDRIVERS_01","A_M_M_GaMHighSociety_01","A_M_M_GriFancyTravellers_01","A_M_M_GriRoughTravellers_01",
  "A_M_M_GriSurvivalist_01","A_M_M_GuaTownfolk_01","A_M_M_HUNTERTRAVELERS_WARM_01","A_M_M_HtlFancyDRIVERS_01",
  "A_M_M_HtlFancyTravellers_01","A_M_M_HtlRoughTravellers_01","A_M_M_HtlSurvivalist_01","A_M_M_JamesonGuard_01",
  "A_M_M_LOWERTRAINPASSENGERS_01","A_M_M_LagTownfolk_01","A_M_M_LowerSDTownfolk_01","A_M_M_LowerSDTownfolk_02",
  "A_M_M_MIDDLETRAINPASSENGERS_01","A_M_M_MOONSHINERS_01","A_M_M_MiddleSDTownfolk_01","A_M_M_MiddleSDTownfolk_02",
  "A_M_M_MiddleSDTownfolk_03","A_M_M_NEAROUGHTRAVELLERS_01","A_M_M_NbxDockWorkers_01","A_M_M_NbxLaborers_01",
  "A_M_M_NbxSlums_01","A_M_M_NbxUpperClass_01","A_M_M_RANCHERTRAVELERS_COOL_01","A_M_M_RANCHERTRAVELERS_WARM_01",
  "A_M_M_RANCHER_01","A_M_M_RHDDEPUTYRESIDENT_01","A_M_M_RHDObeseMen_01","A_M_M_RHDTOWNFOLK_01_LABORER",
  "A_M_M_RhdForeman_01","A_M_M_RhdTownfolk_01","A_M_M_RhdTownfolk_02","A_M_M_RhdUpperClass_01",
  "A_M_M_RkrFancyDRIVERS_01","A_M_M_RkrFancyTravellers_01","A_M_M_RkrRoughTravellers_01","A_M_M_RkrSurvivalist_01",
  "A_M_M_SDChinatown_01","A_M_M_SDDockForeman_01","A_M_M_SDDockWorkers_02","A_M_M_SDFANCYTRAVELLERS_01",
  "A_M_M_SDLaborers_02","A_M_M_SDObesemen_01","A_M_M_SDROUGHTRAVELLERS_01","A_M_M_SDSERVERSFORMAL_01",
  "A_M_M_SDSlums_02","A_M_M_STRDEPUTYRESIDENT_01","A_M_M_STRFANCYTOURIST_01","A_M_M_SclFancyDRIVERS_01",
  "A_M_M_SclFancyTravellers_01","A_M_M_SclRoughTravellers_01","A_M_M_SkpPrisonLine_01","A_M_M_SkpPrisoner_01",
  "A_M_M_SmHThug_01","A_M_M_StrLaborer_01","A_M_M_StrTownfolk_01","A_M_M_TumTownfolk_01",
  "A_M_M_TumTownfolk_02","A_M_M_UPPERTRAINPASSENGERS_01","A_M_M_UniBoatCrew_01","A_M_M_UniCoachGuards_01",
  "A_M_M_UniCorpse_01","A_M_M_UniGunslinger_01","A_M_M_VALCRIMINALS_01","A_M_M_VALDEPUTYRESIDENT_01",
  "A_M_M_VHTBOATCREW_01","A_M_M_ValFarmer_01","A_M_M_ValLaborer_01","A_M_M_ValTownfolk_01",
  "A_M_M_ValTownfolk_02","A_M_M_VhtThug_01","A_M_M_VhtTownfolk_01","A_M_M_WapWarriors_01",
  "A_M_M_armTOWNFOLK_02","A_M_M_asbminer_04","A_M_M_deliverytravelers_warm_01","A_M_M_huntertravelers_cool_01",
  "A_M_O_BlWUpperClass_01","A_M_O_BtcHillbilly_01","A_M_O_GuaTownfolk_01","A_M_O_LagTownfolk_01",
  "A_M_O_SDChinatown_01","A_M_O_SDUpperClass_01","A_M_O_WAPTOWNFOLK_01","A_M_Y_ASBMINER_03",
  "A_M_Y_ASBMINER_04","A_M_Y_AsbMiner_01","A_M_Y_AsbMiner_02","A_M_Y_NbxStreetKids_01",
  "A_M_Y_NbxStreetKids_Slums_01","A_M_Y_SDStreetKids_Slums_02","A_M_Y_UniCorpse_01","CS_ANGEL",
  "CS_ANTONYFOREMEN","CS_ARTAPPRAISER","CS_ASBDEPUTY_01","CS_ASHTON",
  "CS_AberdeenPigFarmer","CS_AberdeenSister","CS_Acrobat","CS_AgnesDowd",
  "CS_AndersHelgerson","CS_ArchieDown","CS_BATHINGLADIES_01","CS_BLWPHOTOGRAPHER",
  "CS_BLWWITNESS","CS_BeatenUpCaptain","CS_BivCoachDriver","CS_BrontesButler",
  "CS_Bubba","CS_CABARETMC","CS_CAJUN","CS_CAVEHERMIT",
  "CS_CIGCARDGUY","CS_CLEET","CS_COOPER","CS_CanCanMan_01",
  "CS_Cassidy","CS_ChelonianMaster","CS_ColmODriscoll","CS_CornwallTrainConductor",
  "CS_DESMOND","CS_DIDSBURY","CS_DOROETHEAWICKLOW","CS_DaveyCallender",
  "CS_DinoBonesLady","CS_DisguisedDuster_01","CS_DisguisedDuster_02","CS_DisguisedDuster_03",
  "CS_DrHiggins","CS_DrMalcolmMacIntosh","CS_DusterInformant_01","CS_EDITH_JOHN",
  "CS_EXCONFEDINFORMANT","CS_EXOTICCOLLECTOR","CS_EagleFlies","CS_EdithDown",
  "CS_EscapeArtist","CS_EscapeArtistAssistant","CS_FEATHERSTONCHAMBERS","CS_FIGHTREF",
  "CS_FISHCOLLECTOR","CS_FORMYARTBIGWOMAN","CS_FRANCIS_SINCLAIR","CS_FRENCHMAN_01",
  "CS_FamousGunslinger_05","CS_FamousGunslinger_06","CS_FeatsOfStrength","CS_Fire_Breather",
  "CS_GAVIN","CS_GILBERTKNIGHTLY","CS_GLORIA","CS_GermanDaughter",
  "CS_GermanFather","CS_GermanMother","CS_GermanSon","CS_GrizzledJon",
  "CS_GuidoMartelli","CS_HAMISH","CS_HERBALIST","CS_HestonJameson",
  "CS_IANGRAY","CS_JAMIE","CS_JANSON","CS_JOE",
  "CS_JOHNTHEBAPTISINGMADMAN","CS_Jeb","CS_JoeButler","CS_JohnWeathers",
  "CS_Jules","CS_KarensJohn_01","CS_LARAMIE","CS_LUCANAPOLI",
  "CS_LemiuxAssistant","CS_LeviSimon","CS_LillianPowell","CS_LondonderrySon",
  "CS_MAMAWATSON","CS_MARSHALL_THURWELL","CS_MEDITATINGMONK","CS_MIXEDRACEKID",
  "CS_MOIRA","CS_MP_AGENT_HIXON","CS_MP_ALFREDO_MONTEZ","CS_MP_AMOS_LANSING",
  "CS_MP_BOUNTYHUNTER","CS_MP_CLIFF","CS_MP_CRIPPS","CS_MP_DANNYLEE",
  "CS_MP_GRACE_LANCING","CS_MP_GUS_MACMILLAN","CS_MP_HANS","CS_MP_HARRIET_DAVENPORT",
  "CS_MP_HORLEY","CS_MP_JEREMIAH_SHAW","CS_MP_JESSICA","CS_MP_JORGE_MONTEZ",
  "CS_MP_LANGSTON","CS_MP_LEE","CS_MP_LEM","CS_MP_MABEL",
  "CS_MP_MAGGIE","CS_MP_MARSHALL_DAVIES","CS_MP_MOONSHINER","CS_MP_MRADLER",
  "CS_MP_OLDMAN_JONES","CS_MP_REVENGE_MARSHALL","CS_MP_SAMSON_FINCH","CS_MP_SETH",
  "CS_MP_SHAKY","CS_MP_SHERIFFFREEMAN","CS_MP_TEDDYBROWN","CS_MP_TERRANCE",
  "CS_MP_THE_BOY","CS_MP_TRAVELLINGSALESWOMAN","CS_MP_WENT","CS_MRDEVON",
  "CS_MRLINTON","CS_MRS_SINCLAIR","CS_MRWAYNE","CS_Magnifico",
  "CS_Meredith","CS_MeredithsMother","CS_MicahBell","CS_MicahsNemesis",
  "CS_Mickey","CS_MrsFellows","CS_MrsLondonderry","CS_MrsWeathers",
  "CS_Mrs_Calhoun","CS_MysteriousStranger","CS_NIAL_WHELAN","CS_NILS",
  "CS_NbxDrunk","CS_NbxExecuted","CS_NbxPoliceChiefFormal","CS_NicholasTimmins",
  "CS_NorrisForsythe","CS_ODProstitute","CS_OPERASINGER","CS_PAYTAH",
  "CS_POORJOE","CS_PRIEST_WEDDING","CS_PinkertonGoon","CS_PoisonWellShaman",
  "CS_PrincessIsabeau","CS_RAMON_CORTEZ","CS_ROCKYSEVEN_WIDOW","CS_ReverendFortheringham",
  "CS_RhoDeputy_02","CS_RhodesAssistant","CS_SCOTTGRAY","CS_SDDoctor_01",
  "CS_SDPRIEST","CS_SDSALOONDRUNK_01","CS_SDStreetKidThief","CS_SD_STREETKID_01",
  "CS_SD_STREETKID_01A","CS_SD_STREETKID_01B","CS_SD_STREETKID_02","CS_SHERIFFFREEMAN",
  "CS_SOOTHSAYER","CS_SUNWORSHIPPER","CS_SWAMPWEIRDOSONNY","CS_SheriffOwens",
  "CS_SwampFreak","CS_SwordDancer","CS_TAXIDERMIST","CS_TINYHERMIT",
  "CS_TREASUREHUNTER","CS_TigerHandler","CS_TimothyDonahue","CS_TownCrier",
  "CS_UNIDUSTERJAIL_01","CS_VALDEPUTY_01","CS_VALSHERIFF","CS_VHT_BATHGIRL",
  "CS_ValPrayingMan","CS_ValProstitute_01","CS_ValProstitute_02","CS_Vampire",
  "CS_WATSON_01","CS_WATSON_02","CS_WATSON_03","CS_WELSHFIGHTER",
  "CS_WapitiBoy","CS_WintonHolmes","CS_Wrobel","CS_abe",
  "CS_abigailroberts","CS_adamgray","CS_albertcakeesquire","CS_albertmason",
  "CS_angryhusband","CS_angusgeddes","CS_ansel_atherton","CS_archerfordham",
  "CS_archibaldjameson","CS_balloonoperator","CS_bandbassist","CS_banddrummer",
  "CS_bandpianist","CS_bandsinger","CS_baptiste","CS_bartholomewbraithwaite",
  "CS_beaugray","CS_billwilliamson","CS_braithwaitebutler","CS_braithwaitemaid",
  "CS_braithwaiteservant","CS_brendacrawley","CS_bronte","CS_brotherdorkins",
  "CS_brynntildon","CS_cancan_01","CS_cancan_02","CS_cancan_03",
  "CS_cancan_04","CS_captainmonroe","CS_catherinebraithwaite","CS_cattlerustler",
  "CS_chainprisoner_01","CS_chainprisoner_02","CS_charlessmith","CS_clay",
  "CS_clive","CS_colfavours","CS_crackpotRobot","CS_crackpotinventor",
  "CS_creepyoldlady","CS_creolecaptain","CS_creoledoctor","CS_creoleguy",
  "CS_dalemaroney","CS_davidgeddes","CS_duncangeddes","CS_dutch",
  "CS_edgarross","CS_edmundlowry","CS_evelynmiller","CS_exconfedsleader_01",
  "CS_famousgunslinger_01","CS_famousgunslinger_02","CS_famousgunslinger_03","CS_famousgunslinger_04",
  "CS_forgivenhusband_01","CS_forgivenwife_01","CS_frenchartist","CS_fussar",
  "CS_garethbraithwaite","CS_genstoryfemale","CS_genstorymale","CS_geraldbraithwaite",
  "CS_hectorfellowes","CS_henrilemiux","CS_hercule","CS_hobartcrawley",
  "CS_hoseamatthews","CS_jackmarston","CS_jackmarston_teen","CS_javierescuella",
  "CS_jimcalloway","CS_jockgray","CS_johnmarston","CS_josiahtrelawny",
  "CS_karen","CS_kieran","CS_leighgray","CS_lenny",
  "CS_leon","CS_leostrauss","CS_leviticuscornwall","CS_lillymillet",
  "CS_marybeth","CS_marylinton","CS_miltonandrews","CS_missMarjorie",
  "CS_mollyoshea","CS_mradler","CS_mrpearson","CS_mrsadler",
  "CS_mrsgeddes","CS_mud2bigguy","CS_nbxreceptionist_01","CS_obediahhinton",
  "CS_oddfellowspinhead","CS_penelopebraithwaite","CS_professorbell","CS_rainsfall",
  "CS_revswanson","CS_rhodeputy_01","CS_rhodeskidnapvictim","CS_rhodessaloonbouncer",
  "CS_ringmaster","CS_samaritan","CS_sean","CS_sistercalderon",
  "CS_slavecatcher","CS_strawberryoutlaw_01","CS_strawberryoutlaw_02","CS_strdeputy_01",
  "CS_strdeputy_02","CS_strsheriff_01","CS_susangrimshaw","CS_tavishgray",
  "CS_theodorelevin","CS_thomasdown","CS_tilly","CS_tomdickens",
  "CS_twinbrother_01","CS_twinbrother_02","CS_twingroupie_01","CS_twingroupie_02",
  "CS_uncle","CS_valauctionboss_01","CS_warvet","G_F_M_UNIDUSTER_01",
  "G_M_M_BountyHunters_01","G_M_M_UNIDUSTER_05","G_M_M_UNILANGSTONBOYS_01","G_M_M_UNIMICAHGOONS_01",
  "G_M_M_UNISWAMP_01","G_M_M_UniAfricanAmericanGang_01","G_M_M_UniBanditos_01","G_M_M_UniBraithwaites_01",
  "G_M_M_UniBronteGoons_01","G_M_M_UniCornwallGoons_01","G_M_M_UniCriminals_01","G_M_M_UniCriminals_02",
  "G_M_M_UniDuster_01","G_M_M_UniDuster_02","G_M_M_UniDuster_03","G_M_M_UniDuster_04",
  "G_M_M_UniGrays_01","G_M_M_UniGrays_02","G_M_M_UniInbred_01","G_M_M_UniMountainMen_01",
  "G_M_M_UniRanchers_01","G_M_O_UniExConfeds_01","G_M_Y_UNIEXCONFEDS_02","G_M_Y_UniExConfeds_01",
  "S_F_M_BwmWorker_01","S_F_M_CghWorker_01","S_F_M_MaPWorker_01","S_M_M_ASBCowpoke_01",
  "S_M_M_ASBDEALER_01","S_M_M_AmbientBlWPolice_01","S_M_M_AmbientLawRural_01","S_M_M_AmbientSDPolice_01",
  "S_M_M_Army_01","S_M_M_BLWCOWPOKE_01","S_M_M_BLWDEALER_01","S_M_M_BankClerk_01",
  "S_M_M_Barber_01","S_M_M_BwmWorker_01","S_M_M_CKTWorker_01","S_M_M_COACHTAXIDRIVER_01",
  "S_M_M_CghWorker_01","S_M_M_CornwallGuard_01","S_M_M_DispatchLawRural_01","S_M_M_DispatchLeaderPolice_01",
  "S_M_M_DispatchLeaderRural_01","S_M_M_DispatchPolice_01","S_M_M_FussarHenchman_01","S_M_M_GENCONDUCTOR_01",
  "S_M_M_HOFGuard_01","S_M_M_LiveryWorker_01","S_M_M_MAGICLANTERN_01","S_M_M_MARSHALLSRURAL_01",
  "S_M_M_MaPWorker_01","S_M_M_MarketVendor_01","S_M_M_MicGuard_01","S_M_M_NBXRIVERBOATDEALERS_01",
  "S_M_M_NbxRiverBoatGuards_01","S_M_M_ORPGUARD_01","S_M_M_PinLaw_01","S_M_M_RACRAILGUARDS_01",
  "S_M_M_RHDCOWPOKE_01","S_M_M_RHDDEALER_01","S_M_M_RaCRailWorker_01","S_M_M_SDCOWPOKE_01",
  "S_M_M_SDDEALER_01","S_M_M_SDTICKETSELLER_01","S_M_M_STRCOWPOKE_01","S_M_M_STRDEALER_01",
  "S_M_M_SkpGuard_01","S_M_M_StGSailor_01","S_M_M_StrLumberjack_01","S_M_M_Tailor_01",
  "S_M_M_TrainStationWorker_01","S_M_M_TumDeputies_01","S_M_M_UNIBUTCHERS_01","S_M_M_UniTrainEngineer_01",
  "S_M_M_UniTrainGuards_01","S_M_M_VALDEALER_01","S_M_M_VALDEPUTY_01","S_M_M_VHTDEALER_01",
  "S_M_M_ValBankGuards_01","S_M_M_ValCowpoke_01","S_M_O_CKTWorker_01","S_M_Y_Army_01",
  "S_M_Y_NewspaperBoy_01","S_M_Y_RaCRailWorker_01","U_F_M_BHT_WIFE","U_F_M_CIRCUSWAGON_01",
  "U_F_M_EMRDAUGHTER_01","U_F_M_FUSSAR1LADY_01","U_F_M_HTLWIFE_01","U_F_M_LagMother_01",
  "U_F_M_NbxResident_01","U_F_M_RhdNudeWoman_01","U_F_M_RkSHomesteadTenant_01","U_F_M_STORY_BLACKBELLE_01",
  "U_F_M_STORY_NIGHTFOLK_01","U_F_M_TljBartender_01","U_F_M_TumGeneralStoreOwner_01","U_F_M_VHTBARTENDER_01",
  "U_F_M_ValTownfolk_01","U_F_M_ValTownfolk_02","U_F_O_Hermit_woman_01","U_F_O_WtCTownfolk_01",
  "U_F_Y_BRAITHWAITESSECRET_01","U_F_Y_CzPHomesteadDaughter_01","U_M_M_ANNOUNCER_01","U_M_M_APFDeadMan_01",
  "U_M_M_ARMGENERALSTOREOWNER_01","U_M_M_ARMTRAINSTATIONWORKER_01","U_M_M_ARMUNDERTAKER_01","U_M_M_ARMYTRN4_01",
  "U_M_M_AsbGunsmith_01","U_M_M_AsbPrisoner_01","U_M_M_AsbPrisoner_02","U_M_M_BHT_BANDITOMINE",
  "U_M_M_BHT_BANDITOSHACK","U_M_M_BHT_BENEDICTALLBRIGHT","U_M_M_BHT_BLACKWATERHUNT","U_M_M_BHT_LOVER",
  "U_M_M_BHT_MINEFOREMAN","U_M_M_BHT_NATHANKIRK","U_M_M_BHT_ODRISCOLLDRUNK","U_M_M_BHT_ODRISCOLLMAULED",
  "U_M_M_BHT_ODRISCOLLSLEEPING","U_M_M_BHT_OLDMAN","U_M_M_BHT_OUTLAWMAULED","U_M_M_BHT_SAINTDENISSALOON",
  "U_M_M_BHT_SHACKESCAPE","U_M_M_BHT_SKINNERBROTHER","U_M_M_BHT_SKINNERSEARCH","U_M_M_BHT_STRAWBERRYDUEL",
  "U_M_M_BULLETCATCHVOLUNTEER_01","U_M_M_BiVForeman_01","U_M_M_BlWTrainStationWorker_01","U_M_M_BwmStablehand_01",
  "U_M_M_CAJHOMESTEAD_01","U_M_M_CHELONIANJUMPER_01","U_M_M_CHELONIANJUMPER_02","U_M_M_CHELONIANJUMPER_03",
  "U_M_M_CHELONIANJUMPER_04","U_M_M_CKTManager_01","U_M_M_CORNWALLDRIVER_01","U_M_M_CRDHOMESTEADTENANT_02",
  "U_M_M_CRDWITNESS_01","U_M_M_CircusWagon_01","U_M_M_CrDHomesteadTenant_01","U_M_M_CreoleCaptain_01",
  "U_M_M_CzPHomesteadFather_01","U_M_M_DorHomesteadHusband_01","U_M_M_EXECUTIONER_01","U_M_M_EmRFarmHand_03",
  "U_M_M_EmRFather_01","U_M_M_FATDUSTER_01","U_M_M_FINALE2_AA_UPPERCLASS_01","U_M_M_GAMDoorman_01",
  "U_M_M_GalaStringQuartet_01","U_M_M_GalaStringQuartet_02","U_M_M_GalaStringQuartet_03","U_M_M_GalaStringQuartet_04",
  "U_M_M_HHRRANCHER_01","U_M_M_HTLHUSBAND_01","U_M_M_HtlForeman_01","U_M_M_HtlRancherBounty_01",
  "U_M_M_ISLBUM_01","U_M_M_LNSOUTLAW_01","U_M_M_LNSOUTLAW_02","U_M_M_LNSOUTLAW_04",
  "U_M_M_LnSWorker_01","U_M_M_LnSWorker_02","U_M_M_LnSWorker_03","U_M_M_LnSWorker_04",
  "U_M_M_LrsHomesteadTenant_01","U_M_M_MFRRANCHER_01","U_M_M_MUD3PIMP_01","U_M_M_NBXGraverobber_01",
  "U_M_M_NBXGraverobber_02","U_M_M_NBXGraverobber_03","U_M_M_NBXGraverobber_04","U_M_M_NBXGraverobber_05",
  "U_M_M_NBXLiveryWorker_01","U_M_M_NBXRIVERBOATPITBOSS_01","U_M_M_NBXRIVERBOATTARGET_01","U_M_M_NBXShadyDealer_01",
  "U_M_M_NbxBankerBounty_01","U_M_M_NbxBartender_01","U_M_M_NbxBartender_02","U_M_M_NbxBoatTicketSeller_01",
  "U_M_M_NbxBronteAsc_01","U_M_M_NbxBronteGoon_01","U_M_M_NbxBronteSecForm_01","U_M_M_NbxGeneralStoreOwner_01",
  "U_M_M_NbxGunsmith_01","U_M_M_NbxMusician_01","U_M_M_NbxPriest_01","U_M_M_NbxResident_01",
  "U_M_M_NbxResident_02","U_M_M_NbxResident_03","U_M_M_NbxResident_04","U_M_M_NbxSkiffDriver_01",
  "U_M_M_ODDFELLOWPARTICIPANT_01","U_M_M_ODriscollBrawler_01","U_M_M_ORPGUARD_01","U_M_M_RHDDOCTOR_01",
  "U_M_M_RIODONKEYRIDER_01","U_M_M_RKFRANCHER_01","U_M_M_RKRDONKEYRIDER_01","U_M_M_RWFRANCHER_01",
  "U_M_M_RaCForeman_01","U_M_M_RaCQuarterMaster_01","U_M_M_RhdBackupDeputy_01","U_M_M_RhdBackupDeputy_02",
  "U_M_M_RhdBartender_01","U_M_M_RhdFiddlePlayer_01","U_M_M_RhdGenStoreOwner_01","U_M_M_RhdGenStoreOwner_02",
  "U_M_M_RhdGunsmith_01","U_M_M_RhdPreacher_01","U_M_M_RhdSheriff_01","U_M_M_RhdTrainStationWorker_01",
  "U_M_M_RhdUndertaker_01","U_M_M_SDBANKGUARD_01","U_M_M_SDCUSTOMVENDOR_01","U_M_M_SDEXOTICSSHOPKEEPER_01",
  "U_M_M_SDPHOTOGRAPHER_01","U_M_M_SDPoliceChief_01","U_M_M_SDSTRONGWOMANASSISTANT_01","U_M_M_SDTRAPPER_01",
  "U_M_M_SDWEALTHYTRAVELLER_01","U_M_M_SHACKSERIALKILLER_01","U_M_M_SHACKTWIN_01","U_M_M_SHACKTWIN_02",
  "U_M_M_SKINNYOLDGUY_01","U_M_M_STORY_ARMADILLO_01","U_M_M_STORY_CHELONIAN_01","U_M_M_STORY_EMERALDRANCH_01",
  "U_M_M_STORY_SDSTATUE_01","U_M_M_STORY_TUMBLEWEED_01","U_M_M_STRWELCOMECENTER_01","U_M_M_StrFreightStationOwner_01",
  "U_M_M_StrGenStoreOwner_01","U_M_M_StrSherriff_01","U_M_M_TUMTRAINSTATIONWORKER_01","U_M_M_TumBartender_01",
  "U_M_M_TumButcher_01","U_M_M_TumGunsmith_01","U_M_M_UNIDUSTERHENCHMAN_01","U_M_M_UNIDUSTERHENCHMAN_02",
  "U_M_M_UNIDUSTERHENCHMAN_03","U_M_M_UNIONLEADER_01","U_M_M_UNIONLEADER_02","U_M_M_UniBountyHunter_01",
  "U_M_M_UniBountyHunter_02","U_M_M_UniDusterLeader_01","U_M_M_UniExConfedsBounty_01","U_M_M_UniPeepingTom_01",
  "U_M_M_VALBUTCHER_01","U_M_M_VALTHEMAN_01","U_M_M_ValAuctionForman_01","U_M_M_ValAuctionForman_02",
  "U_M_M_ValBarber_01","U_M_M_ValBartender_01","U_M_M_ValBearTrap_01","U_M_M_ValDoctor_01",
  "U_M_M_ValGenStoreOwner_01","U_M_M_ValGunsmith_01","U_M_M_ValHotelOwner_01","U_M_M_ValPokerPlayer_01",
  "U_M_M_ValPokerPlayer_02","U_M_M_ValPoopingMan_01","U_M_M_ValSheriff_01","U_M_M_ValTownfolk_01",
  "U_M_M_ValTownfolk_02","U_M_M_VhtStationClerk_01","U_M_M_WAPOFFICIAL_01","U_M_M_WaLGENERALSTOREOWNER_01",
  "U_M_M_WtCCowboy_04","U_M_M_lnsoutlaw_03","U_M_M_story_CANNIBAL_01","U_M_M_story_COPPERHEAD_01",
  "U_M_M_story_CREEPER_01","U_M_M_story_HUNTER_01","U_M_M_story_MANZANITA_01","U_M_M_story_MURFEE_01",
  "U_M_M_story_PIGFARM_01","U_M_M_story_PRINCESS_01","U_M_M_story_REDHARLOW_01","U_M_M_story_RHODES_01",
  "U_M_M_story_SPECTRE_01","U_M_M_story_TREASURE_01","U_M_M_story_VALENTINE_01","U_M_O_ARMBARTENDER_01",
  "U_M_O_AsbSheriff_01","U_M_O_BHT_DOCWORMWOOD","U_M_O_BLWPHOTOGRAPHER_01","U_M_O_BlWBartender_01",
  "U_M_O_BlWGeneralStoreOwner_01","U_M_O_BlWPoliceChief_01","U_M_O_CMRCIVILWARCOMMANDO_01","U_M_O_CaJHomestead_01",
  "U_M_O_MaPWiseOldMan_01","U_M_O_OLDCAJUN_01","U_M_O_PSHRancher_01","U_M_O_RigTrainStationWorker_01",
  "U_M_O_ValBartender_01","U_M_O_VhTExoticShopkeeper_01","U_M_Y_CZPHOMESTEADSON_04","U_M_Y_CZPHOMESTEADSON_05",
  "U_M_Y_CajHomeStead_01","U_M_Y_CzPHomesteadSon_01","U_M_Y_CzPHomesteadSon_02","U_M_Y_CzPHomesteadSon_03",
  "U_M_Y_DuelListBounty_01","U_M_Y_EmRSon_01","U_M_Y_HtlWorker_01","U_M_Y_HtlWorker_02",
  "U_M_Y_ShackStarvingKid_01",
};

static const char *const ANIMAL_LIST[] = {
  "A_C_Alligator_01","A_C_Alligator_02","A_C_Alligator_03","A_C_Armadillo_01",
  "A_C_Badger_01","A_C_Bat_01","A_C_BearBlack_01","A_C_Bear_01",
  "A_C_Beaver_01","A_C_BigHornRam_01","A_C_BlueJay_01","A_C_BoarLegendary_01",
  "A_C_Boar_01","A_C_Buck_01","A_C_Buffalo_01","A_C_Buffalo_Tatanka_01",
  "A_C_Bull_01","A_C_CaliforniaCondor_01","A_C_Cardinal_01","A_C_CarolinaParakeet_01",
  "A_C_Cat_01","A_C_CedarWaxwing_01","A_C_Chicken_01","A_C_Chipmunk_01",
  "A_C_Cormorant_01","A_C_Cougar_01","A_C_Cougar_03","A_C_Cow",
  "A_C_Coyote_01","A_C_Crab_01","A_C_CraneWhooping_01","A_C_Crawfish_01",
  "A_C_Crow_01","A_C_Deer_01","A_C_DogAmericanFoxhound_01","A_C_DogAustralianSheperd_01",
  "A_C_DogBluetickCoonhound_01","A_C_DogCatahoulaCur_01","A_C_DogChesBayRetriever_01","A_C_DogCollie_01",
  "A_C_DogHobo_01","A_C_DogHound_01","A_C_DogHusky_01","A_C_DogLab_01",
  "A_C_DogLion_01","A_C_DogPoodle_01","A_C_DogRufus_01","A_C_DogStreet_01",
  "A_C_Donkey","A_C_Donkey_01","A_C_Duck_01","A_C_EAGLE_01",
  "A_C_Egret_01","A_C_Elk_01","A_C_FishBluegil_01_ms","A_C_FishBluegil_01_sm",
  "A_C_FishBullHeadCat_01_ms","A_C_FishBullHeadCat_01_sm","A_C_FishChainPickerel_01_ms","A_C_FishChainPickerel_01_sm",
  "A_C_FishChannelCatfish_01_XL","A_C_FishChannelCatfish_01_lg","A_C_FishLakeSturgeon_01_lg","A_C_FishLargeMouthBass_01_lg",
  "A_C_FishLargeMouthBass_01_ms","A_C_FishLongNoseGar_01_lg","A_C_FishMuskie_01_lg","A_C_FishNorthernPike_01_lg",
  "A_C_FishPerch_01_ms","A_C_FishPerch_01_sm","A_C_FishRainbowTrout_01_lg","A_C_FishRainbowTrout_01_ms",
  "A_C_FishRedfinPickerel_01_ms","A_C_FishRedfinPickerel_01_sm","A_C_FishRockBass_01_ms","A_C_FishRockBass_01_sm",
  "A_C_FishSalmonSockeye_01_lg","A_C_FishSalmonSockeye_01_ml","A_C_FishSalmonSockeye_01_ms","A_C_FishSmallMouthBass_01_lg",
  "A_C_FishSmallMouthBass_01_ms","A_C_Fox_01","A_C_FrogBull_01","A_C_GilaMonster_01",
  "A_C_Goat_01","A_C_GooseCanada_01","A_C_Hawk_01","A_C_Heron_01",
  "A_C_IguanaDesert_01","A_C_Iguana_01","A_C_Javelina_01","A_C_LionMangy_01",
  "A_C_Loon_01","A_C_Moose_01","A_C_Muskrat_01","A_C_Oriole_01",
  "A_C_Owl_01","A_C_Ox_01","A_C_PantherLegendaryr_01","A_C_Panther_01",
  "A_C_Parrot_01","A_C_Pelican_01","A_C_Pheasant_01","A_C_Pig_01",
  "A_C_Pigeon","A_C_Possum_01","A_C_PrairieChicken_01","A_C_Pronghorn_01",
  "A_C_Quail_01","A_C_Rabbit_01","A_C_Raccoon_01","A_C_Rat_01",
  "A_C_Raven_01","A_C_RedFootedBooby_01","A_C_Robin_01","A_C_Rooster_01",
  "A_C_RoseateSpoonbill_01","A_C_Seagull_01","A_C_SharkHammerhead_01","A_C_SharkTiger",
  "A_C_Sheep_01","A_C_Skunk_01","A_C_SnakeBlackTailRattle_01","A_C_SnakeFerDeLance_01",
  "A_C_SnakeRedBoa10ft_01","A_C_SnakeRedBoa_01","A_C_SnakeWater_01","A_C_Snake_01",
  "A_C_SongBird_01","A_C_Sparrow_01","A_C_Spot_Gang_Charles","A_C_Squirrel_01",
  "A_C_Toad_01","A_C_TurkeyWild_01","A_C_Turkey_01","A_C_Turkey_02",
  "A_C_TurtleSea_01","A_C_TurtleSnapping_01","A_C_Vulture_01","A_C_Wolf",
  "A_C_Wolf_Medium","A_C_Wolf_Small","A_C_Woodpecker_01","A_C_Woodpecker_02",
};

static const char *const HORSE_LIST[] = {
  "A_C_HORSE_MISSOURIFOXTROTTER_BLUEROAN","A_C_HORSE_MISSOURIFOXTROTTER_DAPPLEGREY","A_C_HORSE_MUSTANG_BLACKOVERO",
  "A_C_HORSE_MUSTANG_BUCKSKIN","A_C_HORSE_MUSTANG_CHESTNUTTOVERO","A_C_HORSE_MUSTANG_REDDUNOVERO",
  "A_C_HORSE_TURKOMAN_BLACK","A_C_HORSE_TURKOMAN_CHESTNUT","A_C_HORSE_TURKOMAN_GREY",
  "A_C_HORSE_TURKOMAN_PERLINO","A_C_Horse_AmericanPaint_Greyovero","A_C_Horse_AmericanPaint_Overo",
  "A_C_Horse_AmericanPaint_SplashedWhite","A_C_Horse_AmericanPaint_Tobiano","A_C_Horse_AmericanStandardbred_Black",
  "A_C_Horse_AmericanStandardbred_Buckskin","A_C_Horse_AmericanStandardbred_Lightbuckskin","A_C_Horse_AmericanStandardbred_PalominoDapple",
  "A_C_Horse_AmericanStandardbred_SilverTailBuckskin","A_C_Horse_Andalusian_DarkBay","A_C_Horse_Andalusian_Perlino",
  "A_C_Horse_Andalusian_RoseGray","A_C_Horse_Appaloosa_BlackSnowflake","A_C_Horse_Appaloosa_Blanket",
  "A_C_Horse_Appaloosa_BrownLeopard","A_C_Horse_Appaloosa_FewSpotted_PC","A_C_Horse_Appaloosa_Leopard",
  "A_C_Horse_Appaloosa_LeopardBlanket","A_C_Horse_Arabian_Black","A_C_Horse_Arabian_Grey",
  "A_C_Horse_Arabian_RedChestnut","A_C_Horse_Arabian_RedChestnut_PC","A_C_Horse_Arabian_RoseGreyBay",
  "A_C_Horse_Arabian_WarpedBrindle_PC","A_C_Horse_Arabian_White","A_C_Horse_Ardennes_BayRoan",
  "A_C_Horse_Ardennes_IronGreyRoan","A_C_Horse_Ardennes_StrawberryRoan","A_C_Horse_Belgian_BlondChestnut",
  "A_C_Horse_Belgian_MealyChestnut","A_C_Horse_Breton_GrulloDun","A_C_Horse_Breton_MealyDappleBay",
  "A_C_Horse_Breton_RedRoan","A_C_Horse_Breton_Sealbrown","A_C_Horse_Breton_Sorrel",
  "A_C_Horse_Breton_SteelGrey","A_C_Horse_Buell_WarVets","A_C_Horse_Criollo_Baybrindle",
  "A_C_Horse_Criollo_Bayframeovero","A_C_Horse_Criollo_Blueroanovero","A_C_Horse_Criollo_Dun",
  "A_C_Horse_Criollo_Marblesabino","A_C_Horse_Criollo_Sorrelovero","A_C_Horse_DutchWarmblood_ChocolateRoan",
  "A_C_Horse_DutchWarmblood_SealBrown","A_C_Horse_DutchWarmblood_SootyBuckskin","A_C_Horse_EagleFlies",
  "A_C_Horse_Gang_Bill","A_C_Horse_Gang_Charles","A_C_Horse_Gang_Charles_EndlessSummer",
  "A_C_Horse_Gang_Hosea","A_C_Horse_Gang_Javier","A_C_Horse_Gang_John",
  "A_C_Horse_Gang_Karen","A_C_Horse_Gang_Kieran","A_C_Horse_Gang_Lenny",
  "A_C_Horse_Gang_Micah","A_C_Horse_Gang_Sadie","A_C_Horse_Gang_Sadie_EndlessSummer",
  "A_C_Horse_Gang_Sean","A_C_Horse_Gang_Trelawney","A_C_Horse_Gang_Uncle",
  "A_C_Horse_Gang_Uncle_EndlessSummer","A_C_Horse_Gang_arthur","A_C_Horse_GypsyCob_PalominoBlagdon",
  "A_C_Horse_GypsyCob_Piebald","A_C_Horse_GypsyCob_Skewbald","A_C_Horse_GypsyCob_SplashedBay",
  "A_C_Horse_GypsyCob_SplashedPiebald","A_C_Horse_GypsyCob_WhiteBlagdon","A_C_Horse_HungarianHalfbred_DarkDappleGrey",
  "A_C_Horse_HungarianHalfbred_FlaxenChestnut","A_C_Horse_HungarianHalfbred_LiverChestnut","A_C_Horse_HungarianHalfbred_PiebaldTobiano",
  "A_C_Horse_John_EndlessSummer","A_C_Horse_KentuckySaddle_Black","A_C_Horse_KentuckySaddle_ButterMilkBuckskin_PC",
  "A_C_Horse_KentuckySaddle_ChestnutPinto","A_C_Horse_KentuckySaddle_Grey","A_C_Horse_KentuckySaddle_SilverBay",
  "A_C_Horse_Kladruber_Black","A_C_Horse_Kladruber_Cremello","A_C_Horse_Kladruber_Dapplerosegrey",
  "A_C_Horse_Kladruber_Grey","A_C_Horse_Kladruber_Silver","A_C_Horse_Kladruber_White",
  "A_C_Horse_MP_Mangy_Backup","A_C_Horse_MissouriFoxTrotter_AmberChampagne","A_C_Horse_MissouriFoxTrotter_Blacktovero",
  "A_C_Horse_MissouriFoxTrotter_Buckskinbrindle","A_C_Horse_MissouriFoxTrotter_SableChampagne","A_C_Horse_MissouriFoxTrotter_SilverDapplePinto",
  "A_C_Horse_Morgan_Bay","A_C_Horse_Morgan_BayRoan","A_C_Horse_Morgan_FlaxenChestnut",
  "A_C_Horse_Morgan_LiverChestnut_PC","A_C_Horse_Morgan_Palomino","A_C_Horse_MurfreeBrood_Mange_01",
  "A_C_Horse_MurfreeBrood_Mange_02","A_C_Horse_MurfreeBrood_Mange_03","A_C_Horse_Mustang_GoldenDun",
  "A_C_Horse_Mustang_GrulloDun","A_C_Horse_Mustang_TigerStripedBay","A_C_Horse_Mustang_WildBay",
  "A_C_Horse_Nokota_BlueRoan","A_C_Horse_Nokota_ReverseDappleRoan","A_C_Horse_Nokota_WhiteRoan",
  "A_C_Horse_NorfolkRoadster_Black","A_C_Horse_NorfolkRoadster_DappledBuckskin","A_C_Horse_NorfolkRoadster_PiebaldRoan",
  "A_C_Horse_NorfolkRoadster_RoseGrey","A_C_Horse_NorfolkRoadster_SpeckledGrey","A_C_Horse_NorfolkRoadster_SpottedTricolor",
  "A_C_Horse_Shire_DarkBay","A_C_Horse_Shire_LightGrey","A_C_Horse_Shire_RavenBlack",
  "A_C_Horse_SuffolkPunch_RedChestnut","A_C_Horse_SuffolkPunch_Sorrel","A_C_Horse_TennesseeWalker_BlackRabicano",
  "A_C_Horse_TennesseeWalker_Chestnut","A_C_Horse_TennesseeWalker_DappleBay","A_C_Horse_TennesseeWalker_FlaxenRoan",
  "A_C_Horse_TennesseeWalker_GoldPalomino_PC","A_C_Horse_TennesseeWalker_MahoganyBay","A_C_Horse_TennesseeWalker_RedRoan",
  "A_C_Horse_Thoroughbred_BlackChestnut","A_C_Horse_Thoroughbred_BloodBay","A_C_Horse_Thoroughbred_Brindle",
  "A_C_Horse_Thoroughbred_DappleGrey","A_C_Horse_Thoroughbred_ReverseDappleBlack","A_C_Horse_Turkoman_DarkBay",
  "A_C_Horse_Turkoman_Gold","A_C_Horse_Turkoman_Silver","A_C_Horse_Winter02_01",
};

/* verified wagon models from ALL_rdr2_strings.txt (40) */
static const char *const WAGON_LBL[] = {
  "Stagecoach 001x","Stagecoach 002x","Stagecoach 003x","Stagecoach 004x","Stagecoach 004_2x","Stagecoach 005x",
  "Stagecoach 006x","Coach 2","Coach 3","Coach 4","Coach 5","Coach 6",
  "Chuckwagon 000x","Chuckwagon 002x","Armored Car 01x","Armored Car 03x","Armoured Wagon 01x","Bounty Wagon",
  "Police Wagon 01x","Police Gatling Wagon","Prison Wagon 01x","Gatling Chuckwagon","Circus Wagon 01x","Circus Wagon 02x",
  "Dairy Wagon 01x","Doc Wagon 01x","Traveller Wagon 01x","Work Wagon 01x","Wagon 05x 2","Oil Wagon 01x",
  "Oil Wagon 02x","Supply Wagon","Supply Wagon 2","Coal Wagon","Coal Hopper 01x","Mine Cart 01x",
  "Army Supply Wagon","Wagon 03 (cut)","Wagon 04 (cut)","Wagon 06 (cut)",
};
static const char *const WAGON_MDL[] = {
  "stagecoach001x","stagecoach002x","stagecoach003x","stagecoach004x","stagecoach004_2x","stagecoach005x",
  "stagecoach006x","coach2","coach3","coach4","coach5","coach6",
  "chuckwagon000x","chuckwagon002x","armoredCar01x","armoredCar03x","wagonarmoured01x","bountywagon01x",
  "policewagon01x","policeWagongatling01x","wagonPrison01x","gatchuck_2","wagonCircus01x","wagonCircus02x",
  "wagondairy01x","wagondoc01x","wagontraveller01x","wagonwork01x","wagon05x_2","oilWagon01x",
  "oilWagon02x","supplywagon","supplywagon2","coal_wagon","coalHopper01x","mineCart01x",
  "ArmySupplyWagon","coach3_cutscene","chuckwagon000x","chuckwagon002x",
};
PAIR_OK(WAGON_LBL, WAGON_MDL);

static const char *const BOAT_LBL[] = {
  "Steam Boat","Rowboat","Swamp Rowboat","Swamp Rowboat 02","Canoe","Canoe with Tree Trunk",
  "Pirogue","Pirogue 2","Keelboat","Guama Ship 02","NBD Guama Ship","NBD Guama Ship 2",
  "Turbine Boat","Horse Boat","RC Boat","Hot Air Balloon","Breach Cannon","Gatling Gun",
  "Maxim Gatling","Hotchkiss Cannon","Smuggler 02","Steamer Dummy","Mine Cart","Trolley 01x",
};
static const char *const BOAT_MDL[] = {
  "boatsteam02x","rowboat","rowboatSwamp","rowboatSwamp02","canoe","canoeTreeTrunk",
  "pirogue","pirogue2","keelboat","ship_guama02","ship_nbdGuama","ship_nbdGuama2",
  "turbineboat","horseBoat","rcBoat","hotAirBalloon01","breach_cannon","gatling_gun",
  "gatlingMaxim02","hotchkiss_cannon","smuggler02","steamerDummy","mineCart01x","trolley01x",
};
PAIR_OK(BOAT_LBL, BOAT_MDL);

static const char *const TRAIN_LBL[] = {
  "North Steamer 01x","North Coal Car","North Flatcar","North Passenger 01x","North Passenger 03x","Winter Steamer",
  "Winter Coal Car","Private Armoured","Private Baggage 01x","Private Boxcar 01x","Private Boxcar 02x","Private Boxcar 04x",
  "Private Coal Car 01x","Private Dining 01x","Private Flatcar 01x","Private Open Sleeper 01x","Private Open Sleeper 02x","Private Passenger 01x",
  "Private Rooms 01x","Private Steamer 01x","Private Observation Car","Caboose","Midland Boxcar","Midland Refrigerator Car",
};
static const char *const TRAIN_MDL[] = {
  "northsteamer01x","northcoalcar01x","northflatcar01x","northpassenger01x","northpassenger03x","winterSteamer",
  "wintercoalcar","privateArmoured","privatebaggage01x","privateboxcar01x","privateboxcar02x","privateboxcar04x",
  "privatecoalcar01x","privatedining01x","privateflatcar01x","privateopensleeper01x","privateopensleeper02x","privatepassenger01x",
  "privaterooms01x","privatesteamer01x","privateObservationcar","caboose01x","midlandboxcar05x","midlandrefrigeratorcar",
};
PAIR_OK(TRAIN_LBL, TRAIN_MDL);

static const char *const LEGA_LBL[] = {
  "Bharati Grizzly Bear","Cogi Boar","Cross Fox","Emerald Wolf","Ghost Panther","Giaguaro Panther",
  "Golden Spirit Bear","Icahi Boar","Iguga Cougar","Inahme Elk","Katata Elk","Knight Moose",
  "Marble Fox","Maza Cougar","Midnight Paw Coyote","Milk Coyote",
};
static const char *const LEGA_MDL[] = {
  "A_C_Bear_01","A_C_BoarLegendary_01","A_C_Fox_01","A_C_Wolf_Medium","A_C_Panther_01","A_C_PantherLegendaryr_01",
  "A_C_Bear_01","A_C_BoarLegendary_01","A_C_Cougar_03","A_C_Elk_01","A_C_Elk_01","A_C_Moose_01",
  "A_C_Fox_01","A_C_Cougar_01","A_C_Coyote_01","A_C_Coyote_01",
};
PAIR_OK(LEGA_LBL, LEGA_MDL);

static const char *const LEGB_LBL[] = {
  "Moon Beaver","Moonstone Wolf","Mud Runner Buck","Night Beaver","Nightwalker Panther","Onyx Wolf",
  "Ota Fox","Owiza Bear","Ozula Elk","Payta Bison","Red Streak Coyote","Ridgeback Spirit Bear",
  "Ruddy Moose","Sapa Cougar","Shadow Buck","Snow Buck",
};
static const char *const LEGB_MDL[] = {
  "A_C_Beaver_01","A_C_Wolf_Medium","A_C_Buck_01","A_C_Beaver_01","A_C_PantherLegendaryr_01","A_C_Wolf",
  "A_C_Fox_01","A_C_BearBlack_01","A_C_Elk_01","A_C_Buffalo_Tatanka_01","A_C_Coyote_01","A_C_Bear_01",
  "A_C_Moose_01","A_C_Cougar_03","A_C_Buck_01","A_C_Buck_01",
};
PAIR_OK(LEGB_LBL, LEGB_MDL);

static const char *const LEGC_LBL[] = {
  "Snowflake Moose","Sun Gator","Tatanka Bison","Teca Gator","Wakpa Boar","Winyan Bison",
  "Zizi Beaver","Banded Gator","Bull Gator","Iwakta Panther","Legendary White Bison","Chalk Horn Ram",
  "Gabbro Horn Ram","Granite Horn Ram","Rutile Horn Ram",
};
static const char *const LEGC_MDL[] = {
  "A_C_Moose_01","A_C_Alligator_02","A_C_Buffalo_Tatanka_01","A_C_Alligator_03","A_C_BoarLegendary_01","A_C_Buffalo_Tatanka_01",
  "A_C_Beaver_01","A_C_Alligator_01","A_C_Alligator_03","A_C_Panther_01","A_C_Buffalo_Tatanka_01","A_C_BigHornRam_01",
  "A_C_BigHornRam_01","A_C_BigHornRam_01","A_C_BigHornRam_01",
};
PAIR_OK(LEGC_LBL, LEGC_MDL);

static const char *const TRAVEL_LBL[] = {
  "Valentine","Strawberry","Rhodes","Emerald Ranch","Saint Denis","Van Horn","Annesburg","Colter",
  "Horseshoe Overlook","Clemens Point","Shady Belle","Lagras","Beaver Hollow","Wapiti Reservation","Blackwater",
  "Beecher's Hope","MacFarlane's Ranch","Armadillo","Tumbleweed","Manzanita Post","Sisika Island","Guarma",
  "Fort Wallace","Mount Hagen",
};
static const float TRAVEL_XYZ[][3] = {
  {-231.34f, 703.27f, 113.74f}, {-1731.43f, -412.90f, 154.87f}, {1232.21f, -1251.09f, 73.68f},
  {1418.27f, 316.29f, 88.49f},  {2328.74f, -1096.29f, 44.74f},  {2983.45f, 430.15f, 51.18f},
  {2904.37f, 1248.81f, 44.87f}, {-1343.56f, 2425.95f, 307.40f}, {-69.79f, 109.28f, 89.52f},
  {843.99f, -1029.49f, 51.99f}, {1763.23f, -1772.34f, 50.68f},  {2105.41f, -682.16f, 42.27f},
  {2401.96f, 1237.94f, 102.54f},{448.93f, 2239.87f, 248.44f},   {-798.98f, -1247.72f, 43.43f},
  {-1641.80f, -1399.68f, 82.80f},{-2300.93f, -2450.02f, 61.97f}, {-3665.95f, -2612.44f, -14.08f},
  {-5517.38f, -2936.82f, -2.22f},{-1962.67f, -1614.49f, 116.03f},{3136.87f, -767.74f, 44.82f},
  {1997.57f, -4499.81f, 41.77f},{361.91f, 1461.30f, 179.20f},   {-1504.35f, 1246.99f, 313.68f},
};
PAIR_OK(TRAVEL_LBL, TRAVEL_XYZ);

static const char *const TAROT_LIST[] = {
  "DOCUMENT_CARD_ACE_CUPS","DOCUMENT_CARD_ACE_PENTACLES","DOCUMENT_CARD_ACE_SWORDS","DOCUMENT_CARD_ACE_WANDS",
  "DOCUMENT_CARD_EIGHT_CUPS","DOCUMENT_CARD_EIGHT_PENTACLES","DOCUMENT_CARD_EIGHT_SWORDS","DOCUMENT_CARD_EIGHT_WANDS",
  "DOCUMENT_CARD_FIVE_CUPS","DOCUMENT_CARD_FIVE_PENTACLES","DOCUMENT_CARD_FIVE_SWORDS","DOCUMENT_CARD_FIVE_WANDS",
  "DOCUMENT_CARD_FOUR_CUPS","DOCUMENT_CARD_FOUR_PENTACLES","DOCUMENT_CARD_FOUR_SWORDS","DOCUMENT_CARD_FOUR_WANDS",
  "DOCUMENT_CARD_KING_CUPS","DOCUMENT_CARD_KING_PENTACLES","DOCUMENT_CARD_KING_SWORDS","DOCUMENT_CARD_KING_WANDS",
  "DOCUMENT_CARD_KNIGHT_CUPS","DOCUMENT_CARD_KNIGHT_PENTACLES","DOCUMENT_CARD_KNIGHT_SWORDS","DOCUMENT_CARD_KNIGHT_WANDS",
  "DOCUMENT_CARD_NINE_CUPS","DOCUMENT_CARD_NINE_PENTACLES","DOCUMENT_CARD_NINE_SWORDS","DOCUMENT_CARD_NINE_WANDS",
  "DOCUMENT_CARD_PAGE_CUPS","DOCUMENT_CARD_PAGE_PENTACLES","DOCUMENT_CARD_PAGE_SWORDS","DOCUMENT_CARD_PAGE_WANDS",
  "DOCUMENT_CARD_QUEEN_CUPS","DOCUMENT_CARD_QUEEN_PENTACLES","DOCUMENT_CARD_QUEEN_SWORDS","DOCUMENT_CARD_QUEEN_WANDS",
  "DOCUMENT_CARD_SEVEN_CUPS","DOCUMENT_CARD_SEVEN_PENTACLES","DOCUMENT_CARD_SEVEN_SWORDS","DOCUMENT_CARD_SEVEN_WANDS",
  "DOCUMENT_CARD_SIX_CUPS","DOCUMENT_CARD_SIX_PENTACLES","DOCUMENT_CARD_SIX_SWORDS","DOCUMENT_CARD_SIX_WANDS",
  "DOCUMENT_CARD_TEN_CUPS","DOCUMENT_CARD_TEN_PENTACLES","DOCUMENT_CARD_TEN_SWORDS","DOCUMENT_CARD_TEN_WANDS",
  "DOCUMENT_CARD_THREE_CUPS","DOCUMENT_CARD_THREE_PENTACLES","DOCUMENT_CARD_THREE_SWORDS","DOCUMENT_CARD_THREE_WANDS",
  "DOCUMENT_CARD_TWO_CUPS","DOCUMENT_CARD_TWO_PENTACLES","DOCUMENT_CARD_TWO_SWORDS","DOCUMENT_CARD_TWO_WANDS",
};

static const char *const COIN_LIST[] = {
  "PROVISION_COIN_1700_NY_TKN","PROVISION_COIN_1787_CENT_TKN","PROVISION_COIN_1789_PNY","PROVISION_COIN_1792_LIB_QTR",
  "PROVISION_COIN_1792_NICKEL","PROVISION_COIN_1792_QTR","PROVISION_COIN_1794_SLV_DLR","PROVISION_COIN_1795_HLF_EAG",
  "PROVISION_COIN_1796_HLF_PNY","PROVISION_COIN_1797_GLD_EAG","PROVISION_COIN_1798_SLV_DLR","PROVISION_COIN_1800_FIVE_DLR",
  "PROVISION_COIN_1800_GLD_DLR","PROVISION_COIN_1800_GLD_QTR","PROVISION_COIN_1800_HLF_DIME",
};
static const char *const ARROW_LIST[] = {
  "PROVISION_ARROWHEAD_AGATE","PROVISION_ARROWHEAD_BONE","PROVISION_ARROWHEAD_CHIPPED","PROVISION_ARROWHEAD_CRUDE",
  "PROVISION_ARROWHEAD_FELDSPAR","PROVISION_ARROWHEAD_FLINT","PROVISION_ARROWHEAD_OBSIDIAN","PROVISION_ARROWHEAD_QUARTZ",
  "PROVISION_ARROWHEAD_RAW","PROVISION_ARROWHEAD_ROUGH","PROVISION_ARROWHEAD_SLATE","PROVISION_ARROWHEAD_SPLINTERED",
};
static const char *const HEIR_LIST[] = {
  "PROVISION_HRLM_BRUSH_BOAR","PROVISION_HRLM_BRUSH_EBONY","PROVISION_HRLM_BRUSH_GOATHAIR","PROVISION_HRLM_BRUSH_HORSEHAIR",
  "PROVISION_HRLM_BRUSH_ROSEWOOD","PROVISION_HRLM_BRUSH_ROSEWOOD_NG","PROVISION_HRLM_COMB_BOXWOOD","PROVISION_HRLM_COMB_CHERRYWOOD",
  "PROVISION_HRLM_COMB_IVORY","PROVISION_HRLM_COMB_TORTOISESHELL","PROVISION_HRLM_HAIRPIN_EBONY","PROVISION_HRLM_HAIRPIN_IVORY",
  "PROVISION_HRLM_HAIRPIN_JADE","PROVISION_HRLM_HAIRPIN_METAL","PROVISION_HRLM_HAIRPIN_WOODEN",
};
static const char *const JEWEL_LIST[] = {
  "PROVISION_JEWELRY_AMETHYST_NECKLACE","PROVISION_JEWELRY_BLCK_PEARL_NECKLACE","PROVISION_JEWELRY_CARVED_BRACELET","PROVISION_JEWELRY_CORAL_DNGL_EARRING",
  "PROVISION_JEWELRY_CORAL_RING","PROVISION_JEWELRY_DMND_BNGLE_BRACELET","PROVISION_JEWELRY_DMND_PENDT_EARRING","PROVISION_JEWELRY_DROP_EARRING",
  "PROVISION_JEWELRY_ELK_TOOTH_EARRING","PROVISION_JEWELRY_EMERALD_EARRING","PROVISION_JEWELRY_EMERALD_RING","PROVISION_JEWELRY_FRENCH_DMND_RING",
  "PROVISION_JEWELRY_GLD_BNGLE_BRACELET","PROVISION_JEWELRY_GLD_CROSS_NECKLACE","PROVISION_JEWELRY_GLD_PEARL_NECKLACE","PROVISION_JEWELRY_GLD_PENDT_NECKLACE",
  "PROVISION_JEWELRY_GRNET_BRACELET","PROVISION_JEWELRY_GRNET_POST_EARRING","PROVISION_JEWELRY_MOON_RING","PROVISION_JEWELRY_MTHR_PEARL_NECKLACE",
  "PROVISION_JEWELRY_ONYX_RING","PROVISION_JEWELRY_PEARL_BRACELET","PROVISION_JEWELRY_PEARL_EARRING","PROVISION_JEWELRY_PEARL_RING",
  "PROVISION_JEWELRY_PERS_TURQ_RING","PROVISION_JEWELRY_PORCELAIN_NECKLACE","PROVISION_JEWELRY_QN_DMND_EARRING","PROVISION_JEWELRY_RUDY_DNGL_EARRING",
  "PROVISION_JEWELRY_SLVR_PEARL_NECKLACE","PROVISION_JEWELRY_SPHR_BNGLE_BRACELET","PROVISION_JEWELRY_SPHR_BRACELET","PROVISION_JEWELRY_TOPAZ_NECKLACE",
  "PROVISION_JEWELRY_TOPAZ_RING","PROVISION_JEWEL
