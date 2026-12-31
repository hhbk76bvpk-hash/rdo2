/* ============================================================================
   rdr2menu.c — RDR2 PS4 mod menu "rdr2menu", CUSA08519 / CUSA03041, v1.32
   ONE file: entry + native resolver v2 + tables + pages + apply.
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

/* ---------- 0. plugin entry ---------- */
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
    rdr2_scan();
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

/* ---------- 1. hash natives + resolver v2 ---------- */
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

typedef struct { uint64_t va, len; uint32_t flags; } Seg;
#define NSEG 12
static Seg s_seg[NSEG];
static int s_segn;
static uint8_t *s_img;
static size_t s_len;
static struct { uint64_t h, handler, via; } s_nat[NWANT];
static int s_scanned;
static uint64_t s_bloom[64];

static int in_seg(uint64_t q, int need_exec) {
    for (int i = 0; i < s_segn; i++) {
        uint64_t b = (uint64_t)(uintptr_t)s_img + s_seg[i].va;
        uint64_t e = b + s_seg[i].len;
        if (q >= b && q + 8 <= e) {
            if (!need_exec) return 1;
            if (s_seg[i].flags & 1) return 1;
        }
    }
    return 0;
}
static int in_img(uint64_t q)  { return in_seg(q, 0); }
static int in_exec(uint64_t q) { return in_seg(q, 1); }

static void *as_handler(uint64_t q) {
    if (in_exec(q)) return (void *)(uintptr_t)q;
    if (q && q < 0x20000000ULL) {                /* RVA stored instead of pointer */
        uint64_t r = (uint64_t)(uintptr_t)s_img + q;
        if (in_exec(r)) return (void *)(uintptr_t)r;
    }
    if (in_img(q)) {                             /* slot holding the handler */
        uint64_t r; memcpy(&r, (void *)(uintptr_t)q, 8);
        if (in_exec(r)) return (void *)(uintptr_t)r;
    }
    return 0;
}
static void *code_anchor(uint8_t *p, uint64_t h) {
    (void)h;
    if (p - 2 < s_img) return 0;
    if (p[-2] != 0x48 || p[-1] != 0xB9) return 0;            /* mov rcx, imm64 */
    if (p + 15 > s_img + s_len) return 0;
    if (p[8] != 0x48 || p[9] != 0x8D || p[10] != 0x15) return 0; /* lea rdx, [rip+d] */
    int32_t d; memcpy(&d, p + 11, 4);
    uint64_t t = (uint64_t)(uintptr_t)(p + 15 + d);
    if (in_exec(t)) return (void *)(uintptr_t)t;
    if (in_img(t)) {
        uint64_t r; memcpy(&r, (void *)(uintptr_t)t, 8);
        if (in_exec(r)) return (void *)(uintptr_t)r;
    }
    return 0;
}
static int want_idx(uint64_t h) {
    for (int i = 0; i < NWANT; i++) if (WANT[i] == h) return i;
    return -1;
}
static void bloom_add(uint64_t h) { s_bloom[(h >> 6) & 4095] |= 1ULL << (h & 63); }
static int  bloom_has(uint64_t h) { return (int)((s_bloom[(h >> 6) & 4095] >> (h & 63)) & 1ULL); }

static void rdr2_scan(void) {
    if (s_scanned) return;
    s_scanned = 1;
    for (int i = 0; i < NWANT; i++) { s_nat[i].h = WANT[i]; s_nat[i].handler = 0; s_nat[i].via = 0; }
    s_segn = 0; s_img = (uint8_t *)(uintptr_t)g_base; s_len = 0;
    memset(s_bloom, 0, sizeof s_bloom);
    if (!s_img) return;
    if (!(s_img[0] == 0x7f && s_img[1] == 'E' && s_img[2] == 'L' && s_img[3] == 'F')) return;
    uint64_t phoff = 0; uint16_t phent = 0, phnum = 0;
    memcpy(&phoff, s_img + 0x20, 8);
    memcpy(&phent, s_img + 0x36, 2);
    memcpy(&phnum, s_img + 0x38, 2);
    if (phoff > 0x100000ULL || phent < 0x38 || !phnum || phnum > 96) return;
    for (uint16_t i = 0; i < phnum && s_segn < NSEG; i++) {
        const uint8_t *ph = s_img + phoff + (size_t)i * phent;
        uint32_t type, flags; uint64_t va, ms;
        memcpy(&type, ph, 4); memcpy(&flags, ph + 4, 4);
        memcpy(&va, ph + 0x10, 8); memcpy(&ms, ph + 0x28, 8);
        if (type != 1 || ms == 0) continue;                     /* PT_LOAD only */
        s_seg[s_segn].va = va; s_seg[s_segn].len = ms; s_seg[s_segn].flags = flags; s_segn++;
        if (va + ms > s_len) s_len = (size_t)(va + ms);
    }
    if (!s_segn || s_len < 0x1000) return;
    for (int i = 0; i < NWANT; i++) bloom_add(WANT[i]);

    for (int si = 0; si < s_segn; si++) {
        uint64_t va = s_seg[si].va, len = s_seg[si].len;
        if (va + len > s_len) len = s_len - va;
        if (len < 16) continue;
        uint8_t *b = s_img + va;
        for (uint64_t o = 0; o + 16 <= len; o++) {
            uint64_t v; memcpy(&v, b + o, 8);
            if (!bloom_has(v)) continue;
            int idx = want_idx(v);
            if (idx < 0 || s_nat[idx].handler) continue;
            uint8_t *p = b + o;
            uint64_t n1; memcpy(&n1, p + 8, 8);
            void *h = as_handler(n1); uint64_t via = 1;          /* {hash, handler} */
            if (!h && o >= 8) {
                uint64_t n0; memcpy(&n0, p - 8, 8);
                h = as_handler(n0); via = 2;                     /* {handler, hash} */
            }
            if (!h) { h = code_anchor(p, v); via = 3; }           /* mov rcx,h ; lea rdx */
            if (h) { s_nat[idx].handler = (uint64_t)(uintptr_t)h; s_nat[idx].via = via; }
        }
    }
}

/* offset fallback: if the base offsets.h happens to have one of these names it is
   used when the hash is not found (all blocks are #ifdef -> zero compile risk) */
static uint64_t fb_off(uint64_t h) {
    (void)h;
#ifdef OFF_REQUEST_MODEL
    if (h == H_REQUEST_MODEL) return OFF_REQUEST_MODEL;
#endif
#ifdef OFF_HAS_MODEL_LOADED
    if (h == H_HAS_MODEL_LOADED) return OFF_HAS_MODEL_LOADED;
#endif
#ifdef OFF_CREATE_PED
    if (h == H_CREATE_PED) return OFF_CREATE_PED;
#endif
#ifdef OFF_CREATE_VEHICLE
    if (h == H_CREATE_VEHICLE) return OFF_CREATE_VEHICLE;
#endif
#ifdef OFF_DELETE_PED
    if (h == H_DELETE_PED) return OFF_DELETE_PED;
#endif
#ifdef OFF_DELETE_VEHICLE
    if (h == H_DELETE_VEHICLE) return OFF_DELETE_VEHICLE;
#endif
#ifdef OFF_SET_PLAYER_MODEL
    if (h == H_SET_PLAYER_MODEL) return OFF_SET_PLAYER_MODEL;
#endif
#ifdef OFF_GET_ENTITY_MODEL
    if (h == H_GET_ENTITY_MODEL) return OFF_GET_ENTITY_MODEL;
#endif
#ifdef OFF_GET_OFFSET_WORLD_COORDS
    if (h == H_GET_OFFSET_WORLD_COORDS) return OFF_GET_OFFSET_WORLD_COORDS;
#endif
#ifdef OFF_SET_ENTITY_HEADING
    if (h == H_SET_ENTITY_HEADING) return OFF_SET_ENTITY_HEADING;
#endif
#ifdef OFF_GET_ENTITY_HEADING
    if (h == H_GET_ENTITY_HEADING) return OFF_GET_ENTITY_HEADING;
#endif
#ifdef OFF_SET_ENTITY_AS_MISSION_ENTITY
    if (h == H_SET_ENTITY_AS_MISSION_ENTITY) return OFF_SET_ENTITY_AS_MISSION_ENTITY;
#endif
#ifdef OFF_SET_VEHICLE_ON_GROUND
    if (h == H_SET_VEHICLE_ON_GROUND) return OFF_SET_VEHICLE_ON_GROUND;
#endif
#ifdef OFF_SET_PED_INTO_VEHICLE
    if (h == H_SET_PED_INTO_VEHICLE) return OFF_SET_PED_INTO_VEHICLE;
#endif
#ifdef OFF_SET_PED_FLEE_ATTRIBUTES
    if (h == H_SET_PED_FLEE_ATTRIBUTES) return OFF_SET_PED_FLEE_ATTRIBUTES;
#endif
#ifdef OFF_SET_PED_COMBAT_ATTRIBUTES
    if (h == H_SET_PED_COMBAT_ATTRIBUTES) return OFF_SET_PED_COMBAT_ATTRIBUTES;
#endif
#ifdef OFF_DISPLAY_HUD
    if (h == H_DISPLAY_HUD) return OFF_DISPLAY_HUD;
#endif
#ifdef OFF_DELETE_ALL_TRAINS
    if (h == H_DELETE_ALL_TRAINS) return OFF_DELETE_ALL_TRAINS;
#endif
#ifdef OFF_SET_TRAIN_SPEED
    if (h == H_SET_TRAIN_SPEED) return OFF_SET_TRAIN_SPEED;
#endif
#ifdef OFF_SET_TRAIN_CRUISE_SPEED
    if (h == H_SET_TRAIN_CRUISE_SPEED) return OFF_SET_TRAIN_CRUISE_SPEED;
#endif
#ifdef OFF_GET_WAYPOINT_COORDS
    if (h == H_GET_WAYPOINT_COORDS) return OFF_GET_WAYPOINT_COORDS;
#endif
#ifdef OFF__GET_WAYPOINT_COORDS
    if (h == H_GET_WAYPOINT_COORDS) return OFF__GET_WAYPOINT_COORDS;
#endif
#ifdef OFF_SET_PED_CAN_RAGDOLL
    if (h == H_SET_PED_CAN_RAGDOLL) return OFF_SET_PED_CAN_RAGDOLL;
#endif
    return 0;
}

static void *nat_find(uint64_t h) {
    if (!s_scanned) rdr2_scan();
    int idx = want_idx(h);
    if (idx >= 0) return (void *)(uintptr_t)s_nat[idx].handler;
    return 0;
}
static void *nat_ptr(uint64_t h) {
    void *p = nat_find(h);
    if (p) return p;
    uint64_t o = fb_off(h);
    return o ? (void *)(uintptr_t)(g_base + o) : 0;
}
static int nat_ok(uint64_t h) { return nat_ptr(h) != 0; }

static uint64_t nh(uint64_t h, const uint64_t *a, uint32_t n) {
    void *p = nat_ptr(h);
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

/* ---------- 2. state + ini ---------- */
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

/* ---------- 3. helpers ---------- */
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
static SV3 t_offs(int e, float ox, float oy, float oz) {
    SV3 o; memset(&o, 0, sizeof o);
    if (!e) return o;
    void *p = nat_ptr(H_GET_OFFSET_WORLD_COORDS);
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
        if (s_last_veh) { if (nat_ok(H_DELETE_VEHICLE)) NH1(H_DELETE_VEHICLE, (uint32_t)s_last); }
        else            { if (nat_ok(H_DELETE_PED))     NH1(H_DELETE_PED,     (uint32_t)s_last); }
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
    void *wp = nat_ptr(H_GET_WAYPOINT_COORDS);
    if (!wp) return 0;
    uint64_t buf[16]; memset(buf, 0, sizeof buf);
    buf[0] = (uint64_t)(uintptr_t)&w; buf[1] = (uint64_t)(uintptr_t)&w;
    NativeCtx ctx = {0}; ctx.ret = &w; ctx.argc = 2; ctx.args = buf;
    ((native_fn)wp)(&ctx);
    if (w.x == 0.0f && w.y == 0.0f) return 0;
    o[0] = w.x; o[1] = w.y; o[2] = w.z;
    return 1;
}

/* ---------- 4. tables ---------- */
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
  "CS_Meredith","CS_M MeredithsMother","CS_MicahBell","CS_MicahsNemesis",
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

static const char *const WAGON_LBL[] = {
  "Stagecoach 001x","Stagecoach 002x","Stagecoach 003x","Stagecoach 004x","Stagecoach 004_2x","Stagecoach 005x",
  "Stagecoach 006x","Coach 2","Coach 3","Coach 4","Coach 5","Coach 6",
  "Chuckwagon 000x","Chuckwagon 002x","Armored Car 01x","Armored Car 03x","Armoured Wagon 01x","Bounty Wagon",
  "Police Wagon 01x","Police Gatling Wagon","Prison Wagon 01x","Gatling Chuckwagon","Circus Wagon 01x","Circus Wagon 02x",
  "Dairy Wagon 01x","Doc Wagon 01x","Traveller Wagon 01x","Work Wagon 01x","Wagon 05x 2","Oil Wagon 01x",
  "Oil Wagon 02x","Supply Wagon","Supply Wagon 2","Coal Wagon","Coal Hopper 01x","Mine Cart 01x",
  "Army Supply Wagon","Coach 3 (cut)","Chuckwagon 000x","Chuckwagon 002x",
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
  "PROVISION_JEWELRY_TOPAZ_RING","PROVISION_JEWELRY_TURQUOISE_BRACELET","PROVISION_JEWELRY_TURQUOISE_RING","PROVISION_JEWELRY_TURQ_STUD_EARRING",
  "PROVISION_JEWELRY_WHTGLD_DMND_RING","PROVISION_JEWELRY_WHT_DMND_EARRING","PROVISION_JEWELRY_YLWGLD_DMND_RING",
};
static const char *const BOTTLE_LIST[] = {
  "CONSUMABLE_CARIB_RUM","CONSUMABLE_COGNAC","CONSUMABLE_CYPRUS_BRANDY","CONSUMABLE_IRISH_WHISKEY",
  "CONSUMABLE_LONDRY_GIN","CONSUMABLE_OLDTOM_GIN","CONSUMABLE_PLYMOUTH_GIN","CONSUMABLE_SCOTCH_WHISKEY",
  "CONSUMABLE_TENN_WHISKEY",
};

/* ---------- 5. pages ---------- */
static int s_preset_idx, s_ped_idx, s_animal_idx, s_horse_idx, s_wagon_idx,
           s_boat_idx, s_train_idx, s_travel_idx, s_leg_a, s_leg_b, s_leg_c;

static SV3 s_loc; static int s_has_loc = 0;
static void loc_save(void) {
    int p = t_ped(); if (!p) return;
    s_loc = t_pos(p); s_has_loc = 1;
    ui_notify("location saved (slot 1)");
}
static void loc_load(void) {
    int p = t_ped(); if (!p) return;
    if (!s_has_loc) { ui_notify("no saved location"); return; }
    t_setpos((uint32_t)p, s_loc.x, s_loc.y, s_loc.z);
    ui_notify("teleported to saved");
}

static void p_max_stats(void) {
    int ped = t_ped(); if (!ped) return;
    for (int i = 0; i < 3; i++) {
        nat_call(g_base, OFF_SET_ATTRIBUTE_BASE_RANK, (uint64_t[]){(uint32_t)ped, (uint32_t)i, 10u}, 3);
        nat_call(g_base, OFF__SET_ATTRIBUTE_CORE_VALUE, (uint64_t[]){(uint32_t)ped, (uint32_t)i, 100u}, 3);
    }
    ui_notify("stats maxed");
}
static void p_heal(void) {
    int ped = t_ped(); if (!ped) return;
    int mx = (int)nat_call(g_base, OFF_GET_ENTITY_MAX_HEALTH, (uint64_t[]){(uint32_t)ped}, 1);
    if (mx <= 0) mx = 200;
    for (int i = 0; i < 3; i++)
        nat_call(g_base, OFF__SET_ATTRIBUTE_CORE_VALUE, (uint64_t[]){(uint32_t)ped, (uint32_t)i, 100u}, 3);
    nat_call(g_base, OFF_SET_ENTITY_HEALTH, (uint64_t[]){(uint32_t)ped, (uint32_t)mx, 0u}, 3);
    ui_notify("healed");
}
static void p_explode(void) {
    int ped = t_ped(); if (!ped) return;
    SV3 p = t_pos(ped);
    t_explode((uint32_t)ped, p.x, p.y, p.z, 25, 1.0f);
}
static void p_tp_fwd(void) {
    int ped = t_ped(); if (!ped) return;
    SV3 p = t_offs(ped, 0.0f, 2.0f, 0.0f);
    t_setpos((uint32_t)ped, p.x, p.y, p.z);
    ui_notify("teleported 2m forward");
}
static void p_coords(void) {
    int ped = t_ped(); if (!ped) return;
    SV3 p = t_pos(ped);
    char m[96]; snprintf(m, sizeof m, "X %.1f  Y %.1f  Z %.1f", p.x, p.y, p.z);
    ui_notify(m);
}
static void p_bodyguard(void) { t_spawn("CS_charlessmith", 0, 2.0f, 0, 1); }

static void page_player(void) {
    ui_title("Player Extra");
    ui_toggle("No Ragdoll", &T.no_ragdoll);
    ui_toggle("Anti Lasso / Hogtie", &T.anti_lasso);
    ui_toggle("Keep Cores Filled", &T.cores);
    ui_toggle("Overpower Cores (gold)", &T.overcores);
    ui_toggle("Hide HUD", &T.hide_hud);
    ui_toggle("Drunk Mode", &T.drunk);
    ui_toggle("No Clip (hold SPRINT)", &T.noclip);
    ui_scroll_int("No Clip Speed", &T.noclip_speed, 1, 10, 1);
    ui_action("Max Stats", p_max_stats);
    ui_action("Heal Player", p_heal);
    ui_action("Explode Player", p_explode);
    ui_action("Teleport 2m Forward", p_tp_fwd);
    ui_action("Show My Coords", p_coords);
    ui_action("Save Location (Slot 1)", loc_save);
    ui_action("Teleport To Saved", loc_load);
    ui_action("Spawn Bodyguard", p_bodyguard);
    ui_action("Delete Last Spawned", t_del_last);
}

static void w_give_extra(void) {
    int ped = t_ped(); if (!ped) return;
    static const char *const W[] = {
      "WEAPON_BOW_IMPROVED","WEAPON_LASSO_REINFORCED","WEAPON_KIT_BINOCULARS",
      "WEAPON_FISHINGROD","WEAPON_MELEE_LANTERN","WEAPON_THROWN_BOLAS",
      "WEAPON_THROWN_TOMAHAWK","WEAPON_THROWN_THROWING_KNIVES","WEAPON_REPEATER_EVANS",
      "WEAPON_RIFLE_ELEPHANT","WEAPON_SNIPERRIFLE_CARCANO","WEAPON_PISTOL_MAUSER"
    };
    for (unsigned i = 0; i < sizeof W / sizeof W[0]; i++) {
        uint32_t w = j32(W[i]);
        nat_call(g_base, OFF_GIVE_WEAPON_TO_PED,
          (uint64_t[]){(uint32_t)ped, w, 500u, 1u, 0u, 0, 0, fx(0.5f), fx(1.0f),
                       0x2CD419DCu, 1u, fx(0.0f), 0}, 13);
        nat_call(g_base, OFF_SET_PED_AMMO, (uint64_t[]){(uint32_t)ped, w, 500u}, 3);
    }
    ui_notify("extra weapons given");
}
static void w_strike(void) {
    int ped = t_ped(); if (!ped) return;
    SV3 c; memset(&c, 0, sizeof c);
    if (!(int)nat_call(g_base, OFF_GET_PED_LAST_WEAPON_IMPACT_COORD,
                       (uint64_t[]){(uint32_t)ped, (uint64_t)(uintptr_t)&c}, 2)) {
        ui_notify("shoot the ground first"); return;
    }
    t_explode((uint32_t)ped, c.x, c.y, c.z, 25, 3.0f);
    ui_notify("lightning strike");
}
static void page_weapons(void) {
    ui_title("Weapons Extra");
    ui_toggle("Infinite Clip", &T.inv_clip);
    ui_toggle("Fire Bullets", &T.fire_bullets);
    ui_toggle("Lightning Bullets", &T.lightning_bullets);
    ui_action("Lightning Strike (last impact)", w_strike);
    ui_action("Give Extra Weapons", w_give_extra);
}

static int s_orig = 0;
static void m_set(uint32_t h) {
    int pl = t_player(), ped = t_ped();
    if (!ped || !pl) return;
    if (!nat_ok(H_SET_PLAYER_MODEL)) { ui_notify("native missing: SET_PLAYER_MODEL"); return; }
    if (!s_orig && nat_ok(H_GET_ENTITY_MODEL))
        s_orig = (int)NH1(H_GET_ENTITY_MODEL, (uint32_t)ped);
    if (!s_orig) s_orig = (int)j32("player_zero");
    if (!t_model_h(h)) return;
    nh(H_SET_PLAYER_MODEL, (uint64_t[]){(uint32_t)pl, h, 0}, 3);
    ui_notify("model changed");
}
static void m_preset(void) { m_set(j32(PRESET_MDL[s_preset_idx])); }
static void m_ped(void)    { m_set(j32(PED_LIST[s_ped_idx])); }
static void m_animal(void) { m_set(j32(ANIMAL_LIST[s_animal_idx])); }
static void m_reset(void)  { m_set((uint32_t)(s_orig ? s_orig : (int)j32("player_zero"))); }

static void page_model(void) {
    ui_title("Model Changer");
    ui_scroll_opt("Preset", &s_preset_idx, PRESET_LBL, NTAB(PRESET_LBL));
    ui_action("Change Model (Preset)", m_preset);
    ui_scroll_opt("Ped", &s_ped_idx, PED_LIST, NTAB(PED_LIST));
    ui_action("Change Model (Ped)", m_ped);
    ui_scroll_opt("Animal", &s_animal_idx, ANIMAL_LIST, NTAB(ANIMAL_LIST));
    ui_action("Change Model (Animal)", m_animal);
    ui_action("Reset To Original Model", m_reset);
}

static void s_ped_do(void)    { t_spawn(PED_LIST[s_ped_idx], 0, 2.5f, T.spawn_dead, T.tame_spawn); }
static void s_animal_do(void) { t_spawn(ANIMAL_LIST[s_animal_idx], 0, 3.5f, T.spawn_dead, T.tame_spawn); }
static void page_peds(void) {
    ui_title("Spawn Peds");
    ui_scroll_opt("Ped", &s_ped_idx, PED_LIST, NTAB(PED_LIST));
    ui_action("Spawn Ped", s_ped_do);
    ui_scroll_opt("Animal", &s_animal_idx, ANIMAL_LIST, NTAB(ANIMAL_LIST));
    ui_action("Spawn Animal", s_animal_do);
    ui_toggle("Spawn Dead", &T.spawn_dead);
    ui_toggle("Tame Spawn", &T.tame_spawn);
    ui_action("Delete Last Spawned", t_del_last);
}

static void l_a(void) { t_spawn(LEGA_MDL[s_leg_a], 0, 3.5f, T.spawn_dead, 1); }
static void l_b(void) { t_spawn(LEGB_MDL[s_leg_b], 0, 3.5f, T.spawn_dead, 1); }
static void l_c(void) { t_spawn(LEGC_MDL[s_leg_c], 0, 3.5f, T.spawn_dead, 1); }
static void page_leg_a(void) {
    ui_title("Legendary: A-M");
    ui_scroll_opt("Animal", &s_leg_a, LEGA_LBL, NTAB(LEGA_LBL));
    ui_action("Spawn Selected", l_a);
    ui_toggle("Spawn Dead", &T.spawn_dead);
}
static void page_leg_b(void) {
    ui_title("Legendary: M-S");
    ui_scroll_opt("Animal", &s_leg_b, LEGB_LBL, NTAB(LEGB_LBL));
    ui_action("Spawn Selected", l_b);
    ui_toggle("Spawn Dead", &T.spawn_dead);
}
static void page_leg_c(void) {
    ui_title("Legendary: S-Z");
    ui_scroll_opt("Animal", &s_leg_c, LEGC_LBL, NTAB(LEGC_LBL));
    ui_action("Spawn Selected", l_c);
    ui_toggle("Spawn Dead", &T.spawn_dead);
}
static void page_legend(void) {
    ui_title("Legendary Animals");
    ui_submenu("Legendary: A-M", page_leg_a);
    ui_submenu("Legendary: M-S", page_leg_b);
    ui_submenu("Legendary: S-Z", page_leg_c);
    ui_toggle("Spawn Dead", &T.spawn_dead);
    ui_toggle("Tame Spawn", &T.tame_spawn);
}

static void h_spawn(void) {
    int e = t_spawn(HORSE_LIST[s_horse_idx], 0, 3.5f, 0, 1);
    if (!e) return;
    int pl = t_player(); if (!pl) return;
    nat_call(g_base, OFF__SET_PED_AS_SADDLE_HORSE_FOR_PLAYER, (uint64_t[]){(uint32_t)pl, (uint32_t)e}, 2);
    nat_call(g_base, OFF_SET_ATTRIBUTE_BASE_RANK, (uint64_t[]){(uint32_t)e, 7u, 4u}, 3);
    nat_call(g_base, OFF__SET_MOUNT_BONDING_LEVEL, (uint64_t[]){(uint32_t)e, 4u}, 2);
    ui_notify("horse spawned + bond 4");
}
static void h_bring(void) {
    int ped = t_ped(); if (!ped) return;
    int h = t_horse(); if (!h) { ui_notify("no horse found"); return; }
    SV3 p = t_offs(ped, 2.0f, 3.5f, 0.0f);
    t_setpos((uint32_t)h, p.x, p.y, p.z);
    ui_notify("horse brought");
}
static void h_mount(void) {
    int ped = t_ped(); if (!ped) return;
    int h = t_horse(); if (!h) { ui_notify("no horse found"); return; }
    nh(H_SET_PED_INTO_VEHICLE, (uint64_t[]){(uint32_t)ped, (uint32_t)h, 0xFFFFFFFFu}, 3);
}
static void h_max(void) {
    int h = t_horse(); if (!h) { ui_notify("no horse found"); return; }
    nat_call(g_base, OFF_SET_ATTRIBUTE_BASE_RANK, (uint64_t[]){(uint32_t)h, 7u, 4u}, 3);
    nat_call(g_base, OFF__SET_MOUNT_BONDING_LEVEL, (uint64_t[]){(uint32_t)h, 4u}, 2);
    nat_call(g_base, OFF_SET_ENTITY_INVINCIBLE, (uint64_t[]){(uint32_t)h, 1u}, 2);
    ui_notify("horse stats maxed");
}
static void page_horse(void) {
    ui_title("Horse Spawner");
    ui_scroll_opt("Horse", &s_horse_idx, HORSE_LIST, NTAB(HORSE_LIST));
    ui_action("Spawn Horse", h_spawn);
    ui_action("Bring Last Horse", h_bring);
    ui_action("Mount Last Horse", h_mount);
    ui_action("Max Horse Stats + Bonding", h_max);
    ui_toggle("Flaming Hooves", &T.flaming_hooves);
    ui_toggle("Keep Horse Clean", &T.horse_clean);
    ui_toggle("Keep Horse Cores Filled", &T.horse_cores);
    ui_action("Delete Last Spawned", t_del_last);
}

static void v_wagon(void) { t_spawn(WAGON_MDL[s_wagon_idx], 1, 4.5f, 0, 0); }
static void v_boat(void)  { t_spawn(BOAT_MDL[s_boat_idx], 1, 4.5f, 0, 0); }
static void v_repair(void) {
    if (!s_last || !s_last_veh || !t_exists(s_last)) { ui_notify("no vehicle"); return; }
    SV3 p = t_pos(s_last); float h = t_heading(s_last);
    t_setpos((uint32_t)s_last, p.x, p.y, p.z + 1.0f);
    if (nat_ok(H_SET_ENTITY_HEADING)) nh(H_SET_ENTITY_HEADING, (uint64_t[]){(uint32_t)s_last, fx(h)}, 2);
    ui_notify("vehicle uprighted");
}
static void page_wagons(void) {
    ui_title("Wagons & Coaches");
    ui_scroll_opt("Wagon", &s_wagon_idx, WAGON_LBL, NTAB(WAGON_LBL));
    ui_action("Spawn Wagon", v_wagon);
    ui_action("Delete Last Spawned", t_del_last);
}
static void page_boats(void) {
    ui_title("Boats & Special");
    ui_scroll_opt("Model", &s_boat_idx, BOAT_LBL, NTAB(BOAT_LBL));
    ui_action("Spawn Boat / Special", v_boat);
    ui_action("Delete Last Spawned", t_del_last);
}
static void t_train_spawn(void) { t_spawn(TRAIN_MDL[s_train_idx], 1, 14.0f, 0, 0); }
static void t_train_ghost(void) {
    static const char *const G[4] = {
      "GhostTrainSteamer","GhostTrainCoalCar","GhostTrainPassenger","GhostTrainCaboose"};
    for (int i = 0; i < 4; i++) t_spawn(G[i], 1, 12.0f + 14.0f * (float)i, 0, 0);
    ui_notify("ghost train spawned");
}
static void t_train_speed(void) {
    if (!s_last || !s_last_veh || !t_exists(s_last)) { ui_notify("spawn a train car first"); return; }
    if (!nat_ok(H_SET_TRAIN_CRUISE_SPEED) || !nat_ok(H_SET_TRAIN_SPEED)) {
        ui_notify("native missing: train speed"); return;
    }
    nh(H_SET_TRAIN_CRUISE_SPEED, (uint64_t[]){(uint32_t)s_last, fx(25.0f)}, 2);
    nh(H_SET_TRAIN_SPEED,        (uint64_t[]){(uint32_t)s_last, fx(25.0f)}, 2);
    ui_notify("train speed set");
}
static void t_train_del(void) {
    if (nat_ok(H_DELETE_ALL_TRAINS)) NH1(H_DELETE_ALL_TRAINS, 1);
    s_last = 0;
    ui_notify("all trains deleted");
}
static void page_train(void) {
    ui_title("Train Creator");
    ui_scroll_opt("Car", &s_train_idx, TRAIN_LBL, NTAB(TRAIN_LBL));
    ui_action("Spawn Car", t_train_spawn);
    ui_action("Spawn Ghost Train", t_train_ghost);
    ui_action("Set Train Speed", t_train_speed);
    ui_action("Delete All Trains", t_train_del);
}
static void page_veh(void) {
    ui_title("Vehicle Spawner");
    ui_submenu("Wagons & Coaches", page_wagons);
    ui_submenu("Boats & Special", page_boats);
    ui_submenu("Train Creator", page_train);
    ui_toggle("Warp Inside On Spawn", &T.mount_on_spawn);
    ui_toggle("Invincible Vehicle", &T.inv_veh);
    ui_action("Repair / Flip Upright", v_repair);
    ui_action("Delete Last Spawned", t_del_last);
}

static void tr_tp(void) {
    int ped = t_ped(); if (!ped) return;
    t_setpos((uint32_t)ped, TRAVEL_XYZ[s_travel_idx][0], TRAVEL_XYZ[s_travel_idx][1], TRAVEL_XYZ[s_travel_idx][2]);
    ui_notify(TRAVEL_LBL[s_travel_idx]);
}
static void tr_wp(void) {
    int ped = t_ped(); if (!ped) return;
    float w[3];
    if (!t_waypoint(w)) { ui_notify("no waypoint set"); return; }
    t_setpos((uint32_t)ped, w[0], w[1], w[2] + 1.0f);
    ui_notify("teleported to waypoint");
}
static void page_travel(void) {
    ui_title("Fast Travel");
    ui_scroll_opt("Location", &s_travel_idx, TRAVEL_LBL, NTAB(TRAVEL_LBL));
    ui_action("Teleport", tr_tp);
    ui_action("Teleport To Waypoint", tr_wp);
    ui_toggle("Auto Teleport To Waypoint", &T.auto_wp);
    ui_action("Save Location (Slot 1)", loc_save);
    ui_action("Teleport To Saved", loc_load);
}

static void give_item(const char *name) {
    int ped = t_ped(); if (!ped) return;
    nat_call(g_base, OFF__REFRESH_META_PED_SHOP_ITEMS, (uint64_t[]){(uint32_t)ped, 1u}, 2);
    nat_call(g_base, OFF__APPLY_SHOP_ITEM_TO_PED, (uint64_t[]){(uint32_t)ped, j32(name), 1u, 0u, 0u}, 5);
}
static void give_set(const char *const *a, int n) { for (int i = 0; i < n; i++) give_item(a[i]); }
static void give_tarot_suit(int suit) {
    static const char *const S[4] = {"CUPS", "PENTACLES", "SWORDS", "WANDS"};
    size_t sl = strlen(S[suit]);
    for (int i = 0; i < NTAB(TAROT_LIST); i++) {
        size_t n = strlen(TAROT_LIST[i]);
        if (n > sl && !strcmp(TAROT_LIST[i] + n - sl, S[suit])) give_item(TAROT_LIST[i]);
    }
}
static void c_cups(void) { give_tarot_suit(0); ui_notify("Tarot - Cups"); }
static void c_pent(void) { give_tarot_suit(1); ui_notify("Tarot - Pentacles"); }
static void c_swor(void) { give_tarot_suit(2); ui_notify("Tarot - Swords"); }
static void c_wand(void) { give_tarot_suit(3); ui_notify("Tarot - Wands"); }
static void c_tarot_all(void) { for (int s = 0; s < 4; s++) give_tarot_suit(s); ui_notify("full tarot deck"); }
static void c_coins(void)  { give_set(COIN_LIST,  NTAB(COIN_LIST));  ui_notify("Coins set given"); }
static void c_arrows(void) { give_set(ARROW_LIST, NTAB(ARROW_LIST)); ui_notify("Arrowheads set given"); }
static void c_heir(void)   { give_set(HEIR_LIST,  NTAB(HEIR_LIST));  ui_notify("Heirlooms set given"); }
static void c_jewel(void)  { give_set(JEWEL_LIST, NTAB(JEWEL_LIST)); ui_notify("Jewelry set given"); }
static void c_bottle(void) { give_set(BOTTLE_LIST, NTAB(BOTTLE_LIST)); ui_notify("bottles set given"); }
static void c_all(void) {
    for (int s = 0; s < 4; s++) give_tarot_suit(s);
    give_set(COIN_LIST, NTAB(COIN_LIST)); give_set(ARROW_LIST, NTAB(ARROW_LIST));
    give_set(HEIR_LIST, NTAB(HEIR_LIST)); give_set(JEWEL_LIST, NTAB(JEWEL_LIST));
    ui_notify("ALL sets given");
}
static void page_coll_tarot(void) {
    ui_title("Tarot Deck");
    ui_action("Give Tarot - Cups", c_cups);
    ui_action("Give Tarot - Pentacles", c_pent);
    ui_action("Give Tarot - Swords", c_swor);
    ui_action("Give Tarot - Wands", c_wand);
    ui_action("Give Full Tarot Deck", c_tarot_all);
}
static void page_coll_misc(void) {
    ui_title("Bottles / Trader Goods");
    ui_action("Give All Alcohol Bottles", c_bottle);
    ui_action("Give Full Tarot Deck", c_tarot_all);
    ui_action("Give ALL Sets", c_all);
}
static void page_coll(void) {
    ui_title("Collectibles");
    ui_submenu("Tarot Deck", page_coll_tarot);
    ui_action("Give Coins Set", c_coins);
    ui_action("Give Arrowheads Set", c_arrows);
    ui_action("Give Heirlooms Set", c_heir);
    ui_action("Give Jewelry Set", c_jewel);
    ui_submenu("Bottles / Trader Goods", page_coll_misc);
    ui_action("Give ALL Sets", c_all);
}

/* ---- natives diagnostics ---- */
static void natives_count(void) {
    if (!s_scanned) rdr2_scan();
    int ok = 0;
    for (int i = 0; i < NWANT; i++) if (s_nat[i].handler || fb_off(WANT[i])) ok++;
    char m[64]; snprintf(m, sizeof m, "natives resolved: %d / %d", ok, NWANT);
    ui_notify(m);
}
static void natives_dump(void) {
    if (!s_scanned) rdr2_scan();
    FILE *f = fopen("/data/GoldHEN/rdr2menu_natives.txt", "w");
    if (!f) { ui_notify("dump failed (no write)"); return; }
    fprintf(f, "rdr2menu native report\n");
    fprintf(f, "base=0x%llx img=0x%llx len=0x%llx segs=%d\n",
            (unsigned long long)g_base, (unsigned long long)(uintptr_t)s_img,
            (unsigned long long)s_len, s_segn);
    for (int i = 0; i < s_segn; i++)
        fprintf(f, "seg%d va=0x%llx len=0x%llx flags=%u\n", i,
                (unsigned long long)s_seg[i].va, (unsigned long long)s_seg[i].len, s_seg[i].flags);
    int ok = 0;
    for (int i = 0; i < NWANT; i++) {
        uint64_t o = fb_off(WANT[i]);
        int have = (s_nat[i].handler != 0) || (o != 0);
        if (have) ok++;
        fprintf(f, "%016llx  %s  via=%llu  handler=0x%llx  fb=0x%llx\n",
                (unsigned long long)WANT[i],
                s_nat[i].handler ? "HASH" : (o ? "OFF " : "MISS"),
                (unsigned long long)s_nat[i].via,
                (unsigned long long)s_nat[i].handler, (unsigned long long)o);
    }
    fprintf(f, "resolved %d/%d\n", ok, NWANT);
    fclose(f);
    char m[80]; snprintf(m, sizeof m, "report: %d/%d -> rdr2menu_natives.txt", ok, NWANT);
    ui_notify(m);
}
static void natives_rescan(void) { s_scanned = 0; rdr2_scan(); natives_count(); }
static void page_natives(void) {
    ui_title("Natives Check");
    ui_action("Count Resolved Natives", natives_count);
    ui_action("Dump Report To File", natives_dump);
    ui_action("Rescan Image", natives_rescan);
}

static void w_time(unsigned h) { nat_call(g_base, OFF_SET_CLOCK_TIME, (uint64_t[]){h, 0u, 0u}, 3); }
static void w_morn(void) { w_time(8u);  ui_notify("Time: Morning"); }
static void w_noon(void) { w_time(12u); ui_notify("Time: Noon"); }
static void w_even(void) { w_time(19u); ui_notify("Time: Evening"); }
static void w_mid(void)  { w_time(0u);  ui_notify("Time: Midnight"); }
static void page_settings(void) {
    ui_title("Settings Extra");
    ui_action("Save Settings", ini_save);
    ui_action("Load Settings", ini_load);
    ui_action("Delete Extra Config", ini_del);
}
static void page_world(void) {
    ui_title("World / Extras");
    ui_action("Time: Morning", w_morn);
    ui_action("Time: Noon", w_noon);
    ui_action("Time: Evening", w_even);
    ui_action("Time: Midnight", w_mid);
    ui_submenu("Natives Check", page_natives);
    ui_submenu("Settings Extra", page_settings);
    ui_action("Delete Last Spawned", t_del_last);
}

/* ---------- 6. ROOT ---------- */
static void rdr2_root(void) {
    features_build_root();
    ui_submenu("Player Extra", page_player);
    ui_submenu("Weapons Extra", page_weapons);
    ui_submenu("Model Changer", page_model);
    ui_submenu("Spawn Peds", page_peds);
    ui_submenu("Legendary Animals", page_legend);
    ui_submenu("Horse Spawner", page_horse);
    ui_submenu("Vehicle Spawner", page_veh);
    ui_submenu("Train Creator", page_train);
    ui_submenu("Fast Travel", page_travel);
    ui_submenu("Collectibles", page_coll);
    ui_submenu("World / Extras", page_world);
    ui_title("RDR2 MENU");
}

/* ---------- 7. per-frame apply ---------- */
static void rdr2_apply(uint64_t base) {
    static int loaded = 0, prev_rag = -1, prev_hud = -1, prev_clip = -1;
    static int pfire = 0, plight = 0, bprimed = 0;
    static float blx = 0, bly = 0, blz = 0;
    static float wpx = 0, wpy = 0, wpz = 0; static int wp_have = 0;
    static unsigned lf = 0;

    if (!loaded) { loaded = 1; ini_load(); if (!s_scanned) rdr2_scan(); }

    int ped = t_ped();
    if (!ped) return;

    int rag = (T.no_ragdoll || T.anti_lasso) ? 0 : 1;
    if (rag != prev_rag) {
        if (nat_ok(H_SET_PED_CAN_RAGDOLL))
            nh(H_SET_PED_CAN_RAGDOLL, (uint64_t[]){(uint32_t)ped, (uint32_t)rag}, 2);
        prev_rag = rag;
    }

    if (T.cores)
        for (int i = 0; i < 3; i++)
            nat_call(base, OFF__SET_ATTRIBUTE_CORE_VALUE,
                     (uint64_t[]){(uint32_t)ped, (uint32_t)i, 100u}, 3);

    if (T.overcores)
        for (int i = 0; i < 3; i++)
            nat_call(base, OFF__ENABLE_ATTRIBUTE_CORE_OVERPOWER,
                     (uint64_t[]){(uint32_t)ped, 1u}, 2);

    int hud = T.hide_hud ? 0 : 1;
    if (hud != prev_hud) {
        if (nat_ok(H_DISPLAY_HUD)) NH1(H_DISPLAY_HUD, (uint32_t)hud);
        prev_hud = hud;
    }

    int clip = T.inv_clip ? 1 : 0;
    if (clip != prev_clip) {
        nat_call(base, OFF__SET_PED_INFINITE_AMMO_CLIP,
                 (uint64_t[]){(uint32_t)ped, (uint32_t)clip}, 2);
        prev_clip = clip;
    }

    if (T.noclip && (int)nat_call(base, OFF_IS_PED_SPRINTING, (uint64_t[]){(uint32_t)ped}, 1)) {
        int sp = T.noclip_speed < 1 ? 1 : (T.noclip_speed > 10 ? 10 : T.noclip_speed);
        float hd = t_heading(ped);
        SV3 p = t_pos(ped);
        float k = 0.25f * (float)sp;
        t_setpos((uint32_t)ped, p.x - t_sin(hd) * k, p.y + t_cos(hd) * k, p.z + 0.15f);
    }

    if (T.drunk && !(int)nat_call(base, OFF_IS_PED_RAGDOLL, (uint64_t[]){(uint32_t)ped}, 1)) {
        unsigned fr = (unsigned)nat_call(base, OFF_GET_FRAME_COUNT, 0, 0);
        float w = t_sin((float)(fr & 63u) * 5.6f) * 2.5f;
        nat_call(base, OFF_APPLY_FORCE_TO_ENTITY,
          (uint64_t[]){(uint32_t)ped, 1u, fx(w), 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 1}, 14);
    }

    if (T.fire_bullets || T.lightning_bullets) {
        if (!pfire && !plight) bprimed = 0;
        SV3 c; memset(&c, 0, sizeof c);
        int hit = (int)nat_call(base, OFF_GET_PED_LAST_WEAPON_IMPACT_COORD,
                                (uint64_t[]){(uint32_t)ped, (uint64_t)(uintptr_t)&c}, 2);
        if (hit && (!bprimed || c.x != blx || c.y != bly || c.z != blz)) {
            if (bprimed)
                t_explode((uint32_t)ped, c.x, c.y, c.z,
                          T.lightning_bullets ? 25 : 4,
                          T.lightning_bullets ? 2.0f : 1.0f);
            blx = c.x; bly = c.y; blz = c.z; bprimed = 1;
        }
    } else bprimed = 0;
    pfire = T.fire_bullets; plight = T.lightning_bullets;

    int horse = (T.flaming_hooves || T.horse_clean || T.horse_cores) ? t_horse() : 0;

    if (T.flaming_hooves && horse) {
        unsigned fr = (unsigned)nat_call(base, OFF_GET_FRAME_COUNT, 0, 0);
        if (fr - lf > 12u) {
            lf = fr;
            SV3 p = t_pos(horse);
            t_explode((uint32_t)horse, p.x, p.y, p.z, 4, 0.4f);
        }
    }
    if (T.horse_clean && horse) {
        nat_call(base, OFF_CLEAR_PED_ENV_DIRT, (uint64_t[]){(uint32_t)horse}, 1);
        nat_call(base, OFF_CLEAR_PED_WETNESS,  (uint64_t[]){(uint32_t)horse}, 1);
        nat_call(base, OFF__SET_PED_DIRT_CLEANED,
                 (uint64_t[]){(uint32_t)horse, fx(0.0f), (uint64_t)-1, 1u, 1u}, 5);
    }
    if (T.horse_cores && horse)
        for (int i = 0; i < 3; i++)
            nat_call(base, OFF__SET_ATTRIBUTE_CORE_VALUE,
                     (uint64_t[]){(uint32_t)horse, (uint32_t)i, 100u}, 3);

    if (T.inv_veh && s_last && s_last_veh && t_exists(s_last))
        nat_call(base, OFF_SET_ENTITY_INVINCIBLE, (uint64_t[]){(uint32_t)s_last, 1u}, 2);

    if (T.auto_wp) {
        float w[3];
        if (t_waypoint(w)) {
            if (!wp_have || w[0] != wpx || w[1] != wpy || w[2] != wpz) {
                wp_have = 1; wpx = w[0]; wpy = w[1]; wpz = w[2];
                t_setpos((uint32_t)ped, w[0], w[1], w[2] + 1.0f);
            }
        }
    } else wp_have = 0;
}
