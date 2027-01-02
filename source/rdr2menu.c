/* ============================================================================
rdr2menu.c - RDR2 PS4 menu (Cowboy Menu base) + RDO ONLINE 1775 natives
ONE FILE BUILD: main + ui + features + config + outfits data + RDO caller.
Build: drop as src/rdr2menu.c (only .c in src) and run the workflow / make
docker.
Key: R1+O. Root: Player / Weapon / Horse / Money / Weather & Time /
Settings / RDO ONLINE
==========================================================================
*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <GoldHEN/Common.h>
#include "features.h"
/* ================== [1] offsets ================== */
// rdr2 ps4 CUSA08519 game 1.32. ALL handler offsets below were resolved by
// anchor-scanning
// bin/eboot.bin for each native's 64-bit hash (mov rcx,<hash> ; lea rdx,
// [rip+disp]). generated,
// do not hand-edit; re-run the scan if the eboot changes. vaddr = file offset
// - 0x4000.
#define GAME_TITLEID "CUSA08519"
#define GAME_TITLEID_US "CUSA03041"
#define GAME_VERSION "1.32"
// metaped category hash (joaat "satchels")
#define HASH_SATCHELS 0x94504D26u
#define HASH_SUSPENDERS 0x877A2CF7u
// control-index hashes (passed as native args, not handler lookups)
#define CTRL_RB 0x17BEC168u
#define CTRL_CANCEL 0x156F7119u
#define CTRL_UP 0x6319DB71u
#define CTRL_DOWN 0x05CA7C52u
#define CTRL_LEFT 0xA65EBAB4u
#define CTRL_RIGHT 0xDEB34313u
#define CTRL_ACCEPT 0xC7B5340Au
#define PRF_INFINITE_STAMINA 6
// native handler offsets (add running eboot base at call time)
#define OFF_SET_ATTRIBUTE_BASE_RANK 0x1d5d980ULL //
// 0x5DA12E025D47D4E5 SET_ATTRIBUTE_BASE_RANK
#define OFF__SET_ATTRIBUTE_CORE_VALUE 0x1d5e630ULL //
// 0xC6258F41D86676E0 _SET_ATTRIBUTE_CORE_VALUE
#define OFF__GET_ATTRIBUTE_CORE_VALUE 0x1d5e700ULL //
// 0x36731AC041289BB1 _GET_ATTRIBUTE_CORE_VALUE
#define OFF__ENABLE_ATTRIBUTE_CORE_OVERPOWER 0x1d5e960ULL //
// 0x4AF5A4C7B9157D14 _ENABLE_ATTRIBUTE_CORE_OVERPOWER
#define OFF_PLAY_SOUND_FRONTEND 0x1d860a0ULL //
// 0x67C540AA08E4A6F5 PLAY_SOUND_FRONTEND
#define OFF_DOES_ENTITY_EXIST 0x1e5a450ULL // 0xd42bd6eb2e0f1677
#define OFF_GET_ENTITY_COORDS 0x1e5b2e0ULL //
// 0xA86D5F069399F44D GET_ENTITY_COORDS
#define OFF_GET_ENTITY_MAX_HEALTH 0x1e5baa0ULL //
// 0x15D757606D170C3C GET_ENTITY_MAX_HEALTH
#define OFF_SET_ENTITY_MAX_HEALTH 0x1e5bbc0ULL //
// 0x166E7CF68597D8B5 SET_ENTITY_MAX_HEALTH
#define OFF_SET_ENTITY_CAN_BE_DAMAGED 0x1e63140ULL //
// 0x0D06D522B90E861F SET_ENTITY_CAN_BE_DAMAGED
#define OFF_SET_ENTITY_COORDS 0x1e63470ULL //
// 0x06843DA7060A026B SET_ENTITY_COORDS
#define OFF_SET_ENTITY_HEALTH 0x1e635d0ULL //
// 0xAC2767ED8BDFAB15 SET_ENTITY_HEALTH
#define OFF_SET_ENTITY_INVINCIBLE 0x1e635f0ULL //
// 0xA5C38736C426FCB8 SET_ENTITY_INVINCIBLE
#define OFF_SET_ENTITY_PROOFS 0x1e63e90ULL //
// 0xFAEE099C6F890BB8 SET_ENTITY_PROOFS
#define OFF_SET_ENTITY_VISIBLE 0x1e640f0ULL //
// 0x1794B4FCC84D812F SET_ENTITY_VISIBLE
#define OFF_SET_ENTITY_ALPHA 0x1e645c0ULL //
// 0x0DF7692B1D9E7BA7 SET_ENTITY_ALPHA
#define OFF_RESET_ENTITY_ALPHA 0x1e64770ULL //
// 0x744B9EF44779D9AB RESET_ENTITY_ALPHA
#define OFF_ADD_OWNED_EXPLOSION 0x1e78f20ULL //
// 0xD84A917A64D4D016 ADD_OWNED_EXPLOSION
#define OFF_DRAW_RECT 0x1ebbd40ULL //
// 0x405224591DF02025 DRAW_RECT
#define OFF_SET_WANTED_SCORE 0x1f2dd80ULL //
// 0xA80FF73F772ACF6A SET_WANTED_SCORE
#define OFF_CLEAR_WANTED_SCORE 0x1f2dec0ULL //
// 0x062B4A4A3396351D CLEAR_WANTED_SCORE
#define OFF__SET_LAW_DISABLED 0x1f2e220ULL //
// 0x8DE82BC774F3B862 _SET_LAW_DISABLED
#define OFF_CLEAR_PLAYER_PAST_CRIMES 0x1f30d00ULL //
// 0xBCC6DC59E32A2BDC CLEAR_PLAYER_PAST_CRIMES
#define OFF_VAR_STRING 0x1f5c2d0ULL //
// 0xFA925AC00EB830B9 VAR_STRING
#define OFF_SET_TIME_SCALE 0x1f7e6d0ULL //
// 0x9682AF6050854856 SET_TIME_SCALE
#define OFF_GET_FRAME_COUNT 0x1f7f9a0ULL //
// 0x77DFA958FCF100C1 GET_FRAME_COUNT
#define OFF_SET_SUPER_JUMP_THIS_FRAME 0x1f83e30ULL //
// 0xB3E9BE963F10C445 SET_SUPER_JUMP_THIS_FRAME
#define OFF_IS_CONTROL_PRESSED 0x2040610ULL //
// 0xF3A21BCD95725A4A IS_CONTROL_PRESSED
#define OFF_IS_DISABLED_CONTROL_PRESSED 0x2040a20ULL //
// 0xE2587F8CBBD87B1D IS_DISABLED_CONTROL_PRESSED
#define OFF_IS_DISABLED_CONTROL_JUST_PRESSED 0x2040a50ULL //
// 0x91AEF906BCA88877 IS_DISABLED_CONTROL_JUST_PRESSED
#define OFF_SET_INPUT_EXCLUSIVE 0x20416b0ULL //
// 0xEDE476E5EE29EDB1 SET_INPUT_EXCLUSIVE
#define OFF_DISABLE_CONTROL_ACTION 0x20418a0ULL //
// 0xFE99B66D079CF6BC DISABLE_CONTROL_ACTION
#define OFF_SET_PED_ACCURACY 0x21127e0ULL //
// 0x7AEFB85C1D49DEB6 SET_PED_ACCURACY
#define OFF__SET_PED_DAMAGE_CLEANLINESS 0x2117570ULL //
// 0x7528720101A807A5 _SET_PED_DAMAGE_CLEANLINESS
#define OFF_CLEAR_PED_BLOOD_DAMAGE 0x212c970ULL //
// 0x8FE22675A5A45817 CLEAR_PED_BLOOD_DAMAGE
#define OFF_CLEAR_PED_BLOOD_DAMAGE_BY_ZONE 0x212ca00ULL //
// 0x56E3B78C5408D9F4 CLEAR_PED_BLOOD_DAMAGE_BY_ZONE
#define OFF__CLEAR_PED_BLOOD_DAMAGE_FACIAL 0x212cd10ULL //
// 0x7F5D88333EE8A86F _CLEAR_PED_BLOOD_DAMAGE_FACIAL
#define OFF_CLEAR_PED_WETNESS 0x212d3b0ULL //
// 0x9C720776DAA43E7E CLEAR_PED_WETNESS
#define OFF_CLEAR_PED_ENV_DIRT 0x212dba0ULL //
// 0x6585D955A68452A5 CLEAR_PED_ENV_DIRT
#define OFF_CLEAR_PED_DAMAGE_DECAL_BY_ZONE 0x212cb40ULL //
// 0x523C79AEEFCC4A2A CLEAR_PED_DAMAGE_DECAL_BY_ZONE
#define OFF__SET_PED_DIRT_CLEANED 0x2139ef0ULL //
// 0xE3144B932DFDFF65 _SET_PED_DIRT_CLEANED
#define OFF_IS_PED_ON_MOUNT 0x2114860ULL //
// 0x460BC76A0E10655E IS_PED_ON_MOUNT
#define OFF_IS_PED_FULLY_ON_MOUNT 0x2114960ULL //
// 0x95CBC65780DE7EB1 IS_PED_FULLY_ON_MOUNT
#define OFF_GET_MOUNT 0x2114a20ULL //
// 0xE7E11B8DCBED1058 GET_MOUNT
#define OFF__GET_LAST_MOUNT 0x2114c50ULL //
// 0x4C8B59171957BCF7 _GET_LAST_MOUNT
#define OFF__SET_MOUNT_BONDING_LEVEL 0x2115e40ULL //
// 0xA69899995997A63B _SET_MOUNT_BONDING_LEVEL
#define OFF_SET_PED_FIRING_PATTERN 0x211fd60ULL //
// 0x9AC577F5A12AD8A9 SET_PED_FIRING_PATTERN
#define OFF_SET_PED_SHOOT_RATE 0x2120150ULL //
// 0x614DA022990752DC SET_PED_SHOOT_RATE
#define OFF_APPLY_DAMAGE_TO_PED 0x2122e70ULL //
// 0x697157CED63F18D4 APPLY_DAMAGE_TO_PED
#define OFF_SET_PED_RESET_FLAG 0x2131fb0ULL //
// 0xc1e8a365bf3b29f2
#define OFF_SET_PED_MOVE_RATE_OVERRIDE 0x213bbe0ULL //
// 0x085BF80FA50A39D1 SET_PED_MOVE_RATE_OVERRIDE
#define OFF__IS_META_PED_USING_COMPONENT 0x21455e0ULL //
// 0xFB4891BD7578CDC1 _IS_META_PED_USING_COMPONENT
#define OFF__SET_META_PED_TAG 0x2145940ULL //
// 0xBC6DF00D7A4A6819 _SET_META_PED_TAG
#define OFF_REMOVE_TAG_FROM_META_PED 0x2145a60ULL //
// 0xD710A5007C2AC539 REMOVE_TAG_FROM_META_PED
#define OFF__UPDATE_PED_VARIATION 0x2146070ULL //
// 0xCC8CA3E88256E58F _UPDATE_PED_VARIATION
#define OFF__GET_PED_MAX_STAMINA 0x2149880ULL //
// 0xCB42AFE2B613EE55 _GET_PED_MAX_STAMINA
#define OFF__APPLY_SHOP_ITEM_TO_PED 0x214d570ULL //
// 0xD3A7B003ED343FD9 _APPLY_SHOP_ITEM_TO_PED
#define OFF__REMOVE_SHOP_ITEM_FROM_PED 0x214d6a0ULL //
// 0x0D7FFA1B2F69ED82 _REMOVE_SHOP_ITEM_FROM_PED
#define OFF_REMOVE_SHOP_ITEM_FROM_PED_BY_CATEGORY 0x214d830ULL //
// 0xDF631E4BCE1B1FC4 REMOVE_SHOP_ITEM_FROM_PED_BY_CATEGORY
#define OFF__SET_ACTIVE_META_PED_COMPONENTS_UPDATED 0x214e040ULL //
// 0xAAB86462966168CE _SET_ACTIVE_META_PED_COMPONENTS_UPDATED
#define OFF__REFRESH_META_PED_SHOP_ITEMS 0x214e240ULL //
// 0x59BD177A1A48600A _REFRESH_META_PED_SHOP_ITEMS
#define OFF_GET_PLAYER_PED 0x21b9140ULL //
// 0x275F255ED201B937 GET_PLAYER_PED
#define OFF_CLEAR_PLAYER_WANTED_LEVEL 0x21b9740ULL //
// 0x4E4B996C928C7AA6 CLEAR_PLAYER_WANTED_LEVEL
#define OFF_SET_MAX_WANTED_LEVEL 0x21b98c0ULL //
// 0x28A4BD2CEE236E19 SET_MAX_WANTED_LEVEL
#define OFF_SET_EVERYONE_IGNORE_PLAYER 0x21b9be0ULL //
// 0x34630A768925B852 SET_EVERYONE_IGNORE_PLAYER
#define OFF__SET_DISABLE_PLAYER_WANTED_LEVEL 0x21ba730ULL //
// 0x8674D138391FFB1B _SET_DISABLE_PLAYER_WANTED_LEVEL
#define OFF_RESTORE_PLAYER_STAMINA 0x21bbfd0ULL //
// 0xC41F4B6E23FE6A4A RESTORE_PLAYER_STAMINA
#define OFF_PLAYER_ID 0x21bdaa0ULL //
// 0x217E9DC48139933D PLAYER_ID
#define OFF_PLAYER_PED_ID 0x21bdac0ULL //
// 0x096275889B8E0EE0 PLAYER_PED_ID
#define OFF_SET_PLAYER_INVINCIBLE 0x21be1c0ULL //
// 0xFEBEEBC9CBDF4B12 SET_PLAYER_INVINCIBLE
#define OFF_GET_PLAYER_INVINCIBLE 0x21be1e0ULL //
// 0x0CBBCB2CCFA7DC4E GET_PLAYER_INVINCIBLE
#define OFF_SET_SWIM_MULTIPLIER_FOR_PLAYER 0x21bf1d0ULL //
// 0xBFCEABDE34DA5085 SET_SWIM_MULTIPLIER_FOR_PLAYER
#define OFF__SPECIAL_ABILITY_RESTORE_BY_AMOUNT 0x21bfc50ULL //
// 0x51345AE20F22C261 _SPECIAL_ABILITY_RESTORE_BY_AMOUNT
#define OFF__SPECIAL_ABILITY_RESTORE_OUTER_RING 0x21bff10ULL //
// 0x2498035289B5688F _SPECIAL_ABILITY_RESTORE_OUTER_RING
#define OFF__GET_PLAYER_DEAD_EYE 0x21c10f0ULL //
// 0xA81D24AE0AF99A5E _GET_PLAYER_DEAD_EYE
#define OFF__GET_PLAYER_MAX_DEAD_EYE 0x21c13c0ULL //
// 0x592F58BC4D2A2CF3 _GET_PLAYER_MAX_DEAD_EYE
#define OFF__MODIFY_INFINITE_TRAIL_VISION 0x21bfa20ULL //
// 0x28A13BF6B05C3D83 _MODIFY_INFINITE_TRAIL_VISION
#define OFF_SET_PLAYER_STAMINA_RECHARGE_MULTIPLIER 0x21c2270ULL //
// 0xFECA17CF3343694B SET_PLAYER_STAMINA_RECHARGE_MULTIPLIER
#define OFF__SET_PLAYER_STAMINA_SPRINT_DEPLETION_MULTIPLIER 0x21c23f0ULL //
// 0xBBADFB5E5E5766FB _SET_PLAYER_STAMINA_SPRINT_DEPLETION_MULTIPLIER
#define OFF__SET_PED_AS_SADDLE_HORSE_FOR_PLAYER 0x21c2650ULL //
// 0xD2CB0FB0FDCB473D _SET_PED_AS_SADDLE_HORSE_FOR_PLAYER
#define OFF__GET_SADDLE_HORSE_FOR_PLAYER 0x21c2660ULL //
// 0xB48050D326E9A2F3 _GET_SADDLE_HORSE_FOR_PLAYER
#define OFF_BOOST_PLAYER_HORSE_SPEED_FOR_TIME 0x21c2b30ULL //
// 0x09C28F828EE674FA BOOST_PLAYER_HORSE_SPEED_FOR_TIME
#define OFF_SET_PLAYER_WEAPON_DAMAGE_MODIFIER 0x21c2c60ULL //
// 0x94D529F7B73D7A85 SET_PLAYER_WEAPON_DAMAGE_MODIFIER
#define OFF__SET_PLAYER_EXPLOSIVE_WEAPON_DAMAGE_MODIFIER 0x21c2f90ULL //
// 0x2D3ACE3DE0A2B622 _SET_PLAYER_EXPLOSIVE_WEAPON_DAMAGE_MODIFIER
#define OFF_SET_PLAYER_WEAPON_TYPE_DAMAGE_MODIFIER 0x21c3880ULL //
// 0xD04AD186CE8BB129 SET_PLAYER_WEAPON_TYPE_DAMAGE_MODIFIER
#define OFF__SET_PLAYER_WEAPON_GROUP_AS_INSTANT_KILL 0x21c3c70ULL //
// 0x59F0AFF3E0A1B019 _SET_PLAYER_WEAPON_GROUP_AS_INSTANT_KILL
#define OFF__SET_PLAYER_TOTAL_ACCURACY_MODIFIER 0x21c3f20ULL //
// 0x967FF5BC0CFE6D26 _SET_PLAYER_TOTAL_ACCURACY_MODIFIER
#define OFF_START_SHAPE_TEST_LOS_PROBE 0x2201190ULL //
// 0x7EE9F5D83DD4F90E START_SHAPE_TEST_LOS_PROBE
#define OFF_GET_SHAPE_TEST_RESULT 0x2201420ULL //
// 0xEDE8AC7C5108FB1D GET_SHAPE_TEST_RESULT
#define OFF__BG_DISPLAY_TEXT 0x2313aa0ULL //
// 0x16794E044C9EFB58 _BG_DISPLAY_TEXT
#define OFF__UILOG_SET_CACHED_OBJECTIVE 0x2321a40ULL //
// 0xFA233F8FE190514C _UILOG_SET_CACHED_OBJECTIVE
#define OFF__ADD_AMMO_TO_PED_BY_TYPE 0x23f46c0ULL //
// 0x106A811C6D3035F3 _ADD_AMMO_TO_PED_BY_TYPE
#define OFF_SET_PED_AMMO 0x23f4a30ULL //
// 0x14E56BC5B5DB6A19 SET_PED_AMMO
#define OFF_SET_PED_INFINITE_AMMO 0x23f4f30ULL //
// 0x3EDCB0505123623B SET_PED_INFINITE_AMMO
#define OFF__SET_PED_INFINITE_AMMO_CLIP 0x23f4f50ULL //
// 0xFBAA1E06B6BCA741 _SET_PED_INFINITE_AMMO_CLIP
#define OFF_SET_PED_AMMO_BY_TYPE 0x23f54b0ULL //
// 0x5FD1E1F011E76D7E SET_PED_AMMO_BY_TYPE
#define OFF_GET_PED_AMMO_TYPE_FROM_WEAPON 0x23f5630ULL //
// 0x7FEAD38B326B9F74 GET_PED_AMMO_TYPE_FROM_WEAPON
#define OFF_GIVE_WEAPON_TO_PED 0x23f5990ULL //
// 0x5E3BDDBCB83F3D84 GIVE_WEAPON_TO_PED
#define OFF_SET_CURRENT_PED_WEAPON 0x23f5d50ULL //
// 0xADF692B254977C0C SET_CURRENT_PED_WEAPON
#define OFF_GET_CURRENT_PED_WEAPON 0x23f6170ULL //
// 0x3A87E44BB9A01D54 GET_CURRENT_PED_WEAPON
#define OFF_GET_BEST_PED_WEAPON 0x23f66d0ULL //
// 0x8483E98E8B888AE2 GET_BEST_PED_WEAPON
#define OFF__GET_BEST_PED_WEAPON_IN_GROUP 0x23f6be0ULL //
// 0x9F67929D98E7C6E8 _GET_BEST_PED_WEAPON_IN_GROUP
#define OFF_GIVE_DELAYED_WEAPON_TO_PED 0x23f7b30ULL //
// 0xB282DC6EBD803C75 GIVE_DELAYED_WEAPON_TO_PED
#define OFF_REMOVE_ALL_PED_WEAPONS 0x23f7b50ULL //
// 0xF25DF915FA38C5F3 REMOVE_ALL_PED_WEAPONS
#define OFF_REMOVE_WEAPON_FROM_PED 0x23f7b70ULL //
// 0x4899CB088EDF59B8 REMOVE_WEAPON_FROM_PED
#define OFF_GET_PED_LAST_WEAPON_IMPACT_COORD 0x23f8460ULL //
// 0x6C4D0409BA1A2BC2 GET_PED_LAST_WEAPON_IMPACT_COORD
#define OFF__ATTACH_WEAPON_TO_HORSE_HOLSTER 0x23f9c50ULL //
// 0x14FF0C2545527F9B _ATTACH_WEAPON_TO_HORSE_HOLSTER
#define OFF__DELETE_WEAPON_OBJECTS_ON_HORSE 0x23f9c70ULL //
// 0xD4C6E24D955FF061 _DELETE_WEAPON_OBJECTS_ON_HORSE
#define OFF__GET_WEAPON_FROM_HORSE_HOLSTER 0x23f9c80ULL //
// 0xAFFD0CCF31F469B8 _GET_WEAPON_FROM_HORSE_HOLSTER
#define OFF__GIVE_WEAPON_COMPONENT_TO_ENTITY 0x23fa620ULL //
// 0x74C9090FDD1BB48E _GIVE_WEAPON_COMPONENT_TO_ENTITY
#define OFF_GET_ALLOW_DUAL_WIELD 0x23fbb70ULL //
// 0x918990BD9CE08582 GET_ALLOW_DUAL_WIELD
#define OFF__SET_ALLOW_DUAL_WIELD 0x23fbc80ULL //
// 0x83B8D50EB9446BBA _SET_ALLOW_DUAL_WIELD
#define OFF__ENABLE_AMMO_TYPE_FOR_PED_WEAPON 0x23fd550ULL //
// 0x23FB9FACA28779C1 _ENABLE_AMMO_TYPE_FOR_PED_WEAPON
#define OFF__ENABLE_ALL_SPECIAL_AMMO_FOR_PED 0x23fd730ULL //
// 0x404514D231DB27A0 _ENABLE_ALL_SPECIAL_AMMO_FOR_PED
// super run natives (player + horse), resolved by anchor scan like the rest
#define OFF_APPLY_FORCE_TO_ENTITY 0x1e620b0ULL // 0xF15E8F5D333F09C4
// APPLY_FORCE_TO_ENTITY
#define OFF_IS_PED_RUNNING 0x22f2430ULL // 0xC5286FFC176F28A2
// IS_PED_RUNNING
#define OFF_IS_PED_SPRINTING 0x22f2560ULL // 0x57E457CD2C0FC168
// IS_PED_SPRINTING
#define OFF_IS_PED_RAGDOLL 0x2129130ULL // 0x47E4E977581C5B55
// IS_PED_RAGDOLL
// horse stamina BAR fill (gallop drains the bar, not the core)
#define OFF__GET_PED_STAMINA 0x21496c0ULL // 0x775A1CA7893AA8B5
// _GET_PED_STAMINA
#define OFF__CHANGE_PED_STAMINA 0x21495b0ULL // 0xC3D4B754C0E86B9E
// _CHANGE_PED_STAMINA
// money (single-player cash, stored in CENTS)
#define OFF__MONEY_GET_CASH_BALANCE 0x1f8c120ULL // 0x0C02DABFA3B98176
// _MONEY_GET_CASH_BALANCE
#define OFF__MONEY_INCREMENT_CASH_BALANCE 0x1f8c1c0ULL // 0xBC3422DC91667621
// _MONEY_INCREMENT_CASH_BALANCE
#define OFF__MONEY_DECREMENT_CASH_BALANCE 0x1f8c150ULL // 0x466BC8769CF26A7A
// _MONEY_DECREMENT_CASH_BALANCE
// weather
#define OFF_SET_WEATHER_TYPE 0x1f7edf0ULL // 0x59174F1AFE095B5A
// SET_WEATHER_TYPE
#define OFF_SET_CURR_WEATHER_STATE 0x1f7f0b0ULL // 0xFA3E3CA8A1DE6D5D
// SET_CURR_WEATHER_STATE
#define OFF__SET_WEATHER_TYPE_FROZEN 0x1f7f140ULL // 0xD74ACDF7DB8114AF
// _SET_WEATHER_TYPE_FROZEN
// time (in-game clock)
#define OFF_SET_CLOCK_TIME 0x1dc8830ULL // 0x3A52C59FFB2DEED8
// SET_CLOCK_TIME
#define OFF_PAUSE_CLOCK 0x1dc8910ULL // 0x4D1A590C92BF377E
// PAUSE_CLOCK
#define OFF_GET_CLOCK_HOURS 0x1dc89a0ULL // 0xC82CF208C2B19199
// GET_CLOCK_HOURS
#define ADD_REASON_DEFAULT_MONEY 0x2CD419DCu // joaat
// ADD_REASON_DEFAULT (money add reason)
// honour. no native sets it directly: the story keeps it in the saved-global
// slot
// Global_40.f_11095.f_35 and mirrors that into the HONOR_CURRENT stat.
#define OFF_STAT_ID_SET_INT 0x221b990ULL // 0xA4DDF5DF95E65EEE
// STAT_ID_SET_INT
#define STAT_HASH_HONOR_CURRENT 0x89587B4Eu // joaat
// HONOR_CURRENT (rdr3_discoveries stat_values.lua)
#define GLOBAL_HONOR_INDEX 11170 // 40 + 11095 + 35
#define GLOBAL_HONOR_UNLOCK_INDEX 7898 // 40 + 7857 + 1,
// first word of featureUnlocked[]
#define HONOR_WIDE_RANGE_BIT 6
#define HONOR_NARROW_LIMIT 240
#define HONOR_WIDE_LIMIT 320
// script-global block table. the vm's global-load handler (0x5d2a6cc) does
// block = index >> 18, slot = index & 0x3ffff, each slot 8 bytes.
#define OFF_GLOBAL_BLOCK_TABLE 0x940F7B8ULL // u64[64] block base
// pointers
#define OFF_GLOBAL_BLOCK_LOADED 0x940F9B8ULL // u8[64], block
// loaded flags
#define GLOBAL_BLOCK_SHIFT 18
#define GLOBAL_BLOCK_MASK 0x3FFFF
#define GLOBAL_BLOCK_COUNT 64
/* ================== [2] natives abi ================== */
// rdr2 ps4 native handler abi: void handler(NativeCtx* ctx), ctx in rdi.
// ctx+0x00 = return slot ptr, ctx+0x10 = args array of 8-byte slots.
typedef struct {
void* ret; // +0x00
uint32_t argc; // +0x08
uint32_t _pad; // +0x0c
void* args; // +0x10
} NativeCtx;
typedef void (*native_fn)(NativeCtx*);
// generic native call. base = running eboot base, off = handler offset in
// offsets.h,
// a/n = up to 16 input slots (ped handles go in the low dword). returns the
// result slot.
static inline uint64_t nat_call(uint64_t base, uint64_t off, const uint64_t *a,
uint32_t n) {
uint64_t ret = 0;
uint64_t argbuf[16];
memset(argbuf, 0, sizeof(argbuf));
for (uint32_t i = 0; i < n && i < 16; i++) argbuf[i] = a[i];
NativeCtx ctx = {0};
ctx.ret = &ret;
ctx.argc = n;
ctx.args = argbuf;
((native_fn)(base + off))(&ctx);
return ret;
}
/* ================== [3] ui api ================== */
// set by main.c before any ui call (defined in main.c)
extern uint64_t g_base;
// read R1+O while closed and open the menu (debounced to one shot)
void ui_toggle_open_with_r1_o(void);
int ui_is_open(void);
// the root page build fn (shown when the menu first opens)
void ui_set_root(void (*page)(void));
// call once per frame while open: suppress game input, read nav,
// run the current page build fn, draw, process select/back/close
void ui_tick(void);
// immediate-mode items, called from inside a page build fn:
void ui_title(const char *label); // sets the banner text
void ui_toggle(const char *label, int *state); // ACCEPT flips *state,
// draws a checkbox
void ui_submenu(const char *label, void (*page)(void)); // ACCEPT pushes page
void ui_action(const char *label, void (*fn)(void)); // ACCEPT calls fn (and
// shows a toast)
void ui_scroll_int(const char *label, int *val, int lo, int hi, int step); //
// LEFT/RIGHT adjust
void ui_scroll_opt(const char *label, int *idx, const char *const *opts, int
count); // LEFT/RIGHT cycle
void ui_scroll_opt_apply(const char *label, int *idx, const char *const *opts,
int count,
void (*apply)(int id), int id); // X/LEFT/RIGHT cycle
// and apply
// show a toast for ~2.5s (actions call this for messages like "all weapons
// given")
void ui_notify(const char *msg);
/* ================== [4] features api ================== */
extern FeatureState r2m_feat;
void r2m_apply_all(uint64_t base); // every frame from main.c tick
void r2m_build_root(void); // ui_set_root(r2m_build_root)
/* ================== [5] config api ================== */
// persist r2m_feat + menu scrollers to /data/GoldHEN/cowboy_menu.ini
static void r2m_config_load(void); // call once at start; no-op if the file is absent
static void r2m_config_save(void); // write the current toggle/scroller state
static void r2m_config_delete(void); // remove the file (does not touch live state)
/* ================== [6] main / module entry ================== */
// #include <GoldHEN/Common.h> // orbis libkernel, goldhen (proc_info), detour
// api
#ifndef attr_public
#define attr_public __attribute__((visibility("default")))
#endif
attr_public const char *g_pluginName = "rdr2menu";
attr_public const char *g_pluginDesc = "rdr2 menu + rdo online";
attr_public const char *g_pluginAuth = "ricardoofnl";
attr_public uint32_t g_pluginVersion = 0x00000100;
uint64_t g_base = 0; // running eboot base, referenced by ui.c and features.c
static Detour g_detour;
static int g_hooked = 0;
static unsigned g_lastFrame = 0;
typedef void (*get_player_ped_t)(NativeCtx *);
// per-frame tick on the script thread: the game calls GET_PLAYER_PED
// constantly, we gate it
// down to once per rendered frame with GET_FRAME_COUNT, then run input, menu
// and the toggles.
static void hk_tick(NativeCtx *ctx) {
(void)ctx;
Detour_Stub(&g_detour, get_player_ped_t, ctx); // let the original fill
// ctx->ret first
unsigned f = (unsigned)nat_call(g_base, OFF_GET_FRAME_COUNT, 0, 0);
if (f == g_lastFrame) return;
g_lastFrame = f;
ui_toggle_open_with_r1_o();
if (ui_is_open()) ui_tick();
r2m_apply_all(g_base);
}
static int r2m_boot(void) {
    struct proc_info pi;
    if (sys_sdk_proc_info(&pi) != 0) return -1;
    if (strcmp(pi.titleid, GAME_TITLEID) != 0 &&
        strcmp(pi.titleid, GAME_TITLEID_US) != 0) return -2;
    /* Version gate relaxed: official cowboy works on this console.
       Still require a non-empty version string and a valid base. */
    if (pi.base_address == 0) return -4;
    if (g_hooked) return 0;
    g_base = pi.base_address;
    ui_set_root(r2m_build_root);
    r2m_config_load();
    Detour_Construct(&g_detour, DetourMode_x64);
    Detour_DetourFunction(&g_detour, g_base + OFF_GET_PLAYER_PED, (void *)hk_tick);
    g_hooked = 1;
    return 0;
}

/* GoldHEN modern entry */
attr_public int32_t plugin_load(int32_t argc, const char *argv[]) {
    (void)argc; (void)argv;
    (void)r2m_boot();
    return 0;
}
attr_public int32_t plugin_unload(int32_t argc, const char *argv[]) {
    (void)argc; (void)argv;
    if (g_hooked) {
        Detour_RestoreFunction(&g_detour);
        Detour_Destroy(&g_detour);
        g_hooked = 0;
    }
    return 0;
}

/* legacy entry used by some GoldHEN / crtprx paths */
int32_t module_start(size_t argc, const void *args) {
    (void)argc; (void)args;
    (void)r2m_boot();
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
/* ================== [7] ui.c ================== */
// ---- native arg packing helpers -------------------------------------------
#define UI_PTR(p) ((uint64_t)(uintptr_t)(p))
// floats ride in the low 32 bits of a slot (bit-cast, not converted)
static inline uint64_t ui_fbits(float f) {
union { float f; uint32_t u; } u;
u.f = f;
return (uint64_t)u.u;
}
// ---- thin native wrappers -------------------------------------------------
static void ui_draw_rect(float x, float y, float w, float h,
int r, int g, int b, int a) {
uint64_t s[10];
s[0] = ui_fbits(x); s[1] = ui_fbits(y);
s[2] = ui_fbits(w); s[3] = ui_fbits(h);
s[4] = (uint32_t)r; s[5] = (uint32_t)g; s[6] = (uint32_t)b; s[7] =
(uint32_t)a;
s[8] = 0; s[9] = 1; // p8=false, p9=true (copied from epinegui)
nat_call(g_base, OFF_DRAW_RECT, s, 10);
}
static void ui_escape_text(char *out, size_t capacity, const char *text) {
size_t used = 0;
if (!capacity) return;
for (; *text; text++) {
const char *escaped = 0;
if (*text == '&') escaped = "&amp;";
else if (*text == '<') escaped = "&lt;";
else if (*text == '>') escaped = "&gt;";
size_t len = escaped ? strlen(escaped) : 1;
if (len >= capacity - used) break;
memcpy(out + used, escaped ? escaped : text, len);
used += len;
}
out[used] = '\0';
}
static void ui_draw_text(const char *text, float x, float y, int size,
const char *face, const char *hex, const char *align)
{
char escaped[512], buf[768];
// scaleform treats raw angle brackets as tags and hides selector values
ui_escape_text(escaped, sizeof escaped, text);
snprintf(buf, sizeof buf,
"<TEXTFORMAT INDENT='0' LEFTMARGIN='0' RIGHTMARGIN='0' LEADING='0'>"
"<FONT FACE='$%s' COLOR='#%s' SIZE='%d'><P ALIGN='%s'>%s</P></FONT></TEXTFORMAT>",
face, hex, size, align, escaped);
// same two-step wrap the base uses: literal -> color string -> submit
uint64_t a1[3] = { 10, UI_PTR("LITERAL_STRING"), UI_PTR(buf) };
const char *lit = (const char *)(uintptr_t)nat_call(g_base, OFF_VAR_STRING,
a1, 3);
uint64_t a2[4] = { 42, UI_PTR("COLOR_STRING"), 0, UI_PTR(lit) };
const char *col = (const char *)(uintptr_t)nat_call(g_base, OFF_VAR_STRING,
a2, 4);
uint64_t a3[3] = { UI_PTR(col), ui_fbits(x), ui_fbits(y) };
nat_call(g_base, OFF__BG_DISPLAY_TEXT, a3, 3);
}
static int ui_ctrl_pressed(uint32_t c) {
uint64_t s[2] = { 0, (uint64_t)c };
return (int)nat_call(g_base, OFF_IS_CONTROL_PRESSED, s, 2);
}
static int ui_ctrl_just_dis(uint32_t c) {
uint64_t s[2] = { 0, (uint64_t)c };
return (int)nat_call(g_base, OFF_IS_DISABLED_CONTROL_JUST_PRESSED, s, 2);
}
static void ui_disable_ctrl(uint32_t c) {
uint64_t s[3] = { 0, (uint64_t)c, 1 };
nat_call(g_base, OFF_DISABLE_CONTROL_ACTION, s, 3);
}
static void ui_input_excl(uint32_t c) {
uint64_t s[2] = { 0, (uint64_t)c };
nat_call(g_base, OFF_SET_INPUT_EXCLUSIVE, s, 2);
}
static void ui_sound(const char *name) {
uint64_t s[4] = { UI_PTR(name), UI_PTR("HUD_PLAYER_MENU"), 1, 0 };
nat_call(g_base, OFF_PLAY_SOUND_FRONTEND, s, 4);
}
// ---- menu state -----------------------------------------------------------
enum { UI_TOGGLE, UI_SUBMENU, UI_ACTION, UI_SCROLL_INT, UI_SCROLL_OPT };
typedef struct {
int kind;
const char *label;
int *state; // UI_TOGGLE flag / scroller value or
// index
void (*page)(void); // UI_SUBMENU
void (*fn)(void); // UI_ACTION
int lo, hi, step; // UI_SCROLL_INT bounds
const char *const *opts; // UI_SCROLL_OPT labels
int nopts;
void (*apply)(int id);
int apply_id;
} ui_item;
#define UI_MAX_ITEMS 32
#define UI_MAX_DEPTH 8
static ui_item s_items[UI_MAX_ITEMS];
static int s_itemCount;
static const char *s_banner;
static void (*s_root)(void);
static void (*s_stack[UI_MAX_DEPTH])(void);
static int s_savedCursor[UI_MAX_DEPTH];
static int s_sp; // current depth, 0 = root
static int s_cursor;
static int s_open;
static int s_comboPrev; // edge-detect for the R1+O combo
static int s_justOpened;// swallow the opening frame's inputs
static float s_hotY = -1.0f; // smoothed highlight y, lerps toward the
// cursor row
static float s_anim; // 0..1 open-in progress (panel
// eases/slides in)
static char s_noteMsg[128]; // toast text
static const char *s_noteCol = "E8D9B8";
static int s_noteTimer;
// nav controls we suppress + read every frame while open
static const uint32_t s_nav[] = {
CTRL_UP, CTRL_DOWN, CTRL_LEFT, CTRL_RIGHT, CTRL_ACCEPT, CTRL_CANCEL
};
// ---- public: open / query / root ------------------------------------------
int ui_is_open(void) { return s_open; }
void ui_set_root(void (*page)(void)) {
s_root = page;
s_stack[0] = page;
s_sp = 0;
s_cursor = 0;
}
void ui_toggle_open_with_r1_o(void) {
  /* Prefer disabled-control reads: story mode often masks IS_CONTROL_PRESSED. */
  int rb = ui_ctrl_pressed(CTRL_RB);
  int o  = ui_ctrl_pressed(CTRL_CANCEL);
  if (!rb || !o) {
    uint64_t s1[2] = { 0, (uint64_t)CTRL_RB };
    uint64_t s2[2] = { 0, (uint64_t)CTRL_CANCEL };
    rb = rb || (int)nat_call(g_base, OFF_IS_DISABLED_CONTROL_PRESSED, s1, 2);
    o  = o  || (int)nat_call(g_base, OFF_IS_DISABLED_CONTROL_PRESSED, s2, 2);
  }
  int combo = rb && o;
  int fresh = combo && !s_comboPrev;
  s_comboPrev = combo;
  if (!fresh) return;
s_open = !s_open;
if (s_open) {
s_sp = 0;
s_cursor = 0;
s_stack[0] = s_root;
s_justOpened = 1; // eat the circle that was part of the combo
s_anim = 0.0f; // play the open-in animation
s_hotY = -1.0f; // snap the highlight to the first row
s_noteTimer = 0;
ui_sound("MENU_ENTER");
} else {
ui_sound("MENU_CLOSE");
}
}
// ---- public: item registration (called from a page build fn) --------------
void ui_title(const char *label) { s_banner = label; }
static ui_item *ui_push(int kind, const char *label) {
if (s_itemCount >= UI_MAX_ITEMS) return 0;
ui_item *it = &s_items[s_itemCount++];
it->kind = kind; it->label = label;
it->state = 0; it->page = 0; it->fn = 0;
it->lo = it->hi = it->step = 0; it->opts = 0; it->nopts = 0;
it->apply = 0; it->apply_id = 0;
return it;
}
void ui_toggle(const char *label, int *state) {
ui_item *it = ui_push(UI_TOGGLE, label); if (it) it->state = state;
}
void ui_submenu(const char *label, void (*page)(void)) {
ui_item *it = ui_push(UI_SUBMENU, label); if (it) it->page = page;
}
void ui_action(const char *label, void (*fn)(void)) {
ui_item *it = ui_push(UI_ACTION, label); if (it) it->fn = fn;
}
void ui_scroll_int(const char *label, int *val, int lo, int hi, int step) {
ui_item *it = ui_push(UI_SCROLL_INT, label);
if (it) { it->state = val; it->lo = lo; it->hi = hi; it->step = step; }
}
void ui_scroll_opt(const char *label, int *idx, const char *const *opts, int
count) {
ui_item *it = ui_push(UI_SCROLL_OPT, label);
if (it) { it->state = idx; it->opts = opts; it->nopts = count; }
}
void ui_scroll_opt_apply(const char *label, int *idx, const char *const *opts,
int count,
void (*apply)(int id), int id) {
ui_item *it = ui_push(UI_SCROLL_OPT, label);
if (it) {
it->state = idx; it->opts = opts; it->nopts = count;
it->apply = apply; it->apply_id = id;
}
}
void ui_notify(const char *msg) {
snprintf(s_noteMsg, sizeof s_noteMsg, "%s", msg ? msg : "");
s_noteCol = "E8D9B8";
s_noteTimer = 150;
}
// ---- draw -----------------------------------------------------------------
// normalized 0..1 coords; DRAW_RECT x/y is the rect center. positions, sizes
// and colors are eyeball starting points - tune on console.
// toggle checkbox: a bordered box, filled amber (checked) when on, hollow when
// off
static void ui_checkbox(float cx, float cy, int on) {
ui_draw_rect(cx, cy, 0.014f, 0.021f, 60, 48, 30, 240); // frame
ui_draw_rect(cx, cy, 0.010f, 0.015f, 18, 14, 10, 255); // inner bg
if (on) ui_draw_rect(cx, cy, 0.007f, 0.010f, 214, 158, 48, 255); // check
// mark
}
static void ui_draw(void) {
const float MX = 0.825f, MW = 0.230f; // top-right panel (epinegui layout)
const float bannerY = 0.138f, bannerH = 0.040f;
const float rowH = 0.035f;
const float firstRowY = bannerY + bannerH * 0.5f + rowH * 0.5f + 0.004f;
const float textL = MX - MW * 0.5f + 0.012f;
const float textR = MX + MW * 0.5f - 0.016f;
const float dx = (1.0f - s_anim) * 0.10f; // slide in from the right
// _BG_DISPLAY_TEXT ALIGN=CENTER centers in the field [x,1.0], so centered
// // text at box center CX needs x = 2*CX-1; vertically it sits ~size*0.0004 above the
// box center.
const float cx = 2.0f * (MX + dx) - 1.0f;
// brand box: COWBOY MENU centered inside the red box above the menu
const float brandH = 0.046f;
const float brandY = bannerY - bannerH * 0.5f - brandH * 0.5f - 0.003f;
ui_draw_rect(MX + dx, brandY, MW, brandH, 122, 20, 24, 240);
ui_draw_text("RDR2 MENU", cx, brandY - 30 * 0.0004f, 30, "title", "F2E9D0",
"CENTER");
// page box: current page name centered inside
ui_draw_rect(MX + dx, bannerY, MW, bannerH, 60, 10, 12, 235);
ui_draw_text(s_banner ? s_banner : "Menu", cx, bannerY - 22 * 0.0004f, 22,
"body", "E8D9B8", "CENTER");
if (s_itemCount <= 0) return;
// dark body behind the rows
float bodyH = s_itemCount * rowH;
float bodyY = firstRowY - rowH * 0.5f + bodyH * 0.5f;
ui_draw_rect(MX + dx, bodyY, MW, bodyH, 18, 14, 10, 210);
// smooth highlight bar: ease toward the cursor row
float targetY = firstRowY + s_cursor * rowH;
if (s_hotY < 0.0f) s_hotY = targetY;
else s_hotY += (targetY - s_hotY) * 0.35f;
ui_draw_rect(MX + dx, s_hotY, MW, rowH, 214, 158, 48, 235);
for (int i = 0; i < s_itemCount; i++) {
float cy = firstRowY + i * rowH;
int hot = (i == s_cursor);
const char *hex = hot ? "1A1206" : "D8C9A8";
float ty = cy - 0.012f;
ui_item *it = &s_items[i];
if (it->kind == UI_SCROLL_INT) {
char lb[96]; snprintf(lb, sizeof lb, "%s: [ %d ]", it->label, it->state ? *it->state : 0);
ui_draw_text(lb, textL + dx, ty, 22, "body", hex, "LEFT");
} else if (it->kind == UI_SCROLL_OPT) {
const char *v = (it->state && it->opts && *it->state >= 0 && *it->state < it->nopts)
? it->opts[*it->state] : "";
char lb[96]; snprintf(lb, sizeof lb, "%s: [ %s ]", it->label, v);
ui_draw_text(lb, textL + dx, ty, 22, "body", hex, "LEFT");
} else {
ui_draw_text(it->label, textL + dx, ty, 22, "body", hex, "LEFT");
if (it->kind == UI_TOGGLE)
ui_checkbox(textR + dx, cy, it->state && *it->state);
else if (it->kind == UI_SUBMENU)
ui_draw_text(">", textL + dx + 0.185f, ty, 22, "body", hex,
"LEFT");
}
}
const ui_item *selected = &s_items[s_cursor];
int scroller = selected->kind == UI_SCROLL_INT || selected->kind ==
UI_SCROLL_OPT;
float helpY = firstRowY + (s_itemCount - 0.5f) * rowH + 0.006f;
ui_draw_rect(MX + dx, helpY + 0.027f, MW, 0.054f, 18, 14, 10, 235);
ui_draw_text(scroller ? "D-pad Left / Right: change" : "D-pad Up / Down: navigate",
textL + dx, helpY + 0.003f, 16, "body", "E8D9B8", "LEFT");
ui_draw_text(scroller ? (selected->apply ? "X: apply O: back" : "X: next value O: back") : "X: select O: back",
textL + dx, helpY + 0.026f, 16, "body", "E8D9B8", "LEFT");
// toast at the bottom-center (toggles + action messages via ui_notify)
if (s_noteTimer > 0 && s_noteMsg[0]) {
ui_draw_rect(0.5f, 0.900f, 0.30f, 0.040f, 18, 14, 10, 235);
ui_draw_text(s_noteMsg, 0.0f, 0.900f - 20 * 0.0004f, 20, "body",
s_noteCol, "CENTER");
}
}
// ---- per-frame tick --------------------------------------------------------
void ui_tick(void) {
if (!s_open) return;
s_anim += (1.0f - s_anim) * 0.25f; // ease the open-in animation
if (s_noteTimer > 0) s_noteTimer--; // age the toggle toast
// suppress the game reacting to our buttons this frame
for (int i = 0; i < (int)(sizeof s_nav / sizeof s_nav[0]); i++) {
ui_disable_ctrl(s_nav[i]);
ui_input_excl(s_nav[i]);
}
// read nav as edges off the disabled controls (same as the base)
int up = ui_ctrl_just_dis(CTRL_UP);
int down = ui_ctrl_just_dis(CTRL_DOWN);
// left/right: edge-detect off the HELD disabled state - the "just pressed"
// variant doesn't
// fire for frontend left/right on this build, so scrollers would never
// // move.
static int s_lHeld, s_rHeld;
int lNow = (int)nat_call(g_base, OFF_IS_DISABLED_CONTROL_PRESSED,
(uint64_t[]){0, CTRL_LEFT}, 2);
int rNow = (int)nat_call(g_base, OFF_IS_DISABLED_CONTROL_PRESSED,
(uint64_t[]){0, CTRL_RIGHT}, 2);
int left = lNow && !s_lHeld; s_lHeld = lNow;
int right = rNow && !s_rHeld; s_rHeld = rNow;
int accept = ui_ctrl_just_dis(CTRL_ACCEPT);
int cancel = ui_ctrl_just_dis(CTRL_CANCEL);
// the opening frame's circle is still down - ignore it once
if (s_justOpened) { s_justOpened = 0; up = down = left = right = accept =
cancel = 0; }
// build the current page's item list
s_itemCount = 0;
s_banner = "RDR2 MENU";
void (*page)(void) = s_stack[s_sp];
if (page) page();
// back / close
if (cancel) {
if (s_sp == 0) { s_open = 0; ui_sound("MENU_CLOSE"); return; }
s_sp--;
s_cursor = s_savedCursor[s_sp];
s_hotY = -1.0f;
ui_sound("BACK");
return; // popped page draws next frame
}
// move cursor (wrap)
if (s_itemCount > 0) {
if (up) { s_cursor = (s_cursor <= 0) ? s_itemCount - 1 : s_cursor -
1; ui_sound("NAV_UP"); }
if (down) { s_cursor = (s_cursor >= s_itemCount - 1) ? 0 : s_cursor +
1; ui_sound("NAV_DOWN"); }
if (s_cursor >= s_itemCount) s_cursor = s_itemCount - 1;
} else {
s_cursor = 0;
}
// left/right adjusts a scroller on the current row
if ((left || right) && s_itemCount > 0) {
ui_item *it = &s_items[s_cursor];
if (it->kind == UI_SCROLL_INT && it->state) {
*it->state += right ? it->step : -it->step;
if (*it->state < it->lo) *it->state = it->lo;
if (*it->state > it->hi) *it->state = it->hi;
ui_sound("NAV_LEFT");
} else if (it->kind == UI_SCROLL_OPT && it->state && it->nopts > 0) {
*it->state = (*it->state + (right ? 1 : -1) + it->nopts) % it->nopts;
// option changes stay local until X confirms the selection
ui_sound("NAV_LEFT");
}
}
// select / toggle / push
if (accept && s_itemCount > 0) {
ui_item *it = &s_items[s_cursor];
if (it->kind == UI_TOGGLE) {
if (it->state) {
*it->state = !*it->state;
snprintf(s_noteMsg, sizeof s_noteMsg, "%s: %s", it->label, *it->state ? "ENABLED" : "DISABLED");
s_noteCol = *it->state ? "7CCB6B" : "D8795A";
s_noteTimer = 150;
}
ui_sound("SELECT");
} else if (it->kind == UI_ACTION) {
ui_notify(it->label); // default toast; the fn can override via
// ui_notify()
if (it->fn) it->fn();
ui_sound("SELECT");
} else if (it->kind == UI_SUBMENU) {
if (it->page && s_sp < UI_MAX_DEPTH - 1) {
s_savedCursor[s_sp] = s_cursor;
s_stack[++s_sp] = it->page;
s_cursor = 0;
s_hotY = -1.0f;
ui_sound("SELECT");
return; // child page builds + draws next frame
}
} else if (it->kind == UI_SCROLL_INT) {
if (it->state) { *it->state += it->step; if (*it->state > it->hi)
*it->state = it->lo; }
ui_sound("SELECT");
} else if (it->kind == UI_SCROLL_OPT) {
if (it->state && it->nopts > 0) {
if (it->apply) {
// apply-select rows use X as confirm; left/right only
// previews
it->apply(it->apply_id);
} else {
*it->state = (*it->state + 1) % it->nopts;
}
}
ui_sound("SELECT");
}
}
ui_draw();
}
/* ================== [8] config.c ================== */
// goldhen plugins can write anywhere under /data. keep it next to the loader
// config.
// overridable for host-side tests.
#ifndef CONFIG_PATH
#define CONFIG_PATH "/data/GoldHEN/cowboy_menu.ini"
#endif
// scroller defaults mirrored from features.c so a missing ini section restores
// them
static int g_cfg_money_idx, g_cfg_weather_idx, g_cfg_hour, g_cfg_minute;
static const char *const FIELD[] = {
"god", "no_satchel", "never_wanted", "super_run", "super_swim",
"super_jump",
"invisible", "slow_motion", "unlimited_stamina", "unlimited_deadeye",
"player_ignore",
"infinite_ammo", "one_hit_kill", "teleport_gun", "rapid_fire",
"perfect_accuracy",
"explosive_bullet",
"horse_unlimited_stamina", "horse_god", "horse_invisible",
"horse_super_run",
"freeze_time",
};
#define NFIELDS (sizeof(FIELD) / sizeof(FIELD[0]))
static int *field_ptr(int i) {
// FeatureState is a flat run of ints in declaration order - index into it
// ponytail: // a table of &r2m_feat.x would be safer against reordering;
// revisit if fields split
_Static_assert(sizeof(FeatureState) / sizeof(int) >= 23, "field table out of sync");
return &r2m_feat.god + i;
}
static void r2m_config_load(void) {
FILE *f = fopen(CONFIG_PATH, "r");
if (!f) return;
char line[128];
while (fgets(line, sizeof line, f)) {
char key[64]; int v;
if (sscanf(line, "%63[^=]=%d", key, &v) != 2) continue;
for (unsigned i = 0; i < NFIELDS; i++) {
if (!strcmp(key, FIELD[i])) { *field_ptr((int)i) = v != 0; goto
next; }
}
if (!strcmp(key, "wittemore_variant")) r2m_feat.wittemore_variant = v;
if (!strcmp(key, "money_idx")) g_cfg_money_idx = v;
if (!strcmp(key, "weather_idx")) g_cfg_weather_idx = v;
if (!strcmp(key, "hour")) g_cfg_hour = v;
if (!strcmp(key, "minute")) g_cfg_minute = v;
next:;
}
fclose(f);
}
static void r2m_config_save(void) {
FILE *f = fopen(CONFIG_PATH, "w");
if (!f) { ui_notify("save failed (no write access)"); return; }
for (unsigned i = 0; i < NFIELDS; i++)
fprintf(f, "%s=%d\n", FIELD[i], *field_ptr((int)i) ? 1 : 0);
fprintf(f,
"wittemore_variant=%d\nmoney_idx=%d\nweather_idx=%d\nhour=%d\nminute=%d\n",
r2m_feat.wittemore_variant, g_cfg_money_idx, g_cfg_weather_idx,
g_cfg_hour, g_cfg_minute);
fclose(f);
ui_notify("config saved");
}
static void r2m_config_delete(void) {
remove(CONFIG_PATH);
ui_notify("config deleted");
}
/* ================== [9] outfits data ================== */
static const uint32_t OF_HATS[] = {
0xC2F59087u,
0x3296ADD6u,
0x054442A0u,
0xA7E79553u,
0x971306DEu,
0x66DA1DF4u,
0x28A86103u,
0x795E4034u,
0x7B3487C0u,
0xED0395BEu,
0xBDD4D09Du,
0x31A7A75Cu,
0x9C77E68Du,
0xC3A3D2B5u,
0x986E0F1Bu,
0x13929FE4u,
0x8D8846C6u,
0x367C98A4u,
0x684E7C47u,
0x530851BBu,
0x04B0350Cu,
0xF5729691u,
0x1F3EEA29u,
0x105C4C64u,
0xF218AA69u,
0x0C978766u,
0x9D9C8102u,
0x0EBF63B6u,
0xC0F9C7BCu,
0xCEB56333u,
0x64768EB7u,
0x724D2A64u,
0x6D6AA10Bu,
0x9BFE8728u,
0x2B894FADu,
0x351C62D3u,
0x8DC06AACu,
0xF5943A56u,
0xE7DE9EEBu,
0xCA2A637Fu,
0x4C2CE786u,
0x3A80442Du,
0x2D162959u,
0x1F648DF6u,
0x39CBADBFu,
0x18672379u,
0x2B0D9043u,
0x3D4534AEu,
0x2F6418ECu,
0x61FAFE19u,
0xF4E223E9u,
0xE3C781B4u,
0x1868EAF6u,
0x0713484Bu,
0x6A36FD12u,
0xF3497A83u,
0x587D599Fu,
0xB3D51051u,
0x2A09FCB5u,
0x189C59DAu,
0xFEE5266Cu,
0x7EBDA623u,
0x6D0B02BEu,
0xE330EF08u,
0x3D007BA1u,
0x6A1B0F18u,
0x985DEB9Du,
0x6B0FD7DFu,
0x58C5334Au,
0xA55BCC72u,
0x936E2897u,
0xC1DF8579u,
0xB018E1ECu,
0xF893F2E1u,
0xEDC9DD4Du,
0xAC05C48Du,
0x74BBFA72u,
0x66F75EE9u,
0x1E2FA8E7u,
0xEFDECC42u,
0xFA93E1ACu,
0xCC6A0559u,
0x4D2786D6u,
0x66E0BA48u,
0x39BBDFFFu,
0x435DF343u,
0xD44722FDu,
0x7ADC9932u,
0xA57BC291u,
0x8D233DBFu,
0x565FD039u,
0x689D74B4u,
0x44832C80u,
0x0FDCC334u,
0x221867ABu,
0xFB591A2Du,
0x07B232DFu,
0xE76058D1u,
0xA2978F63u,
0x99123C36u,
0x23015012u,
0xD57E3509u,
0xC77418F5u,
0xF902FC12u,
0x5CAEC36Cu,
0x0E87A71Fu,
0x00498AA3u,
0x4F2033D6u,
0x886F77D6u,
0x415A184Au,
0xAF93F4BCu,
0x9DB65101u,
0x8C6A2E69u,
0x7A978AC4u,
0xE8E56762u,
0xD6FBC38Fu,
0x84471E8Bu,
0xD948D2FBu,
0xA3CDE76Fu,
0xCB71374Cu,
0xB3DC0822u,
0xA60B6C81u,
0x013622C1u,
0xF2F4863Eu,
0xE29AE58Bu,
0xCC48B8E7u,
0x4F993F9Eu,
0x5B5DBE77u,
0x46CF7351u,
0x461793EBu,
0xB2FA6D9Fu,
0x9CDC4163u,
0x89921ACFu,
0xF8F8799Au,
0x7BDAFF61u,
0x6590D2CDu,
0x5649343Eu,
0xB64819ACu,
0x26AE40ADu,
0x0243B1A2u,
0xD40DD537u,
0x0EA04A5Bu,
0x215DEFD6u,
0x4E2DC9B9u,
0x7FE7AD2Cu,
0x420D3178u,
0x34539605u,
0x2D207906u,
0x1AF154A8u,
0x18244F12u,
0x0693ABF1u,
0xF3D1866Du,
0xD1DE4287u,
0xCDCDBA66u,
0xBC8F97EAu,
0x43E73021u,
0xE91101E3u,
0x5ABC5DCBu,
0x6881F956u,
0xFD4922E6u,
0x139F4F92u,
0x2172EB39u,
0xB627149Fu,
0xC40FB070u,
0xDAB9DDC4u,
0x9E5565B2u,
0x7006CC0Du,
0x30058910u,
0x41CC2C9Du,
0x657473EDu,
0xF57913F8u,
0x0786B813u,
0x19D05CA6u,
0x1C22614Au,
0x3B1B9F4Cu,
0x25EF7B74u,
0xE1BB5830u,
0x118952A8u,
0x033CB60Fu,
0xED0D89B1u,
0xDE67EC5Au,
0xAAF7857Eu,
0x9507599Eu,
0xEC6151D0u,
0xE6772E1Fu,
0xFEAEF68Fu,
0xDA5DADEDu,
0xC8320996u,
0x35D8E4E2u,
0x23A6407Du,
0x23553FDBu,
0x10D39AD8u,
0x7DC6749Cu,
0x2E74CFDEu,
0x6DB5E6A8u,
0x5AC1A87Bu,
0xBF2DF152u,
0x7419DB2Bu,
0xA1F436DFu,
0x6BC9CA5Bu,
0x9A9427EFu,
0x5EDD3082u,
0x26FEB3EFu,
0xCB07100Fu,
0x74454E7Bu,
0x815AE8A6u,
0x50B98764u,
0x3B0DDC0Du,
0x4C2F7E50u,
0x1A549A9Bu,
0x82D3EB8Cu,
0xC8163642u,
0x1C1C4BE0u,
0xFE6222D9u,
0x2CAA7F69u,
0x63336C92u,
0xF2EE0BF1u,
0x48B1B78Fu,
0x566652F8u,
0x2D91813Bu,
0x5B57DCC7u,
0xEA59E8A8u,
0x6EAA1AA8u,
0xDBA04B35u,
0xC631A0DCu,
0xF39AFBAEu,
0xE5A65FC5u,
0x8F63B341u,
0x00DD9637u,
0x2A49E90Fu,
0xA468E782u,
0x9AFE4BE4u,
0xB2548361u,
0x37FB8EA9u,
0x47922DD6u,
0x6832EF17u,
0x0667AB86u,
0x2ABFF436u,
0x39569163u,
0x585116FBu,
0xE4CA44D0u,
0x6D597A84u,
0x9C588EEBu,
0x89137A7Eu,
0xF4F2C17Du,
0x05FC4F77u,
0x6C857105u,
0xAD678539u,
0xDB2A60BEu,
0x727D970Bu,
0x5B81CB0Fu,
0x0ABEC24Au,
0x86F2C5DEu,
0xF805D3D9u,
0x04AFD7FEu,
0xC7E0B325u,
0x73ADFC62u,
0xF1C1EBD2u,
0xC66C79E1u,
0x7DBBF737u,
0xB39B919Eu,
0xDEE7942Fu,
0x21D78CD7u,
0xD5905CEEu,
0xC9B12985u,
0x626B555Cu,
0xF5861CC8u,
0xDB29AF44u,
0x50BE4FDCu,
0x1E55237Du,
0x06E86861u,
0xA479E260u,
0x18BEFAB4u,
0x73968A7Eu,
0xCA2FAA11u,
0x0BF0BB3Cu,
0xFAAC18B3u,
0xD6E57DB5u,
0xCB1069B6u,
0x92DCC8FEu,
0x34A4191Eu,
0x2DA80B7Au,
0x449FB915u,
0x7B6C26ADu,
0xD8ADD75Bu,
0x42B8391Eu,
0x0226B31Cu,
0xE0306F30u,
0x37981DFAu,
0x5BD1666Cu,
0x1C8EEA58u,
0xD95CE3F5u,
0xF203B67Eu,
0xB1FC1534u,
0x710E8D72u,
0x7AD4A0FEu,
0xCD80C659u,
0xFE573C2Au,
0xC4943480u,
0xFEDBA90Eu,
0x4725B899u,
0xB471F06Au,
0xBD912572u,
0x279BF986u,
0x4CB851A6u,
0x144F60D5u,
0xA7AEFD66u,
0x79A8A15Au,
0x6D2E8866u,
0x5F73ECF1u,
0xFEFDB842u,
0xC91DE988u,
0x660AA363u,
0x0BA1EE93u,
0xF9844A58u,
0xA847A7DCu,
0xE970AA31u,
0x726A3FA6u,
0xB2F7C0C0u,
0x4D6EDC6Cu,
0x16A1F838u,
0x54F13AD7u,
0xA0977C6Du,
0xD27A6462u,
0xD44F333Au,
0xD1F44584u,
0xA53EAF6Du,
0x17FF42D8u,
0xE83908D5u,
0xBE66854Au,
0x5305447Fu,
0x4B161404u,
0xE5CBECFFu,
0x9DCEBC09u,
};
static const char *const OF_HATS_N[] = {
"Hats 000 (C2F59087)",
"Clothing Hat 000 Police",
"Clothing Hat Grizzled Jon",
"Hat 000 000 1",
"Hat 000 001 1",
"Hat 000 002 1",
"Hat 000 003 1",
"Hat 000 004 1",
"Hat 000 005 1",
"Hat 000 006 1",
"Hat 000 007 1",
"Hat 000 008 1",
"Hat 000 009 1",
"Hat 000 010 1",
"Hat 000 011 1",
"Hat 002 10",
"Hat 002 2",
"Hat 002 3",
"Hat 002 4",
"Hat 002 5",
"Hat 002 6",
"Hat 002 7",
"Hat 002 8",
"Hat 002 9",
"Hat 003 1",
"Hat 003 10",
"Hat 003 2",
"Hat 003 3",
"Hat 003 4",
"Hat 003 5",
"Hat 003 6",
"Hat 003 7",
"Hat 003 8",
"Hat 004 1",
"Hat 004 10",
"Hat 004 11",
"Hat 004 2",
"Hat 004 3",
"Hat 004 4",
"Hat 004 5",
"Hat 004 6",
"Hat 004 7",
"Hat 004 8",
"Hat 004 9",
"Hat 005 1",
"Hat 005 10",
"Hat 005 2",
"Hat 005 3",
"Hat 005 4",
"Hat 005 5",
"Hat 005 6",
"Hat 005 7",
"Hat 005 8",
"Hat 005 9",
"Hat 006 1",
"Hat 006 10",
"Hat 006 2",
"Hat 006 3",
"Hat 006 4",
"Hat 006 5",
"Hat 006 6",
"Hat 006 7",
"Hat 006 8",
"Hat 006 9",
"Hat 007 1",
"Hat 007 10",
"Hat 007 11",
"Hat 007 2",
"Hat 007 3",
"Hat 007 4",
"Hat 007 5",
"Hat 007 6",
"Hat 007 7",
"Hat 007 8",
"Hat 007 9",
"Hat 008 1",
"Hat 008 10",
"Hat 008 11",
"Hat 008 2",
"Hat 008 3",
"Hat 008 4",
"Hat 008 5",
"Hat 008 6",
"Hat 008 7",
"Hat 008 8",
"Hat 008 9",
"Hat 008 C1 1",
"Hat 009 1",
"Hat 009 10",
"Hat 009 2",
"Hat 009 3",
"Hat 009 4",
"Hat 009 5",
"Hat 009 6",
"Hat 009 7",
"Hat 009 8",
"Hat 009 9",
"Hat 010 1",
"Hat 010 10",
"Hat 010 2",
"Hat 010 3",
"Hat 010 4",
"Hat 010 5",
"Hat 010 6",
"Hat 010 7",
"Hat 010 8",
"Hat 010 9",
"Hat 011 1",
"Hat 011 10",
"Hat 011 2",
"Hat 011 3",
"Hat 011 4",
"Hat 011 5",
"Hat 011 6",
"Hat 011 7",
"Hat 011 8",
"Hat 011 9",
"Hat 012 1",
"Hat 012 10",
"Hat 012 2",
"Hat 012 3",
"Hat 012 4",
"Hat 012 5",
"Hat 012 6",
"Hat 012 7",
"Hat 012 8",
"Hat 012 9",
"Hat 013 1",
"Hat 013 10",
"Hat 013 2",
"Hat 013 3",
"Hat 013 4",
"Hat 013 5",
"Hat 013 6",
"Hat 013 7",
"Hat 013 8",
"Hat 013 9",
"Hat 015 1",
"Hat 015 10",
"Hat 015 2",
"Hat 015 3",
"Hat 015 4",
"Hat 015 5",
"Hat 015 6",
"Hat 015 7",
"Hat 015 8",
"Hat 015 9",
"Hat 016 1",
"Hat 016 2",
"Hat 016 3",
"Hat 016 4",
"Hat 016 5",
"Hat 016 7",
"Hat 016 8",
"Hat 016 9",
"Hat 027 1",
"Hat 027 10",
"Hat 027 2",
"Hat 027 3",
"Hat 027 4",
"Hat 027 5",
"Hat 027 6",
"Hat 027 7",
"Hat 027 8",
"Hat 027 9",
"Hat 028 1",
"Hat 028 10",
"Hat 028 2",
"Hat 028 3",
"Hat 028 4",
"Hat 028 5",
"Hat 028 6",
"Hat 028 7",
"Hat 028 8",
"Hat 028 9",
"Hat 029 1",
"Hat 029 10",
"Hat 029 2",
"Hat 029 3",
"Hat 029 4",
"Hat 029 5",
"Hat 029 6",
"Hat 029 7",
"Hat 030 1",
"Hat 030 10",
"Hat 030 2",
"Hat 030 3",
"Hat 030 4",
"Hat 030 5",
"Hat 030 6",
"Hat 030 7",
"Hat 030 8",
"Hat 030 9",
"Hat 031 1",
"Hat 031 10",
"Hat 031 2",
"Hat 031 4",
"Hat 031 5",
"Hat 031 6",
"Hat 031 7",
"Hat 031 8",
"Hat 031 9",
"Hat 032 1",
"Hat 032 10",
"Hat 032 2",
"Hat 032 3",
"Hat 032 4",
"Hat 032 6",
"Hat 032 7",
"Hat 032 8",
"Hat 032 9",
"Hat 033 1",
"Hat 033 10",
"Hat 033 2",
"Hat 033 3",
"Hat 033 4",
"Hat 033 5",
"Hat 033 6",
"Hat 033 7",
"Hat 033 8",
"Hat 033 9",
"Hat 034 1",
"Hat 034 10",
"Hat 034 2",
"Hat 034 3",
"Hat 034 4",
"Hat 034 5",
"Hat 034 6",
"Hat 034 8",
"Hat 034 9",
"Hat 038 1",
"Hat 038 11",
"Hat 038 2",
"Hat 038 3",
"Hat 038 4",
"Hat 038 6",
"Hat 038 7",
"Hat 038 8",
"Hat 038 9",
"Hat 040 1",
"Hat 041 1",
"Hat 042 1",
"Hat 043 1",
"Hat 044 1",
"Hat 045 1",
"Hat 046 1",
"Hat 047 1",
"Hat 048 1",
"Hat 048 2",
"Hat 050 1",
"Hat 052 1",
"Hat 053 1",
"Hat 054 1",
"Hat 056 1",
"Hat 057 1",
"Hat 058 1",
"Hat 059 1",
"Hat 060 1",
"Hat 061 1",
"Hat 062 1",
"Hat 063 1",
"Hat 064 1",
"Hat 065 1",
"Hat 066 1",
"Hat 067 1",
"Hat 068 1",
"Hat 069 1",
"Hat 070 1",
"Hat 071 1",
"Hat 072 1",
"Hat 073 1",
"Hat Pzero 000",
"Pz Hat Pirate 01",
"Sp Collectable Hat Mr1 000",
"Sp Collectable Hat Mr1 002 Alt02",
"Sp Collectable Hat Mr1 004",
"Sp Collectable Hat Mr1 005",
"Sp Collectable Hat Mr1 006 Alt02",
"Sp Collectable Hat Mr1 007 Alt02",
"Sp Collectable Hat Mr1 008",
"Sp Collectable Hat Mr1 012",
"Sp Collectable Hat Mr1 013",
"Sp Collectable Hat Mr1 015",
"Sp Collectable Hat Mr1 016",
"Sp Collectable Hat Mr1 017 Alt02",
"Sp Collectable Hat Mr1 019 Alt01",
"Sp Collectable Hat Mr1 020",
"Sp Collectable Hat Mr1 021",
"Sp Collectable Hat Mr1 025",
"Sp Collectable Hat Mr1 026",
"Sp Collectable Hat Mr1 041",
"Sp Collectable Hat Mr1 045",
"Sp Collectable Hat Mr1 047 Alt02",
"Sp Collectable Hat Mr1 048",
"Sp Collectable Hat Mr1 050",
"Sp Collectable Hat Mr1 051",
"Sp Collectable Hat Mr1 052",
"Sp Collectable Hat Mr1 053 Alt02",
"Sp Collectable Hat Mr1 055",
"Sp Collectable Hat Mr1 058",
"Sp Collectable Hat Mr1 060",
"Sp Collectable Hat Mr1 063 Alt01",
"Sp Collectable Hat Mr1 068",
"Sp Collectable Hat Mr1 069",
"Sp Collectable Hat Mr1 075",
"Sp Collectable Hat Mr1 079",
"Sp Collectable Hat Mr1 086",
"Sp Collectable Hat Mr1 087",
"Sp Collectable Hat Mr1 088",
"Sp Collectable Hat Mr1 089",
"Sp Collectable Hat Mr1 093",
"Sp Collectable Hat Mr1 100",
"Sp Collectable Hat Mr1 102",
"Sp Collectable Hat Mr1 103",
"Sp Collectable Hat Mr1 104",
"Sp Collectable Hat Mr1 105",
"Sp Collectable Hat Mr1 109",
"Sp Collectable Hat Mr1 111",
"Sp Collectable Hat Mr1 112",
"Sp Collectable Hat Mr1 133",
"Sp Exoticcollector Hat 000",
"Sp Fishcollector Hat 000",
"Sp Valsheriff Hat 000",
"Clothing P3 Player Three Ms1 Hat 000 000",
"Clothing P3 Player Three Ms1 Hat 001 000",
"Chinese Labor Hat 000 1",
"Civil War Hat 000 1",
"Conquistador Hat 000 1",
"Dead Miner Hat 000 1",
"Scarecrow 01 Hat 000 1",
"Scarecrow 02 Hat 000 1",
"Scarecrow 03 Hat 000 1",
"Scarecrow 04 Hat 000 1",
"Viking Hat 000 1",
};
static const uint32_t OF_HAIR[] = {
0x10A31955u,
0x10DC5877u,
0x1F992CE6u,
0x23E6F04Au,
0x33698F4Bu,
0x37A566F6u,
0x39665BB3u,
0x3C534B23u,
0x44EAB19Eu,
0x457AD09Du,
0x4C43EAB8u,
0x4F8F7636u,
0x52499FACu,
0x57B7420Fu,
0x60169744u,
0x819EDFACu,
0x834F7AE9u,
0x87BB07E7u,
0x8EB6A076u,
0xA5EF55ABu,
0xA846C709u,
0xACFEB669u,
0xB920F6EFu,
0xBB97200Fu,
0xBC0220E9u,
0xC150DF0Bu,
0xC5392F63u,
0xC89BC076u,
0xCEB1AE42u,
0xCF748206u,
0xD41F46FBu,
0xD7C79FBFu,
0xE23A582Fu,
0xED6494D5u,
0xF160F64Cu,
0xF4712E87u,
0x264A371Eu,
0xA83C1A4Au,
};
static const char *const OF_HAIR_N[] = {
"Hair 000 (10A31955)",
"Hair 001 (10DC5877)",
"Hair 002 (1F992CE6)",
"Hair 003 (23E6F04A)",
"Hair 004 (33698F4B)",
"Hair 005 (37A566F6)",
"Hair 006 (39665BB3)",
"Hair 007 (3C534B23)",
"Hair 008 (44EAB19E)",
"Hair 009 (457AD09D)",
"Hair 010 (4C43EAB8)",
"Hair 011 (4F8F7636)",
"Hair 012 (52499FAC)",
"Hair 013 (57B7420F)",
"Hair 014 (60169744)",
"Hair 015 (819EDFAC)",
"Hair 016 (834F7AE9)",
"Hair 017 (87BB07E7)",
"Hair 018 (8EB6A076)",
"Hair 019 (A5EF55AB)",
"Hair 020 (A846C709)",
"Hair 021 (ACFEB669)",
"Hair 022 (B920F6EF)",
"Hair 023 (BB97200F)",
"Hair 024 (BC0220E9)",
"Hair 025 (C150DF0B)",
"Hair 026 (C5392F63)",
"Hair 027 (C89BC076)",
"Hair 028 (CEB1AE42)",
"Hair 029 (CF748206)",
"Hair 030 (D41F46FB)",
"Hair 031 (D7C79FBF)",
"Hair 032 (E23A582F)",
"Hair 033 (ED6494D5)",
"Hair 034 (F160F64C)",
"Hair 035 (F4712E87)",
"Hair Bald",
"Hair Swept Back",
};
static const uint32_t OF_COATS[] = {
0x13BD3752u,
0xE9F757DFu,
0xD017A38Cu,
0x3BC47129u,
0xCE8E16BEu,
0x49B20D24u,
0x541721EEu,
0x803E7A3Cu,
0x92E99F92u,
0x9CF0B3A0u,
0xAEB35725u,
0xA743471Du,
0xBAC3F8E5u,
0xAD7E5E56u,
0xB93875CAu,
0x89E9972Du,
0x63CA4AEFu,
0x423A87D0u,
0xFDB71807u,
0xC23D7A58u,
0xFA28CAB2u,
0xA7D22606u,
0x97CB85F9u,
0x5D5D9122u,
0xDDDBCE39u,
0xFF952C3Fu,
0xC6AF3A74u,
0x5C164AB0u,
0x413E1500u,
0x4F94B1ADu,
0x259B5DB7u,
0x5F29D0DFu,
0x7552FD31u,
0x3A9D87C7u,
0x48D0242Cu,
0x1673E2BAu,
0xA50DF3A0u,
0xDBE1E14Bu,
0xAC2A0E28u,
0xB9F0A9B5u,
0xDD5C708Cu,
0x72861ADDu,
0x80B03731u,
0x492DC835u,
0x57DFE599u,
0x580255A0u,
0xB01517ECu,
0x2A2BF9DCu,
0xFBD31D2Bu,
0xB0558631u,
0x1AF85B75u,
0xCDB4C0EFu,
0xDF656450u,
0x77701467u,
0x821829B7u,
0x4D86ED04u,
0x96F78CD6u,
0xDCCC987Fu,
0x5B26883Fu,
0x6A38A663u,
0x77F941E4u,
0x84F45BDEu,
0x928F7714u,
0x9D6E8CD2u,
0xAB34285Du,
0xBBB9C968u,
0x9907257Eu,
0xE5CC198Cu,
0xF4093606u,
0x874181F3u,
0xBCACECC9u,
0xAA724854u,
0x4DFB0F67u,
0x7B50EA12u,
0xA09934A6u,
0x8FE3933Bu,
0x132F99D1u,
0x33B0719Du,
0x336DCC4Du,
0x739D76A1u,
0xBBF0D5E8u,
0xC9887117u,
0x8B0CD608u,
0x2B56DA12u,
0xDFA86A70u,
0xCC03C967u,
0x2F0BB426u,
0x9200EEFAu,
0x04CA5AA8u,
0x66D34751u,
0x8CA97E08u,
0x8A6A702Au,
0xEB679BBFu,
0xB85C9551u,
0x39AB3C5Cu,
};
static const char *const OF_COATS_N[] = {
"Coats 000 (13BD3752)",
"Coats 001 (E9F757DF)",
"Coat 001 1",
"Coat 001 10",
"Coat 001 11",
"Coat 001 12",
"Coat 001 13",
"Coat 001 14",
"Coat 001 16",
"Coat 001 17",
"Coat 001 18",
"Coat 001 20",
"Coat 001 3",
"Coat 001 4",
"Coat 001 5",
"Coat 001 6",
"Coat 001 7",
"Coat 001 9",
"Coat 005 12",
"Coat 005 4",
"Coat 009 1",
"Coat 009 2",
"Coat 009 3",
"Coat 009 4",
"Coat 011 1",
"Coat 011 10",
"Coat 011 11",
"Coat 011 2",
"Coat 011 3",
"Coat 011 4",
"Coat 011 5",
"Coat 011 6",
"Coat 011 7",
"Coat 011 8",
"Coat 011 9",
"Coat 012 1",
"Coat 012 10",
"Coat 012 11",
"Coat 012 2",
"Coat 012 3",
"Coat 012 5",
"Coat 012 6",
"Coat 012 7",
"Coat 012 8",
"Coat 012 9",
"Coat 013 1",
"Coat 013 10",
"Coat 013 2",
"Coat 013 3",
"Coat 013 4",
"Coat 013 5",
"Coat 013 6",
"Coat 013 7",
"Coat 013 8",
"Coat 013 9",
"Coat 014 1",
"Coat 014 10",
"Coat 014 11",
"Coat 014 2",
"Coat 014 3",
"Coat 014 4",
"Coat 014 5",
"Coat 014 6",
"Coat 014 7",
"Coat 014 8",
"Coat 014 9",
"Coat 016 1",
"Coat 016 10",
"Coat 016 11",
"Coat 016 2",
"Coat 016 3",
"Coat 016 4",
"Coat 016 5",
"Coat 016 6",
"Coat 016 7",
"Coat 016 8",
"Coat 016 9",
"Coat 017 5",
"Coat 021 2",
"Coat 026 1",
"Coat 029 1",
"Coat 029 2",
"Coat 030 1",
"Coat 031 1",
"Coat 032 1",
"Coat 033 1",
"Coat 034 1",
"Coat 035 1",
"Coat 036 1",
"Coat 037 1",
"Coat Duster01 Variation 01",
"Coat Fancy01 Variation 01",
"Coat Heist01 Variation 01",
"Coat Rancher01 Variation 01",
"Coat Winter01 Variation 01",
};
static const uint32_t OF_SHIRTS_FULL[] = {
0x146F37E2u,
0x3B171A26u,
0x4C31BC5Bu,
0x50D5054Bu,
0x524CEF30u,
0x5536513Bu,
0x6768F5A0u,
0x9CDC866Au,
0x97F60895u,
0xC68365AFu,
0xB444C132u,
0x72DE3E66u,
0x62789D9Bu,
0xCB1F62EFu,
0x961E85C6u,
0x5BE9915Du,
0xCF92F8AEu,
0x777BC881u,
0x6DEDB565u,
0xC2AD4C0Cu,
0xC851C0C7u,
0xB5239A6Bu,
0xD166D2F9u,
0xD457EF61u,
0xC2404B3Eu,
0x67F696ACu,
0x7568318Fu,
0x8B3E5D3Bu,
0x990AF8D4u,
0x1EC90452u,
0x307CA7B9u,
0x56D85F1Cu,
0x259713C7u,
0x36CDB634u,
0xFFE24862u,
0x77B6A0D8u,
0x69750455u,
0xB2791660u,
0x8E1BCDA2u,
0xD6D6DF1Bu,
0xC090B28Fu,
0xE9B484D6u,
0xE5217BB0u,
0xEE995266u,
0x0B8F9A4Au,
0x20244373u,
0x51DB26E0u,
0x00DAF6E9u,
0xD3249B7Du,
0xE341BBB7u,
0x273743A1u,
0x38D5E6DEu,
0x0A938A5Au,
0x1C472DC1u,
0x0F1E930Cu,
0x826C6F53u,
0x7041CAFEu,
0x48FDFC73u,
0x3713589Eu,
0x257A356Cu,
0x13849181u,
0xF0364AE1u,
0xA570B557u,
0xCCA883C6u,
0xDF32E793u,
0x617BB8FDu,
0xE1493896u,
0x36B8E374u,
0x70CA0AB7u,
0xB8247775u,
0xA9C15AAFu,
0x8C9E2069u,
0x37A1F672u,
0x829AAE58u,
0x92454DADu,
0x33FA9119u,
0x47103744u,
0x57DF58E2u,
0x44333196u,
0x7591C78Cu,
0x87AA97FBu,
0x91B2F27Bu,
0x27771AE0u,
};
static const char *const OF_SHIRTS_FULL_N[] = {
"Shirts 000 (146F37E2)",
"Shirts 001 (3B171A26)",
"Shirts 002 (4C31BC5B)",
"Shirts 003 (50D5054B)",
"Shirts 004 (524CEF30)",
"Shirts 005 (5536513B)",
"Shirts 006 (6768F5A0)",
"Shirt 000 1",
"Shirt 000 13",
"Shirt 000 14",
"Shirt 000 15",
"Shirt 000 16",
"Shirt 000 17",
"Shirt 000 2",
"Shirt 000 21",
"Shirt 000 22",
"Shirt 000 23",
"Shirt 000 24",
"Shirt 000 25",
"Shirt 005 1",
"Shirt 005 10",
"Shirt 005 11",
"Shirt 005 14",
"Shirt 005 2",
"Shirt 005 3",
"Shirt 005 4",
"Shirt 005 5",
"Shirt 005 6",
"Shirt 005 7",
"Shirt 005 8",
"Shirt 005 9",
"Shirt 006 1",
"Shirt 006 15",
"Shirt 006 16",
"Shirt 006 17",
"Shirt 006 2",
"Shirt 006 3",
"Shirt 006 4",
"Shirt 006 5",
"Shirt 006 6",
"Shirt 006 7",
"Shirt 006 8",
"Shirt 006 9",
"Shirt 009 1",
"Shirt 009 10",
"Shirt 009 12",
"Shirt 009 13",
"Shirt 009 2",
"Shirt 009 3",
"Shirt 009 4",
"Shirt 009 5",
"Shirt 009 6",
"Shirt 009 7",
"Shirt 009 8",
"Shirt 009 9",
"Shirt 010 1",
"Shirt 010 2",
"Shirt 010 3",
"Shirt 010 4",
"Shirt 010 5",
"Shirt 010 6",
"Shirt 010 7",
"Shirt 010 8",
"Shirt 010 9",
"Ust 000 1",
"Ust 000 17",
"Ust 000 18",
"Ust 000 19",
"Ust 000 2",
"Ust 000 20",
"Ust 000 21",
"Ust 000 22",
"Ust 000 29",
"Ust 000 3",
"Ust 000 4",
"Ust 000 5",
"Ust 000 6",
"Ust 000 7",
"Ust 000 8",
"Coat Police01 Variation 01",
"Shirt Bounty01 Variation 01",
"Shirt Fancy01 Variation 01",
"Shirt Island01 Variation 01",
};
static const uint32_t OF_VESTS[] = {
0x0B161B73u,
0x8E7B25F4u,
0xE38B7A07u,
0xE3F12FF2u,
0xAB9C65F4u,
0xAD09683Au,
0xC473970Eu,
0x395C353Fu,
0xDCF16BF7u,
0x036F1224u,
0xAA95CF24u,
0x1CAC7B98u,
0xC014C1C2u,
0xF5A60D53u,
0x4D229596u,
0x04E8FADBu,
0x64DCF194u,
0xE46B39EDu,
0x1C50DE66u,
0xBA0D6076u,
0x9B6744B9u,
0x030CD547u,
0x116571F8u,
0xCD2FA84Du,
0xC1020FF2u,
0x647056D0u,
0x965DBAAAu,
0x88141E17u,
0x9BC44577u,
0x1BB0C54Eu,
0x4D7628DCu,
0x3D631CA8u,
0x0845977Du,
0xB55A77C9u,
0x94F7AE6Eu,
0x83B3947Cu,
0x4EC52AA0u,
0x21194F45u,
0x6AB8E287u,
0x3C760602u,
0x08299D6Au,
0x09E6A0E4u,
0x273EDB94u,
0x976AD293u,
0x07ADD4CBu,
0xC4282C05u,
0xAE9500DFu,
0xA7C97348u,
0x9A20D7F7u,
0x8E1EBFF3u,
0x773D9231u,
0x3171869Au,
0x5AB1D91Au,
0x5CB81FEBu,
0x8675BB7Eu,
0xA9A401E6u,
0x9B786583u,
0x531554BEu,
0x2D3C090Cu,
0x78931FB9u,
0x60BCF00Du,
0xFA6DA36Cu,
0xEC780781u,
0x1DF16A73u,
0x24B42FE4u,
0xEF288742u,
0xFCEF22CFu,
0x1A675DBFu,
0x2EE54446u,
0x8117E8AAu,
0x13508D1Du,
0x8BAA7DDBu,
0x194C1920u,
0x668AB39Cu,
0x74F2506Bu,
0x89EE6BFAu,
0x427FE04Du,
0x14AD04A8u,
0x9055FBECu,
0x1BAF0F7Du,
0x2C5A30D3u,
0x3EBCD598u,
0x50A2F964u,
0xE56A22F4u,
0xFBA04F60u,
0x0C047028u,
0x9EEA15EDu,
0x9F7E2464u,
0x176EC610u,
};
static const char *const OF_VESTS_N[] = {
"Vests 000 (0B161B73)",
"Vests 001 (8E7B25F4)",
"Vests 002 (E38B7A07)",
"Vests 003 (E3F12FF2)",
"Vests 006 11",
"Vests 012 1",
"Vests 012 2",
"Vests 013 1",
"Vests 014 1",
"Vests 016 1",
"Vests 017 1",
"Vests 018 1",
"Vests 019 1",
"Vests 020 1",
"Vests 021 1",
"Vests 022 1",
"Vests 023 1",
"Vests 025 1",
"Vests 026 1",
"Vests 027 1",
"Vest 000 1",
"Vest 000 10",
"Vest 000 11",
"Vest 000 2",
"Vest 000 3",
"Vest 000 4",
"Vest 000 5",
"Vest 000 6",
"Vest 000 7",
"Vest 000 8",
"Vest 000 9",
"Vest 003 10",
"Vest 003 7",
"Vest 004 1",
"Vest 004 10",
"Vest 004 2",
"Vest 004 3",
"Vest 004 4",
"Vest 004 5",
"Vest 004 6",
"Vest 004 7",
"Vest 004 8",
"Vest 004 9",
"Vest 009 1",
"Vest 009 10",
"Vest 009 2",
"Vest 009 3",
"Vest 009 4",
"Vest 009 5",
"Vest 009 6",
"Vest 009 7",
"Vest 009 8",
"Vest 009 9",
"Vest 010 1",
"Vest 010 10",
"Vest 010 11",
"Vest 010 12",
"Vest 010 13",
"Vest 010 14",
"Vest 010 15",
"Vest 010 16",
"Vest 010 17",
"Vest 010 18",
"Vest 010 19",
"Vest 010 2",
"Vest 010 20",
"Vest 010 21",
"Vest 010 22",
"Vest 010 3",
"Vest 010 4",
"Vest 010 5",
"Vest 010 6",
"Vest 010 7",
"Vest 010 8",
"Vest 010 9",
"Vest 011 1",
"Vest 011 10",
"Vest 011 11",
"Vest 011 12",
"Vest 011 2",
"Vest 011 3",
"Vest 011 4",
"Vest 011 5",
"Vest 011 6",
"Vest 011 7",
"Vest 011 8",
"Vest 011 9",
"Pre Player Vest 005 1",
"Vest Fancy01 Variation 01",
};
static const uint32_t OF_PANTS[] = {
0x0D1129BCu,
0x0E5E7EBCu,
0x193FA872u,
0x2348562Au,
0x2F659E51u,
0xA27AD48Du,
0xA5532C9Fu,
0xB7B4FF01u,
0xD2E52DA6u,
0xF9F8A51Du,
0xD00D4014u,
0x0913F63Du,
0xDAC999A9u,
0xEC983D46u,
0x3E67E0E4u,
0x0F85031Fu,
0x21BEA792u,
0x734C4AB4u,
0x850EEE39u,
0x19689676u,
0x27AB32FBu,
0xE24FE499u,
0xF06143B8u,
0x2C93BC1Cu,
0x5B5B99B3u,
0x888DF417u,
0x76C8508Cu,
0x96818FFEu,
0xC3A76A49u,
0x35778AEFu,
0x10777E8Cu,
0xD9B51108u,
0x150807ADu,
0xFEC8DB2Fu,
0x318D40B7u,
0x4356E44Au,
0x55D20938u,
0x6808ADA5u,
0x5E2419E8u,
0x6FDABD55u,
0x46B12D62u,
0x6390A36Du,
0x36D94A27u,
0x83EFE42Bu,
0x524000CCu,
0xA15D9F06u,
0xAFB13BADu,
0x982D8CD2u,
0xA603287Du,
0xB2D94229u,
0xC281E17Au,
0x1033C060u,
0x43BA672Du,
0x520C03D8u,
0x67232E06u,
0x7561CA83u,
0x857C6AB8u,
0x98B7912Eu,
0xAE58BC70u,
0xBC9B58F5u,
0xF2E9C5B1u,
0xE0A32124u,
0x227A64EDu,
0x54C10822u,
0x7B795592u,
0x8F7F7D9Eu,
0x9D3F191Du,
0xA3FA2693u,
0xB1E2C264u,
0xA5C2AA20u,
0xCC1576C5u,
0xD9531140u,
0x7E4D1C99u,
0x8F8ABF14u,
0x591F523Eu,
0xAA613CE9u,
0xEC8D1636u,
0x981E9864u,
0x06907542u,
0xF556D2CFu,
0x51DB8BDBu,
0xBF96674Fu,
0xAA3E3C9Fu,
0x97F79812u,
0x18D219C5u,
0xA98929E6u,
0x451BD071u,
0x9842F6BEu,
0x25E8920Bu,
0xCEFCE401u,
0xA5381078u,
0xB4EF2FE6u,
0x0545D092u,
0x96D20478u,
0x4178CA0Bu,
0x85FC5311u,
0x245D8FD5u,
0x669B144Fu,
0x74EBB0F0u,
0xBFCFC707u,
0xDA07FB77u,
0x050D60EDu,
0xF4E5C09Eu,
0xF21ABB08u,
0xE0599786u,
0x4D92F203u,
0x3DB55248u,
0x1B7E0DDAu,
0xFE5CC00Eu,
0xA25EDE89u,
0xD878CABCu,
0x354B2DEAu,
0x23088965u,
0x969A7083u,
0x87DCD308u,
0xBE2F3FACu,
0xAB6A9A23u,
0x1FD482F9u,
0x5511ED73u,
0xF161CB0Eu,
0x7EF7B514u,
0x0793F772u,
0x93DD9007u,
0xAAA8BD9Du,
0xB3F6D039u,
0xCA9DFD87u,
0x58649912u,
0x6CEAC21Eu,
0x83CCEFE2u,
0x6ECDBFA1u,
0x09EB6074u,
0xFFF64C8Au,
0x539B73D3u,
0xD387F3AAu,
0xC8C4DE24u,
0xF721BAE1u,
0xDC458529u,
0x7C3C4518u,
0xAA78218Fu,
0xEBF639F8u,
0xF154B6FFu,
0x3F8AD36Au,
0xBA42D68Au,
0x95270C53u,
0x169F8F4Au,
0x2126A458u,
0xF200C60Du,
0x00B36372u,
0x038C1B3Fu,
0xB6215765u,
0x2BF95796u,
0x02DD30BCu,
};
static const char *const OF_PANTS_N[] = {
"Pants 000 (0D1129BC)",
"Pants 001 (0E5E7EBC)",
"Pants 002 (193FA872)",
"Pants 003 (2348562A)",
"Pants 004 (2F659E51)",
"Pants 005 (A27AD48D)",
"Pants 006 (A5532C9F)",
"Pants 007 (B7B4FF01)",
"Pants 008 (D2E52DA6)",
"Pants 009 (F9F8A51D)",
"Pants 000 1",
"Pants 000 10",
"Pants 000 11",
"Pants 000 12",
"Pants 000 13",
"Pants 000 14",
"Pants 000 15",
"Pants 000 16",
"Pants 000 17",
"Pants 000 18",
"Pants 000 19",
"Pants 000 2",
"Pants 000 20",
"Pants 000 21",
"Pants 000 25",
"Pants 000 26",
"Pants 000 27",
"Pants 000 28",
"Pants 000 29",
"Pants 000 3",
"Pants 000 30",
"Pants 000 31",
"Pants 000 32",
"Pants 000 33",
"Pants 000 34",
"Pants 000 35",
"Pants 000 36",
"Pants 000 37",
"Pants 000 38",
"Pants 000 39",
"Pants 000 4",
"Pants 000 40",
"Pants 000 41",
"Pants 000 42",
"Pants 000 43",
"Pants 000 44",
"Pants 000 45",
"Pants 000 46",
"Pants 000 47",
"Pants 000 48",
"Pants 000 49",
"Pants 000 5",
"Pants 000 50",
"Pants 000 51",
"Pants 000 52",
"Pants 000 53",
"Pants 000 54",
"Pants 000 55",
"Pants 000 56",
"Pants 000 57",
"Pants 000 58",
"Pants 000 59",
"Pants 000 6",
"Pants 000 60",
"Pants 000 61",
"Pants 000 62",
"Pants 000 63",
"Pants 000 64",
"Pants 000 65",
"Pants 000 66",
"Pants 000 67",
"Pants 000 68",
"Pants 000 7",
"Pants 000 8",
"Pants 000 9",
"Pants 006 1",
"Pants 006 10",
"Pants 006 2",
"Pants 006 3",
"Pants 006 4",
"Pants 006 5",
"Pants 006 6",
"Pants 006 7",
"Pants 006 8",
"Pants 006 9",
"Pants 007 1",
"Pants 007 10",
"Pants 007 11",
"Pants 007 12",
"Pants 007 16",
"Pants 007 17",
"Pants 007 18",
"Pants 007 19",
"Pants 007 2",
"Pants 007 20",
"Pants 007 21",
"Pants 007 22",
"Pants 007 23",
"Pants 007 24",
"Pants 007 25",
"Pants 007 26",
"Pants 007 3",
"Pants 007 4",
"Pants 007 5",
"Pants 007 6",
"Pants 007 7",
"Pants 007 8",
"Pants 007 9",
"Pants 011 1",
"Pants 011 10",
"Pants 011 11",
"Pants 011 2",
"Pants 011 3",
"Pants 011 4",
"Pants 011 5",
"Pants 011 6",
"Pants 011 7",
"Pants 011 8",
"Pants 011 9",
"Pants 012 1",
"Pants 012 10",
"Pants 012 2",
"Pants 012 3",
"Pants 012 4",
"Pants 012 5",
"Pants 012 6",
"Pants 012 7",
"Pants 012 8",
"Pants 012 9",
"Pants 013 1",
"Pants 013 10",
"Pants 013 11",
"Pants 013 13",
"Pants 013 14",
"Pants 013 15",
"Pants 013 16",
"Pants 013 17",
"Pants 013 18",
"Pants 013 19",
"Pants 013 2",
"Pants 013 20",
"Pants 013 21",
"Pants 013 3",
"Pants 013 5",
"Pants 013 6",
"Pants 013 7",
"Pants 013 8",
"Pants 013 9",
"Pants Fancy01 Variation 01",
"Pants Island01 Variation 01",
"Pants Police01 Variation 01",
"Pants Rancher01 Variation 01",
};
static const uint32_t OF_BOOTS[] = {
0x38B4CA64u,
0xE90F4791u,
0xDF063937u,
0xC9B70445u,
0xE7623F9Bu,
0xF522DB1Cu,
0x996F23BAu,
0xA80EC0F9u,
0xC4E5FAA7u,
0x506791A8u,
0x29289C65u,
0x1A92FF39u,
0x1781880Du,
0xAB122035u,
0x9D5384B8u,
0xB4083225u,
0xA64996A8u,
0xD862FADAu,
0xCAA15F57u,
0x88AA25ABu,
0xB5397EC9u,
0xD67D414Cu,
0x39FD0852u,
0x9F3252BBu,
0x51C337DEu,
0x9BA1CBAEu,
0x3389C841u,
0xEC5B758Du,
0x2242A5B3u,
0x1008013Eu,
0x90688205u,
0x8F237F73u,
0x7DC9DCC0u,
0x6B843835u,
0xC5A4EC7Du,
0xA6623F35u,
0x4C0B0A88u,
0x81C675FEu,
0x15581CBFu,
0xFF86F11Du,
0xA5E419EDu,
0x4CA21D9Au,
0xC10AD03Au,
0xCFC7EDB4u,
0xBE854B2Bu,
0xCB4364A7u,
0xDA200264u,
0x08E15FE6u,
0xE3A56EBCu,
0xD230CBD3u,
0x7F2225B7u,
0x98ED594Du,
0x46C2B4F9u,
0x0629B194u,
0x04D1ED42u,
0xF81C1579u,
0x78971675u,
0x92C04AC7u,
0x44042D50u,
0x2E4201CCu,
0x184A55B9u,
0x29907845u,
0x454BD427u,
0x99D2C74Fu,
0x380AB9ADu,
0x8D5C644Fu,
0x5A8FFEB7u,
0x49C95D2Au,
0x6702979Cu,
0xD527F3D9u,
0x81774C85u,
0x70BCAB10u,
0xCE316CE3u,
0x39B657FDu,
0x13E70C5Fu,
0xD7F88075u,
0x65869B8Fu,
0x77553F2Cu,
0x80E35248u,
0x92DAF637u,
0x30F1B266u,
0x431956B5u,
0x5CAC89E7u,
0x5FE31E18u,
0xCDD9AEE4u,
0x4E607B13u,
0xA14CA0EAu,
0x8599E985u,
0x0AB3F3BFu,
0xED163884u,
0x257D9CE3u,
0x7BC2496Bu,
0x6E03ADEEu,
0x5E570E95u,
0x508DF303u,
0xD4CBFB79u,
0xB6453A65u,
0x84DBD793u,
0x544E7651u,
0x65379827u,
0x0AB16318u,
0x53CE18F9u,
0xA02BE8A3u,
0xCBE5DE6Fu,
0xDA1C7ADCu,
0x6032870Au,
0x5411F92Cu,
0x8DFE747Fu,
0x65C69C99u,
0xE7621FCEu,
0xE9232350u,
0x0CB0EA6Bu,
0xD061F1CEu,
0xF8E22BAFu,
0x0691470Du,
0xDB6DF0C7u,
0xC179B830u,
0xCC129CA9u,
0x24FD7F3Au,
0x93795C24u,
0x2A4B1F4Au,
0x60248AFCu,
0x91AC6E0Bu,
0x0EB13E05u,
0xFC629968u,
0x8F28BEFEu,
0xB3C90836u,
0x501340D4u,
0x07134084u,
0x19C0E5DFu,
0x5F157083u,
0xAFD21BBAu,
0x4CCB2BB7u,
0x6CA642D0u,
0x27AE38FDu,
0xCFD6094Eu,
0xE290AEC3u,
0x08D3182Cu,
0x3E136C5Fu,
0xF74DDED5u,
0x2A92455Du,
0x7C927FA9u,
0x65B151E7u,
0x5766B552u,
0xC2058A92u,
0x3450EF27u,
0x1F99C5B9u,
0x0FDB263Cu,
0x6903D89Cu,
0xFE2DFD30u,
0x061E2F1Du,
0xC5E2D11Eu,
0x92B3B4BCu,
0xA267420Cu,
0xEB4AEB74u,
0x8AF24615u,
0x1A667B0Au,
0x741C2CF4u,
0x38277461u,
0xE953A7C5u,
0xD716034Au,
0x8112D739u,
};
static const char *const OF_BOOTS_N[] = {
"Boots 000 (38B4CA64)",
"Clothing Boots 000 Police",
"Boot 000 10",
"Boot 000 2",
"Boot 000 3",
"Boot 000 4",
"Boot 000 5",
"Boot 000 6",
"Boot 000 7",
"Boot 000 9",
"Boot 002 2",
"Boot 003 1",
"Boot 003 10",
"Boot 003 2",
"Boot 003 3",
"Boot 003 4",
"Boot 003 5",
"Boot 003 6",
"Boot 003 7",
"Boot 004 1",
"Boot 004 2",
"Boot 004 4",
"Boot 004 5",
"Boot 004 7",
"Boot 004 8",
"Boot 004 9",
"Boot 005 1",
"Boot 005 10",
"Boot 005 2",
"Boot 005 3",
"Boot 005 4",
"Boot 005 5",
"Boot 005 6",
"Boot 005 7",
"Boot 005 9",
"Boot 006 1",
"Boot 006 2",
"Boot 006 3",
"Boot 006 7",
"Boot 006 8",
"Boot 007 1",
"Boot 007 10",
"Boot 007 3",
"Boot 007 4",
"Boot 007 5",
"Boot 007 6",
"Boot 007 7",
"Boot 007 8",
"Boot 008 1",
"Boot 008 2",
"Boot 008 3",
"Boot 008 6",
"Boot 008 7",
"Boot 009 1",
"Boot 009 10",
"Boot 009 2",
"Boot 009 3",
"Boot 009 4",
"Boot 009 5",
"Boot 009 6",
"Boot 009 7",
"Boot 009 8",
"Boot 010 1",
"Boot 010 10",
"Boot 010 2",
"Boot 010 3",
"Boot 010 4",
"Boot 010 5",
"Boot 010 6",
"Boot 010 7",
"Boot 010 8",
"Boot 010 9",
"Boot 012 1",
"Boot 012 10",
"Boot 012 11",
"Boot 012 2",
"Boot 012 3",
"Boot 012 4",
"Boot 012 5",
"Boot 012 6",
"Boot 012 7",
"Boot 012 8",
"Boot 012 9",
"Boot 015 1",
"Boot 015 10",
"Boot 015 2",
"Boot 015 4",
"Boot 015 6",
"Boot 015 7",
"Boot 015 9",
"Boot 016 1",
"Boot 016 3",
"Boot 016 4",
"Boot 016 5",
"Boot 016 6",
"Boot 016 7",
"Boot 017 1",
"Boot 017 2",
"Boot 017 4",
"Boot 017 7",
"Boot 017 8",
"Boot 020 1",
"Boot 021 2",
"Boot 022 2",
"Boot 022 3",
"Boot 022 4",
"Boot 025 1",
"Boot 025 10",
"Boot 025 2",
"Boot 025 3",
"Boot 025 4",
"Boot 025 6",
"Boot 025 8",
"Boot 026 1",
"Boot 026 2",
"Boot 026 6",
"Boot 027 1",
"Boot 027 10",
"Boot 027 3",
"Boot 027 9",
"Boot 028 1",
"Boot 028 5",
"Boot 028 6",
"Boot 032 3",
"Boot 032 4",
"Boot 032 6",
"Boot 032 8",
"Boot 032 9",
"Boot 033 1",
"Boot 033 2",
"Boot 033 8",
"Boot 034 1",
"Boot 035 1",
"Boot 036 1",
"Boot 036 3",
"Boot 036 6",
"Boot 036 7",
"Boot 037 1",
"Boot 037 10",
"Boot 037 14",
"Boot 037 15",
"Boot 037 2",
"Boot 037 3",
"Boot 037 4",
"Boot 037 5",
"Boot 037 6",
"Boot 037 7",
"Boot 037 8",
"Boot 037 9",
"Boot 038 1",
"Boot 040 1",
"Boot 042 1",
"Boot 044 1",
"Boot 045 1",
"Boot 046 1",
"Boot 047 1",
"Boot 048 1",
"Boot 050 1",
"Boot 052 1",
"Boots Pzero 000",
"Boots Pzero 001",
"Boots Pzero 002",
};
static const uint32_t OF_GLOVES[] = {
0x5C536CAEu,
0xC581FE0Au,
0xA7F580A8u,
0x28E344D5u,
0x372CE168u,
0x9DB76C2Cu,
0x8BC4C847u,
0x713B9335u,
0x67147EE3u,
0x54E1DA7Eu,
0x3A4DA556u,
0x282000FBu,
0x1DB0EC1Du,
0x71B6D9F2u,
0x6E7153A2u,
0x6048B751u,
0x64963FB1u,
0x4CD4102Du,
0x2FDA563Eu,
0x0AA10BCCu,
0x79476917u,
0x6609429Bu,
0xE4CCC020u,
0xD70F24A5u,
0xA9E11990u,
0x8AD6E14Au,
0xA5BA114Au,
0xB3F72DC4u,
0xC993D8FDu,
0xD8B5F741u,
0x90E0E798u,
0x5E1B020Du,
0x344FAE77u,
0x431BF28Bu,
0x7CDFD715u,
0x4668BD60u,
0x6F463C85u,
0x68B00B9Fu,
0x444F45DDu,
0x110241BAu,
0xC5459A31u,
0x694A52D4u,
0x0DE74ADAu,
0x21A51495u,
0x8BE9DC6Fu,
0x65842E31u,
0xC7A9A76Fu,
0x6AF284B7u,
0x11FF5266u,
0x3254B95Bu,
0xCB7D9189u,
};
static const char *const OF_GLOVES_N[] = {
"Gloves 000 11",
"Gloves 000 7",
"Gloves 001 1",
"Gloves 001 10",
"Gloves 001 11",
"Gloves 001 2",
"Gloves 001 3",
"Gloves 001 4",
"Gloves 001 5",
"Gloves 001 6",
"Gloves 001 7",
"Gloves 001 8",
"Gloves 001 9",
"Gloves 002 1",
"Gloves 002 10",
"Gloves 002 11",
"Gloves 002 2",
"Gloves 002 3",
"Gloves 002 4",
"Gloves 002 5",
"Gloves 002 6",
"Gloves 002 7",
"Gloves 002 8",
"Gloves 002 9",
"Gloves 004 1",
"Gloves 004 10",
"Gloves 004 2",
"Gloves 004 3",
"Gloves 004 4",
"Gloves 004 5",
"Gloves 004 6",
"Gloves 004 7",
"Gloves 004 8",
"Gloves 005 1",
"Gloves 006 2",
"Gloves 009 1",
"Gloves 010 1",
"Gloves 011 1",
"Gloves 012 1",
"Gloves 013 1",
"Gloves 014 1",
"Gloves 015 1",
"Gloves 016 1",
"Gloves 017 1",
"Gloves 018 1",
"Gloves 019 1",
"Gloves 020 1",
"Gloves 022 1",
"Gloves 023 1",
"Gloves Pzero 000",
"Clothing P3 Player Three Ms1 Gloves 000 000",
};
static const uint32_t OF_NECKTIES[] = {
0xDF4A0DD2u,
0xF8716430u,
0x6743BFCBu,
0x52E1DB7Du,
0x87990075u,
0x79B964B6u,
0xC205754Du,
0x9B7D283Du,
0xE070B227u,
0xD0271194u,
0xDB24A78Bu,
0xD4E29B07u,
0x03720302u,
0x02D3B9E8u,
0x309A5D52u,
0x5F053A27u,
0xDA6130E1u,
0xC8300C7Fu,
0xF9ECEFF8u,
0xE7934B45u,
0x837B8313u,
0xB132DE81u,
0x5A6AC812u,
0xC92DA59Au,
0x8DD16589u,
};
static const char *const OF_NECKTIES_N[] = {
"Neckties 000 (DF4A0DD2)",
"Neckties 001 (F8716430)",
"Necktie 002 1",
"Necktie 002 10",
"Necktie 002 2",
"Necktie 002 3",
"Necktie 002 4",
"Necktie 002 5",
"Necktie 002 6",
"Necktie 002 7",
"Necktie 002 8",
"Necktie 002 9",
"Necktie 003 1",
"Necktie 003 10",
"Necktie 003 2",
"Necktie 003 3",
"Necktie 003 4",
"Necktie 003 5",
"Necktie 003 6",
"Necktie 003 7",
"Necktie 003 8",
"Necktie 003 9",
"Necktie 004 3",
"Necktie 004 7",
"Neckties Pzero 001",
};
static const uint32_t OF_NECKWEAR[] = {
0x7C76451Bu,
0xE508E276u,
0x32544B14u,
0x9F37DDC6u,
0xF4FBCF50u,
};
static const char *const OF_NECKWEAR_N[] = {
"Neckwear 000 (7C76451B)",
"Neckwear 001 (E508E276)",
"Pz Neckerchief 001",
"Kit Bandana",
"Provision Talisman Boar Tusk",
};
static const uint32_t OF_SUSPENDERS[] = {
0x6D087754u,
0xA7CDECDEu,
0x7457A184u,
0x46A04266u,
0x673A0749u,
0xD90BEAEBu,
0xBBAAB029u,
0xAD611396u,
0x2077F9C2u,
0x11C75C61u,
0xF5422357u,
0xE79287F8u,
0xFA1FAD0Bu,
0x374F306Du,
0xA5220311u,
0x178467D4u,
0xCFDDD888u,
0xC1283B1Du,
0x6C38913Fu,
0xDDBEF44Au,
0x7700A6CBu,
0x684E8967u,
0x53242C60u,
0x7F9F1718u,
0xEDDA738Du,
0xA32ADE2Fu,
0xA51DD066u,
0x973D34A5u,
0x426F8B0Bu,
0xB4B8EF9Cu,
0x5E124250u,
0x4D5FA0EBu,
0x1A223A71u,
0x09B0998Eu,
0x6D6D5755u,
0xE8D55DEFu,
0x97ABABD1u,
0x49FA106Fu,
0x7BECF454u,
0xA470C55Bu,
0xCE2918CBu,
0x88C30E00u,
0xB2A461C2u,
0xCAD19224u,
0x6B3703ABu,
0xBAF93206u,
};
static const char *const OF_SUSPENDERS_N[] = {
"Suspenders 000 (6D087754)",
"Suspenders 001 (A7CDECDE)",
"Suspenders 000 1",
"Suspenders 000 10",
"Suspenders 000 2",
"Suspenders 000 3",
"Suspenders 000 4",
"Suspenders 000 5",
"Suspenders 000 6",
"Suspenders 000 7",
"Suspenders 000 8",
"Suspenders 000 9",
"Suspenders 005 1",
"Suspenders 005 10",
"Suspenders 005 2",
"Suspenders 005 3",
"Suspenders 005 4",
"Suspenders 005 5",
"Suspenders 005 6",
"Suspenders 005 7",
"Suspenders 005 8",
"Suspenders 005 9",
"Suspenders 006 1",
"Suspenders 006 10",
"Suspenders 006 11",
"Suspenders 006 12",
"Suspenders 006 2",
"Suspenders 006 3",
"Suspenders 006 4",
"Suspenders 006 5",
"Suspenders 006 6",
"Suspenders 006 7",
"Suspenders 006 8",
"Suspenders 006 9",
"Suspenders 007 1",
"Suspenders 007 10",
"Suspenders 007 2",
"Suspenders 007 3",
"Suspenders 007 4",
"Suspenders 007 5",
"Suspenders 007 6",
"Suspenders 007 7",
"Suspenders 007 8",
"Suspenders 007 9",
"Suspenders Hunter01 Variation 01",
"Suspenders Island01 Variation 01",
};
static const uint32_t OF_SPATS[] = {
0x953D528Eu,
0x49A14A8Du,
0xA7D31233u,
0xBE183EBDu,
0x22837C52u,
0xAD4591D4u,
0xF62FA3ABu,
0x07F64738u,
0x664783D9u,
0x77EE2726u,
0xC9D4CAF2u,
0xDBA46E91u,
0x877F9599u,
0xDE086354u,
0x955C3152u,
0x63CCCE34u,
0x078415A4u,
0x409A07CFu,
0x4DF8A28Cu,
0xCD322105u,
0xE3694D73u,
0x38C6782Cu,
0x69995DB3u,
0xBA4EF0B9u,
0xDD60D28Fu,
0x187C9718u,
0x26911A76u,
0x1C5C7CC2u,
0xBDCFAF4Fu,
0x42D097FCu,
};
static const char *const OF_SPATS_N[] = {
"Spats 000 (953D528E)",
"Spats 000 1",
"Spats 000 10",
"Spats 000 11",
"Spats 000 2",
"Spats 000 3",
"Spats 000 4",
"Spats 000 5",
"Spats 000 6",
"Spats 000 7",
"Spats 000 8",
"Spats 000 9",
"Spats 001 1",
"Spats 001 10",
"Spats 001 2",
"Spats 001 3",
"Spats 001 4",
"Spats 001 5",
"Spats 001 6",
"Spats 001 7",
"Spats 001 8",
"Spats 001 9",
"Spats 005 1",
"Spats 006 1",
"Spats 008 1",
"Spats 010 1",
"Spats 011 1",
"Spats 012 1",
"Spats 013 1",
"Spats 014 1",
};
static const uint32_t OF_CHAPS[] = {
0x3B2C8C3Cu,
0x6EE3F3AAu,
0xEE8472E5u,
0xE0DDD798u,
0x844A9E73u,
0x25A5E12Bu,
0x279DD42Eu,
0x4399D496u,
0xFD5E8782u,
0x2F1FEB04u,
0x528F31E6u,
0x5EF70B54u,
0x9148EFF7u,
0xA21C11B1u,
0xD3CEF516u,
0xEE6C2A54u,
0xE0458E07u,
0x0B13E3A3u,
0xF9B040DCu,
0xCA4316DDu,
0x18E48396u,
0x4B13E766u,
0x24B41AA7u,
0x35FDBD3Au,
0x923775A8u,
0x82835B7Fu,
0x5812069Du,
0x710B8C63u,
0xBBA13AFCu,
};
static const char *const OF_CHAPS_N[] = {
"Chaps 000 1",
"Chaps 000 2",
"Chaps 000 3",
"Chaps 000 4",
"Chaps 000 6",
"Chaps 000 7",
"Chaps 001 5",
"Chaps 002 1",
"Chaps 002 10",
"Chaps 002 11",
"Chaps 002 12",
"Chaps 002 2",
"Chaps 002 3",
"Chaps 002 4",
"Chaps 002 5",
"Chaps 002 6",
"Chaps 002 7",
"Chaps 002 8",
"Chaps 002 9",
"Chaps 003 2",
"Chaps 005 1",
"Chaps 006 1",
"Chaps 006 2",
"Chaps 006 3",
"Chaps 006 4",
"Chaps 007 1",
"Chaps 007 2",
"Chaps 008 1",
"Chaps 009 1",
};
static const uint32_t OF_ACCESSORIES[] = {
0x281A5C46u,
0x51FBD089u,
0x7DCD208Fu,
0x1C92E7D8u,
};
static const char *const OF_ACCESSORIES_N[] = {
"Accessories 000 (281A5C46)",
"Accessories 001 (51FBD089)",
"Accessories 002 (7DCD208F)",
"Satchel Pz 000 Money Bag",
};
static const uint32_t OF_BELTS[] = {
0x57CE45CAu,
0x58226307u,
0x6E03DF12u,
};
static const char *const OF_BELTS_N[] = {
"Belts 000 (57CE45CA)",
"Belts 001 (58226307)",
"Belts 002 (6E03DF12)",
};
static const uint32_t OF_GUNBELTS[] = {
0x408C9C8Eu,
0x48FF3E48u,
0xDE42DD9Eu,
0x8675FB36u,
0xE5404163u,
0xE3093CF5u,
0x2E43D36Du,
0xB7BD69B6u,
0x4CDE0BEAu,
0x14ED6C7Eu,
0xC4EA99AAu,
0xE56257BCu,
0x7FEA9DBAu,
0xFB5FF58Fu,
0x13AE3B04u,
0xB7F16340u,
0xFF3B18DDu,
0xE40099F8u,
};
static const char *const OF_GUNBELTS_N[] = {
"Gunbelts 000 (408C9C8E)",
"Gunbelts 001 (48FF3E48)",
"Gunbelts 002 (DE42DD9E)",
"Gunbelt Pzero 000",
"Gunbelt 001",
"Gunbelt 002",
"Gunbelt 005",
"Gunbelt 013",
"Provision Reinforced Gunbelt Bear",
"Provision Reinforced Gunbelt Boar",
"Provision Reinforced Gunbelt Buffalo",
"Provision Reinforced Gunbelt Cougar",
"Provision Reinforced Gunbelt Deer",
"Provision Reinforced Gunbelt Gator",
"Provision Reinforced Gunbelt Panther",
"Provision Reinforced Gunbelt Rabbit",
"Provision Reinforced Gunbelt Snake",
"Upgrade Gun Belt",
};
static const uint32_t OF_BADGES[] = {
0xDB4C451Du,
0x0A8CAFE6u,
};
static const char *const OF_BADGES_N[] = {
"Badges 000 (DB4C451D)",
"Badge Pzero 000",
};
static const uint32_t OF_CLOAKS[] = {
0xFBB3435Eu,
0x41C8FF69u,
};
static const char *const OF_CLOAKS_N[] = {
"Cloak 000 1",
"Cloak 001 1",
};
static const uint32_t OF_SATCHELS[] = {
0x7AF05834u,
0xAB430AE8u,
0xCE847162u,
0x36B2ED97u,
0xA1CA0708u,
0x4E14E705u,
0x5BE33D1Du,
0xDC99106Du,
0xA8D83213u,
0x3EC38679u,
};
static const char *const OF_SATCHELS_N[] = {
"Satchels 000 (7AF05834)",
"Satchel 002 1",
"Satchel 003 1",
"Satchel 004 1",
"Satchel 005 1",
"Satchel 006 1",
"Satchel 007 1",
"Satchel 008 1",
"Satchel 009 1",
"Satchel Pz 000",
};
static const uint32_t OF_BOOT_ACCESSORIES[] = {
0xC589C410u,
0xCE51F28Cu,
0xBB68960Fu,
0xD6B2CCA3u,
0xE8106F5Eu,
0x646AE815u,
0x3E995419u,
0xC17659D1u,
0xAEA13427u,
0x9CF290CAu,
0xFC434F6Eu,
0x7A80CBE7u,
0xCA92B20Du,
0xC71F5C6Cu,
0xBCCF1686u,
0xEF357B52u,
0xE17ADFDDu,
0x01AA203Bu,
0xF7290B39u,
0x265AE99Cu,
0x17BE4C63u,
0xCC5EB555u,
0xAB37A805u,
0x7445D866u,
0xD9C90527u,
0xC81661C2u,
0x8D80EC98u,
0x7CB74B05u,
0xA9C2A517u,
0x980C01AAu,
0x56AB7EEEu,
0x45EDDD73u,
0xAB1DC6D5u,
0x25F04AE8u,
0x088E1024u,
0xA1AE426Au,
0x93F0A6EFu,
0x7370DF5Au,
0x139E7CE0u,
0x06B705E8u,
0x149CA1B3u,
0xAAAA4DCCu,
0xB954EB21u,
0x4F881789u,
0xCEEC9650u,
0xDDC433FFu,
0x258D6A24u,
0x09D2B2AFu,
0xFB7C1602u,
0xE01F5F49u,
0xCEE9BF06u,
0x860DAD4Fu,
0xDE9B6D84u,
0xFE6C1F97u,
0xC8054058u,
0xBA26A49Bu,
0xA7677F19u,
0x91A65397u,
0x6CDB8A02u,
0x7DE02C0Fu,
0xDD516B6Eu,
0xEAF486B4u,
0xFA8725D9u,
0x784CA162u,
0x95FDDCC4u,
0xA3BB783Fu,
0xB36F97ABu,
0x54C5DA59u,
0x64337934u,
0x633B2062u,
0xDABD0B78u,
0x550183EFu,
0xAC74B2D4u,
0x9E371659u,
0xF06D3AF0u,
0xF3C14198u,
0x95F27C1Au,
0xEFD7270Au,
0xA77E1F31u,
0xB9B743A3u,
0xC89BE16Cu,
0xDAF88629u,
0xEC35A8A3u,
0xFE7F4D36u,
0x11E173FAu,
0x2413985Eu,
0xCCD8FE3Fu,
0x13629C06u,
0xDB548518u,
};
static const char *const OF_BOOT_ACCESSORIES_N[] = {
"Spurs 000 (C589C410)",
"Spurs 001 (CE51F28C)",
"Spurs 000 10",
"Spurs 000 11",
"Spurs 000 12",
"Spurs 000 13",
"Spurs 000 3",
"Spurs 000 4",
"Spurs 000 5",
"Spurs 000 6",
"Spurs 000 7",
"Spurs 000 8",
"Spurs 001 1",
"Spurs 001 10",
"Spurs 001 2",
"Spurs 001 3",
"Spurs 001 4",
"Spurs 001 5",
"Spurs 001 6",
"Spurs 001 7",
"Spurs 001 8",
"Spurs 001 9",
"Spurs 002 1",
"Spurs 002 10",
"Spurs 002 2",
"Spurs 002 3",
"Spurs 002 4",
"Spurs 002 5",
"Spurs 002 6",
"Spurs 002 7",
"Spurs 002 8",
"Spurs 002 9",
"Spurs 003 10",
"Spurs 003 2",
"Spurs 003 3",
"Spurs 003 7",
"Spurs 003 8",
"Spurs 004 1",
"Spurs 004 10",
"Spurs 004 2",
"Spurs 004 3",
"Spurs 004 5",
"Spurs 004 6",
"Spurs 004 7",
"Spurs 004 8",
"Spurs 004 9",
"Spurs 005 1",
"Spurs 005 2",
"Spurs 005 3",
"Spurs 005 5",
"Spurs 005 6",
"Spurs 005 9",
"Spurs 006 1",
"Spurs 006 10",
"Spurs 006 2",
"Spurs 006 3",
"Spurs 006 4",
"Spurs 006 5",
"Spurs 006 7",
"Spurs 006 8",
"Spurs 013 1",
"Spurs 013 2",
"Spurs 013 3",
"Spurs 013 4",
"Spurs 013 5",
"Spurs 013 6",
"Spurs 013 7",
"Spurs 013 8",
"Spurs 013 9",
"Spurs 014 1",
"Spurs 014 10",
"Spurs 014 2",
"Spurs 014 5",
"Spurs 014 6",
"Spurs 014 7",
"Spurs 014 9",
"Spurs 022 1",
"Spurs 022 10",
"Spurs 022 2",
"Spurs 022 3",
"Spurs 022 4",
"Spurs 022 5",
"Spurs 022 6",
"Spurs 022 7",
"Spurs 022 8",
"Spurs 022 9",
"Spurs 023 1",
"Spurs 024 1",
"Provision Talisman Eagle Talon",
};
static const uint32_t OF_HOLSTERS_LEFT[] = {
0xA5A5989Au,
0x359EFAD0u,
0xEDFD6B8Eu,
0xDE333016u,
0x2F85F580u,
0x9C7D5A0Fu,
0xC3B3D66Bu,
0x1EC3956Eu,
0x3F8B767Cu,
0xC7F0E174u,
0x79069109u,
0x7C3D43CAu,
0xB95C1E20u,
};
static const char *const OF_HOLSTERS_LEFT_N[] = {
"Holster L 000 (A5A5989A)",
"Offhand 000",
"Offhand 004",
"Provision Reinforced Offhand Bear",
"Provision Reinforced Offhand Boar",
"Provision Reinforced Offhand Buffalo",
"Provision Reinforced Offhand Cougar",
"Provision Reinforced Offhand Deer",
"Provision Reinforced Offhand Gator",
"Provision Reinforced Offhand Panther",
"Provision Reinforced Offhand Rabbit",
"Provision Reinforced Offhand Snake",
"Upgrade Offhand Holster",
};
static const uint32_t OF_HOLSTERS_RIGHT[] = {
0x893C30D0u,
0x9B3E539Bu,
0xA9CBE70Bu,
0xB3911F0Du,
0xDE5D4F11u,
0xE8B0946Du,
0xFFBC3D1Cu,
0x5358D14Au,
0xFDDEB0C0u,
0x26D2671Bu,
0x147DE3DAu,
0x7B8DA3D9u,
0x25376605u,
0x8197ED62u,
0x97BF4614u,
0xDD3438B1u,
0x8A444D5Au,
};
static const char *const OF_HOLSTERS_RIGHT_N[] = {
"Holster R 000 (893C30D0)",
"Holster R 001 (9B3E539B)",
"Holster R 002 (A9CBE70B)",
"Holster R 003 (B3911F0D)",
"Holster R 004 (DE5D4F11)",
"Holster R 005 (E8B0946D)",
"Holster R 006 (FFBC3D1C)",
"Provision Reinforced Holster Bear",
"Provision Reinforced Holster Boar",
"Provision Reinforced Holster Buffalo",
"Provision Reinforced Holster Cougar",
"Provision Reinforced Holster Deer",
"Provision Reinforced Holster Gator",
"Provision Reinforced Holster Panther",
"Provision Reinforced Holster Rabbit",
"Provision Reinforced Holster Snake",
"Upgrade Holster",
};
static const uint32_t OF_MASKS_LARGE[] = {
0xDC928FFCu,
0xE33F3DA1u,
0x3ECF4B14u,
0x1C52051Du,
0xA9257E62u,
0x656A8ED4u,
0x29F2D782u,
0xE563CBF2u,
0x446654CBu,
0xF0AC3045u,
0xC12284ECu,
};
static const char *const OF_MASKS_LARGE_N[] = {
"Masks 000 (DC928FFC)",
"Masks 001 (E33F3DA1)",
"Mask Pig 001",
"Skullmask Mr1 000 1",
"Skullmask Mr1 001 1",
"Skullmask Mr1 002 1",
"Kit Mask Black Hood",
"Kit Mask Brown Sack",
"Kit Mask Grey Cloth",
"Kit Mask Metal",
"Kit Mask Psycho",
};
typedef struct { const char *label; const uint32_t *hash; const char *const
*names; int n; uint32_t category; } OutfitCategory;
static const OutfitCategory OUTFIT_CATS[] = {
{ "Hats", OF_HATS, OF_HATS_N, 334, 0x9925C067 },
{ "Hair", OF_HAIR, OF_HAIR_N, 38, 0x864B03AE },
{ "Coats", OF_COATS, OF_COATS_N, 95, 0xE06D30CE },
{ "Shirts", OF_SHIRTS_FULL, OF_SHIRTS_FULL_N, 83, 0x2026C46D },
{ "Vests", OF_VESTS, OF_VESTS_N, 89, 0x485EE834 },
{ "Pants", OF_PANTS, OF_PANTS_N, 152, 0x1D4C528A },
{ "Boots", OF_BOOTS, OF_BOOTS_N, 162, 0x777EC6EF },
{ "Gloves", OF_GLOVES, OF_GLOVES_N, 51, 0xEABE0032 },
{ "Neckties", OF_NECKTIES, OF_NECKTIES_N, 25, 0x7A96FACA },
{ "Neckwear", OF_NECKWEAR, OF_NECKWEAR_N, 5, 0x5FC29285 },
{ "Suspenders", OF_SUSPENDERS, OF_SUSPENDERS_N, 46, 0x877A2CF7 },
{ "Spats", OF_SPATS, OF_SPATS_N, 30, 0x514ADCEA },
{ "Chaps", OF_CHAPS, OF_CHAPS_N, 29, 0x3107499B },
{ "Accessories", OF_ACCESSORIES, OF_ACCESSORIES_N, 4, 0x79D7DF96 },
{ "Belts", OF_BELTS, OF_BELTS_N, 3, 0xA6D134C6 },
{ "Gunbelts", OF_GUNBELTS, OF_GUNBELTS_N, 18, 0x9B2C8B89 },
{ "Badges", OF_BADGES, OF_BADGES_N, 2, 0x3F7F3587 },
{ "Cloaks", OF_CLOAKS, OF_CLOAKS_N, 2, 0x3C1A74CD },
{ "Satchels", OF_SATCHELS, OF_SATCHELS_N, 10, 0x94504D26 },
{ "Spurs", OF_BOOT_ACCESSORIES, OF_BOOT_ACCESSORIES_N, 89, 0x18729F39 },
{ "Holster L", OF_HOLSTERS_LEFT, OF_HOLSTERS_LEFT_N, 13, 0xB6B6122D },
{ "Holster R", OF_HOLSTERS_RIGHT, OF_HOLSTERS_RIGHT_N, 17, 0xB9E2FA01 },
{ "Masks", OF_MASKS_LARGE, OF_MASKS_LARGE_N, 11, 0x4A73515C },
};
#define NOUTFIT_CATS (sizeof(OUTFIT_CATS) / sizeof(OUTFIT_CATS[0]))
static const uint32_t OF_BEARDS_CHIN[] = { 0x4F585B0Fu, 0x621738F5u,
0x0CA2326Cu, 0x78CDED83u };
static const char *const OF_BEARDS_CHIN_N[] = { "Beard Chin 000 (4F585B0F)",
"Beard Chin 001 (621738F5)", "Beard Forked", "Beard Single" };
static const uint32_t OF_BEARDS_CHOPS[] = { 0x4FB035E3u, 0x9CD93ADAu,
0xBDAC3340u, 0xF5D31879u };
static const char *const OF_BEARDS_CHOPS_N[] = { "Beard Chops 000 (4FB035E3)",
"Beard Chops 001 (9CD93ADA)", "Chops Dunbeary", "Chops Normal" };
static const uint32_t OF_BEARDS_MUSTACHE[] = { 0x0CE2B7AEu, 0xAFA9EC70u,
0xEAD62A92u, 0xA0E6A078u, 0x611B0DCFu, 0x876C5E60u };
static const char *const OF_BEARDS_MUSTACHE_N[] = { "Mustache 000 (0CE2B7AE)",
"Mustache 001 (AFA9EC70)", "Mustache 002 (EAD62A92)", "Stache 002", "Stache Handlebar", "Stache Normal" };
static const OutfitCategory OUTFIT_BEARDS[] = {
{ "Beard Chin", OF_BEARDS_CHIN, OF_BEARDS_CHIN_N, 4, 0x15D3C7F2 },
{ "Beard Chops", OF_BEARDS_CHOPS, OF_BEARDS_CHOPS_N, 4, 0xB6B63737 },
{ "Mustache", OF_BEARDS_MUSTACHE, OF_BEARDS_MUSTACHE_N, 6, 0xECC8B25A },
};
#define NOUTFIT_BEARDS (sizeof(OUTFIT_BEARDS) / sizeof(OUTFIT_BEARDS[0]))
/* ================== [10] RDO ONLINE ================== */
#define RDO_NS 27
#define RDO_PER 17
#define RDO_NS_PER 15
#define RDO_ARGS 16
typedef struct { uint64_t h; const char *name; uint16_t sig; } RdoNat;
static const char *const RDO_TYPE[] = {
"Any","int","float","BOOL","Entity","Player","Ped","Hash","char*","const char*",
"Any*","int*","BOOL*","Hash*","float*","Vector3*","Vehicle","Object","Pickup",
"ScrHandle","Volume","AnimScene","ItemSet","PropSet","Entity*"
};
static const char *const RDO_SIG[] = {
"", "b", "f", "a", "h", "aa", "d", "k", "fc", "hh", "fd", "hb", "aaa", "hk",
"j", "aaaa", "fb", "gb", "bb", "g", "ab", "e", "kkd", "kk", "aj", "kb", "bk",
"aaaaa", "ed", "fg", "fj", "bh", "hbk", "ah", "bd", "fbd", "aaaaaaa", "hhk",
"aja", "bkd", "aaaaaa", "c", "l", "bbk", "hhb", "jj", "hhbk", "bhd", "hd",
"gbb", "abb", "ff", "fy", "fe", "aaaaaaaa", "hbn", "aha", "kkdd", "bbbk",
"jbb", "v", "fa", "bbbb", "hc", "ak", "fq", "fcc", "fhc", "gd", "hg", "ha",
"hhh", "ajh", "bhh", "kd", "db", "kl", "lll", "bdb", "q", "fk", "ka", "kj",
"ad", "u", "dd", "hhc", "hhd", "ba", "abk", "fhd", "fbb", "fed", "fgb",
"aaaaaaaaaaa", "fcbbb", "fcb", "fh", "fea", "fhb", "hdd", "fbh", "kc", "gh",
"ahh", "hklb", "hj", "jjd", "ajd", "ahb", "ajc", "ahj", "ajj", "abha", "ajb",
"bkhk", "bkh", "aaaaaaaaaa", "hccc", "bjl", "bji", "jl", "hbb", "bhhh", "bhj",
"gbcd", "kkddd", "kkbb", "hbbab", "bbbbk", "bbkbk", "bbbbd", "bbbbdd",
"kjkbbb", "bab", "jbdb", "hbdb", "jbh", "fka", "bn", "gk", "fgk", "fel", "fn",
"ccccbdad", "s", "t", "r", "x", "ki", "bkbb", "kkcccca", "bfd", "ddb", "eddb",
"bllllll", "cccdllll", "efk", "dg", "dccc", "ddbd", "ebd", "cccc", "bdc",
"udaa", "udcaa", "ccc", "hhl", "bbjbbb", "bbbjbd", "jdj", "aba", "jjbbb",
"jbbb", "kjjd", "kbjd", "kaaakd", "dkb", "bbc", "kbbbbbbbbbbbbbb", "hhbb",
"hbdd", "bbkb", "fbjj", "fdbd", "fbbd", "fgbbd", "fgbb", "fydd", "fp",
"fgccbbd", "fgd", "fga", "fgbd", "jb", "fcccjcccej", "fgjcccej", "fbk",
"fdgbd", "fca", "cccbbb", "fccccdddd", "fbc", "fcbcdd", "fccccb", "ejaa",
"eebc", "eeb", "fdk", "ebbb", "ec", "en", "kbd", "kcd", "kdd", "kjd", "ko",
"km", "ek", "gchh", "bbaa", "addd", "ag", "w", "hgh", "hgg", "khl", "bhbk",
"ahccc", "hhf", "hbbnl", "hl", "klb", "bbn", "bkbn", "aaba", "hhbbk", "hhbn",
"hhbnln", "jh", "ahd", "jjj", "abja", "aaja", "abh", "ac", "bhllllll", "bkhhk",
"bkkd", "bkkbb", "bkak", "bkkhhbh", "bkkb", "bkbh", "bhbh", "bkkhbk", "bkk",
"bjhl", "bkl", "bkll", "dbk", "bkb", "bkhbk", "hkb", "hlb", "bjdd", "bjbb",
"hdg", "ajkg", "akg", "dddddd", "bbka", "bbl", "aaaab", "aaaaahhad", "aacccb",
"aah", "aagaaaa", "aaaad", "aaaaaaaaa", "bbj", "jbd", "jcd", "jo", "ji", "i",
"jlj", "joj", "jij", "ij", "bjo", "bi", "bbccchha", "bhbj", "bj", "bhhjddd",
"hhjjh", "kkddh", "bdd", "bbd", "ll", "hlkb", "lhh", "bhkbkb", "bhkk", "bl",
"kbk", "jjjb"
};
static const char *const RDO_NSNAME[RDO_NS] =
{ "NETWORK","PLAYER","STATS","ITEMDATABASE","DATABINDING","INVENTORY","TELEMETRY","MINIGAME","COMPENDIUM","SOCIALCLUB","COLLECTABLE","POSSE","UILOG","ATTRIBUTE","UIFEED","NETSHOPPING","VOICE","UIAPPS","CREW","UISTATEMACHINE","UNLOCK","MONEY","UISTICKYFEED","COMPAPP","GOOGLE_ANALYTICS","UIEVENTS","SOCIALCLUBFEED" };
static const uint16_t RDO_NSFIRST[RDO_NS] =
{ 0,566,961,1049,1133,1216,1299,1377,1425,1459,1492,1523,1554,1584,1611,1638,1662,1686,1705,1723,1735,1744,1752,1760,1765,1769,1773 };
static const uint16_t RDO_NSCOUNT[RDO_NS] =
{ 566,395,88,84,83,83,78,48,34,33,31,31,30,27,27,24,24,19,18,12,9,8,8,5,4,4,2 }
;
static const RdoNat RDO[] = {
/*NETWORK*/
{0x02B3CDD652B3CDD6ULL,0,0},
{0x02C4C6C2900D84DFULL,0,61},
{0x039AD6B57D5179FFULL,0,0},
{0x039B692B3318FAB6ULL,0,6},
{0x062842D61D0D53FDULL,0,0},
{0x0B6B4507AC5EA8B8ULL,0,0},
{0x0BF90CBB6B72977BULL,0,0},
{0x0CC28C08613BA9E5ULL,0,1},
{0x0D183D8490EE4366ULL,0,18},
{0x0E54D4DA6018FF8EULL,0,0},
{0x106CBDD5077DEDE1ULL,0,6},
{0x13F592FC3BF0EA84ULL,0,165},
{0x1413B6BF27AB7A95ULL,0,0},
{0x160F0CE6D76A39C9ULL,0,0},
{0x16EFB123C4451032ULL,0,26},
{0x18B94666CF610AEBULL,0,0},
{0x19447FCAE97704DCULL,0,181},
{0x19B52C20B5C4757CULL,0,0},
{0x1E4E097D71D449FBULL,0,6},
{0x232E1EB23CDB313CULL,0,0},
{0x236321F1178A5446ULL,0,141},
{0x2686BD9566B65EDAULL,0,166},
{0x26A867C0B7A456D1ULL,0,21},
{0x271F95E55C663B8BULL,0,5},
{0x273E04A3A7AD1F2DULL,0,0},
{0x27B1AE4D8C652F08ULL,0,1},
{0x2C4E98DDA475364FULL,0,14},
{0x2CD41AC000E6F611ULL,0,0},
{0x3034C77C79A58880ULL,0,6},
{0x316FD416C432C761ULL,0,0},
{0x335AF56613CA0F49ULL,0,1},
{0x34BC1E79546BA543ULL,0,6},
{0x3AA0CDC63696166DULL,0,1},
{0x3CBD6565D9C3B133ULL,0,178},
{0x3E4A16BC669E71B3ULL,0,0},
{0x3E74A687A73979C6ULL,0,6},
{0x3E8CCE6769DB5F34ULL,0,1},
{0x3F0ABAE38A0515ADULL,0,18},
{0x3F2EE18A3E294801ULL,0,1},
{0x405DDEFB1F531B18ULL,0,164},
{0x40FEDB13870042F1ULL,0,0},
{0x41452E8A3B9C0C4BULL,0,0},
{0x422F9D6D6C7BC290ULL,0,1},
{0x43CF999205084B4BULL,0,0},
{0x4538EE7C321590BCULL,0,1},
{0x455156F47DC6B78CULL,0,6},
{0x4835413EA6F9C9CDULL,0,6},
{0x49CF17A564918E8DULL,0,0},
{0x5133CF81924F1129ULL,0,0},
{0x51951DE06C0D1C40ULL,0,16},
{0x564552C6AF1EEAB1ULL,0,0},
{0x5759160AC17C13CEULL,0,82},
{0x5A91BCEF74944E93ULL,0,8},
{0x5B9C6AC118FD4774ULL,0,0},
{0x5CB8B0C846D0F30BULL,0,3},
{0x5CD3AAD8FF9ED121ULL,0,3},
{0x5D3C528B7A7DF836ULL,0,4},
{0x5ED39DA62BEB1330ULL,0,1},
{0x5F0E99071582DECAULL,0,50},
{0x5F328FC909F0E0FFULL,0,62},
{0x603469298A4308AFULL,0,6},
{0x61BFBAA795E712ADULL,0,0},
{0x64A36BA85CE01A81ULL,0,15},
{0x67CCDF74C4DF7169ULL,0,0},
{0x691E4DE5309EAEFCULL,0,64},
{0x6C27442A225A241AULL,0,1},
{0x6C7E04E9DE451789ULL,0,0},
{0x6CEE2E30021DAEC6ULL,0,0},
{0x6CF82A7F65A5AD5FULL,0,140},
{0x704F92B3AF20D857ULL,0,6},
{0x71FA2D1880C48032ULL,0,6},
{0x744BFBB0CA908161ULL,0,6},
{0x75FC34A2BA345BD1ULL,0,157},
{0x7673C0D2C5CDAC55ULL,0,0},
{0x77B299E8799B1332ULL,0,12},
{0x780A13F780A13F1BULL,0,6},
{0x78271BC02AE9AF83ULL,0,1},
{0x7A8E8DF782B47EB0ULL,0,12},
{0x7B3FF2D193628126ULL,0,2},
{0x7BCA0A3972708436ULL,0,25},
{0x7E300B5B86AB1D1AULL,0,179},
{0x814729078AED6D30ULL,0,0},
{0x862C5040F4888741ULL,0,51},
{0x880A7202301E282BULL,0,151},
{0x894B5ECAB45D2342ULL,0,88},
{0x917AD74BDCF8B6E9ULL,0,6},
{0x923346025512DFB7ULL,0,3},
{0x950ACD8F05B7B9DFULL,0,21},
{0x979765465A6F25FCULL,0,28},
{0x97BCE4C4B3191228ULL,0,0},
{0x981146E5C9CE9250ULL,0,1},
{0x982D7AD755B8F62CULL,0,6},
{0x9B39B0555CC692B5ULL,0,0},
{0x9E5A47744C0F0376ULL,0,1},
{0xA2837A5E21FB5A58ULL,0,3},
{0xA47D48D06AA5A188ULL,0,0},
{0xA63E4F050F20021FULL,0,0},
{0xA6F1BAABFF6AD7B9ULL,0,7},
{0xA7670F7991099680ULL,0,1},
{0xA94ECE191D90637AULL,0,0},
{0xA95470DA137587F5ULL,0,6},
{0xACC44768AF229042ULL,0,0},
{0xAFA14F98327791CEULL,0,7},
{0xB131E686BD97B3F8ULL,0,0},
{0xB389289F031F059AULL,0,0},
{0xBAF7E2979442B29FULL,0,6},
{0xBB1EC8C2EEF33BAAULL,0,21},
{0xBB697756309D77EEULL,0,6},
{0xBC7D36946D19E60EULL,0,6},
{0xBF8276E51761F9DAULL,0,0},
{0xC028B3F52C707C49ULL,0,3},
{0xC0CFFDA87C2C163DULL,0,134},
{0xC1968045EEB563B7ULL,0,1},
{0xC8B6D18E22484643ULL,0,0},
{0xC964FCD3D1720697ULL,0,0},
{0xCA58D4FD20D70F24ULL,0,3},
{0xCC4E72C339461ED1ULL,0,0},
{0xCD53E6CBF609C012ULL,0,1},
{0xCF23AB5BD47B384DULL,0,3},
{0xD1FFB246F4E088ACULL,0,1},
{0xD39A72AE5EBD57E5ULL,0,0},
{0xD3A3C8B9F3BDEF81ULL,0,0},
{0xD3B6EBC6C3D77D44ULL,0,1},
{0xD4022C7286B0DFA2ULL,0,59},
{0xD42C543F73233041ULL,0,6},
{0xD637D327080CD86EULL,0,1},
{0xD78A26024BB13E08ULL,0,2},
{0xD7BAD4062074B9C1ULL,0,3},
{0xD7D0DF27CB1765B5ULL,0,1},
{0xDA1BFED8582F61F0ULL,0,0},
{0xDBDF80673BBA3D65ULL,0,1},
{0xDC6AD5C046F33AB4ULL,0,85},
{0xDCA4A74135E1DEA5ULL,0,3},
{0xE10F2D7715ABABECULL,0,3},
{0xE31A04513237DC89ULL,0,21},
{0xE39600E50D608693ULL,0,5},
{0xE3AB5EEFCB6671A2ULL,0,1},
{0xE5634491A58C2703ULL,0,41},
{0xE59F4924BD3A718DULL,0,1},
{0xE5FF65CFF5160752ULL,0,0},
{0xE79BA3BC265895DAULL,0,1},
{0xE8E633215471BB5DULL,0,3},
{0xEC089F84A9C16C62ULL,0,0},
{0xF23A6D6C11D8EC15ULL,0,7},
{0xF260AF6F43953316ULL,0,146},
{0xF302AB9D978352EEULL,0,21},
{0xF342F6BD0A8287D5ULL,0,3},
{0xF8DC69DC1AD19072ULL,0,6},
{0xFB3205788F8AFA3FULL,0,0},
{0xFC6FCF4C03F1BBF6ULL,0,0},
{0xFD8112109A96877CULL,0,0},
{0xFE53B1F8D43F19BFULL,0,51},
{0xFF36F36B07E69059ULL,0,3},
{0xD45B1FFCCD52FF19ULL,"ACTIVATE_DAMAGE_TRACKER_ON_NETWORK_ID",34},
{0x69778E7564BADE6DULL,"CAN_REGISTER_MISSION_ENTITIES",62},
{0x800DD4721A8B008BULL,"CAN_REGISTER_MISSION_OBJECTS",1},
{0xBCBF4FEF9FA5D781ULL,"CAN_REGISTER_MISSION_PEDS",1},
{0xF0460C7BF80011EAULL,"CAN_REGISTER_MISSION_PICKUPS",1},
{0x7277F1F2E085EE74ULL,"CAN_REGISTER_MISSION_VEHICLES",1},
{0x966DD84FB6A46017ULL,"CLEAR_SERVICE_EVENT_ARGUMENTS",0},
{0x3A3D5568AF297CD5ULL,"CLOUD_DID_REQUEST_SUCCEED",1},
{0x4C61B39930D045DAULL,"CLOUD_HAS_REQUEST_COMPLETED",1},
{0xAC97AF97FA68E5D5ULL,"CONVERT_POSIX_TIME",26},
{0x9A73240B49945C76ULL,"GET_CLOUD_TIME_AS_INT",0},
{0x65E65CA6A0FE59D4ULL,"GET_LAUNCH_PARAM_VALUE",14},
{0xC7BE335216B5EC7CULL,"GET_MAX_NUM_NETWORK_OBJECTS",0},
{0x0C1F7D49C39D2289ULL,"GET_MAX_NUM_NETWORK_PEDS",0},
{0xA72835064DD63E4CULL,"GET_MAX_NUM_NETWORK_PICKUPS",0},
{0x0AFCE529F69B21FFULL,"GET_MAX_NUM_NETWORK_VEHICLES",0},
{0x7A5487FE9FAA6B48ULL,"GET_NETWORK_TIME",0},
{0x89023FBBF9200E9FULL,"GET_NETWORK_TIME_ACCURATE",0},
{0x12B6281B6C6706C0ULL,"GET_NUM_CREATED_MISSION_OBJECTS",6},
{0xCB215C4B56A7FAE7ULL,"GET_NUM_CREATED_MISSION_PEDS",6},
{0x0CD9AB83489430EAULL,"GET_NUM_CREATED_MISSION_VEHICLES",6},
{0xAA81B5F10BC43AC2ULL,"GET_NUM_RESERVED_MISSION_OBJECTS",6},
{0x1F13D5AE5CB17E17ULL,"GET_NUM_RESERVED_MISSION_PEDS",6},
{0xCF3A965906452031ULL,"GET_NUM_RESERVED_MISSION_VEHICLES",6},
{0x5E71E72A94985214ULL,"GET_RESERVED_MISSION_ENTITIES_IN_AREA",156},
{0x8BD6C6DEA20E82C6ULL,"GET_STATUS_OF_TEXTURE_DOWNLOAD",1},
{0xA2C6FC031D46FFF0ULL,"GET_TIME_DIFFERENCE",18},
{0x017008CCDAD48503ULL,"GET_TIME_OFFSET",18},
{0x07F723401B9D921CULL,"GET_UNIQUE_INT_FOR_PLAYER",2},
{0x46718ACEEDEAFC84ULL,"HAS_NETWORK_TIME_STARTED",0},
{0x6E192E33AD436366ULL,"IS_DAMAGE_TRACKER_ACTIVE_ON_NETWORK_ID",1},
{0x21D04D7BC538C146ULL,"IS_ENTITY_A_GHOST",21},
{0xA1607996431332DFULL,"IS_NETWORK_ID_OWNED_BY_PARTICIPANT",1},
{0x8FE9EB11EC9CC23AULL,"IS_OBJECT_REASSIGNMENT_IN_PROGRESS",0},
{0xD82CF8E64C8729D8ULL,"IS_SPHERE_VISIBLE_TO_ANOTHER_MACHINE",27},
{0xDC3A310219E5DA62ULL,"IS_SPHERE_VISIBLE_TO_PLAYER",40},
{0xCB2CF5148012C8D0ULL,"IS_TIME_LESS_THAN",18},
{0xDE350F8651E4346CULL,"IS_TIME_MORE_THAN",18},
{0xE1BC73D6815BA361ULL,"KEEP_NETWORK_ID_IN_FAST_INSTANCE",78},
{0xB2CEA5105AAC8DDEULL,"NETWORK_ACCEPT_RS_INVITE",1},
{0xAA6A47A573ABB75AULL,"NETWORK_ACCESS_TUNABLE_BOOL",9},
{0x8BE1146DFD5D4468ULL,"NETWORK_ACCESS_TUNABLE_INT",167},
{0x3B82ACC3F4B6240CULL,"NETWORK_ACTION_PLATFORM_INVITE",0},
{0x3FE141FDB990E3D1ULL,"NETWORK_ACTIVITY_RESET_TO_IDLE",0},
{0x9ADAC065D9F6706FULL,"NETWORK_ACTIVITY_SET_CURRENT",1},
{0x8E02D73914064223ULL,"NETWORK_ADD_FRIEND",82},
{0x4B05B97BA46F419DULL,"NETWORK_ALLOW_ALL_ENTITY_FADING_FOR_INSTANCES",6},
{0xF3354D6CA46F419DULL,"NETWORK_ALLOW_ENTITY_FADING_FOR_INSTANCES",28},
{0x267C78C60E806B9AULL,"NETWORK_ALLOW_REMOTE_ATTACHMENT_MODIFICATION",28},
{0x57DBA049E110F217ULL,"NETWORK_ARE_HANDLES_THE_SAME",23},
{0x9DE986FC9A87C474ULL,"NETWORK_ARE_PLAYERS_IN_SAME_TUTORIAL_SESSION",16},
{0xE404BFF0ABA23CDCULL,"NETWORK_AUTO_SESSION_CAN_SPLIT_SESSION",42},
{0xBB51299166B844F3ULL,"NETWORK_AUTO_SESSION_FINISH_INSTANCE",0},
{0xAADED99A6B268A27ULL,"NETWORK_AUTO_SESSION_IS_ALLOWED_TO_MERGE",0},
{0x0E2C3AEE6CE603B7ULL,"NETWORK_AUTO_SESSION_IS_OBJECT_CREATION_PAUSED",0},
{0xC223D299C670413DULL,"NETWORK_AUTO_SESSION_SPLIT_SESSION",62},
{0xFBE782B3165AC8ECULL,"NETWORK_AWARD_HAS_REACHED_MAXCLAIM",3},
{0xAF50DA1A3F8B1BA4ULL,"NETWORK_CAN_ACCESS_MULTIPLAYER",42},
{0x1AF5E28E64A76A9FULL,"NETWORK_CAN_REFRESH_FRIEND_PAGE",0},
{0x4EEBC3694E49C572ULL,"NETWORK_CAN_SESSION_END",0},
{0x246545C37C27A717ULL,"NETWORK_CAN_VIEW_GAMER_USER_CONTENT",7},
{0x2A8112A974DE1EF6ULL,"NETWORK_CHECK_ACCESS_AND_ALERT_IF_FAIL",0},
{0x83F28CE49FBBFFBAULL,"NETWORK_CHECK_COMMUNICATION_PRIVILEGES",1},
{0x595F028698072DD9ULL,"NETWORK_CHECK_USER_CONTENT_PRIVILEGES",1},
{0xD972DF67326F966EULL,"NETWORK_CLEAR_CLOCK_TIME_OVERRIDE",0},
{0x6D14CCEE1B40381AULL,"NETWORK_CLEAR_FOUND_GAMERS",0},
{0x86E0660E4F5C956DULL,"NETWORK_CLEAR_GET_GAMER_STATUS",0},
{0xA4484173759749B1ULL,"NETWORK_CLEAR_PLATFORM_INVITE",0},
{0xBBDF066252829606ULL,"NETWORK_CONCEAL_PLAYER",10},
{0xF9B83B77929D8863ULL,"NETWORK_DID_FIND_GAMERS_SUCCEED",0},
{0x5AE17C6B0134B7F1ULL,"NETWORK_DID_GET_GAMER_STATUS_SUCCEED",0},
{0xC505036A35AFD01BULL,"NETWORK_DISABLE_LEAVE_REMOTE_PED_BEHIND",6},
{0x407091CF6037118EULL,"NETWORK_DISABLE_PROXIMITY_MIGRATION",1},
{0x236905C700FDB54DULL,"NETWORK_DISABLE_REALTIME_MULTIPLAYER",0},
{0xD66C9E72B3CC4982ULL,"NETWORK_DISPLAYNAMES_FROM_HANDLES_START",81},
{0x38CE16C96BD11344ULL,"NETWORK_DOES_NETWORK_ID_EXIST",1},
{0x85E5F8B9B898B20AULL,"NETWORK_DOES_TUNABLE_EXIST",9},
{0xAEDF1BC1C133D6E3ULL,"NETWORK_DUMP_NET_IF_CONFIG",0},
{0xD0AFAFF5A51D72F7ULL,"NETWORK_END_TUTORIAL_SESSION",0},
{0x4CACA84440FA26F6ULL,"NETWORK_GET_ASSISTED_DAMAGE_OF_ENTITY",142},
{0xD414BE129BB81B32ULL,"NETWORK_GET_AVERAGE_LATENCY",2},
{0x350C23949E43686CULL,"NETWORK_GET_AVERAGE_PACKET_LOSS",2},
{0x0E3A041ED6AC2B45ULL,"NETWORK_GET_AVERAGE_PING",2},
{0x7A1ADEEF01740A24ULL,"NETWORK_GET_DESTROYER_OF_NETWORK_ID",139},
{0x58CC181719256197ULL,"NETWORK_GET_DISPLAYNAMES_FROM_HANDLES",12},
{0xCE4E5D9B0A4FF560ULL,"NETWORK_GET_ENTITY_FROM_NETWORK_ID",1},
{0xC7827959479DCC78ULL,"NETWORK_GET_ENTITY_IS_NETWORKED",21},
{0x42B2DAA6B596F5F8ULL,"NETWORK_GET_ENTITY_KILLER_OF_PLAYER",143},
{0x426141162EBE5CDBULL,"NETWORK_GET_GAMERTAG_FROM_HANDLE",7},
{0x225640E09EFFDC3FULL,"NETWORK_GET_GAME_MODE",0},
{0x11A7ADCD629E170FULL,"NETWORK_GET_GLOBAL_CLOCK",77},
{0x6D03BFBD643B2A02ULL,"NETWORK_GET_GLOBAL_MULTIPLAYER_CLOCK",77},
{0x52C1EADAF7B10302ULL,"NETWORK_GET_HIGHEST_RELIABLE_RESEND_COUNT",2},
{0x1D6A14F1F9A736FCULL,"NETWORK_GET_HOST_OF_SCRIPT",59},
{0xC7B4D79B01FA7A5CULL,"NETWORK_GET_HOST_OF_THIS_SCRIPT",0},
{0xB4A25351D79B444CULL,"NETWORK_GET_HOST_OF_THREAD",1},
{0x638A3A81733086DBULL,"NETWORK_GET_INSTANCE_ID_OF_THIS_SCRIPT",0},
{0xE86051786B66CD8EULL,"NETWORK_GET_LOCAL_HANDLE",7},
{0xA6C90FBC38E395EEULL,"NETWORK_GET_MAX_NUM_PARTICIPANTS",0},
{0xA11700682F3AD45CULL,"NETWORK_GET_NETWORK_ID_FROM_ENTITY",21},
{0x42871327315EDAE8ULL,"NETWORK_GET_NETWORK_ID_FROM_ROPE_ID",1},
{0x6FD992C4A1C1B986ULL,"NETWORK_GET_NET_STATISTICS_INFO",0},
{0x74FB3E29E6D10FA9ULL,"NETWORK_GET_NP_UNAVAILABLE_REASON",0},
{0xA4A79DD2D9600654ULL,"NETWORK_GET_NUM_CONNECTED_PLAYERS",0},
{0x18D0456E86604654ULL,"NETWORK_GET_NUM_PARTICIPANTS",0},
{0x3658E8CD94FC121AULL,"NETWORK_GET_NUM_SCRIPT_PARTICIPANTS",137},
{0xFF8FCF9FFC458A1CULL,"NETWORK_GET_NUM_UNACKED_RELIABLES",2},
{0x1B84DF6AF2A46938ULL,"NETWORK_GET_PARTICIPANT_INDEX",1},
{0xCE5F689CF5A0A49DULL,"NETWORK_GET_PLAYER_FROM_GAMER_HANDLE",7},
{0x24FB80D107371267ULL,"NETWORK_GET_PLAYER_INDEX",2},
{0x6C0E2E0125610278ULL,"NETWORK_GET_PLAYER_INDEX_FROM_PED",19},
{0x2FB53C631A49BE92ULL,"NETWORK_GET_PROMOTION_DLG_SEEN_COUNT",0},
{0xE30CF56F1EFA5F43ULL,"NETWORK_GET_RANDOM_INT_RANGED",18},
{0xFEFCC345CE357453ULL,"NETWORK_GET_RECENT_GAMER_NAMES",182},
{0xEB1A4DD8352EC828ULL,"NETWORK_GET_ROPE_ID_FROM_NETWORK_ID",1},
{0x57D158647A6BFABFULL,"NETWORK_GET_SCRIPT_STATUS",0},
{0x2910669969E9535EULL,"NETWORK_GET_THIS_SCRIPT_IS_NETWORK_SCRIPT",0},
{0x5ED0356A0CE3A34FULL,"NETWORK_GET_TIMEOUT_TIME",0},
{0xDB7ABDD203FA3704ULL,"NETWORK_GET_TOTAL_NUM_FRIENDS",0},
{0xCF61D4B4702EE9EBULL,"NETWORK_GET_TOTAL_NUM_PLAYERS",0},
{0x10BD227A753B0D84ULL,"NETWORK_GET_TUNABLE_CLOUD_CRC",0},
{0x3765C3A3E8192E10ULL,"NETWORK_GET_UNRELIABLE_RESEND_COUNT",2},
{0xD45CB817D7E177D2ULL,"NETWORK_HANDLE_FROM_FRIEND",26},
{0x388EB2B86C73B6B3ULL,"NETWORK_HANDLE_FROM_PLAYER",80},
{0xBC1D768F2F5D6C05ULL,"NETWORK_HASH_FROM_PLAYER_HANDLE",2},
{0x01BF60A500E28887ULL,"NETWORK_HAS_CONTROL_OF_ENTITY",21},
{0x4D36070FE0215186ULL,"NETWORK_HAS_CONTROL_OF_NETWORK_ID",1},
{0x5BC9495F0B3B6FA6ULL,"NETWORK_HAS_CONTROL_OF_PICKUP",145},
{0x51EABCF2786515ABULL,"NETWORK_HAS_CONTROL_OF_PICKUP_PLACEMENT",3},
{0xB07D3185E11657A5ULL,"NETWORK_HAS_ENTITY_BEEN_REGISTERED_WITH_THIS_THREAD",21
},
{0xD0498AD30E16B6BDULL,"NETWORK_HAS_PENDING_INVITE_FAILURE",0},
{0x5D10B3795F3FC886ULL,"NETWORK_HAS_RECEIVED_HOST_BROADCAST_DATA",0},
{0xA699957E60D80214ULL,"NETWORK_HAS_ROS_PRIVILEGE",1},
{0x67A5589628E0CFF6ULL,"NETWORK_HAS_SOCIAL_CLUB_ACCOUNT",0},
{0x85443FF4C328F53BULL,"NETWORK_HAS_VALID_ROS_CREDENTIALS",0},
{0x25CB5A9F37BFD063ULL,"NETWORK_HAVE_ONLINE_PRIVILEGES",0},
{0x8020A73847E0CA7DULL,"NETWORK_HAVE_ROS_BANNED_PRIV",0},
{0x8E7CE19219669AEBULL,"NETWORK_IS_AIM_CAM_ACTIVE",2},
{0xD7C95D322FF57522ULL,"NETWORK_IS_CLOCK_TIME_OVERRIDDEN",0},
{0x9A4CF4F48AD77302ULL,"NETWORK_IS_CLOUD_AVAILABLE",0},
{0x16D3D49902F697BBULL,"NETWORK_IS_CONNECTED_VIA_RELAY",2},
{0x78A9535AF83715C6ULL,"NETWORK_IS_CUSTOM_UPSELL_ENABLED",0},
{0x9C725D149622BFDEULL,"NETWORK_IS_FEATURE_SUPPORTED",1},
{0xDDDF64C91BFCF0AAULL,"NETWORK_IS_FINDING_GAMERS",0},
{0x1A24A179F9B31654ULL,"NETWORK_IS_FRIEND",7},
{0x0F10B05DDF8D16E9ULL,"NETWORK_IS_GAMER_IN_MY_SESSION",7},
{0x10FAB35428CCC9D7ULL,"NETWORK_IS_GAME_IN_PROGRESS",0},
{0x6F79B93B0A8E4133ULL,"NETWORK_IS_HANDLE_VALID",7},
{0x8DB296B814EDDA07ULL,"NETWORK_IS_HOST",0},
{0x83CD99A1E6061AB5ULL,"NETWORK_IS_HOST_OF_THIS_SCRIPT",0},
{0x6CC27C9FA2040220ULL,"NETWORK_IS_IN_MP_CUTSCENE",0},
{0x2FC5650B0271CB57ULL,"NETWORK_IS_IN_PLATFORM_PARTY",0},
{0xFD8B834A8BA05048ULL,"NETWORK_IS_IN_PLATFORM_PARTY_CHAT",0},
{0xCA97246103B63917ULL,"NETWORK_IS_IN_SESSION",0},
{0x048746E388762E11ULL,"NETWORK_IS_IN_SPECTATOR_MODE",0},
{0xADA24309FE08DACFULL,"NETWORK_IS_IN_TUTORIAL_SESSION",0},
{0x6FF8FF40B6357D45ULL,"NETWORK_IS_PARTICIPANT_ACTIVE",1},
{0x0BE73DA6984A6E33ULL,"NETWORK_IS_PENDING_FRIEND",7},
{0xFC4165C9165C166FULL,"NETWORK_IS_PLATFORM_INVITE_PENDING",0},
{0xB8DFD30D6973E135ULL,"NETWORK_IS_PLAYER_ACTIVE",2},
{0x3CA58F6CB7CBD784ULL,"NETWORK_IS_PLAYER_A_PARTICIPANT",2},
{0x1AD5B71586B94820ULL,"NETWORK_IS_PLAYER_A_PARTICIPANT_ON_SCRIPT",138},
{0x919B3C98ED8292F9ULL,"NETWORK_IS_PLAYER_CONCEALED",2},
{0x93DC1BE4E1ABE9D1ULL,"NETWORK_IS_PLAYER_CONNECTED",2},
{0x255A5EF65EDA9167ULL,"NETWORK_IS_PLAYER_INDEX_VALID",2},
{0x63F9EE203C3619F2ULL,"NETWORK_IS_PLAYER_IN_MP_CUTSCENE",2},
{0x8FF6059DA26E688AULL,"NETWORK_IS_PROMOTION_ENABLED",0},
{0x1BB50CD340A996E6ULL,"NETWORK_IS_RESETTING_POPULATION",0},
{0x9D40DF90FAD26098ULL,"NETWORK_IS_SCRIPT_ACTIVE",135},
{0x1B89BC43B6E69107ULL,"NETWORK_IS_SCRIPT_ACTIVE_BY_HASH",136},
{0xD83C2B94E7508980ULL,"NETWORK_IS_SESSION_ACTIVE",0},
{0x9DE624D2FC4B603FULL,"NETWORK_IS_SESSION_STARTED",0},
{0x1077788E268557C2ULL,"NETWORK_IS_SIGNED_ONLINE",0},
{0x0467C11ED88B7D28ULL,"NETWORK_IS_TUNABLE_CLOUD_REQUEST_PENDING",0},
{0x35F0B98A8387274DULL,"NETWORK_IS_TUTORIAL_SESSION_CHANGE_PENDING",0},
{0x2302C0264EA58D31ULL,"NETWORK_PREVENT_SCRIPT_HOST_MIGRATION",0},
{0x1F51F367B710A832ULL,"NETWORK_REFRESH_CURRENT_FRIEND_PAGE",0},
{0x06FAACD625D80CAAULL,"NETWORK_REGISTER_ENTITY_AS_NETWORKED",21},
{0x3E9B2F01C50DF595ULL,"NETWORK_REGISTER_HOST_BROADCAST_VARIABLES",12},
{0x3364AA97340CA215ULL,"NETWORK_REGISTER_PLAYER_BROADCAST_VARIABLES",12},
{0x42FB3B532D526E6CULL,"NETWORK_REQUEST_CLOUD_TUNABLES",0},
{0xB69317BF5E782347ULL,"NETWORK_REQUEST_CONTROL_OF_ENTITY",21},
{0xA670B3662FAFFBD0ULL,"NETWORK_REQUEST_CONTROL_OF_NETWORK_ID",1},
{0x56ED2C48558DAB78ULL,"NETWORK_REQUEST_CONTROL_OF_PICKUP_PLACEMENT",3},
{0xE483BB6BE686F632ULL,"NETWORK_REQUEST_JOIN",7},
{0x6D206D383BB5F6B1ULL,"NETWORK_REQUEST_RECENT_GAMER_NAMES",18},
{0x04019AE4956D4393ULL,"NETWORK_REQUEST_SESSION_SEAMLESS",43},
{0x101F538C25ABB39AULL,"NETWORK_RESET_POPULATION",75},
{0xEA23C49EAA83ACFBULL,"NETWORK_RESURRECT_LOCAL_PLAYER",144},
{0xF1B84178F8674195ULL,"NETWORK_SEED_RANDOM_NUMBER_GENERATOR",1},
{0x51F33DBC1A41CBFDULL,"NETWORK_SESSION_GET_SESSION_FLAGS",0},
{0xF0C0C94B404206FAULL,"NETWORK_SESSION_GET_SESSION_TYPE",0},
{0xBAFFDE5F953720D9ULL,"NETWORK_SESSION_IS_ANY_REQUEST_IN_PROGRESS",0},
{0xCEF70AA5B3F89BA1ULL,"NETWORK_SESSION_IS_PRIVATE",0},
{0x8FB7C254CFCBF78EULL,"NETWORK_SESSION_IS_REQUEST_IN_PROGRESS",7},
{0xCCF878D50F8AB10DULL,"NETWORK_SESSION_IS_REQUEST_PENDING_TRANSITION",7},
{0x2F54B146D3EDCE4DULL,"NETWORK_SESSION_IS_SESSION_REQUEST_ID_VALID",7},
{0xF2CBC969C4F090C7ULL,"NETWORK_SESSION_IS_TRANSITIONING",0},
{0x17C21B7319A05047ULL,"NETWORK_SESSION_LEAVE_SESSION",0},
{0xECE6A0C1B59CD8BEULL,"NETWORK_SESSION_LEFT_QUEUE_OR_REQUESTED_SESSION",7},
{0x78335E12DB0BF961ULL,"NETWORK_SESSION_REMOVE_SESSION_FLAGS",1},
{0x309BBEBEA8A3986CULL,"NETWORK_SESSION_REQUEST_SESSION_COMPETITIVE",129},
{0x39A8EF7AF29A192CULL,"NETWORK_SESSION_REQUEST_SESSION_PRIVATE",58},
{0x2989E131FDE37E97ULL,"NETWORK_SESSION_REQUEST_SESSION_SEAMLESS",58},
{0x2C5BD9A43987AA27ULL,"NETWORK_SET_COMPLETED_MP_INTRO_FLOW_ON_CURRENT_SLOT",6}
,
{0xF1CA12B18AEF5298ULL,"NETWORK_SET_ENTITY_ONLY_EXISTS_FOR_PARTICIPANTS",28},
{0xD785864798258032ULL,"NETWORK_SET_ENTITY_REMAINS_WHEN_UNNETWORKED",28},
{0xF808475FA571D823ULL,"NETWORK_SET_FRIENDLY_FIRE_OPTION",6},
{0x9CA5DE655269FEC4ULL,"NETWORK_SET_IN_MP_CUTSCENE",160},
{0x423DE3854BB50894ULL,"NETWORK_SET_IN_SPECTATOR_MODE",158},
{0x2D95C7E2D7E07307ULL,"NETWORK_SET_LOCAL_PLAYER_INVINCIBLE_TIME",1},
{0x007FF852DCF49DA4ULL,"NETWORK_SET_LOCAL_PLAYER_PENDING_FAST_INSTANCE_ID",1},
{0x524FF0AEFF9C3973ULL,"NETWORK_SET_LOCAL_PLAYER_SYNC_LOOK_AT",6},
{0x3B3D11CD9FFCDFC9ULL,"NETWORK_SET_MISSION_FINISHED",0},
{0x86FD10251A7118A4ULL,"NETWORK_SET_MP_MISSION_FLAG_ON_CURRENT_SLOT",75},
{0x9C25E8EC4C535FBDULL,"NETWORK_SET_PLAYER_IS_PASSIVE",6},
{0x29FE035D35B8589CULL,"NETWORK_SET_RECENT_GAMERS_ENABLED",6},
{0x1DCCACDCFC569362ULL,"NETWORK_SET_RICH_PRESENCE",150},
{0x7AC752103856FB20ULL,"NETWORK_SET_SCRIPT_READY_FOR_EVENTS",6},
{0x1CA59E306ECB80A5ULL,"NETWORK_SET_THIS_SCRIPT_IS_NETWORK_SCRIPT",78},
{0xDA4B1A479C414FB2ULL,"NETWORK_SHOULD_SHOW_PROMOTION_DLG",0},
{0x83FE8D7229593017ULL,"NETWORK_SHOW_ACCOUNT_UPGRADE_UI",0},
{0x6BFF5F84102DF80AULL,"NETWORK_SHOW_CHAT_RESTRICTION_MSC",2},
{0x859ED1CEA343FCA8ULL,"NETWORK_SHOW_PROFILE_UI",7},
{0x5C497525F803486BULL,"NETWORK_SHOW_PSN_UGC_RESTRICTION",0},
{0xF94A0D5B254375DFULL,"NETWORK_SPAWN_CONFIG_SET_FLAGS",1},
{0x59577799F6AE2F34ULL,"NETWORK_SPAWN_CONFIG_SET_GROUND_TO_ROOT_OFFSET",41},
{0x0608326F7B98C08DULL,"NETWORK_SPAWN_CONFIG_SET_TUNING_FLOAT",63},
{0x17E0198B3882C2CBULL,"NETWORK_START_SOLO_TUTORIAL_SESSION",0},
{0xDEB2B99A1AF1A2A6ULL,"NETWORK_START_USER_CONTENT_PERMISSIONS_CHECK",7},
{0x0C8BC052AE87D744ULL,"NETWORK_TRIGGER_DAMAGE_EVENT_FOR_ZERO_DAMAGE",28},
{0xB2AD5D29A99D4B26ULL,"NETWORK_TRY_ACCESS_TUNABLE_BOOL_HASH",87},
{0xA18393089C05E49CULL,"NETWORK_TRY_ACCESS_TUNABLE_FLOAT_HASH",86},
{0xA25E006B36719774ULL,"NETWORK_TRY_ACCESS_TUNABLE_INT_HASH",44},
{0xBFFEAB45A9A9094AULL,"NET_TO_ENT",1},
{0xD8515F5FEA14CB3FULL,"NET_TO_OBJ",1},
{0xBDCD95FC216A8B3EULL,"NET_TO_PED",1},
{0x367B936610BA360CULL,"NET_TO_VEH",1},
{0x99BFDC94A603E541ULL,"OBJ_TO_NET",147},
{0x90986E8876CE0A83ULL,"PARTICIPANT_ID",0},
{0x57A3BDDAD8E5AA0AULL,"PARTICIPANT_ID_TO_INT",0},
{0x0EDEC3C276198689ULL,"PED_TO_NET",19},
{0x89D803CD48622150ULL,"PREVENT_MIGRATION_OF_ENTITIES_IN_FAST_INSTANCE_FOR_LOCA L_PLAYER",6},
{0x7182EDDA1EE7DB5AULL,"PREVENT_NETWORK_ID_MIGRATION",1},
{0xE7DDA8BD3BCF751CULL,"RESERVE_NETWORK_CLIENT_MISSION_OBJECTS",1},
{0x807E119F80231732ULL,"RESERVE_NETWORK_CLIENT_MISSION_PEDS",1},
{0x4E5C93BD0C32FBF8ULL,"RESERVE_NETWORK_MISSION_OBJECTS",1},
{0xB60FEBA45333D36FULL,"RESERVE_NETWORK_MISSION_PEDS",1},
{0x4D40E7D749BC6E6DULL,"RESERVE_NETWORK_MISSION_PICKUPS",1},
{0x76B02E21ED27A469ULL,"RESERVE_NETWORK_MISSION_VEHICLES",1},
{0xE0031D3C8F36AB82ULL,"SET_ENTITY_VISIBLE_IN_CUTSCENE",154},
{0x5FFE9B4144F9712FULL,"SET_LOCAL_PLAYER_AS_GHOST",6},
{0xE5F773C1A1D9D168ULL,"SET_LOCAL_PLAYER_INVISIBLE_LOCALLY",6},
{0xD1065D68947E7B6EULL,"SET_LOCAL_PLAYER_VISIBLE_IN_CUTSCENE",153},
{0xA8A024587329F36AULL,"SET_NETWORK_ID_ALWAYS_EXISTS_FOR_PLAYER",152},
{0xE05E81A888FA63C8ULL,"SET_NETWORK_ID_EXISTS_ON_ALL_MACHINES",34},
{0x9ED3108D6847760AULL,"SET_NETWORK_ID_STOP_CLONING",34},
{0xA6928482543022B4ULL,"SET_NETWORK_ID_VISIBLE_IN_CUTSCENE",15},
{0x12B37D54667DB0B8ULL,"SET_PLAYER_INVISIBLE_LOCALLY",10},
{0xFAA10F1FAFB11AF2ULL,"SET_PLAYER_VISIBLE_LOCALLY",10},
{0x3448505B6E35262DULL,"TEXTURE_DOWNLOAD_GET_NAME",1},
{0x487EB90B98E9FB19ULL,"TEXTURE_DOWNLOAD_RELEASE",1},
{0x16160DA74A8E74A2ULL,"TEXTURE_DOWNLOAD_REQUEST",174},
{0xE931354FEA710038ULL,"UGC_CLEAR_QUERY_RESULTS",1},
{0x162C23CA83ED0A62ULL,"UGC_DID_DESCRIPTION_REQUEST_SUCCEED",4},
{0x0B6009A90B8495F1ULL,"UGC_DID_REQUEST_SUCCEED",1},
{0x40F7E66472DF3E5CULL,"UGC_GET_CACHED_DESCRIPTION",11},
{0xEBFA8D50ADDC54C4ULL,"UGC_HAS_DESCRIPTION_REQUEST_FINISHED",4},
{0xA9EB4D606076615DULL,"UGC_HAS_REQUEST_FINISHED",1},
{0x2D5DC831176D0114ULL,"UGC_IS_DESCRIPTION_REQUEST_IN_PROGRESS",4},
{0xF53E48461B71EECBULL,"UGC_IS_LANGUAGE_SUPPORTED",1},
{0xF4AC4FA844FD559AULL,"UGC_IS_REQUEST_PENDING",1},
{0xF794765390A6DCA5ULL,"UGC_QUERY_GET_CONTENT_HAS_PLAYER_RECORD",20},
{0x76160E0396142765ULL,"UGC_QUERY_GET_CONTENT_NUM",1},
{0xF8F0705E77A0E705ULL,"UGC_QUERY_WAS_FORCE_CANCELLED",1},
{0x68103E2247887242ULL,"UGC_RELEASE_ALL_CACHED_DESCRIPTIONS",0},
{0x5A34CD9C3C5BEC44ULL,"UGC_RELEASE_CACHED_DESCRIPTION",4},
{0x5E0165278F6339EEULL,"UGC_REQUEST_CACHED_DESCRIPTION",4},
{0x7FD2990AF016795EULL,"UGC_REQUEST_CONTENT_DATA_FROM_PARAMS",172},
{0xF98DDE0A8ED09323ULL,"UGC_SET_QUERY_DATA_FROM_OFFLINE",6},
{0x308F96458B7087CCULL,"UGC_TEXTURE_DOWNLOAD_REQUEST",176},
{0xB4C94523F023419CULL,"VEH_TO_NET",79},
{0xE0D73CDDEA79DDCDULL,"_ANIM_SCENE_TO_NET",60},
{0x782C94DB6469634DULL,"_CLEAR_LAUNCH_PARAM",14},
{0xDBC754CB6CCB9378ULL,"_COMMERCE_STORE_IS_ENABLED",0},
{0xCE5E79D9E303628EULL,"_COMMERCE_STORE_IS_OPEN",0},
{0x02E97CE283648CD9ULL,"_GET_LAUNCH_PARAM_EXISTS",14},
{0xC59AB6A04333C502ULL,"_GET_LAUNCH_PARAM_STRING",0},
{0xD2BA051B94CA9BCCULL,"_GET_NUM_CREATED_MISSION_PICKUPS",6},
{0x4FE932E84FE932E8ULL,"_GET_NUM_PEER_NEGOTIATION_RESPONSES",0},
{0x62BE3ECC79FBD004ULL,"_GET_NUM_RESERVED_MISSION_PICKUPS",6},
{0xDCC4B7F7112E8AB7ULL,"_GET_PLAYER_WAYPOINT_IS_ACTIVE",2},
{0x99AAC89C510DEB0DULL,"_GET_RESERVED_MISSION_ENTITIES_FOR_THREAD",155},
{0xD0541EF28E9C4783ULL,"_GET_SOCIAL_MATCHMAKING_ALLOWED",0},
{0x6E2FD8CF7EB10E53ULL,"_LOCAL_PLAYER_PEDSHOT_TEXTURE_DOWNLOAD_REQUEST",18},
{0x9B5DB6CEAFAA10BBULL,"_MUGSHOT_TEXTURE_DOWNLOAD_REQUEST",175},
{0x157D8F3DE12B307FULL,"_NETWORK_ADD_PLAYER_TO_RECENT_GAMERS_LIST",16},
{0x1BAA028F52EED310ULL,"_NETWORK_ALERT",180},
{0xF5C5929E07512F80ULL,"_NETWORK_ARE_ONLINE_NOTIFICATIONS_SHOWN_IN_STORY_MODE",
0},
{0x11820D1AE80DEA39ULL,"_NETWORK_ARE_PLAYERS_IN_SAME_PLATFORM_PARTY",23},
{0xE258570E0C116A66ULL,"_NETWORK_AUTO_SESSION_IS_AUTO_WARP_DISABLED",0},
{0x277865A734918AE6ULL,"_NETWORK_AUTO_SESSION_IS_INSTANCED_SESSION",0},
{0xA021095C983F20D8ULL,"_NETWORK_AUTO_SESSION_IS_PROCESSING_SESSION_SPLIT",0},
{0x63246A24F5747510ULL,"_NETWORK_AUTO_SESSION_SET_ALLOWED_TO_MERGE",177},
{0x0A428058079EE65CULL,"_NETWORK_AUTO_SESSION_SET_ALLOWED_TO_SPLIT",6},
{0x4440FEE3EFE78F54ULL,"_NETWORK_AUTO_SESSION_SET_AUTO_WARP_ENABLED",6},
{0x6D87BA8EF15226CDULL,"_NETWORK_AUTO_SESSION_SPLIT_SESSION_SUCCESSFUL",0},
{0x99ABE9BF9DADA162ULL,"_NETWORK_CAN_ADD_FRIEND",7},
{0xF23D6475640D29EBULL,"_NETWORK_CAN_RECEIVE_INVITE_FROM_HANDLE",7},
{0x65F040D91001ED4BULL,"_NETWORK_CLEAR_CLOCK_OVERRIDE_OVERTIME",1},
{0x669E223E64B1903CULL,"_NETWORK_CLOCK_TIME_OVERRIDE",131},
{0xE28C13ECC36FF14EULL,"_NETWORK_CLOCK_TIME_OVERRIDE_2",132},
{0xFA38B52F91B59075ULL,"_NETWORK_DEBUG_REQUEST_ENTITY_POSITION",7},
{0x12AEB56B489415C5ULL,"_NETWORK_DID_RECENT_GAMER_NAMES_REQUEST_SUCCEED",0},
{0xA3EEC0A5AFF3FC5BULL,"_NETWORK_GET_CURRENT_FRIEND_PAGE_DATA",7},
{0x7FEE4F07C54B6B3CULL,"_NETWORK_GET_DISPLAY_NAME_FROM_HANDLE",149},
{0x5659D87BE674AB17ULL,"_NETWORK_GET_GAMERTAG_FROM_FRIEND",7},
{0xFBDFE1C1356E12E8ULL,"_NETWORK_GET_GAMER_SESSION_FROM_HANDLE",25},
{0xDDAEB478E58F8DEAULL,"_NETWORK_GET_GAMER_STATUS",25},
{0xDD7806FD0543BC3DULL,"_NETWORK_GET_GLOBAL_ENTITY_FLAGS",21},
{0xFB9ECED5B68F3B78ULL,"_NETWORK_GET_INSTANCE_ID_OF_THREAD",1},
{0x37A834AEC6A4F74AULL,"_NETWORK_GET_NUM_RECENT_GAMERS",0},
{0x9BCF28FB5D65A9BEULL,"_NETWORK_GET_PLATFORM_INVITE_ID",0},
{0xD9267375834C5EABULL,"_NETWORK_GET_PLAYER_FAST_INSTANCE_ID",2},
{0xA6C0787443C9583EULL,"_NETWORK_GET_PLAYER_OWNER_OF_NETWORK_ID",1},
{0x32C90CDFAF40514CULL,"_NETWORK_GET_RANK",0},
{0xAC6153A0722F524CULL,"_NETWORK_GET_ROS_TITLE_NAME",0},
{0x8DC9AA3B508B1A85ULL,"_NETWORK_GET_SESSION_HOST",0},
{0xBA24095EA96DFE17ULL,"_NETWORK_GET_SIZE_OF_HOST_BROADCAST_DATA_STORAGE",42},
{0x690806BC83BC8CA2ULL,"_NETWORK_GET_SIZE_OF_PLAYER_BROADCAST_DATA_STORAGE",42}
,
{0xDB438CC9BC6F4022ULL,"_NETWORK_GET_XP",0},
{0xDD73C9838CE7181DULL,"_NETWORK_HAS_COMPLETED_MP_INTRO_FLOW_ON_CURRENT_SLOT",0
},
{0x26A5C12FACFF8724ULL,"_NETWORK_HAS_CONTROL_OF_ANIM_SCENE",60},
{0x25189F9908E9CD65ULL,"_NETWORK_HAS_CURRENT_GET_GAMER_STATUS_STARTED",0},
{0x665161D250850A9FULL,"_NETWORK_IS_FRIEND_HANDLE_IN_SAME_TITLE",7},
{0xE348D1404BD80146ULL,"_NETWORK_IS_FRIEND_HANDLE_ONLINE",7},
{0xC5196C42DE19F646ULL,"_NETWORK_IS_IN_SESSION_LOBBY",0},
{0x5B709519997ECF0FULL,"_NETWORK_IS_PLAYER_IN_SPECTATOR_MODE",2},
{0xA21E3BAD0A42D199ULL,"_NETWORK_IS_PREVIOUS_UPLOAD_PENDING",0},
{0x4664D213A0CCAF40ULL,"_NETWORK_IS_RECENT_GAMER_NAMES_REQUEST_IN_PROGRESS",0},
{0x31DAD2CD6D49546EULL,"_NETWORK_IS_THREAD_ACTIVE",1},
{0xE525878A35B9EEBDULL,"_NETWORK_IS_TRACKED_PLAYER_VISIBLE",51},
{0x2A48D9567940598FULL,"_NETWORK_PERSONA_PHOTO_WRITE_LOCAL",173},
{0xB72999D3120599DFULL,"_NETWORK_PERSONA_PHOTO_WRITE_SC_PROFILE",59},
{0x55F618F68AB854D3ULL,"_NETWORK_REMOVE_FRIEND",7},
{0xAAA92B631B13F614ULL,"_NETWORK_REQUEST_CONTROL_OF_ANIM_SCENE",60},
{0x4154B7D8C75E5DCFULL,"_NETWORK_RESURRECT_LOCAL_PLAYER_2",7},
{0xE47001B7CB8B98AEULL,"_NETWORK_SEND_SESSION_INVITE",133},
{0xE546BDA1B3E288EEULL,"_NETWORK_SESSION_ADD_SESSION_FLAGS",1},
{0x4DEC5000F7B508F0ULL,"_NETWORK_SESSION_ARE_SESSION_IDS_EQUAL",23},
{0xE72E5C1289BD1F40ULL,"_NETWORK_SESSION_CANCEL_REQUEST",7},
{0xE9B356C330C0A806ULL,"_NETWORK_SESSION_GET_SESSION_ID",7},
{0x0DD051B1BF4B8BD6ULL,"_NETWORK_SESSION_GET_SESSION_REQUEST_RESULT",76},
{0x0F44A5C78D114922ULL,"_NETWORK_SESSION_IS_NSRR_SUCCESS",7},
{0x9E762A595CF88E4AULL,"_NETWORK_SESSION_IS_REQUEST_IN_PROGRESS_BY_QUEUE_GROUP"
,1},
{0x8F9DB6CD03B42B58ULL,"_NETWORK_SESSION_PLAYLIST_GET_UPCOMING_CONTENT",0},
{0xBDE605F925B07127ULL,"_NETWORK_SESSION_PLAYLIST_GO_TO_NEXT_CONTENT",0},
{0x3215BBE34D3418C5ULL,"_NETWORK_SESSION_REMOVE_PLAYER_FLAGS",1},
{0x4F4672457FF597D1ULL,"_NETWORK_SESSION_REQUEST_SESSION_NOMINATED",58},
{0x23D9C1F2E4098EDCULL,"_NETWORK_SESSION_REQUEST_SESSION_ON_CALL",130},
{0x0AE241A4A9ADEEECULL,"_NETWORK_SESSION_SET_PLAYER_FLAGS",1},
{0xFD4272A137703449ULL,"_NETWORK_SESSION_SHUTDOWN",0},
{0xF20B18A330E6DB5CULL,"_NETWORK_SESSION_TRANSITION_TO_SESSION",7},
{0xFBF1ECFB39A77B5FULL,"_NETWORK_SET_IN_STATIC_SPECTATOR_MODE",159},
{0xEEB7818B1D307212ULL,"_NETWORK_SPAWN_CONFIG_ADD_EXCLUSION_VOLUME",84},
{0xEB6027FD1B4600D5ULL,"_NETWORK_SPAWN_CONFIG_ADD_PROPERTY_PREFERENCE",163},
{0x44D59EC597BBF348ULL,"_NETWORK_SPAWN_CONFIG_ADD_PROPERTY_SCRIPTED",34},
{0xFD1AC0B3858F224CULL,"_NETWORK_SPAWN_CONFIG_ADD_SPAWN_POINT",162},
{0xA35E7BF20FA269E0ULL,"_NETWORK_SPAWN_CONFIG_REMOVE_EXCLUSION_VOLUME",84},
{0x89EC2FC89ECB1005ULL,"_NETWORK_SPAWN_CONFIG_SEARCH_IN_PROGRESS",0},
{0x765E60A1DCB8B1CEULL,"_NETWORK_SPAWN_CONFIG_SET_CANCEL_SEARCH",0},
{0xBDCC671B911040F9ULL,"_NETWORK_SPAWN_CONFIG_SET_LEVEL_WATER_DEPTH",1},
{0xD7F6781A0ABAF6FBULL,"_NET_TO_ANIM_SCENE",1},
{0xD08066E00D26C448ULL,"_NET_TO_PROPSET",1},
{0xCBAC13F065C47596ULL,"_PEDMUGSHOT_GET_STATUS",0},
{0xFBC30B70B3CDB87EULL,"_PEDMUGSHOT_REQUEST_SEND",0},
{0xCD954F330693F5F2ULL,"_PEDMUGSHOT_TAKE",0},
{0x74F99EF7EF503398ULL,"_PROPSET_TO_NET",148},
{0xA197C35F73AC0F12ULL,"_REPORT_PLAYER",183},
{0x356F9FB0698C1FEBULL,"_REQUEST_PEDSHOT_TEXTURE_LOCAL_BACKUP_DOWNLOAD",18},
{0xCAF4CA2F87779F8FULL,"_REQUEST_PEDSHOT_TEXTURE_LOCAL_DOWNLOAD",25},
{0xB5C4B18B12A2AF23ULL,"_REQUEST_PEDSHOT_TEXTURE_MULTIPLAYER_DOWNLOAD",25},
{0x51D99497ABF3F451ULL,"_SET_DOOR_NETWORKED",4},
{0xC1E1A3D5ED7617B8ULL,"_SET_DOOR_UNNETWORKED",83},
{0xEE5AE9956743BA20ULL,"_SET_ENTITY_GHOSTED_TO_LOCAL_PLAYER",28},
{0xDFFC15AA63D04AABULL,"_SET_LAUNCH_PARAM_STRING",14},
{0x668AF6E4933AC13FULL,"_SET_LAUNCH_PARAM_VALUE",45},
{0xD041A32992A55F84ULL,"_SET_LOCAL_PLAYER_DAMAGE_MULTIPLIER_FOR_PLAYER",8},
{0x442B4347B6EC36E8ULL,"_SET_NETWORK_RESPOT_TIMER",161},
{0xDCA6ABDB9288FBE4ULL,"_SET_PLAYER_VISIBILITY_TO_LOCAL_PLAYER_DISABLED",10},
{0x777D0571A466B520ULL,"_SET_SOCIAL_MATCHMAKING_ALLOWED",6},
{0x7A17B7981560FFA5ULL,"_TEXTURE_DOWNLOAD_RELEASE_BY_NAME",14},
{0xE2C3CEC3C0903A00ULL,"_TEXTURE_DOWNLOAD_TEXTURE_NAME_IS_VALID",14},
{0x6506BFA755FB209CULL,"_UGC_HAS_PRIVILEGE",0},
{0xE42D1042F09865FEULL,"_UGC_IS_BOOK_MARKED",14},
{0x8C109958C9BB559DULL,"_UGC_QUERY_BY_CATEGORY",169},
{0x69D22E183580113FULL,"_UGC_QUERY_BY_CONTENT_ID",170},
{0xF40EF49B3099E98EULL,"_UGC_QUERY_BY_CONTENT_TYPE",168},
{0x98539FC453AEA639ULL,"_UGC_QUERY_GET_BOOK_MARKED",20},
{0xADB56322EEDFBDC9ULL,"_UGC_QUERY_GET_CREATOR_HANDLE",89},
{0x409FE0CA6A4D1D49ULL,"_UGC_QUERY_GET_CREATOR_PHOTO",171},
{0xE0CB4AB15CB32710ULL,"_UGC_QUERY_GET_DATE",89},
{0x97764E8AC6487A9AULL,"_UGC_QUERY_GET_LANGUAGE",20},
{0xA6BF569956C60A60ULL,"_UGC_QUERY_GET_MISSION_DESC_HASH",20},
{0x2D053EA815702DD1ULL,"_UGC_QUERY_GET_NAME",20},
{0xF9F0B3028431967BULL,"_UGC_QUERY_GET_OWNER_ID",20},
{0xCAF50048C8D0FBA0ULL,"_UGC_QUERY_GET_PLAYLIST_NAME",20},
{0x104080CA9E519B00ULL,"_UGC_QUERY_GET_POSIX_PUBLISHED_DATE",5},
{0x21A99A72B00D8002ULL,"_UGC_QUERY_GET_POSIX_UPDATED_DATE",5},
{0x9993F1E11944A3DDULL,"_UGC_QUERY_GET_PUBLISHED",5},
{0x24CD8FAEA1368379ULL,"_UGC_QUERY_GET_RATING",50},
{0x566CEB0542EF5ECFULL,"_UGC_QUERY_GET_ROOT_CONTENT_ID",20},
{0x63E9DCBC8B0931EDULL,"_UGC_QUERY_GET_VERSION",50},
/*PLAYER*/
{0x00B156AFEBCC5AE0ULL,0,3},
{0x03B4B759A8990505ULL,0,3},
{0x06E1FB78B1E59CA5ULL,0,68},
{0x086549F3B0381CB1ULL,0,5},
{0x0869D499A7848309ULL,0,54},
{0x08E22898A6AF4905ULL,0,5},
{0x0B7803F6F7BB43E0ULL,0,0},
{0x0F4EAF69DA41AF43ULL,0,3},
{0x0F9CF06986300875ULL,0,3},
{0x107F2A66E1C4C83AULL,0,3},
{0x113EF458AB6CDA67ULL,0,5},
{0x12E09E278C6C29B7ULL,0,3},
{0x14E57F88BA0A07FCULL,0,4},
{0x19B2C7A6C34FAD54ULL,0,5},
{0x1AD8AD999C27F44AULL,0,3},
{0x1D256EED194F5B58ULL,0,3},
{0x1E8099F449ABB0BAULL,0,3},
{0x1F488807BC8E0630ULL,0,2},
{0x1FDA57E8908F2609ULL,0,191},
{0x21091B4BEB6376EEULL,0,3},
{0x216BC0D3D2E413D2ULL,0,61},
{0x22B3CABEDDB538B2ULL,0,8},
{0x263D69767F76059CULL,0,16},
{0x2BB8D58E88777499ULL,0,3},
{0x2BEED53B912537D0ULL,0,12},
{0x2C2D287748E8E9B7ULL,0,6},
{0x2E1ABE627C95ED9BULL,0,0},
{0x2E67707BEC52CA4BULL,0,3},
{0x310CE349E0C0EC4BULL,0,93},
{0x325434C68358D282ULL,0,6},
{0x35A33783EC3C3448ULL,0,3},
{0x3A8611BD7BDE84F7ULL,0,5},
{0x3ACAC8832E77BC93ULL,0,10},
{0x3AD212429E095EFBULL,0,5},
{0x3B296934DB026873ULL,0,5},
{0x3BB84F812E052C90ULL,0,3},
{0x3C4AE8506638C7E2ULL,0,5},
{0x3D9DA5C9EFD20D88ULL,0,5},
{0x45EF176B532CA851ULL,0,5},
{0x497A18F8F88AA9D8ULL,0,0},
{0x4D1699543B1C023CULL,0,8},
{0x4DBC4873707E8FD6ULL,0,15},
{0x4EC8BE63B8A5D4EFULL,0,16},
{0x4F0D2256AAE94EDAULL,0,1},
{0x51139D8C17B16FBCULL,0,3},
{0x57028FD99886F6F9ULL,0,0},
{0x570A13A4CA2799BBULL,0,10},
{0x57D9991DC1334151ULL,0,3},
{0x585CE159DB46FADBULL,0,5},
{0x5B7B97E99F84138BULL,0,3},
{0x5C2E5E3CAEEB1F58ULL,0,12},
{0x621D1B289CAF5978ULL,0,2},
{0x628E742FE1F79C4AULL,0,5},
{0x65887EAC535A0B0CULL,0,3},
{0x67659A8F248E0141ULL,0,5},
{0x6852288340B43239ULL,0,5},
{0x694FFA4308060CD1ULL,0,5},
{0x6C54E69516CC56BDULL,0,3},
{0x6EDB5D08CB03E763ULL,0,5},
{0x73EB2EF2E92D23BFULL,0,0},
{0x747257807B8721CEULL,0,5},
{0x76F7E1BCD623A429ULL,0,3},
{0x77B0B6D17A3AC9AAULL,0,5},
{0x77E83C315A3B31CAULL,0,3},
{0x818241B3EDA84191ULL,0,10},
{0x83C989D5B5B5B466ULL,0,5},
{0x84481018E668E1B8ULL,0,192},
{0x8591EE69CC3ED257ULL,0,10},
{0x8702D9150D9FBB3DULL,0,5},
{0x8F44EBB3BA8F6D44ULL,0,5},
{0x9044835BE9D9DBFEULL,0,5},
{0x9073EC5456651A90ULL,0,5},
{0x908D4B72854C8F62ULL,0,3},
{0x927861B2C08DBEA5ULL,0,2},
{0x929DDD5538F3DF1FULL,0,5},
{0x93624B36E8851B42ULL,0,2},
{0x9422743A5BA50E10ULL,0,3},
{0x9461A8FAB0378E5BULL,0,5},
{0x9AFCF9FE1884BF62ULL,0,5},
{0x9FC5A003FB76EDBDULL,0,5},
{0xA28056CD1B04B250ULL,0,94},
{0xA342495F93B7B838ULL,0,5},
{0xA54000D4BFD90BDEULL,0,3},
{0xAAED694CE814817FULL,0,3},
{0xB15CD2F9932C9AB5ULL,0,3},
{0xB331D8A73F9D2BDFULL,0,80},
{0xBA5CA1FEB5DE0DF6ULL,0,40},
{0xBB6EA5D59E926095ULL,0,31},
{0xBD96185264DDAAEAULL,0,5},
{0xBED386157F65942CULL,0,5},
{0xBEFED69CE8317F91ULL,0,3},
{0xC177C827CEFC0AA4ULL,0,5},
{0xC4873B053054C04BULL,0,54},
{0xC58CE6824E604DECULL,0,3},
{0xC71D07C96946E263ULL,0,5},
{0xC74EB3F2EC169F6BULL,0,3},
{0xC900A465364A85D6ULL,0,2},
{0xC93A9A45430D484EULL,0,3},
{0xCA59808E51FD67C4ULL,0,5},
{0xCB0B9506BC91E441ULL,0,5},
{0xCB61A63AA53D7D22ULL,0,5},
{0xCD7CA3013FD12749ULL,0,5},
{0xCDDD4B74660E2335ULL,0,12},
{0xCEDC16930526F728ULL,0,3},
{0xCFB2EED4FCB7BD77ULL,0,12},
{0xD1F6B912785BFD35ULL,0,3},
{0xD288E02E364972D2ULL,0,12},
{0xDA9D7BE231FE865FULL,0,12},
{0xDAB6A2FC56B7DE65ULL,0,3},
{0xDD33A82352C4652FULL,0,93},
{0xE1D356F5A66D0FFAULL,0,4},
{0xE50A67C33514A390ULL,0,5},
{0xE7F8707269544B29ULL,0,29},
{0xE956C2340A76272EULL,0,3},
{0xEACEBAAE0A33FB3FULL,0,3},
{0xEBB6E27AC2FF32DAULL,0,27},
{0xEBFF94328FF7A18AULL,0,5},
{0xF21C7A3F3FFBA629ULL,0,2},
{0xF4CB347D7B5EB0FDULL,0,0},
{0xF993373285053D77ULL,0,12},
{0xFA437FA0738C370CULL,0,95},
{0xFA7DAAE3959E6C7BULL,0,5},
{0x09C28F828EE674FAULL,"BOOST_PLAYER_HORSE_SPEED_FOR_TIME",96},
{0x2DF170B1185AF777ULL,"CAN_PLAYER_START_MISSION",2},
{0x0361096D6CE4372CULL,"CLEAR_PLAYER_HAS_DAMAGED_AT_LEAST_ONE_NON_ANIMAL_PED",2
},
{0x270B63A641BE32F2ULL,"CLEAR_PLAYER_HAS_DAMAGED_AT_LEAST_ONE_PED",2},
{0x4E4B996C928C7AA6ULL,"CLEAR_PLAYER_WANTED_LEVEL",2},
{0x2970929FD5F9FC89ULL,"DISABLE_PLAYER_FIRING",10},
{0x62ED71E133B6C9F1ULL,"EAGLE_EYE_SET_CUSTOM_ENTITY_TINT",209},
{0x768C017FB878E4F4ULL,"FORCE_CLEANUP",1},
{0xDAACAF8B687F2353ULL,"FORCE_CLEANUP_FOR_ALL_THREADS_WITH_THIS_NAME",194},
{0xF4C9512A2F0A3031ULL,"FORCE_CLEANUP_FOR_THREAD_WITH_THIS_ID",18},
{0x84E8E29EBD4A46D2ULL,"GET_CAUSE_OF_MOST_RECENT_FORCE_CLEANUP",0},
{0x0139637A3BFF8B6DULL,"GET_DISCOVERABLE_NAME_HASH_AND_TYPE_FOR_ENTITY",211},
{0xA6817C110B830EADULL,"GET_ENTITY_PLAYER_IS_FREE_AIMING_AT",52},
{0x354F689C4FFAAB37ULL,"GET_HAS_PLAYER_DISCOVERED_CHARACTER_NAME_MP",4},
{0x51BEA356B1C60225ULL,"GET_IS_PLAYER_UI_PROMPT_ACTIVE",16},
{0xD04CFAD1E2B7984AULL,"GET_MAX_WANTED_LEVEL",0},
{0xF49F14462F0AE27CULL,"GET_MOUNT_OWNED_BY_PLAYER",2},
{0x2F96E7720B0B19EAULL,"GET_PLAYERS_LAST_VEHICLE",0},
{0xD7ECC25E176ECBA5ULL,"GET_PLAYER_CURRENT_STEALTH_NOISE",2},
{0x9BAB31815159ABCFULL,"GET_PLAYER_GROUP",2},
{0x47E385B0D957C8D4ULL,"GET_PLAYER_INDEX",0},
{0x3EE1F7A8C32F24E1ULL,"GET_PLAYER_INTERACTION_TARGET_ENTITY",188},
{0x0CBBCB2CCFA7DC4EULL,"GET_PLAYER_INVINCIBLE",2},
{0x7124FD9AC0E01BA0ULL,"GET_PLAYER_NAME",2},
{0x275F255ED201B937ULL,"GET_PLAYER_PED",2},
{0x5C880F9056D784C8ULL,"GET_PLAYER_PED_SCRIPT_INDEX",2},
{0xFB6EB8785F808551ULL,"GET_PLAYER_RECEIVED_BATTLE_EVENT_RECENTLY",35},
{0xAE663DDD99C8A670ULL,"GET_PLAYER_TARGET_ENTITY",52},
{0xB464EB6A40C7975BULL,"GET_PLAYER_TEAM",2},
{0xABC532F9098BFD9DULL,"GET_PLAYER_WANTED_LEVEL",2},
{0x36E3D8B5A6552FE8ULL,"GET_TARGET_CHARACTER_NAME_FOR_LOCAL_PLAYER",19},
{0x0335106F3ACABBEDULL,"GET_TARGET_CHARACTER_NAME_SCRIPT_OVERRIDE_HASH",19},
{0x755E08680F21EF30ULL,"GET_TARGET_CHARACTER_NAME_SCRIPT_OVERRIDE_RAW_STRING",19},
{0x80B00EB26D9521C7ULL,"GET_WANTED_LEVEL_RADIUS",1},
{0x1B1A3B358F7D8F07ULL,"GET_WANTED_LEVEL_THRESHOLD",1},
{0xC11469DCA6FC3BB5ULL,"HAS_FORCE_CLEANUP_OCCURRED",1},
{0xC932F57F31EA9152ULL,"HAS_PLAYER_BEEN_SPOTTED_IN_STOLEN_VEHICLE",2},
{0x16C8D205DD5A2E90ULL,"HAS_PLAYER_DAMAGED_AT_LEAST_ONE_NON_ANIMAL_PED",2},
{0xDA4A4B9B96E20092ULL,"HAS_PLAYER_DAMAGED_AT_LEAST_ONE_PED",2},
{0x58FF971FC8F2702CULL,"INT_TO_PARTICIPANTINDEX",1},
{0x748B3A65C2604C33ULL,"INT_TO_PLAYERINDEX",1},
{0xC8183AE963C58374ULL,"IS_PLAYER_BEING_ARRESTED",10},
{0xB8A70C22FD48197AULL,"IS_PLAYER_CLIMBING",2},
{0x7964097FCE4C244BULL,"IS_PLAYER_CONTROL_ON",2},
{0x2E9C3FCB6798F397ULL,"IS_PLAYER_DEAD",2},
{0x936F967D4BE1CE9DULL,"IS_PLAYER_FREE_AIMING",2},
{0x8C67C11C68713D25ULL,"IS_PLAYER_FREE_AIMING_AT_ENTITY",53},
{0xBFFB35986CAAE58CULL,"IS_PLAYER_PLAYING",2},
{0xAA67BCB0097F2FA3ULL,"IS_PLAYER_READY_FOR_CUTSCENE",2},
{0x2FB0ACADA6A238DDULL,"IS_PLAYER_RIDING_TRAIN",2},
{0xB78350754157C00FULL,"IS_PLAYER_SCRIPT_CONTROL_ON",2},
{0x4605C66E0F935F83ULL,"IS_PLAYER_TARGETTING_ANYTHING",2},
{0x27F89FDC16688A7AULL,"IS_PLAYER_TARGETTING_ENTITY",92},
{0x085EEAEB8783FEB5ULL,"IS_PLAYER_TELEPORT_ACTIVE",0},
{0xE1C0AD4C24324C36ULL,"IS_PLAYER_WANTED_LEVEL_GREATER",16},
{0x908258B6209E71F7ULL,"IS_SYSTEM_UI_BEING_DISPLAYED",0},
{0x8A9386F0749A17FAULL,"NETWORK_PLAYER_ID_TO_INT",0},
{0x217E9DC48139933DULL,"PLAYER_ID",0},
{0x096275889B8E0EE0ULL,"PLAYER_PED_ID",0},
{0xCBCCF73FFA69CC6BULL,"REPORT_POLICE_SPOTTED_PLAYER",2},
{0x5CE5CACC01D0F985ULL,"RESET_LAW_RESPONSE_DELAY_OVERRIDE",0},
{0x12917931C31F1750ULL,"RESET_PLAYER_ARREST_STATE",2},
{0x61A2EECAB274829BULL,"RESET_PLAYER_INPUT_GAIT",2},
{0x062D14F18E8B0CAEULL,"RESET_WANTED_LEVEL_DIFFICULTY",2},
{0xC41F4B6E23FE6A4AULL,"RESTORE_PLAYER_STAMINA",8},
{0x5DA6500FE849DA16ULL,"SET_AIR_DRAG_MULTIPLIER_FOR_PLAYERS_VEHICLE",8},
{0x16752DAA7E6D3F72ULL,"SET_ALL_NEUTRAL_RANDOM_PEDS_FLEE_THIS_FRAME",2},
{0xE705309B8C6445A4ULL,"SET_ALL_RANDOM_PEDS_FLEE",10},
{0xD5C198A62F1DEB0AULL,"SET_ALL_RANDOM_PEDS_FLEE_THIS_FRAME",2},
{0x34630A768925B852ULL,"SET_EVERYONE_IGNORE_PLAYER",10},
{0xD2DFC9CCA5596A11ULL,"SET_LAW_RESPONSE_DELAY_OVERRIDE",41},
{0x4A056257802DD3E5ULL,"SET_LOCKON_TO_FRIENDLY_PLAYERS",10},
{0x28A4BD2CEE236E19ULL,"SET_MAX_WANTED_LEVEL",1},
{0x506CE71FB6E8CF5EULL,"SET_MIN_TIME_BEFORE_HORSE_BUCKING",17},
{0x227B06324234FB09ULL,"SET_PED_AS_TEMP_PLAYER_HORSE",29},
{0xC7FE774412046825ULL,"SET_PLAYER_CAN_BE_HASSLED_BY_GANGS",10},
{0x5EDA520F7A3BAF4EULL,"SET_PLAYER_CAN_USE_COVER",10},
{0xD0D9317DFEEF9A66ULL,"SET_PLAYER_CLOTH_PIN_FRAMES",17},
{0x4D51E59243281D80ULL,"SET_PLAYER_CONTROL",184},
{0xD5FCC166AEB2FD0FULL,"SET_PLAYER_FORCED_AIM",198},
{0x8899C244EBCF70DEULL,"SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER",8},
{0xFEBEEBC9CBDF4B12ULL,"SET_PLAYER_INVINCIBLE",10},
{0x462AA1973CBBA75EULL,"SET_PLAYER_LOCKON",10},
{0x3A3CD06597388322ULL,"SET_PLAYER_LOCKON_RANGE_OVERRIDE",8},
{0xBEC463B3A11C909EULL,"SET_PLAYER_MAY_NOT_ENTER_ANY_VEHICLE",2},
{0xDA35A134038557ECULL,"SET_PLAYER_MAY_ONLY_ENTER_THIS_VEHICLE",65},
{0xE4CB5A3F18170381ULL,"SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER",8},
{0xED40380076A31506ULL,"SET_PLAYER_MODEL",90},
{0xB5EC6BDAEBCA454CULL,"SET_PLAYER_NOISE_MULTIPLIER",8},
{0xE0447DEF81CCDFD2ULL,"SET_PLAYER_SIMULATE_AIMING",10},
{0x4DE44FA389DCA565ULL,"SET_PLAYER_SNEAKING_NOISE_MULTIPLIER",8},
{0xFECA17CF3343694BULL,"SET_PLAYER_STAMINA_RECHARGE_MULTIPLIER",8},
{0xD66A941F401E7302ULL,"SET_PLAYER_TARGETING_MODE",1},
{0xE8DD8536F01DE600ULL,"SET_PLAYER_TEAM",35},
{0x384D4765395E006CULL,"SET_PLAYER_WANTED_LEVEL",35},
{0x94D529F7B73D7A85ULL,"SET_PLAYER_WEAPON_DAMAGE_MODIFIER",8},
{0xD15CC2D493160BE3ULL,"SET_PLAYER_WEAPON_DEFENSE_MODIFIER",8},
{0xD04AD186CE8BB129ULL,"SET_PLAYER_WEAPON_TYPE_DAMAGE_MODIFIER",67},
{0x6FD7DD6B63F2820EULL,"SET_POLICE_RADAR_BLIPS",6},
{0xBFCEABDE34DA5085ULL,"SET_SWIM_MULTIPLIER_FOR_PLAYER",8},
{0xD7FA719CB54866C2ULL,"SET_WANTED_LEVEL_MULTIPLIER",41},
{0xFA0C063C422C4355ULL,"SIMULATE_PLAYER_INPUT_GAIT",203},
{0xDF8822C55EDDA65BULL,"START_PLAYER_TELEPORT",201},
{0x0858B86146601BE8ULL,"STOP_PLAYER_TELEPORT",0},
{0x96722257E5381E00ULL,"SUPPRESS_WITNESSES_CALLING_POLICE_THIS_FRAME",2},
{0xC39DCE4672CBFBC1ULL,"UPDATE_PLAYER_TELEPORT",2},
{0xD0B0B044112BF424ULL,"UPDATE_WANTED_POSITION_THIS_FRAME",2},
{0x3946FC742AC305CDULL,"_ADD_AMBIENT_PLAYER_INTERACTIVE_FOCUS_PRESET",196},
{0xD48227263E3D06AEULL,"_ADD_AMBIENT_PLAYER_INTERACTIVE_FOCUS_PRESET_AT_COORDS"
,195},
{0xAC22AA6DF4D1C1DEULL,"_ADD_PLAYER_AS_FOLLOW_TARGET",190},
{0x8F2A81C09DA9124AULL,"_CLEAR_BOUNTY_TARGET",2},
{0x0E9057A9DA78D0F8ULL,"_CLEAR_DEADEYE_AURA_EFFECT_INTENSITY",16},
{0xE5D3EB37ABC1EB03ULL,"_CLEAR_PED_EAGLE_EYE_TRAILS_FOR_PLAYER",2},
{0xC67A4910425F11F1ULL,"_DISABLE_PLAYER_INTERACTIVE_FOCUS_PRESET",30},
{0xBC02B3D151D3859FULL,"_EAGLE_EYE_ADD_FOCUS_SKILL",28},
{0xA62BBAAE67A05BB0ULL,"_EAGLE_EYE_ARE_ALL_TRAILS_HIDDEN",2},
{0x1DA5C5B0923E1B85ULL,"_EAGLE_EYE_CAN_PLAYER_FOCUS_ON_TRACK",2},
{0x40AB73092C95B5F5ULL,"_EAGLE_EYE_DISABLE_TRACKING_TRAIL",205},
{0x3813E11A378958A5ULL,"_EAGLE_EYE_GET_TRACKED_PED_ID",2},
{0xDC5E09D012D759C4ULL,"_EAGLE_EYE_REMOVE_PARTICLE_FX_FROM_ENTITY",207},
{0x2C41D93F550D5E37ULL,"_EAGLE_EYE_SET_COLOR",208},
{0x907B16B3834C69E2ULL,"_EAGLE_EYE_SET_CUSTOM_DISTANCE",210},
{0xE0D6C2A146A5C993ULL,"_EAGLE_EYE_SET_DRAIN_RATE_MODIFIER",8},
{0x2AF423D6ECB2C485ULL,"_EAGLE_EYE_SET_FOCUS_ON_ASSOCIATED_CLUE_TRAIL",53},
{0x330CA55A3647FA1CULL,"_EAGLE_EYE_SET_HIDE_ALL_TRAILS",10},
{0x6ECFC621A168424CULL,"_EAGLE_EYE_SET_PARTICLE_FX_TO_ENTITY",206},
{0xCE285A4413B00B7FULL,"_EAGLE_EYE_SET_PLUS_FLAG_DISABLED",10},
{0x22C8B10802301381ULL,"_EAGLE_EYE_SET_RANGE",8},
{0xDFC85C5199045026ULL,"_EAGLE_EYE_SET_TRACKING_UPGRADE",8},
{0x6FA957D1B55941C1ULL,"_EAGLE_EYE_SET_TRACKING_UPGRADE_2",8},
{0x95EE1DEE1DCD9070ULL,"_ENABLE_CUSTOM_DEADEYE_ABILITY",10},
{0xA63FCAD3A6FEC6D2ULL,"_ENABLE_EAGLEEYE",10},
{0xE5A3DD2FF84E1A4BULL,"_FORCE_REST_SCENARIO",6},
{0x5B6193813E03E4E9ULL,"_FORMAT_PLAYER_NAME_STRING",14},
{0x46FA0AE18F4C7FA9ULL,"_GET_ACTIVE_HORSE_FOR_PLAYER",2},
{0x2E78D822208E740AULL,"_GET_AI_PLAYER_DEFENSE_MODIFIER_AGAINST_AI",2},
{0x8E84119A23C16623ULL,"_GET_CONSTRUCTED_DISCOVERED_CHARACTER_NAME",100},
{0xE92261BD28C0878FULL,"_GET_DEADEYE_ABILITY_DEPLETION_DELAY",2},
{0xCCE7C695C164C35FULL,"_GET_DEADEYE_ABILITY_LEVEL",2},
{0x0772F87D7B07719AULL,"_GET_HAS_PLAYER_DISCOVERED_CHARACTER_NAME_SP",101},
{0x32348719DCED2969ULL,"_GET_IS_DEADEYE_TAGGING_ENABLED",2},
{0x27AD7162D3FED01EULL,"_GET_NUM_DEADEYE_MARKS_ON_PED",29},
{0xCCD9B77F70D31C9DULL,"_GET_NUM_MARKED_DEADEYE_TARGETS",2},
{0x1A6E84F13C952094ULL,"_GET_PEDS_IN_COMBAT_WITH_RECENTLY",197},
{0xDF66A37936D5F3D9ULL,"_GET_PLAYER_CACHED_DEAD_EYE_AMOUNT",2},
{0xA81D24AE0AF99A5EULL,"_GET_PLAYER_DEAD_EYE",2},
{0x3A6AE4EEE30370FEULL,"_GET_PLAYER_DEAD_EYE_METER_LEVEL",10},
{0x7AE93C45EC14A166ULL,"_GET_PLAYER_FREE_AIM_CLOSEST_ENTITY",52},
{0x3DAABE78A23694BCULL,"_GET_PLAYER_FREE_AIM_COORDS",189},
{0x0317C947D062854EULL,"_GET_PLAYER_HEALTH",2},
{0x22CD23BB0C45E0CDULL,"_GET_PLAYER_HEALTH_RECHARGE_MULTIPLIER",2},
{0x5CA6BBD4A7D8145EULL,"_GET_PLAYER_HUNTING_WAGON",2},
{0xBEA3A6E5F5F79A6FULL,"_GET_PLAYER_INTERACTION_AIM_ENTITY",52},
{0x592F58BC4D2A2CF3ULL,"_GET_PLAYER_MAX_DEAD_EYE",61},
{0x054473164C012699ULL,"_GET_PLAYER_MOOD",2},
{0xE631EAF35828FA67ULL,"_GET_PLAYER_MOUNT_IS_SPRINTING_ON_ROAD",2},
{0xAD03B03737CE6810ULL,"_GET_PLAYER_OWNER_OF_MOUNT",19},
{0x7C803BDC8343228DULL,"_GET_PLAYER_OWNER_OF_VEHICLE",79},
{0x5EBE38A20BC51C27ULL,"_GET_PLAYER_PED_2",2},
{0x811A748B1BE231BAULL,"_GET_PLAYER_REQUIRED_DEAD_EYE_AMOUNT",2},
{0xFE691E89C08937B6ULL,"_GET_PLAYER_RESET_FLAG",16},
{0xAB3773E7AA1E9DCCULL,"_GET_PLAYER_SPECIAL_ABILITY_MULTIPLIER",2},
{0x0FF421E467373FCFULL,"_GET_PLAYER_STAMINA",2},
{0x68A0389E0718AC8FULL,"_GET_PLAYER_STAMINA_DEPLETION_MULTIPLIER",2},
{0x617D3494AD58200FULL,"_GET_PLAYER_STAMINA_RECHARGE_MULTIPLIER",2},
{0xEA8F168A76A0B9BCULL,"_GET_PLAYER_UI_PROMPT_FOR_PED_IS_ENABLED",187},
{0x6614F9039BD31931ULL,"_GET_PLAYER_UI_PROMPT_IS_DISABLED",91},
{0xFE0304050261442CULL,"_GET_PLAYER_WEAPON_DAMAGE",97},
{0xB48050D326E9A2F3ULL,"_GET_SADDLE_HORSE_FOR_PLAYER",2},
{0xD3F7445CEA2E5035ULL,"_GET_TEMP_PLAYER_HORSE",2},
{0xB9050A97594C8832ULL,"_GET_VEHICLE_OWNED_BY_PLAYER",2},
{0xA82964B9D8D6A983ULL,"_GET_WANTED_LEVEL_MULTIPLIER",0},
{0x72AD59F7B7FB6E24ULL,"_HAS_PLAYER_DAMAGED_RECENTLY_ATTACKED_PED",16},
{0x8A0643B0B4CA276BULL,"_IS_DEADEYE_ABILITY_LOCKED",16},
{0x0E6846476906C9DDULL,"_IS_EAGLE_EYE_REGISTERED_FOR_ENTITY",53},
{0xE24C64D9ADED2EF5ULL,"_IS_PLAYER_FOLLOWING_TARGET",29},
{0x1A51BFE60708E482ULL,"_IS_PLAYER_FREE_FOCUSING",2},
{0x04D7F33640662FA2ULL,"_IS_PLAYER_IN_SCOPE",2},
{0x2009F8AB7A5E9D6DULL,"_IS_PLAYER_LOCKED_ON_ENTITY_ON_HORSE",2},
{0x45AB66D02B601FA7ULL,"_IS_SECONDARY_SPECIAL_ABILITY_ACTIVE",2},
{0xE022CC1B545F1D9FULL,"_IS_SECONDARY_SPECIAL_ABILITY_ENABLED",2},
{0xB16223CB7DA965F0ULL,"_IS_SPECIAL_ABILITY_ACTIVE",2},
{0xDE6C85975F9D4894ULL,"_IS_SPECIAL_ABILITY_ENABLED",2},
{0x28A13BF6B05C3D83ULL,"_MODIFY_INFINITE_TRAIL_VISION",10},
{0xFB0E622B401884D3ULL,"_MODIFY_PLAYER_DISCOVERED_CHARACTER_NAME_MP_SET_UNDISCO VERED",4},
{0x0751D461F06E41CEULL,"_MODIFY_PLAYER_UI_PROMPT",185},
{0xA3DB37EDF9A74635ULL,"_MODIFY_PLAYER_UI_PROMPT_FOR_PED",186},
{0x0760D6F70EBCC05CULL,"_NETWORK_HAS_PLAYER_VALID_PED",2},
{0x543DFE14BE720027ULL,"_REGISTER_EAGLE_EYE_FOR_ENTITY",92},
{0xAC67098A1E54ABB0ULL,"_REGISTER_EAGLE_EYE_TRAILS_FOR_ENTITY",98},
{0x0C6B89876262A99DULL,"_REMOVE_PLAYER_AS_FOLLOW_TARGET",29},
{0xE910932F4B30BE23ULL,"_RESET_DEADEYE_AURA_EFFECT",2},
{0x1710BC33CFB83634ULL,"_SECONDARY_SPECIAL_ABILITY_SET_ACTIVE",2},
{0x64FF4BF9AF59E139ULL,"_SECONDARY_SPECIAL_ABILITY_SET_DISABLED",10},
{0x914071FF93AF2692ULL,"_SET_AI_PLAYER_DEFENSE_MODIFIER_AGAINST_AI",8},
{0x6ADF821FBF21920EULL,"_SET_BOUNTY_TARGET",51},
{0xBE0C524970892D41ULL,"_SET_BOW_DRAW_REDUCTION_TIME_IN_DEADEYE",8},
{0xFE7C9CF376D23342ULL,"_SET_BOW_STAMINA_DRAIN_SPEED",8},
{0x7761A30432C91297ULL,"_SET_DAMAGE_CLOSE_DISTANCE_BONUS",66},
{0x5006C36652D6EC56ULL,"_SET_DAMAGE_CLOSE_DISTANCE_BONUS_TOTAL",8},
{0xED591CB17C8BA216ULL,"_SET_DAMAGE_FAR_DISTANCE_BONUS",66},
{0x1F0E3A4434565F8FULL,"_SET_DAMAGE_FAR_DISTANCE_BONUS_TOTAL",8},
{0x870634493CB4372CULL,"_SET_DEADEYE_ABILITY_DEPLETION_DELAY",8},
{0xF0FE8E790BFEB5BBULL,"_SET_DEADEYE_ABILITY_LEVEL",16},
{0x2797B8D66DD0EBB8ULL,"_SET_DEADEYE_ABILITY_LOCKED",35},
{0x2B12B6FC8B8772ABULL,"_SET_DEADEYE_ENTITY_AURA_EFFECT",16},
{0x131E294EF60160DFULL,"_SET_DEADEYE_ENTITY_AURA_EFFECT_INTENSITY",204},
{0x83FCD6921FC8FD05ULL,"_SET_DEADEYE_TAGGING_CONFIG",16},
{0x6B5DDFB967E5073DULL,"_SET_DEADEYE_TAGGING_ENABLED",10},
{0x8674D138391FFB1BULL,"_SET_DISABLE_PLAYER_WANTED_LEVEL",10},
{0x7146CF430965927CULL,"_SET_LOCAL_PLAYER_PERSONA_ABILITY_FLAG",34},
{0x5F8E0303C229C84BULL,"_SET_LOCKON_FOCUS_FIRE_VFX",30},
{0xEA6DE0CD15AECBE2ULL,"_SET_MAX_WANTED_LEVEL_2",1},
{0x5B9813ECF7633FE8ULL,"_SET_MOUNT_PROMPT_DISABLED",6},
{0x8FBF9EDB378CCB8CULL,"_SET_PED_ACTIVE_PLAYER_HORSE",29},
{0xD2CB0FB0FDCB473DULL,"_SET_PED_AS_SADDLE_HORSE_FOR_PLAYER",29},
{0xCFFC3ECCD7A5CCEBULL,"_SET_PLAYER_AIM_WEAPON",99},
{0x39363DFD04E91496ULL,"_SET_PLAYER_CAN_MERCY_KILL",10},
{0xD1A70C1E8D1031FEULL,"_SET_PLAYER_CAN_PICKUP_ABILITY",10},
{0xACA45DDCEF6071C4ULL,"_SET_PLAYER_CAN_PICKUP_HAT",10},
{0xCBB54CC7FFFFAB86ULL,"_SET_PLAYER_COOPERATE_PROMPT_THIS_FRAME",193},
{0x78B3D19AF6391A55ULL,"_SET_PLAYER_DAMAGE_INFO_OVERRIDE",30},
{0x768E81AE285A4B67ULL,"_SET_PLAYER_DEAD_EYE_AURA_BY_HASH",97},
{0x497A6539BB0E8787ULL,"_SET_PLAYER_DEFENSE_MODIFIER",66},
{0x93F499CAE53FCD05ULL,"_SET_PLAYER_DEFENSE_TYPE_MODIFIER",202},
{0x2D3ACE3DE0A2B622ULL,"_SET_PLAYER_EXPLOSIVE_WEAPON_DAMAGE_MODIFIER",8},
{0x7C32191D9FB2BDEAULL,"_SET_PLAYER_HAS_DISCOVERED_CHARACTER_NAME_MP",4},
{0x946D46CD6DFB9742ULL,"_SET_PLAYER_HAS_DISCOVERED_CHARACTER_NAME_SP",101},
{0xA0C683284DF027C7ULL,"_SET_PLAYER_HAT_ACCESS",35},
{0x535ED4605F89AB6EULL,"_SET_PLAYER_HEALTH_RECHARGE_TIME_MODIFIER",8},
{0x6A4404BDFA62CE2CULL,"_SET_PLAYER_HUNTING_WAGON",65},
{0x98CD760DE43B612EULL,"_SET_PLAYER_INTERACTION_NEGATIVE_RESPONSE",30},
{0xC6366A585659D15CULL,"_SET_PLAYER_INTERACTION_POSITIVE_RESPONSE",30},
{0x19B4F71703902238ULL,"_SET_PLAYER_IN_VEHICLE_TARGETING_MODE",1},
{0x43F50A7CD2482156ULL,"_SET_PLAYER_LASSO_DAMAGE_PER_SECOND",8},
{0x4EA69188FBCE6A7DULL,"_SET_PLAYER_LOCAL_ACCURACY_FLOOR_MODIFIER",8},
{0x292F0B6EDC82E3A4ULL,"_SET_PLAYER_MANAGE_BUFF_SUPER_JUMP",8},
{0xE133C1EC5300F740ULL,"_SET_PLAYER_MAX_AMMO_OVERRIDE_FOR_AMMO_TYPE",99},
{0x39BED552DB46FFA9ULL,"_SET_PLAYER_MOOD",16},
{0xDF93973251FB2CA5ULL,"_SET_PLAYER_MOUNT_STATE_ACTIVE",10},
{0xE6D4E435B56D5BD0ULL,"_SET_PLAYER_OWNS_MOUNT",29},
{0xD0E02AA618020D17ULL,"_SET_PLAYER_OWNS_VEHICLE",65},
{0x06C3DB00B69D5435ULL,"_SET_PLAYER_PROMPT_LEAVE_TEXT",30},
{0x0FAF95D71ED67ADEULL,"_SET_PLAYER_PROMPT_MELEE_TEXT",30},
{0x988C9045531B9FCEULL,"_SET_PLAYER_PROMPT_SIT_TEXT",30},
{0xDEE80FEDFDD43C9BULL,"_SET_PLAYER_REMOTE_ACCURACY_FLOOR_MODIFIER",8},
{0x9F9A829C6751F3C7ULL,"_SET_PLAYER_RESET_FLAG",35},
{0xBBADFB5E5E5766FBULL,"_SET_PLAYER_STAMINA_SPRINT_DEPLETION_MULTIPLIER",8},
{0x967FF5BC0CFE6D26ULL,"_SET_PLAYER_TOTAL_ACCURACY_MODIFIER",8},
{0xAF341032E97FB061ULL,"_SET_PLAYER_TRAMPLE_DAMAGE_MODIFIER",8},
{0x59F0AFF3E0A1B019ULL,"_SET_PLAYER_WEAPON_GROUP_AS_INSTANT_KILL",90},
{0xFC79DCC94D0A5897ULL,"_SET_PLAYER_WEAPON_GROUP_DAMAGE_MODIFIER",67},
{0xB427911EA6DFFEF3ULL,"_SET_RECEIVED_DAMAGE_TAKEN_ON_HORSEBACK_MODIFIER",8},
{0xDC68829BB3F37023ULL,"_SET_SHOW_INFO_CARD",10},
{0xAE4BCC79C587EBBFULL,"_SET_SPECIAL_ABILITY_ACTIVATION_COST",96},
{0xC0B1C05B313693D1ULL,"_SET_SPECIAL_ABILITY_DISABLE_TIMER",8},
{0xB783F75940B23014ULL,"_SET_SPECIAL_ABILITY_DURATION_COST",8},
{0x5A498FCA232F71E1ULL,"_SET_SPECIAL_ABILITY_MULTIPLIER",8},
{0x00BA333DA05ADC23ULL,"_SET_SPECIAL_ABILITY_TYPE",16},
{0x0E1DB1F8F5B561DCULL,"_SET_USED_ITEM_EFFECT",200},
{0x39D8D7082BC34B72ULL,"_SET_WANTED_COOLDOWN",1},
{0x11A7FF918EF6BC66ULL,"_SET_WEAPON_DEGRADATION_MODIFIER",8},
{0x00EB5A760638DB55ULL,"_SET_WEAPON_DRAW_SPEED",67},
{0x200114E99552462BULL,"_SPECIAL_ABILITY_DRAIN_BY_AMOUNT",199},
{0x029884FB65821B07ULL,"_SPECIAL_ABILITY_GET_AMOUNT_CACHED",2},
{0x51345AE20F22C261ULL,"_SPECIAL_ABILITY_RESTORE_BY_AMOUNT",95},
{0x2498035289B5688FULL,"_SPECIAL_ABILITY_RESTORE_OUTER_RING",8},
{0xBBA140062B15A8ACULL,"_SPECIAL_ABILITY_SET_ACTIVATE",2},
{0xAE637BB8EF017875ULL,"_SPECIAL_ABILITY_SET_DISABLED",10},
{0xC0B21F235C02139CULL,"_SPECIAL_ABILITY_SET_EAGLE_EYE_DISABLED",2},
{0x1D77B47AFA584E90ULL,"_SPECIAL_ABILITY_START_RESTORE",35},
{0x9DAE1380CC5C6451ULL,"_UNREGISTER_EAGLE_EYE_FOR_ENTITY",53},
{0x9A957912CE2EABD1ULL,"_UNREGISTER_EAGLE_EYE_TRAILS_FOR_ENTITY",98},
/*STATS*/
{0x025E98E317652CDDULL,0,1},
{0x0FEE2561120F3333ULL,0,7},
{0x218F7710A139D012ULL,0,0},
{0x302E71C1D9EE75B9ULL,0,226},
{0x378D3B1B11D9385BULL,0,1},
{0x3AEABAE3F3C7600CULL,0,0},
{0x3EB2791A1FBC8A42ULL,0,11},
{0x3F6FD87D2030ADC6ULL,0,0},
{0x4DAC398297981B87ULL,0,1},
{0x4E463A3CDEFFFE96ULL,0,0},
{0x4F2D5FA23DB992DEULL,0,0},
{0x4FCBCC0584CD08E9ULL,0,4},
{0x6123E2832C34243DULL,0,27},
{0x8312F09C56149A8AULL,0,4},
{0x8BA3D7B1E83EF803ULL,0,4},
{0x8C889E4CBB4B2356ULL,0,222},
{0x91A4F58E01ED5E4CULL,0,25},
{0x99230691875FC218ULL,0,228},
{0x9D0F5D2E1951CD84ULL,0,0},
{0xA2E2BEA4E83F6270ULL,0,4},
{0xA59590050F80FF2EULL,0,221},
{0xA596890CF55B5095ULL,0,68},
{0xB112B9262EC29C20ULL,0,11},
{0xB5E2EDA2135E0FA1ULL,0,55},
{0xBE66B26B6529E943ULL,0,224},
{0xCA1F0B5103936891ULL,0,4},
{0xCA41E86545413B5BULL,0,36},
{0xD64DBC8B0424135FULL,0,103},
{0xDA26263C07CCE9C2ULL,0,1},
{0xDDBD560745B1EE98ULL,0,229},
{0xDF95DF488A645CE7ULL,0,0},
{0xE141F6B40B1E3683ULL,0,102},
{0xE5A680A5D8B1F687ULL,0,1},
{0xF21A5D66874FCEDDULL,0,104},
{0xF2B5ABDE09958689ULL,0,225},
{0xF8181B5EF156862CULL,0,19},
{0x808712E428F697B8ULL,"CHAL_ACHIEVEMENT_GET_PROGRESS_INT",9},
{0x77B97A827739D434ULL,"CHAL_ACHIEVEMENT_IS_COMPLETE",9},
{0x86922D8C02FB7703ULL,"CHAL_ADD_GOAL_PROGRESS_FLOAT",86},
{0x86922D8C02FB7705ULL,"CHAL_ADD_GOAL_PROGRESS_FLOAT_BY_SCORE_ID",63},
{0xDDBD560745B1EE9AULL,"CHAL_ADD_GOAL_PROGRESS_INT",44},
{0xDDBD560745B1EE9CULL,"CHAL_ADD_GOAL_PROGRESS_INT_BY_SCORE_ID",11},
{0x58CB53DB63F84DEAULL,"CHAL_GET_MAX_RANKS",4},
{0x58CB53DB63F84DE9ULL,"CHAL_GET_NUM_RANKS_COMPLETED",4},
{0x04DAC3929796EB87ULL,"CHAL_IS_GOAL_ACTIVE",9},
{0x97E18E7C098626DEULL,"CHAL_MISSION_ADD_GOAL_PROGRESS_INT",44},
{0x0B0576DD3A75E58DULL,"CHAL_MISSION_GET_NUM_GOALS",4},
{0xA785A52B59B7E7B2ULL,"CHAL_MISSION_GET_NUM_GOALS_COMPLETE",4},
{0xC0BB774787BBF301ULL,"CHAL_MISSION_IS_GOAL_COMPLETE",9},
{0x4ABF7E4DB6279E8FULL,"CHAL_NET_START_CHAL",4},
{0xC3FCB47344DCB638ULL,"CHAL_NET_START_GOAL",9},
{0x43B0163154A50C86ULL,"CHAL_NET_STOP_CHAL",4},
{0x00CE6A93324A590BULL,"CHAL_NET_STOP_GOAL",9},
{0xF63DF9EE16393343ULL,"CHAL_SET_GOAL_DISABLED",87},
{0xDDBD560745B1EE9BULL,"CHAL_SET_GOAL_PROGRESS_INT",44},
{0xB2A38826E5886E83ULL,"STATSTRACKER_DEED_STARTED",70},
{0x01F4D242765C6B24ULL,"STATSTRACKER_IS_INITIALIZED",4},
{0x6B1044FDC2B09101ULL,"STAT_ADD_BOUNTY_TARGET",69},
{0x262EF7CF49CF1EB9ULL,"STAT_BOUNTY_CAPTURED",21},
{0xB22F05732F72F70CULL,"STAT_BOUNTY_ESCAPED",19},
{0x11B5E6D2AE73F48FULL,"STAT_ID_GET_BOOL",217},
{0x8B0FACEFC36C824CULL,"STAT_ID_GET_DATE",23},
{0xD7AE6C9C9C6AC54DULL,"STAT_ID_GET_FLOAT",216},
{0x767FBC2AC802EF3EULL,"STAT_ID_GET_INT",76},
{0xC48FE1971C9743FFULL,"STAT_ID_IS_VALID",7},
{0x3B5107353267D7A1ULL,"STAT_ID_SET_BOOL",214},
{0x1FAE9B2FAA2DFE06ULL,"STAT_ID_SET_DATE",22},
{0x481BDF6A10C5EF68ULL,"STAT_ID_SET_FLOAT",213},
{0x05060A54834F2382ULL,"STAT_ID_SET_GXT_LABEL",215},
{0xA4DDF5DF95E65EEEULL,"STAT_ID_SET_INT",212},
{0x34B22DE38477EDB4ULL,"STAT_ID_SET_TO_POSSE_ID",7},
{0x4D31051A4CA83787ULL,"STAT_PHOTOGRAPH_TAKEN",223},
{0xCD0D69C65BB0E8B9ULL,"STAT_REGISTER_LEGENDARY_ANIMAL_DEED",4},
{0xBA61BA6205A3F5A8ULL,"WEEKLY_COLLECTIBLE_GET_ITEM_IN_SET",230},
{0x610783F646894D25ULL,"WEEKLY_COLLECTIBLE_GET_ITEM_SET_BUY_AWARD",11},
{0xBFFA88522FF0F730ULL,"WEEKLY_COLLECTIBLE_GET_ITEM_SET_LABEL",11},
{0x7D675C9DDDB365BEULL,"WEEKLY_COLLECTIBLE_GET_NUM_ITEMS_IN_SET",11},
{0x8F5317729F791D10ULL,"WEEKLY_COLLECTIBLE_GET_NUM_SETS",4},
{0xD5910ECF81A2278CULL,"_STATSTRACKER_DEED_STATUS",227},
{0x90E9A5DADBABC918ULL,"_STAT_ADD_ANIMAL_SAMPLE_TARGET",4},
{0x1E7384AB5D4F4581ULL,"_STAT_CALCULATE_COOLDOWN",1},
{0x831BF01C56149A8AULL,"_STAT_CARRIED_SATCHEL_ITEM_FROM_PED",19},
{0x7C2ABF6E556B21FCULL,"_STAT_DONATE_INCREMENT_ITEM",220},
{0xBD861AE8A5181ED7ULL,"_STAT_ID_DECREMENT_INT",25},
{0x4A47E38EA3D60939ULL,"_STAT_ID_INCREMENT_FLOAT",102},
{0x6A0184E904CDF25EULL,"_STAT_ID_INCREMENT_INT",25},
{0xDA26263C87CCE9C1ULL,"_STAT_ITEM_FISH_CAUGHT",219},
{0x5420D398A42917FCULL,"_STAT_PHEROMONE_COOLDOWN_LEGENDARY_ANIMAL",218},
/*ITEMDATABASE*/
{0x17721003A66C72BFULL,0,37},
{0x537A0555F62CA01AULL,0,11},
{0x799FCD53358ED5FAULL,0,5},
{0x8870895BA5ED9385ULL,0,37},
{0xC4146375D8A0B374ULL,0,235},
{0x2A610BEE7D341CC4ULL,"ITEMDATABASE_FILLOUT_ITEM_BY_NAME",13},
{0xCF2D360D27FD1ABFULL,"ITEMDATABASE_FILLOUT_ITEM_EFFECT_ID_INFO",13},
{0xFE90ABBCBFDC13B2ULL,"ITEMDATABASE_FILLOUT_ITEM_INFO",13},
{0x4CE753203FA42214ULL,"ITEMDATABASE_IS_BUYABLE_AWARD_VALID",4},
{0x856FF92C57742AE5ULL,"_ITEMDATABASE_CAN_EQUIP_ITEM_ON_CATEGORY",71},
{0x71EFA7999AE79408ULL,"_ITEMDATABASE_CREATE_ITEM_COLLECTION",232},
{0x99C6EA66DFE73757ULL,"_ITEMDATABASE_DOES_BUNDLE_HAVE_TAG",71},
{0xFF5FB5605AD56856ULL,"_ITEMDATABASE_DOES_ITEM_HAVE_TAG",71},
{0x74F7928816E4E181ULL,"_ITEMDATABASE_FILLOUT_ACQUIRE_COST",37},
{0xF27F01BBF5ACD3F3ULL,"_ITEMDATABASE_FILLOUT_AWARD_ACQUIRE_COST",46},
{0x121D2005DD64496BULL,"_ITEMDATABASE_FILLOUT_AWARD_ITEM_INFO",55},
{0x8D029948CA29409BULL,"_ITEMDATABASE_FILLOUT_AWARD_UNLOCK_FLAG",32},
{0xB542632693D53408ULL,"_ITEMDATABASE_FILLOUT_BUNDLE",46},
{0x74C3B1093728D263ULL,"_ITEMDATABASE_FILLOUT_BUNDLE_UI_DATA",13},
{0xB52E20F6767A09A2ULL,"_ITEMDATABASE_FILLOUT_BUY_AWARD_ACQUIRE_COSTS",105},
{0xF8D09EF8CE61D7BFULL,"_ITEMDATABASE_FILLOUT_BUY_AWARD_UI_DATA",13},
{0xAD73B614DF26CF8AULL,"_ITEMDATABASE_FILLOUT_ITEM",46},
{0x9379BE60DC55BBE6ULL,"_ITEMDATABASE_FILLOUT_ITEM_EFFECT_IDS",13},
{0x60614A0AB580A2B5ULL,"_ITEMDATABASE_FILLOUT_MODIFIER",32},
{0x40C5D95818823C94ULL,"_ITEMDATABASE_FILLOUT_PRICE_MODIFIER_BY_KEY",13},
{0x4776EFD78F75C23FULL,"_ITEMDATABASE_FILLOUT_SATCHEL_DATA",231},
{0x7A62A2EEDE1C3766ULL,"_ITEMDATABASE_FILLOUT_SELL_PRICE",37},
{0x5A11D6EEA17165B0ULL,"_ITEMDATABASE_FILLOUT_TAG_DATA",105},
{0xB86F7CC2DC67AC60ULL,"_ITEMDATABASE_FILLOUT_UI_DATA",13},
{0x6772A83C67A25775ULL,"_ITEMDATABASE_GET_ACQUIRE_COST",32},
{0x01FDDAD392D04144ULL,"_ITEMDATABASE_GET_ACQUIRE_COSTS_COUNT",4},
{0xDEE7B3C76ED664BEULL,"_ITEMDATABASE_GET_ACQUIRE_COSTS_COUNT_FROM_COST_TYPE",9
},
{0x1FC25AEB5F76B38DULL,"_ITEMDATABASE_GET_AWARD_ACQUIRE_COST",32},
{0x12DF9C58201DD19AULL,"_ITEMDATABASE_GET_AWARD_ACQUIRE_COST_COUNT",4},
{0xF540239F9937033BULL,"_ITEMDATABASE_GET_AWARD_ACQUIRE_COST_COUNT_FROM_COST_TY PE",9},
{0xE81D0378A384E755ULL,"_ITEMDATABASE_GET_AWARD_COST_MODIFIERS",13},
{0xD076DB9B96FAADF1ULL,"_ITEMDATABASE_GET_AWARD_INFO",13},
{0x3FAA928A79591761ULL,"_ITEMDATABASE_GET_AWARD_ITEM_COUNT",4},
{0x48229CE0C7938237ULL,"_ITEMDATABASE_GET_AWARD_UNLOCK_FLAG_COUNT",4},
{0x3A0B667ABFF87F6EULL,"_ITEMDATABASE_GET_BUNDLE_ACQUIRE_COST",32},
{0x7A35A72A692BE9DBULL,"_ITEMDATABASE_GET_BUNDLE_ACQUIRE_COSTS_COUNT",4},
{0x388088BFF3681189ULL,"_ITEMDATABASE_GET_BUNDLE_ACQUIRE_COSTS_COUNT_FROM_COST"
,9},
{0xA97EE5E4589FCF5AULL,"_ITEMDATABASE_GET_BUNDLE_ACQUIRE_COST_MODIFIERS",13},
{0x891A45960B6B768AULL,"_ITEMDATABASE_GET_BUNDLE_ID",4},
{0x3332695B01015DF9ULL,"_ITEMDATABASE_GET_BUNDLE_ITEM_COUNT",26},
{0x5D48A77E4B668B57ULL,"_ITEMDATABASE_GET_BUNDLE_ITEM_INFO",234},
{0xAA29A5F13B2C20B2ULL,"_ITEMDATABASE_GET_CATALOG_ITEM_CATEGORY_PATHSET",9},
{0xD389A2549C4EFB30ULL,"_ITEMDATABASE_GET_COLLECTION_SIZE",1},
{0x8750F69A720C2E41ULL,"_ITEMDATABASE_GET_COMPONENT_ITEM",233},
{0x2970D1D6BFCF9B46ULL,"_ITEMDATABASE_GET_FITS_SLOT_COUNT",4},
{0x77210C146CED5261ULL,"_ITEMDATABASE_GET_FITS_SLOT_INFO",55},
{0x44915068579D7710ULL,"_ITEMDATABASE_GET_HAS_SLOT_COUNT",4},
{0x8A9BD0DB7E8376CFULL,"_ITEMDATABASE_GET_HAS_SLOT_INFO",55},
{0xF4452CE83118C738ULL,"_ITEMDATABASE_GET_ITEM_PATHSET",9},
{0x4EB37AAB79AB0C48ULL,"_ITEMDATABASE_GET_ITEM_PRICE_MODIFIERS",13},
{0x6111B8F9413F413AULL,"_ITEMDATABASE_GET_ITEM_TAG_TYPE",9},
{0xCB92EC9C004732B4ULL,"_ITEMDATABASE_GET_MODIFIED_PRICE",11},
{0x5AAAF40E9B224F5EULL,"_ITEMDATABASE_GET_NUMBER_OF_MODIFIED_PRICES",4},
{0x1289D8315235856DULL,"_ITEMDATABASE_GET_NUMBER_OF_MODIFIERS",4},
{0xEF254F1A4C08B7E6ULL,"_ITEMDATABASE_GET_PRIORITY_ACCESS_AWARD",4},
{0xC568B1A0F17C7025ULL,"_ITEMDATABASE_GET_SHOP_INVENTORIES_ITEMS_COUNT",4},
{0x4A79B41B4EB91F4EULL,"_ITEMDATABASE_GET_SHOP_INVENTORIES_ITEM_INFO",32},
{0xCFB06801F5099B25ULL,"_ITEMDATABASE_GET_SHOP_INVENTORIES_ITEM_INFO_BY_KEY",37
},
{0x76C752D788A76813ULL,"_ITEMDATABASE_GET_SHOP_INVENTORIES_REQUIREMENT_GROUP_IN FO",46},
{0xE0EA5C031AE5539FULL,"_ITEMDATABASE_GET_SHOP_INVENTORIES_REQUIREMENT_INFO",236},
{0x66A6D76B6BB999B4ULL,"_ITEMDATABASE_GET_SHOP_LAYOUT_INFO",13},
{0xD66114469978B55BULL,"_ITEMDATABASE_GET_SHOP_LAYOUT_MENU_INFO_BY_ID",37},
{0xF04247092F193B75ULL,"_ITEMDATABASE_GET_SHOP_LAYOUT_MENU_INFO_BY_INDEX",46},
{0x9A60570657A7B635ULL,"_ITEMDATABASE_GET_SHOP_LAYOUT_MENU_PAGE_KEY",237},
{0xDBEADA0DF5F9AB9FULL,"_ITEMDATABASE_GET_SHOP_LAYOUT_PAGE_INFO_BY_INDEX",32},
{0xB347C100DF0C9B7FULL,"_ITEMDATABASE_GET_SHOP_LAYOUT_PAGE_INFO_BY_KEY",37},
{0xF32BEF578B3DBAE8ULL,"_ITEMDATABASE_GET_SHOP_LAYOUT_PAGE_ITEM_KEY",238},
{0x86FCB565CCA0CFA7ULL,"_ITEMDATABASE_GET_SHOP_LAYOUT_ROOT_MENU_INFO",32},
{0x4308812A6E9CA62EULL,"_ITEMDATABASE_IS_BUNDLE_VALID",11},
{0x337F88E3A063995EULL,"_ITEMDATABASE_IS_INTRINSIC_ITEM",4},
{0x6D5D51B188333FD1ULL,"_ITEMDATABASE_IS_KEY_VALID",11},
{0x337F88E3A063995FULL,"_ITEMDATABASE_IS_OVERPOWERED_ITEM",4},
{0x00B9507D8E1D8716ULL,"_ITEMDATABASE_IS_SHOP_KEY_VALID",4},
{0x3AFE5182C45A84F6ULL,"_ITEMDATABASE_IS_SHOP_LAYOUT_KEY_VALID",4},
{0xCEC6A41E8910486AULL,"_ITEMDATABASE_LOCALIZATION_GET_NUM_LABEL_TYPES",3},
{0x49885D82A13EEAEAULL,"_ITEMDATABASE_LOCALIZATION_GET_NUM_VALUES",5},
{0xCABF5D41D0073D4AULL,"_ITEMDATABASE_LOCALIZATION_GET_TYPE",5},
{0x9AE5610FDCED6EA7ULL,"_ITEMDATABASE_LOCALIZATION_GET_VALUE",56},
{0xCBB7B6EDFA933ADEULL,"_ITEMDATABASE_RELEASE_ITEM_COLLECTION",1},
/*DATABINDING*/
{0x02B21B6BEEDD83CCULL,0,11},
{0x05AC9E1E02975AFBULL,0,110},
{0x1919D59E60FD516EULL,0,50},
{0x294AF5323F44B053ULL,0,38},
{0x3BF0767CF33FCC88ULL,0,4},
{0x422179C7F6AD9304ULL,0,64},
{0x6329C34BEE5BFF4BULL,0,33},
{0x7FC60C94C83C5CD7ULL,0,109},
{0xB138CA787F3DD858ULL,0,38},
{0xBFC83DA249BEFCC9ULL,0,56},
{0xC900CEC8A172375BULL,0,114},
{0xD48993A61938C64DULL,0,24},
{0xE6AAB897120492D6ULL,0,24},
{0xE6AAB897120492D7ULL,0,38},
{0xF47E33F8D2523825ULL,0,20},
{0x1E7130793AAAAB8DULL,"DATABINDING_IS_ENTRY_VALID",4},
{0x570784D782597512ULL,"DATABINDING_READ_INT",3},
{0x4FF713B2F17A391EULL,"DATABINDING_WRITE_STRING_FROM_PARENT",112},
{0x58BAA5F635DA2FF4ULL,"_DATABINDING_ADD_DATA_BOOL",108},
{0xBC95D3AE2ECA70D6ULL,"_DATABINDING_ADD_DATA_BOOL_BY_HASH",240},
{0x37BB86A751148A6AULL,"_DATABINDING_ADD_DATA_BOOL_FROM_PATH",107},
{0xEB4F9A3537EEABCDULL,"_DATABINDING_ADD_DATA_CONTAINER",106},
{0x98BB14345BB68257ULL,"_DATABINDING_ADD_DATA_CONTAINER_BY_HASH",33},
{0x0C827D175F1292F4ULL,"_DATABINDING_ADD_DATA_CONTAINER_FROM_PATH",45},
{0xD7DB94AB78E8EBE4ULL,"_DATABINDING_ADD_DATA_CONTAINER_FROM_PATH_BY_HASH",239}
,
{0x5154228273ADB9A6ULL,"_DATABINDING_ADD_DATA_FLOAT",110},
{0x7D0F2014DB28DD00ULL,"_DATABINDING_ADD_DATA_GANG_ID",38},
{0x8538F1205D60ECA6ULL,"_DATABINDING_ADD_DATA_HASH",72},
{0x8E173DFB041993C6ULL,"_DATABINDING_ADD_DATA_HASH_BY_HASH",104},
{0x307A3247C5457BDEULL,"_DATABINDING_ADD_DATA_INT",72},
{0x267F9527F4350ADEULL,"_DATABINDING_ADD_DATA_INT_BY_HASH",109},
{0x7D0F2014DB28DD01ULL,"_DATABINDING_ADD_DATA_POSSE_ID",38},
{0x617FCA1C5652BBADULL,"_DATABINDING_ADD_DATA_STRING",112},
{0xEAD09E76E22630C3ULL,"_DATABINDING_ADD_DATA_STRING_BY_HASH",111},
{0xA381DE86EE170C4AULL,"_DATABINDING_ADD_DATA_STRING_FROM_PATH",241},
{0x52F5F08278EA5D75ULL,"_DATABINDING_ADD_HASH_ARRAY",24},
{0x1B23E0627BDBFE85ULL,"_DATABINDING_ADD_STRING_ARRAY",24},
{0xFE74FA57E0CE6824ULL,"_DATABINDING_ADD_UI_ITEM_LIST",24},
{0x3C7799283325181BULL,"_DATABINDING_ADD_UI_ITEM_LIST_BY_HASH",33},
{0xDB5B9A474148F699ULL,"_DATABINDING_ADD_UI_ITEM_LIST_FROM_PATH",45},
{0xA1F15C1D03DF802DULL,"_DATABINDING_CLEAR_BINDING_ARRAY",4},
{0xD23F5DE04FE717E2ULL,"_DATABINDING_GET_ARRAY_COUNT",4},
{0x0C827D175F1292F3ULL,"_DATABINDING_GET_DATA_CONTAINER_FROM_CHILD_INDEX",11},
{0x0C827D175F1292F2ULL,"_DATABINDING_GET_DATA_CONTAINER_FROM_PATH",14},
{0xE96D7F9FEFCC105FULL,"_DATABINDING_GET_ITEM_CONTEXT_BY_INDEX",20},
{0xEE97A05C05F16E41ULL,"_DATABINDING_INSERT_UI_ITEM_TO_LIST_FROM_CONTEXT_HASH_A LIAS",113},
{0x5859E970794D92F3ULL,"_DATABINDING_INSERT_UI_ITEM_TO_LIST_FROM_CONTEXT_STRING _ALIAS",242},
{0x5740774F608E4FC8ULL,"_DATABINDING_INSERT_UI_ITEM_TO_LIST_FROM_PATH_STRING_AL IAS",243},
{0x5EEFBD4B6D7CD6EBULL,"_DATABINDING_READ_DATA_BOOL",3},
{0xA8EDE09FE07BD77FULL,"_DATABINDING_READ_DATA_BOOL_FROM_PARENT",24},
{0x4CDC3FDDFAE07EB3ULL,"_DATABINDING_READ_DATA_BOOL_FROM_PARENT_BY_HASH",33},
{0x9B535990B01B62DEULL,"_DATABINDING_READ_DATA_HASH_STRING_FROM_PARENT",24},
{0x1F43BC25A119B252ULL,"_DATABINDING_READ_DATA_HASH_STRING_FROM_PARENT_BY_HASH"
,33},
{0xFFC566A4801F6B40ULL,"_DATABINDING_READ_DATA_INT_FROM_PARENT",24},
{0xB5F668B648EC0970ULL,"_DATABINDING_READ_DATA_INT_FROM_PARENT_BY_HASH",33},
{0x3D290B5FFA7C5151ULL,"_DATABINDING_READ_DATA_STRING",3},
{0x6323AD277C4A2AFBULL,"_DATABINDING_READ_DATA_STRING_FROM_PARENT",24},
{0x5FE444EB67C70AD4ULL,"_DATABINDING_READ_FLOAT",4},
{0x81D7183E7A8ECA72ULL,"_DATABINDING_READ_HASH",4},
{0xF68B1726EAF7B285ULL,"_DATABINDING_REMOVE_BINDING_ARRAY_ITEM_BY_DATA_CONTEXT_ ID",33},
{0x0AE9938D0541F2DAULL,"_DATABINDING_REMOVE_DATA_ENTRY",4},
{0x6318FB3BE37E11B3ULL,"_DATABINDING_REMOVE_UI_ITEM_FROM_LIST_BY_INDEX",11},
{0x0AE7138D0541F2DEULL,"_DATABINDING_SET_TEMPLATED_UI_ITEM_HASH_ALIAS",244},
{0xFE74FA57E0CE6825ULL,"_DATABINDING_SET_TEMPLATED_UI_ITEM_LIST_SIZE",20},
{0xAB888B4B91046770ULL,"_DATABINDING_WRITE_DATA_BOOL",83},
{0xBDFE546E4C2D0E21ULL,"_DATABINDING_WRITE_DATA_BOOL_FROM_PARENT",108},
{0xDF504BECEB15DA93ULL,"_DATABINDING_WRITE_DATA_FLOAT",245},
{0xC70041408E16BE2DULL,"_DATABINDING_WRITE_DATA_GANG_ID",38},
{0xACDEF586BD71B1FDULL,"_DATABINDING_WRITE_DATA_HASH_STRING",33},
{0x0971F04E1EAA7AE8ULL,"_DATABINDING_WRITE_DATA_HASH_STRING_FROM_PARENT",72},
{0x20209529689E0953ULL,"_DATABINDING_WRITE_DATA_HASH_STRING_FROM_PARENT_BY_HASH ",56},
{0x335C3F6B3766B8D9ULL,"_DATABINDING_WRITE_DATA_INT",20},
{0x9EFA98238BA08FC4ULL,"_DATABINDING_WRITE_DATA_INT_FROM_PARENT",114},
{0x9D6E10A41D6ED6ECULL,"_DATABINDING_WRITE_DATA_INT_FROM_PARENT_BY_HASH",56},
{0xC70041408E16BE2EULL,"_DATABINDING_WRITE_DATA_POSSE_ID",38},
{0xAB888B4B91046771ULL,"_DATABINDING_WRITE_DATA_SCRIPT_VARIABLES",18},
{0xE1BD342F2872AEE9ULL,"_DATABINDING_WRITE_DATA_STRING",24},
{0xA3BD6FF95E713EE5ULL,"_DATABINDING_WRITE_STRING_FROM_HASH",111},
{0x37963B56755BFB35ULL,"_VIRTUAL_COLLECTION_EXISTS",3},
{0x6DCBF187221CF73DULL,"_VIRTUAL_COLLECTION_ITEM_ADD",113},
{0x09D95666ED2B5F60ULL,"_VIRTUAL_COLLECTION_RESET",3},
{0x49A8447533308BCFULL,"_VIRTUAL_COLLECTION_SET_INTEREST_INDEX",20},
{0x9DCE9B01A93B58BCULL,"_VIRTUAL_COLLECTION_SET_SIZE",20},
/*INVENTORY*/
{0x0349404A22736740ULL,0,260},
{0x46DB71883EE9D5AFULL,0,268},
{0x6862E4D93F64CF01ULL,0,115},
{0x6968CE7AC32F6788ULL,0,1},
{0x75CFAC49301E134FULL,0,100},
{0x951847CEF3D829FFULL,0,269},
{0x9B4E793B1CB6550AULL,0,0},
{0x9E58207B194488ACULL,0,17},
{0xB1DD74A1F5536622ULL,0,26},
{0xD08685BA892DBFABULL,0,259},
{0xE1F45A67A9F0DCBCULL,0,1},
{0x644CCB76A76CFBD6ULL,"INVENTORY_COPY_MP_INVENTORY_TO_MISSION_INVENTORY",270},
{0xE1F389F03DC83673ULL,"INVENTORY_DISABLE_MISSION_INVENTORY_PICKUPS",0},
{0x033EE4B89F3AC545ULL,"INVENTORY_GET_CHILDREN_IN_SLOT_COUNT",116},
{0x886DFD3E185C8A89ULL,"INVENTORY_GET_GUID_FROM_ITEMID",247},
{0x9700E8EFC4AB9089ULL,"INVENTORY_GET_INVENTORY_ITEM",248},
{0x6452B1D357D81742ULL,"_GET_DEFAULT_ITEM_SLOT_INFO",9},
{0xADDD1E7C0ECF7D95ULL,"_GET_ITEM_ROLE_MAX_LEVEL_COUNT",31},
{0xE80E50BEE276A54AULL,"_GET_ITEM_SLOT_MAX_COUNT",9},
{0xCB5D11F9508A928DULL,"_INVENTORY_ADD_ITEM_WITH_GUID",251},
{0x75CFAC49301E134EULL,"_INVENTORY_APPLY_WEAPON_STATS_TO_ENTRY",267},
{0x0FBBFFC891A97C81ULL,"_INVENTORY_ARE_LOCAL_CHANGES_ALLOWED",1},
{0x4C543D5DFCD2DAFDULL,"_INVENTORY_COMPARE_GUIDS",23},
{0xC04F47D488EF9EBAULL,"_INVENTORY_COPY_ITEM_TO_INVENTORY",271},
{0x3112ADB9D5F3426BULL,"_INVENTORY_COPY_ITEM_TO_MISSION_INVENTORY",74},
{0x9D21B185ABC2DBC4ULL,"_INVENTORY_CREATE_CATALOG_ITEM_INSPECTION_EFFECTS_ENTRY ",265},
{0x9D21B185ABC2DBC5ULL,"_INVENTORY_CREATE_CATALOG_ITEM_INSPECTION_STATS_ENTRY",
266},
{0x80D78BDC9D88EF07ULL,"_INVENTORY_CREATE_ITEM_COLLECTION",257},
{0x97A3646645727F42ULL,"_INVENTORY_CREATE_ITEM_COLLECTION_2",42},
{0x640F890C3E5A3FFDULL,"_INVENTORY_CREATE_ITEM_COLLECTION_WITH_FILTER",258},
{0xBB7F968675B34B0CULL,"_INVENTORY_CREATE_SORTED_COLLECTION",272},
{0x766315A564594401ULL,"_INVENTORY_DISABLE_ITEM",73},
{0xE3A46370F70F3607ULL,"_INVENTORY_DISABLE_WEAPONS",88},
{0x88B58B83A43A8CABULL,"_INVENTORY_DOES_ITEM_OWN_EQUIPMENT",116},
{0x6A564540FAC12211ULL,"_INVENTORY_ENABLE_ITEM",31},
{0xD5D72F1624F3BA7CULL,"_INVENTORY_ENABLE_WEAPONS",1},
{0x734311E2852760D0ULL,"_INVENTORY_EQUIP_ITEM_WITH_GUID",39},
{0x780C5B9AE2819807ULL,"_INVENTORY_FITS_SLOT_ID",9},
{0xE843D21A8E2498AAULL,"_INVENTORY_GET_CHILDREN_COUNT",26},
{0x025A1B1FB03FBF61ULL,"_INVENTORY_GET_FULL_INVENTORY_ITEM_DATA",249},
{0x13D234A2A3F66E63ULL,"_INVENTORY_GET_INVENTORY_ID_FROM_PED",19},
{0xCD9A485F2B383B44ULL,"_INVENTORY_GET_INVENTORY_ITEM_CHILD",250},
{0x9AC53CB6907B4428ULL,"_INVENTORY_GET_INVENTORY_ITEM_COMPATIBLE_SLOTS",264},
{0xC97E0D2302382211ULL,"_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_GUID",39},
{0xE787F05DFC977BDEULL,"_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID",47},
{0xA4550FE9C512E3DDULL,"_INVENTORY_GET_INVENTORY_ITEM_DESCRIPTION_HASH",4},
{0xBE012571B25F5ACAULL,"_INVENTORY_GET_INVENTORY_ITEM_EQUIPPED_IN_SLOT",262},
{0x22E590F108289A9DULL,"_INVENTORY_GET_INVENTORY_ITEM_EQUIPPED_IN_SLOT_BY_REF",
115},
{0xB991FE166FAF84FDULL,"_INVENTORY_GET_INVENTORY_ITEM_FIT_SLOT",263},
{0xF9933164965533B7ULL,"_INVENTORY_GET_INVENTORY_ITEM_HIDDEN",26},
{0x0C093C1787F18519ULL,"_INVENTORY_GET_INVENTORY_ITEM_INSPECTION_INFO",13},
{0x70E3A884ED000A01ULL,"_INVENTORY_GET_INVENTORY_ITEM_IN_USE",26},
{0x4AEF1FB5B9011D75ULL,"_INVENTORY_GET_INVENTORY_ITEM_IS_ANIMAL_PELT",4},
{0x112BCA290D2EB53CULL,"_INVENTORY_GET_INVENTORY_ITEM_LAST_CREATION",246},
{0x2E1CDC1FF3B8473EULL,"_INVENTORY_GET_INVENTORY_ITEM_SOUND",11},
{0xAB5F12746A099A0EULL,"_INVENTORY_GET_INVENTORY_ITEM_WEAPON_COPY_ID",26},
{0x2BAE4880DCDD560BULL,"_INVENTORY_GET_IS_INVENTORY_ITEM_SOUND_VALID",11},
{0x4A606C17276E1BCCULL,"_INVENTORY_GET_ITEM_EXPIRY_TIME",7},
{0x82FA24C3D3FCD9B7ULL,"_INVENTORY_GET_ITEM_FROM_COLLECTION_INDEX",43},
{0xB881CA836CC4B6D4ULL,"_INVENTORY_IS_GUID_VALID",7},
{0x3D10D7179D7034AFULL,"_INVENTORY_IS_INVENTORY_ITEM_EQUIPPED",47},
{0x245D07651B1D183BULL,"_INVENTORY_IS_INVENTORY_ITEM_FLAG_ENABLED",11},
{0x0137C77A2EC64536ULL,"_INVENTORY_IS_ITEM_EXPIRED",7},
{0xFC7563F482781A3DULL,"_INVENTORY_IS_PLAYER_INVENTORY_MIRRORING_TRANSACTIONS",
0},
{0x7C7E4AB748EA3B07ULL,"_INVENTORY_IS_USING_BACKUP_INVENTORY",0},
{0xDCCAA7C3BFD88862ULL,"_INVENTORY_MOVE_INVENTORY_ITEM",255},
{0x42A2F33A1942E865ULL,"_INVENTORY_RELEASE_ITEM_COLLECTION",1},
{0x5D6182F3BCE1333BULL,"_INVENTORY_REMOVE_INVENTORY_ITEMS",31},
{0x3E4E811480B3AE79ULL,"_INVENTORY_REMOVE_INVENTORY_ITEM_WITH_GUID",253},
{0xB4158C8C9A3B5DCEULL,"_INVENTORY_REMOVE_INVENTORY_ITEM_WITH_ITEMID",254},
{0x9A113C660AEA3832ULL,"_INVENTORY_SET_INVENTORY_ITEM_HIDDEN",39},
{0xD740F11FBC8AEF43ULL,"_INVENTORY_SET_INVENTORY_ITEM_HIDDEN_2",39},
{0x227522FD59DDB7E8ULL,"_INVENTORY_SET_INVENTORY_ITEM_INSPECTION_ENABLED",39},
{0x65A5F70F4A292EBEULL,"_INVENTORY_SET_INVENTORY_ITEM_IN_USE",39},
{0x6D2F987736A42D4CULL,"_INVENTORY_SET_INVENTORY_ITEM_WEATHER_EFFECTIVENESS",261},
{0xF2753D691BCDA314ULL,"_INVENTORY_SWAP_INVENTORY_ITEM",256},
{0xD80A8854DB5CFBA5ULL,"_INVENTORY_UPDATE_INVENTORY_ITEM",252},
{0xE36D4A38D28D9CFBULL,"_INVENTORY_USE_BACKUP_INVENTORY",6},
{0xA6AA9F56BC6CFF58ULL,"_INVENTORY_USE_MISSION_INVENTORY",85},
{0x46743BBFEDBC859EULL,"_INVENTORY_USE_SATCHEL_ITEM",47},
{0xF666EF30F4F0AC4EULL,"_SET_CARRIABLE_CARRY_ACTION_PROMPT_OVERRIDE",7},
{0xFD41D1D4350F6413ULL,"_SET_ITEM_PROMPT_INFO_REQUEST",7},
{0x597F571DDEE3FFACULL,"_SET_USE_MISSION_INVENTORY",6},
/*TELEMETRY*/
{0x6F5BC5C4EAB42B15ULL,0,280},
{0xEC0BD8736DCAF841ULL,0,6},
{0x3180E991D4B8F248ULL,"ANALYTICS_PLAYTIME_FREEMODE_END",0},
{0xE9F24081D84931B8ULL,"ANALYTICS_PLAYTIME_FREEMODE_START",0},
{0xDF516E598D966D06ULL,"TELEMETRY_CAMP_DONATE",274},
{0xFF9052BC7A3B7D33ULL,"TELEMETRY_PERSONAL_VEHICLE_MOUNT",15},
{0x076C5843371EB889ULL,"TELEMETRY_PLAYER_MENU_PIN",15},
{0x32D5898C4898CD95ULL,"_CLEAR_TELEMETRY_SHOP_UI",0},
{0x3145044F3990D321ULL,"_TELEMETRY_AMBIENT_VIGNETTE",36},
{0x7581972ADF5D699AULL,"_TELEMETRY_ANIMAL_SKINNED",13},
{0x52FA31DB8F3AD25DULL,"_TELEMETRY_BOUNTY_TARGET",7},
{0x565EAA726B2CE3B7ULL,"_TELEMETRY_CAMP_CREATED",3},
{0x217F47761376E16EULL,"_TELEMETRY_CAMP_SUPPLIES",27},
{0x7207AD471BC9278CULL,"_TELEMETRY_CHAR_CREATOR",36},
{0xD6CB05DDAEE43AFDULL,"_TELEMETRY_COLLECT",36},
{0x621D719C4836292BULL,"_TELEMETRY_COUPON",40},
{0x78C2E029DB205A3AULL,"_TELEMETRY_CRAFT_ITEM",15},
{0xE692D336F8A2A97FULL,"_TELEMETRY_CREATE_UUID",7},
{0x40914CCF2A1AB531ULL,"_TELEMETRY_CUSTOM",7},
{0xE57529D23541D2DDULL,"_TELEMETRY_DEFENSIVE",12},
{0xF5EAD898EF387E73ULL,"_TELEMETRY_DISCOVERABLE",3},
{0x2C24AF8EEEEF8A55ULL,"_TELEMETRY_EMOTE_ADD_CATEGORY_TO_SAVE",276},
{0x7CEF4AC79F7E7FADULL,"_TELEMETRY_FAST_TRAVEL",27},
{0x16B23D4F7A1F50D9ULL,"_TELEMETRY_FAVOR_EMOTE",12},
{0x51EC204A6E5B5A1AULL,"_TELEMETRY_GAME_PROGRESS",5},
{0xE6DC9B21AC7A8729ULL,"_TELEMETRY_GANG_SHARES",15},
{0x536B6025E94AC48FULL,"_TELEMETRY_GOLD_STORE",15},
{0x415FE28ED44BFF14ULL,"_TELEMETRY_GUN_LOCKER",0},
{0x317D9C9560529CC2ULL,"_TELEMETRY_GUN_LOCKER_WEAPON_REMOVED",4},
{0xC3ADF4880784FA9CULL,"_TELEMETRY_GUN_LOCKER_WEAPON_STORED",4},
{0xAE693EC3A178F6C2ULL,"_TELEMETRY_HERB_PICKED",4},
{0xE6B763C7F4902201ULL,"_TELEMETRY_HONOR",5},
{0x25CC50EC1A6F3A96ULL,"_TELEMETRY_HUB_NAVIGATION",15},
{0x37AA282163B0D2C4ULL,"_TELEMETRY_HUB_OFFERS",5},
{0x1B554723799245F4ULL,"_TELEMETRY_INTRO_SKIP",12},
{0xECD67E9FA677CCCFULL,"_TELEMETRY_LOBBY_PROGRESSION",15},
{0xCF63EF77B0DF0397ULL,"_TELEMETRY_LOOT",15},
{0x330029E121380CEBULL,"_TELEMETRY_MATCH_NOMINATION",7},
{0xA2058154357726BBULL,"_TELEMETRY_MATCH_OVER",27},
{0x4C08D2B6D8BE17E4ULL,"_TELEMETRY_MATCH_QUEUE",36},
{0xF620F47B4F4A78C4ULL,"_TELEMETRY_MATCH_STARTED",23},
{0xEF3C68F56BAD7B69ULL,"_TELEMETRY_MATCH_VOTE",23},
{0x3255D4D2082C6339ULL,"_TELEMETRY_MENU_NAVIGATION",15},
{0x8EC7890D446BD9C1ULL,"_TELEMETRY_MISSION_CHECKPOINT",12},
{0x6571E4327390EC0BULL,"_TELEMETRY_MISSION_FAILED_TO_LAUNCH",275},
{0xEA323F5E1A4DA2F1ULL,"_TELEMETRY_MISSION_ILO_OPTION",5},
{0xD894437E12C17AECULL,"_TELEMETRY_MISSION_OVER",5},
{0x15B0CC1B36F1DE29ULL,"_TELEMETRY_MISSION_STARTED",15},
{0xB5013EFBB5516867ULL,"_TELEMETRY_MOONSHINE_BREW",94},
{0xA72773C3134F9A57ULL,"_TELEMETRY_NET_CAMP",36},
{0xE26970A7AE0F28E9ULL,"_TELEMETRY_NOTORIETY",15},
{0xF37A2149BC9A8A27ULL,"_TELEMETRY_PARLEY_FEUD",27},
{0xE67AF24C5A3B6058ULL,"_TELEMETRY_PERSONAL_VEHICLE_WAGON",12},
{0xED22BE4C5A399E63ULL,"_TELEMETRY_PHOTO",15},
{0x0777D65EE8A17517ULL,"_TELEMETRY_PHOTO_CAM",279},
{0x5DA4718DF897EB25ULL,"_TELEMETRY_PLAYER_SPAWNED",19},
{0x8127C5AA05C5A210ULL,"_TELEMETRY_POKER_OVER",117},
{0xB204BF9F30298D77ULL,"_TELEMETRY_PRISON",277},
{0xCD6F8A0335D821F9ULL,"_TELEMETRY_REGION",4},
{0xAB43D1C80B5E9500ULL,"_TELEMETRY_ROLE_BOUNTY",3},
{0x4AC38DFD286DAD14ULL,"_TELEMETRY_ROLE_COLLECTOR",36},
{0x99D40C5D74BC88E9ULL,"_TELEMETRY_ROLE_MOONSHINER",5},
{0x6FB9EA308F302922ULL,"_TELEMETRY_ROLE_NATURALIST",117},
{0x32C2939564D74BFFULL,"_TELEMETRY_ROLE_TOKEN_TRANSACTION",40},
{0x476038B5A0734C10ULL,"_TELEMETRY_ROLE_TRADER",5},
{0x7E002A36AEFCFB55ULL,"_TELEMETRY_RPG_GLOBAL_CALCULATE_ATTRIBUTE_CORE_DELTA",0
},
{0x61559675D23D8BD1ULL,"_TELEMETRY_SAMPLE",278},
{0x9BEE018A63FFFAD9ULL,"_TELEMETRY_SET_IS_FLOW",6},
{0xCA9E42F437625A85ULL,"_TELEMETRY_SET_SHOP_FOR_TRANSACTION",73},
{0xB0B19B56697836F5ULL,"_TELEMETRY_SHOP_CUTSCENE",15},
{0x775B2ED944E44973ULL,"_TELEMETRY_SHOP_ENTRY",40},
{0xF78E669FDC202E73ULL,"_TELEMETRY_SHOP_EXIT",5},
{0x2A374E6F0075EE81ULL,"_TELEMETRY_SHOP_PURCHASE",27},
{0x9BD8A9D0A774A6F8ULL,"_TELEMETRY_SHOP_SELL",273},
{0xF9F14080D80937BDULL,"_TELEMETRY_SLEEP",3},
{0xF0D54E0651DD7E07ULL,"_TELEMETRY_START_GUN_LOCKER_INTERACTION",0},
{0x80A02D9F948A8BCAULL,"_TELEMETRY_TRIGGER_TRANSACTION_REQUEST",23},
{0xF184B3ECE36219CFULL,"_TRY_GET_TELEMETRY_ID_FROM_TRANSACTION_ID",23},
/*MINIGAME*/
{0x012027C28F421F46ULL,0,5},
{0x0876326238914A3FULL,0,0},
{0x10342CC82E8356E9ULL,0,5},
{0x15E90B6A993017AAULL,0,0},
{0x18A0D48DF9211C07ULL,0,0},
{0x32A7C216344D623BULL,0,12},
{0x39654E1F68B78287ULL,0,0},
{0x398066F893149856ULL,0,12},
{0x3AE451860F03CA8AULL,0,5},
{0x3B31732FADE5BAF3ULL,0,0},
{0x3DF7EE3A76185108ULL,0,0},
{0x3EECAADAB0D9FE29ULL,0,0},
{0x3F4FD4BED07AB8C4ULL,0,3},
{0x3FFE60DD8A936551ULL,0,5},
{0x455ECCA0715C507FULL,0,0},
{0x578907F59BA01B6DULL,0,3},
{0x580F34C726387226ULL,0,5},
{0x58521E6DCDE97D74ULL,0,12},
{0x644439B5387EE57EULL,0,5},
{0x6480723D3BE535B6ULL,0,3},
{0x910B088E51A511ACULL,0,0},
{0x9DD95B405AB4983EULL,0,5},
{0xA2DB3C6270C122E3ULL,0,5},
{0xBEA7D3CB47E1479CULL,0,0},
{0xD39D32EB3B52DD83ULL,0,3},
{0xDF728C5AE137FC14ULL,0,12},
{0xE1F365C4C8F259D8ULL,0,12},
{0xE53A308AC35877A8ULL,0,0},
{0xEC819D612038EF4BULL,0,54},
{0xF6DE98516FD3AC9BULL,0,0},
{0x399E6CD12FC8CA89ULL,"_DOMINOES_BUY_IN",3},
{0xB79A29B33BF29BA5ULL,"_DOMINOES_PLACE_DOMINO",5},
{0xE26AEE7E67D9E21DULL,"_DOMINOES_REQUEST_VALID_PLACEMENTS",3},
{0xDF728C5AE137FC13ULL,"_MINIGAME_GET_NEXT_EVENT",5},
{0x578907F59BA01B6CULL,"_MINIGAME_GET_NEXT_EVENT_TYPE",0},
{0x2A0C4736AC5AF0CEULL,"_MINIGAME_IS_CONNECTED_TO_SERVER",3},
{0x9105A4A2556FA937ULL,"_MINIGAME_IS_REQUEST_PENDING",3},
{0x8593A8CB0ED2C3B4ULL,"_MINIGAME_IS_SEAT_OCCUPIED",3},
{0xF5446E47941E654CULL,"_MINIGAME_LEAVE_TABLE",3},
{0x833E03BAEBADC4B0ULL,"_MINIGAME_POP_NEXT_EVENT",0},
{0xF6AC6085D8D6C004ULL,"_MINIGAME_REQUEST_SEAT_AT_TABLE",7},
{0xB4D610EA5A1FDE74ULL,"_POKER_BUY_IN",5},
{0x8DED681B161EBD78ULL,"_POKER_CALL",5},
{0x49A045628D9B1B86ULL,"_POKER_CHECK",5},
{0x3DFAB7D9BB45B5BEULL,"_POKER_FOLD",3},
{0x2D20E12E1990D584ULL,"_POKER_GET_GAME_SETTINGS_FOR_ID",3},
{0xECCF45A79A17BB96ULL,"_POKER_RAISE",5},
{0x2F2131DB0A8B02DCULL,"_POKER_REVEAL",3},
/*COMPENDIUM*/
{0x725D52F21A5E9E22ULL,0,4},
{0x729D52461AEA9E22ULL,0,4},
{0x4E4ACAE1C671A9DAULL,"COMPENDIUM_ANIMAL_GET_SAMPLE_INVENTORY_ITEM",1},
{0x6FC24625E4FCAC27ULL,"COMPENDIUM_ANIMAL_HAS_SAMPLE",1},
{0xBCF569FC32FFF456ULL,"COMPENDIUM_ANIMAL_HAS_STAMP",1},
{0x725D52F26A5E9E10ULL,"COMPENDIUM_ANIMAL_OBSERVED_BY_STAT_NAME",48},
{0x67F35C7C9F2BDCFEULL,"COMPENDIUM_ANIMAL_SET_DISCOVERED",1},
{0x725D52F21A5E9E00ULL,"COMPENDIUM_FISH_CAUGHT",103},
{0x725D52F21A5E9E81ULL,"COMPENDIUM_FISH_GET_LURE_SUITABILITY_BY_STAT_ITEM",9},
{0x725D52F21A5E9E04ULL,"COMPENDIUM_GANG_AMBUSH_SURVIVED",3},
{0x725D52F21A5E9E06ULL,"COMPENDIUM_GANG_BOUNTY_CAPTURED",3},
{0x725D52F21A5E9E03ULL,"COMPENDIUM_GANG_CAMP_FOUND",5},
{0x725D52F21A5E9E05ULL,"COMPENDIUM_GANG_ENCOUNTERED",3},
{0x725D52F21A5E9E08ULL,"COMPENDIUM_GANG_HIDEOUT_FOUND",5},
{0x725D52F21A5E9E07ULL,"COMPENDIUM_GANG_MEMBER_KILLED",3},
{0x5CEB63B2E3D9895FULL,"COMPENDIUM_GET_ENTRY_BY_INDEX_IN_SUBCATEGORY",44},
{0x1CFA0219D8E1CF25ULL,"COMPENDIUM_GET_ENTRY_BY_PED_INDEX",69},
{0x66EC938394D76C85ULL,"COMPENDIUM_GET_ENTRY_BY_STAT_ITEM",9},
{0x729D54121A5E9E20ULL,"COMPENDIUM_GET_MAP_DISCOVERABLE_FROM_STAT_ITEM",118},
{0xF58A0C0E086E8E36ULL,"COMPENDIUM_GET_NUM_ENTRIES_IN_SUBCATEGORY",9},
{0x6C5E5D48E48B4C65ULL,"COMPENDIUM_GET_SHORT_DESCRIPTION_FROM_PED",19},
{0x9F678782720349E4ULL,"COMPENDIUM_GET_STUDY_AWARD_ID",19},
{0x9B657550DF55EC96ULL,"COMPENDIUM_GET_SUBCATEGORY_PED_IS_IN",69},
{0x59D4D68CDB82427CULL,"COMPENDIUM_GET_SUBCATEGORY_SAMPLE_TOAST_DESC_COMPLETE",
9},
{0x82BFB5B367957699ULL,"COMPENDIUM_GET_SUBCATEGORY_SAMPLE_TOAST_DESC_PROGRESS",
9},
{0x5E50C67EB60951E6ULL,"COMPENDIUM_GET_SUBCATEGORY_SAMPLE_TOAST_TITLE",9},
{0x2BF30D9D4D680112ULL,"COMPENDIUM_GET_SUBCATEGORY_TOAST_APP_ID",9},
{0x725D52F21A5E9E09ULL,"COMPENDIUM_HERB_PICKED",118},
{0x725D52F21A5E9E50ULL,"COMPENDIUM_HORSE_BONDING",17},
{0x725D58F2125E5E50ULL,"COMPENDIUM_HORSE_OBSERVED",68},
{0x725852D21A2E9E50ULL,"COMPENDIUM_HORSE_WILD_BROKEN",19},
{0x23B5E9C5160BC04FULL,"COMPENDIUM_WAS_ANIMAL_OBSERVED",19},
{0x729D52F61A5A9E22ULL,"_COMPENDIUM_GET_NUM_OF_ENTRIES_IN_CATEGORY",4},
{0xCD278B6BFBDBDC22ULL,"_COMPENDIUM_GET_SUBCATEGORY_HASH_FROM_ANIMAL_TYPE",9},
/*SOCIALCLUB*/
{0x89D9BDE7334B110FULL,"SC_COMMUNITY_EVENT_GET_DISPLAY_NAME",285},
{0x11EA52CAD1B55910ULL,"SC_COMMUNITY_EVENT_GET_DISPLAY_NAME_BY_ID",291},
{0x85EA0BEC7B1F7622ULL,"SC_COMMUNITY_EVENT_GET_DISPLAY_NAME_FOR_TYPE",289},
{0xD635DF6BAA5A6017ULL,"SC_COMMUNITY_EVENT_GET_EVENT_ID",0},
{0x03C03ABBABBEF752ULL,"SC_COMMUNITY_EVENT_GET_EVENT_ID_FOR_TYPE",14},
{0x060BBAD634C2B44BULL,"SC_COMMUNITY_EVENT_GET_EXTRA_DATA_FLOAT",283},
{0x91C9E2A0F9DD6DD4ULL,"SC_COMMUNITY_EVENT_GET_EXTRA_DATA_FLOAT_BY_ID",290},
{0x1BDB56DB258F052DULL,"SC_COMMUNITY_EVENT_GET_EXTRA_DATA_FLOAT_FOR_TYPE",287},
{0xB4411D4D6B81438EULL,"SC_COMMUNITY_EVENT_GET_EXTRA_DATA_INT",121},
{0x7C981DE05A7403A0ULL,"SC_COMMUNITY_EVENT_GET_EXTRA_DATA_INT_BY_ID",119},
{0x3519CC3525319A96ULL,"SC_COMMUNITY_EVENT_GET_EXTRA_DATA_INT_FOR_TYPE",286},
{0x9F6DCD0C939C71E9ULL,"SC_COMMUNITY_EVENT_GET_EXTRA_DATA_STRING",284},
{0x049D2196D9D11184ULL,"SC_COMMUNITY_EVENT_GET_EXTRA_DATA_STRING_BY_ID",120},
{0xC8FC3B2432E8229DULL,"SC_COMMUNITY_EVENT_GET_EXTRA_DATA_STRING_FOR_TYPE",288}
,
{0xCBF743C984695CF3ULL,"SC_COMMUNITY_EVENT_IS_ACTIVE",0},
{0x62B384FEFDE06817ULL,"SC_COMMUNITY_EVENT_IS_ACTIVE_BY_ID",1},
{0x09937EB0CEBC2F9FULL,"SC_COMMUNITY_EVENT_IS_ACTIVE_FOR_TYPE",14},
{0x74CF39E030A382C4ULL,"SC_INBOX_GET_MESSAGE_IS_READ_AT_INDEX",1},
{0xFF92537C4DDC1241ULL,"SC_INBOX_GET_MESSAGE_TYPE_AT_INDEX",1},
{0x8EF0F633280C0663ULL,"SC_INBOX_GET_TOTAL_NUM_MESSAGES",0},
{0x95BB39C4DA99F348ULL,"SC_INBOX_MESSAGE_GET_DATA_INT",119},
{0x66F77FD58506FF6BULL,"SC_INBOX_MESSAGE_GET_DATA_STRING",120},
{0x176D077685CD83E4ULL,"SC_INBOX_MESSAGE_GET_RAW_TYPE_AT_INDEX",1},
{0x63CAC501FFF66DC4ULL,"SC_INBOX_SET_MESSAGE_AS_READ_AT_INDEX",1},
{0xA31DAFCDC33775E9ULL,"SC_PRESENCE_ATTR_SET_FLOAT",63},
{0x00000000467F4CAAULL,"SC_PRESENCE_ATTR_SET_FLOAT_EX",282},
{0x0000000085488C49ULL,"SC_PRESENCE_ATTR_SET_INT_EX",281},
{0x00000000EB2D93B3ULL,"SC_PRESENCE_ATTR_SET_STRING_EX",107},
{0x9C74AC9D87B3FFF4ULL,"SC_PROFANITY_CHECK_STRING",121},
{0x3A10BCD0C8AA0B82ULL,"SC_PROFANITY_GET_CHECK_IS_PENDING",1},
{0x08C8052AF40C4247ULL,"SC_PROFANITY_GET_CHECK_IS_VALID",1},
{0xF302973BB8BE70E6ULL,"SC_PROFANITY_GET_STRING_PASSED",1},
{0x0CF3BFB99EBBE5B1ULL,"SC_PROFANITY_GET_STRING_STATUS",1},
/*COLLECTABLE*/
{0x33825A7388A6B9F6ULL,0,11},
{0x3FD91F1A148A0468ULL,0,11},
{0x61BEFBA3CE7A3BC8ULL,0,11},
{0x6BAB7ACED1017204ULL,0,11},
{0x755901C7598B97BCULL,0,11},
{0x775FA1FC87666847ULL,0,11},
{0x93F2E7B5DB85657BULL,0,5},
{0x9ADEE485726025D4ULL,0,4},
{0xB9020EC89C07DF04ULL,0,122},
{0xC3CA424E1F12ED0CULL,0,11},
{0xC4AC39719C1BB559ULL,0,70},
{0xD1806FB3EDED6D11ULL,0,11},
{0xD297F68928A58130ULL,0,11},
{0xFC832B06127D8E99ULL,0,11},
{0x0B6D275D2F242E17ULL,"COLLECTABLE_CATEGORY_SET_HAS_RECEIVED_LIST",12},
{0xCC644BC1DD655269ULL,"COLLECTABLE_GET_CATEGORY_ITEM_SET_BUY_AWARD",9},
{0x62CAB7DB62EAD434ULL,"_COLLECTABLE_CATEGORY_GET_NUM_COLLECTABLES",9},
{0x5461C821D00FE15AULL,"_COLLECTABLE_CATEGORY_GET_NUM_FOUND",9},
{0x3A65F4844913A047ULL,"_COLLECTABLE_CATEGORY_GET_NUM_TURNED_IN",9},
{0x13AAECDA43318BFEULL,"_COLLECTABLE_CATEGORY_GET_TOAST_TEXTURE_DICTIONARY",9},
{0xD52D20B0C76BB26DULL,"_COLLECTABLE_CATEGORY_GET_TOAST_TEXTURE_NAME",9},
{0x725D52F21A5E9EF6ULL,"_COLLECTABLE_GET_CATEGORY",4},
{0x126CBEBBA46693CFULL,"_COLLECTABLE_GET_COLLECTABLE_ITEM_HASH",73},
{0x922A79CD4A033B8BULL,"_COLLECTABLE_GET_IPL",4},
{0xF83D3DDA4D3C8169ULL,"_COLLECTABLE_GET_NUM_FOUND",4},
{0x9A03F22AD446EEACULL,"_COLLECTABLE_GET_NUM_TURNED_IN",4},
{0x1F1DD794908C2BFAULL,"_COLLECTABLE_GET_PLACEMENT_LOCATION",4},
{0x6052B4DE6657684FULL,"_COLLECTABLE_GET_SUBCATEGORY",4},
{0x3EA62E56F386C997ULL,"_COLLECTABLE_INCREMENT_NUM_FOUND",11},
{0x398FAB9C96A81924ULL,"_COLLECTABLE_INCREMENT_NUM_TURNED_IN",11},
{0xEC3959E9950BF56BULL,"_COLLECTABLE_SET_ITEM_HASH_DISCOVERED",4},
/*POSSE*/
{0xC06CFF658B2E51DAULL,0,12},
{0xC07CFF658B2E51DAULL,0,5},
{0xC084FF658B2E52DAULL,0,3},
{0xC084FF658B2E53DAULL,0,0},
{0xC084FF658B2E54DAULL,0,3},
{0xC084FF658B2E55DAULL,0,5},
{0xC084FF658B2E61DAULL,0,3},
{0xC084FF658B2E71DAULL,0,12},
{0xC084FF658B2E81DAULL,0,12},
{0xC086FF658B2E51DAULL,0,3},
{0xC086FF658B2E51DBULL,0,0},
{0xC087FF658B2E51DAULL,0,5},
{0xC089FF658B2E51DAULL,0,5},
{0xC08AFF658B2E51DAULL,0,3},
{0xC08AFF658B2E51DBULL,0,3},
{0xC08BFF658B2E51DAULL,0,3},
{0xC08CFF658B2E51DAULL,0,5},
{0xC08DEF658B2E51DAULL,0,3},
{0xC08DFF658B2E51DAULL,0,0},
{0xC08DFF658B2E51DBULL,0,3},
{0xC08EFF658B2E51DBULL,0,5},
{0xC08FFF658B2E51DAULL,0,0},
{0xC08FFF658B2E51DBULL,0,3},
{0xC09CFF658B2E51DAULL,0,12},
{0xC184FF658B2E55DAULL,0,5},
{0xC284FF658B2E55DAULL,0,12},
{0xC394FF658B2E55DAULL,0,15},
{0xC484FF658B2E55DAULL,0,3},
{0xC584FF658B2E55DAULL,0,3},
{0xC684FF658B2E55DAULL,0,3},
{0xC088FF658B2E51DAULL,"POSSE_GET_POSSE_MEMBERSHIP_COUNT",0},
/*UILOG*/
{0x2A4765812202E671ULL,0,0},
{0x763637F9B838B0A7ULL,0,124},
{0xA20398536B7F1134ULL,0,40},
{0xA49D6D503E3EA847ULL,0,27},
{0xDA0A30153FCC0FFDULL,0,0},
{0x69D5479982355D8FULL,"_UILOG_ADD_ENTRY_HASH",292},
{0x49C63FDF69744A27ULL,"_UILOG_ADD_ITEM_TO_TASK_LIST",54},
{0xB43163388484CC87ULL,"_UILOG_ADD_OR_UPDATE_OBJECTIVE",295},
{0x60C59968E8E87E6BULL,"_UILOG_ADD_TOTAL_TAKE_ENTRY",296},
{0xB95B4EA6B1EDF035ULL,"_UILOG_CLEAR_ALL_ENTRIES",0},
{0xDFF0D417277B41F8ULL,"_UILOG_CLEAR_CACHED_OBJECTIVE",0},
{0xA3108D6981A5CADBULL,"_UILOG_CLEAR_HAS_DISPLAYED_CACHED_OBJECTIVE",0},
{0x15A4461BEB788096ULL,"_UILOG_GET_CACHED_OBJECTIVE",0},
{0xCC48FFBB45B54F71ULL,"_UILOG_HAS_DISPLAYED_CACHED_OBJECTIVE",0},
{0xB8188CCF52202475ULL,"_UILOG_IS_ENTRY_REGISTERED",31},
{0x3920574CF0A2B7B6ULL,"_UILOG_MARK_ALL_ENTRIES_AVAILABILITY",294},
{0x13E8D7DD08543482ULL,"_UILOG_MARK_ENTRY_AVAILABILITY",293},
{0xDE31D66D1E54C471ULL,"_UILOG_MARK_MISSION_COMPLETED",4},
{0x49E58FE6EF40B987ULL,"_UILOG_POST_NOTIFICATION",7},
{0xE9990552DEC71600ULL,"_UILOG_PRINT_CACHED_OBJECTIVE",0},
{0xD594A19BE09A75C6ULL,"_UILOG_REMOVE_ENTRY",31},
{0xFA233F8FE190514CULL,"_UILOG_SET_CACHED_OBJECTIVE",14},
{0xA31013798FADCADCULL,"_UILOG_SET_DISPLAY_COMPLETION_RATING",47},
{0x69684D9936958D8FULL,"_UILOG_SET_ENTRY_BRIEF_TEXTURE",123},
{0x6965469934958D8FULL,"_UILOG_SET_ENTRY_ICON_TEXTURE",123},
{0x72A5CD214B342568ULL,"_UILOG_SET_ENTRY_PINNED",47},
{0xA3108D6981A5CADCULL,"_UILOG_SET_HAS_DISPLAYED_CACHED_OBJECTIVE",0},
{0x136A027CF37B0A4FULL,"_UILOG_SET_PENDING_DETAILS_ID",31},
{0xD106B211EF1B8F04ULL,"_UILOG_SET_TOTAL_TAKE_SUMMARY",45},
{0x80D6524190258C3EULL,"_UILOG_UPDATE_ENTRY_SUBHEADER",124},
/*ATTRIBUTE*/
{0x75415EE0CB583760ULL,"ADD_ATTRIBUTE_POINTS",49},
{0xF8DAC3D85636C241ULL,"DISABLE_ATTRIBUTE_OVERPOWER",17},
{0xF6A7C08DF2E28B28ULL,"ENABLE_ATTRIBUTE_OVERPOWER",125},
{0x147149F2E909323CULL,"GET_ATTRIBUTE_BASE_RANK",17},
{0x0EFA71F4B4330E04ULL,"GET_ATTRIBUTE_BONUS_RANK",17},
{0x219DA04BAA9CB065ULL,"GET_ATTRIBUTE_POINTS",17},
{0xA4C8E23E29040DE0ULL,"GET_ATTRIBUTE_RANK",17},
{0x94A7F191DB49A44DULL,"GET_DEFAULT_ATTRIBUTE_POINTS_NEEDED_FOR_RANK",122},
{0x958DD43D41F89A47ULL,"GET_DEFAULT_ATTRIBUTE_RANK",11},
{0x7C059C55AD940CB4ULL,"GET_DEFAULT_MAX_ATTRIBUTE_RANK",11},
{0x223BF310F854871CULL,"GET_MAX_ATTRIBUTE_POINTS",17},
{0x704674A0535A471DULL,"GET_MAX_ATTRIBUTE_RANK",17},
{0x5DA12E025D47D4E5ULL,"SET_ATTRIBUTE_BASE_RANK",49},
{0x920F9488BD115EFBULL,"SET_ATTRIBUTE_BONUS_RANK",49},
{0x09A59688C26D88DFULL,"SET_ATTRIBUTE_POINTS",49},
{0xD962F8579D702DB5ULL,"STOP_ITEM_PREVIEW",0},
{0x4AF5A4C7B9157D14ULL,"_ENABLE_ATTRIBUTE_CORE_OVERPOWER",125},
{0xB429F58803D285B1ULL,"_GET_ATTRIBUTE_CORE_OVERPOWER_SECONDS_LEFT",17},
{0x36731AC041289BB1ULL,"_GET_ATTRIBUTE_CORE_VALUE",17},
{0x4C9F782180712742ULL,"_GET_ATTRIBUTE_OVERPOWER_SECONDS_LEFT",17},
{0x200373A8DF081F22ULL,"_IS_ATTRIBUTE_CORE_OVERPOWERED",17},
{0x103C2F885ABEB00BULL,"_IS_ATTRIBUTE_OVERPOWERED",17},
{0xC6258F41D86676E0ULL,"_SET_ATTRIBUTE_CORE_VALUE",49},
{0xA4D3A1C008F250DFULL,"_SET_STATUS_EFFECT_CORE_ICON",1},
{0xFB6E111908502871ULL,"_SET_STATUS_EFFECT_PERIODIC_ICON",1},
{0x7E2C766ADB2C5F1AULL,"_START_ITEM_PREVIEW",20},
{0x3FC4C027FD0936F4ULL,"_STOP_STATUS_EFFECT_PERIODIC_ICON",1},
/*UIFEED*/
{0x0FD07141AD048AAEULL,0,74},
{0x18D6869FBFFEC0F8ULL,0,57},
{0x4E88A65968A55C78ULL,0,74},
{0x6D85126F6CCF02C9ULL,0,299},
{0xAFF5BE9BA496CE40ULL,0,297},
{0xB7223B91CD6B7E07ULL,0,1},
{0xDD1232B332CBB9E7ULL,"UI_FEED_CLEAR_CHANNEL",298},
{0xC17F69E1418CD11FULL,"UI_FEED_GET_CURRENT_MESSAGE",1},
{0x6035E8FBCA32AC5EULL,"_UI_FEED_CLEAR_ALL_CHANNELS",0},
{0x2F901291EF177B02ULL,"_UI_FEED_CLEAR_HELP_TEXT_FEED",34},
{0x59FA676177DBE4C9ULL,"_UI_FEED_GET_MESSAGE_STATE",1},
{0xB2920B9760F0F36BULL,"_UI_FEED_POST_FEED_TICKER",22},
{0x8D1249BD28791878ULL,"_UI_FEED_POST_GAME_UPDATE_SHARD",22},
{0x049D5C615BD38BADULL,"_UI_FEED_POST_HELP_TEXT",22},
{0xD05590C1AB38F068ULL,"_UI_FEED_POST_LOCATION_SHARD",57},
{0x2024F4F333095FB1ULL,"_UI_FEED_POST_MISSION_NAME",22},
{0xCEDBF17EFCC0E4A4ULL,"_UI_FEED_POST_OBJECTIVE",22},
{0x860DDFE97CC94DF0ULL,"_UI_FEED_POST_ONE_TEXT_SHARD",22},
{0x3F9FDDBA79117C69ULL,"_UI_FEED_POST_RANKUP_TOAST",127},
{0x893128CDB4B81FBBULL,"_UI_FEED_POST_RETICLE_MESSAGE",22},
{0xC927890AA64E9661ULL,"_UI_FEED_POST_SAMPLE_NOTIFICATION",127},
{0x26E87218390E6729ULL,"_UI_FEED_POST_SAMPLE_TOAST",57},
{0xB249EBCB30DD88E0ULL,"_UI_FEED_POST_SAMPLE_TOAST_RIGHT",22},
{0x38838A646FB30AAEULL,"_UI_FEED_POST_SAMPLE_TOAST_WITH_APP_LINK",126},
{0x02BCC0FE9EBA3529ULL,"_UI_FEED_POST_THREE_TEXT_SHARD",126},
{0xA6F4216AB10EB08EULL,"_UI_FEED_POST_TWO_TEXT_SHARD",57},
{0xC48152BC6B3E821CULL,"_UI_FEED_POST_VOICE_CHAT_FEED",22},
/*NETSHOPPING*/
{0x38640A8C2DEF011BULL,0,1},
{0x3FA09DD57B93C0DEULL,0,128},
{0x92A32BA29622763FULL,0,43},
{0xA0B7094629724974ULL,0,70},
{0xA3B8D31C13CB4239ULL,0,303},
{0xB6F4557060EF0FB4ULL,0,18},
{0xCE54C9ABE6FBC6DBULL,0,4},
{0xD1555FBC96C88444ULL,0,128},
{0xC019112F8995DC1CULL,"CASHINVENTORY_INIT_SESSION_STATUS",300},
{0x6CE9FB6332B5E46EULL,"CASHINVENTORY_IS_CONNECTION_FAULTED",0},
{0xD1CE92D1D9BE170AULL,"_CASHINVENTORY_INIT_SESSION_IS_FAULTED",0},
{0xFCC24220FDDAC929ULL,"_CASHINVENTORY_IS_SESSION_READY",0},
{0x52BDE32F21BA3B6DULL,"_CASHINVENTORY_TRANSACTION_ADD_AWARD",304},
{0x592BC00BF6629BE7ULL,"_CASHINVENTORY_TRANSACTION_CHECKOUT",1},
{0x26C008791D066F37ULL,"_CASHINVENTORY_TRANSACTION_CHECKOUT_STATUS",305},
{0x59EF5D516E2D96B9ULL,"_CASHINVENTORY_TRANSACTION_DELETE",1},
{0xFFEA09CCEC4AF32FULL,"_CASHINVENTORY_TRANSACTION_FIRE_AND_FORGET_ITEM",301},
{0xBD2D520C51CCFF52ULL,"_CASHINVENTORY_TRANSACTION_GET_ACTION",1},
{0x52A226ADF4A270D2ULL,"_CASHINVENTORY_TRANSACTION_GET_BASKET_IS_VALID",1},
{0x7616B5F0895C2D99ULL,"_CASHINVENTORY_TRANSACTION_GET_ITEM_INFO",43},
{0xCF2D04D076847478ULL,"_CASHINVENTORY_TRANSACTION_GET_NUM_OF_ITEMS",1},
{0x98412398BBE73F61ULL,"_CASHINVENTORY_TRANSACTION_RESPONSE_GET_ITEM_INFO",43},
{0xF039EC27F4490E96ULL,"_CASHINVENTORY_TRANSACTION_START",302},
{0x6C9F12700BCE69F4ULL,"_CASHINVENTORY_TRANSACTION_VALIDATE_ITEM",13},
/*VOICE*/
{0x08797A8C03868CB8ULL,0,41},
{0x0DED260A1958A82EULL,0,2},
{0x1C38C3577901AF1FULL,0,0},
{0x1FBF7F5BA7E4BE3AULL,0,1},
{0x2F82CAB262C8AE26ULL,0,2},
{0x356135B9B10A2A82ULL,0,7},
{0x4791899615D70FA2ULL,0,91},
{0x49623BCFC3A3D829ULL,0,10},
{0x58125B691F6827D5ULL,0,41},
{0x5CA7FB7D6DE49DCCULL,0,2},
{0x767931C727DF2ED7ULL,0,16},
{0x79F478FF5F9F4F05ULL,0,6},
{0x8E462DB1EAA9C47CULL,0,2},
{0x919AF2D93E9AA89DULL,0,2},
{0xAA35FD9ABAB490A3ULL,0,2},
{0xB3E8841F6BDAF83EULL,0,0},
{0xB6E79850B759A30EULL,0,34},
{0xB779F4FA19269AECULL,0,6},
{0xCCF71FCFA0070B1AULL,0,0},
{0xDB622ECD3DCBE078ULL,0,2},
{0xDC9B361CB7776673ULL,0,2},
{0xEC8703E4536A9952ULL,0,0},
{0xEF6F2A35FAAF2ED7ULL,0,2},
{0xF8938CF3984092A5ULL,0,2},
/*UIAPPS*/
{0xE555EC27D65EDE80ULL,"CAN_LAUNCH_UIAPP_BY_HASH",4},
{0x16F47D434B6086BFULL,"CAN_LAUNCH_UIAPP_BY_HASH_WITH_ENTRY",9},
{0xAC959AB99AAF3D9FULL,"IS_ANY_UIAPP_ACTIVE",0},
{0xDB30BEC7A7A5CBD3ULL,"IS_ANY_UIAPP_RUNNING",0},
{0x25B7A0206BDFAC76ULL,"IS_UIAPP_ACTIVE_BY_HASH",4},
{0xDE4A9B35D028979FULL,"IS_UIAPP_RUNNING",14},
{0x4E511D093A86AD49ULL,"IS_UIAPP_RUNNING_BY_HASH",4},
{0x42095B886D30DE66ULL,"IS_UIAPP_TRANSITIONING_BY_HASH",4},
{0xC8FC7F4E4CF4F581ULL,"LAUNCH_UIAPP_BY_HASH",4},
{0xC1BCF31E975B3195ULL,"LAUNCH_UIAPP_BY_HASH_WITH_ENTRY",9},
{0x7B2027BAC5C8EC89ULL,"LAUNCH_UIAPP_WITH_ENTRY",45},
{0x7689CD255655BFD7ULL,"REQUEST_UIAPP_TRANSITION_BY_HASH",9},
{0xAD7B70F7230C5A12ULL,"_CLOSE_ALL_UIAPPS",0},
{0x12769EEB8DBD7A7BULL,"_CLOSE_ALL_UIAPPS_IMMEDIATE",0},
{0x818C6CA9B659E8ECULL,"_CLOSE_UIAPP",14},
{0x2FF10C9C3F92277EULL,"_CLOSE_UIAPP_BY_HASH",4},
{0x04428420A248A354ULL,"_CLOSE_UIAPP_BY_HASH_IMMEDIATE",4},
{0x3015635426D1B17CULL,"_CLOSE_UIAPP_IMMEDIATE",14},
{0x96FD694FE5BE55DCULL,"_GET_UIAPP_CURRENT_ACTIVITY_BY_HASH",4},
/*CREW*/
{0x58D378AF2C8765B7ULL,0,3},
{0x1F471B79ACC90BEFULL,"NETWORK_CLAN_GET_LOCAL_MEMBERSHIPS_COUNT",0},
{0x48DE78AF2C8885B8ULL,"NETWORK_CLAN_GET_MEMBERSHIP_DESC",25},
{0xA134777FF7F33331ULL,"NETWORK_CLAN_IS_EMBLEM_READY",64},
{0xEEE6EACBE8874FBAULL,"NETWORK_CLAN_PLAYER_GET_DESC",306},
{0xB124B57F571D8F18ULL,"NETWORK_CLAN_PLAYER_IS_ACTIVE",7},
{0x113E6E3E50E286B0ULL,"NETWORK_CLAN_RELEASE_EMBLEM",3},
{0x13518FF1C6B28938ULL,"NETWORK_CLAN_REQUEST_EMBLEM",3},
{0x579CCED0265D4896ULL,"NETWORK_CLAN_SERVICE_IS_VALID",0},
{0xE532D6811B3A4D2AULL,"NETWORK_FIND_GAMERS_IN_CREW",1},
{0x9AA46BADAD0E27EDULL,"NETWORK_GET_PRIMARY_CLAN_DATA_CLEAR",0},
{0xC080FF658B2E41DAULL,"NETWORK_GET_PRIMARY_CLAN_DATA_NEW",23},
{0xB5074DB804E28CE7ULL,"NETWORK_GET_PRIMARY_CLAN_DATA_PENDING",0},
{0xCE86D8191B762107ULL,"NETWORK_GET_PRIMARY_CLAN_DATA_START",81},
{0x5B4F04F19376A0BAULL,"NETWORK_GET_PRIMARY_CLAN_DATA_SUCCESS",0},
{0x8E2143144B8E188DULL,"_NETWORK_ACCEPT_CLAN_INVITE",1},
{0xC685B014CE3D988BULL,"_NETWORK_CLAN_INVITE_PLAYER",3},
{0xC080FF658B2E51DAULL,"_NETWORK_CLAN_SET_ACTIVE",3},
/*UISTATEMACHINE*/
{0xF7C180F57F85D0B8ULL,"UI_STATE_MACHINE_CAN_REQUEST_TRANSITION",3},
{0x4C6F2C4B7A03A266ULL,"UI_STATE_MACHINE_CREATE",5},
{0x4EB122210A90E2D8ULL,"UI_STATE_MACHINE_DESTROY",3},
{0x2738D68D2B4E09E7ULL,"UI_STATE_MACHINE_DESTROY_AND_CLEAR",7},
{0x5D15569C0FEBF757ULL,"UI_STATE_MACHINE_EXISTS",3},
{0x6B9FE4F0BA521A19ULL,"UI_STATE_MACHINE_REQUEST_EXIT",5},
{0x7EA9C3547E80350EULL,"UI_STATE_MACHINE_REQUEST_TRANSITION",5},
{0x3B7519720C9DCB45ULL,"_UIFLOWBLOCK_ENTER",5},
{0x10A93C057B6BD944ULL,"_UIFLOWBLOCK_IS_LOADED",3},
{0xF320A77DD5F781DFULL,"_UIFLOWBLOCK_RELEASE",3},
{0xC0081B34E395CE48ULL,"_UIFLOWBLOCK_REQUEST",3},
{0x11E73195E735B25BULL,"_UI_STATE_MACHINE_IS_EXITED",4},
/*UNLOCK*/
{0xC4B660C7B6040E75ULL,"UNLOCK_IS_UNLOCKED",4},
{0x8588A14B75AF096BULL,"UNLOCK_IS_VISIBLE",4},
{0x1B7C5ADA8A6910A0ULL,"UNLOCK_SET_UNLOCKED",48},
{0x46B901A8ECDB5A61ULL,"UNLOCK_SET_VISIBLE",48},
{0x7C1C2062CFAD06FEULL,"_UNLOCK_GET_ITEM_ROLE_UNLOCK_INFO",13},
{0x66BF197E066050DEULL,"_UNLOCK_IS_LOOTABLE",4},
{0x644166BA7AA49DEAULL,"_UNLOCK_IS_NEW",4},
{0x6B6369647F26F09FULL,"_UNLOCK_IS_UNLOCK_FLAG_SET",11},
{0xA6D79C7AEF870A99ULL,"_UNLOCK_SET_NEW",48},
/*MONEY*/
{0x07AD9E43FD478527ULL,0,5},
{0xA46FD001D1BE896CULL,0,0},
{0x466BC8769CF26A7AULL,"_MONEY_DECREMENT_CASH_BALANCE",1},
{0x0C02DABFA3B98176ULL,"_MONEY_GET_CASH_BALANCE",0},
{0xBC3422DC91667621ULL,"_MONEY_INCREMENT_CASH_BALANCE",31},
{0x8A67120DBC299525ULL,"_NETWORK_GET_CASH_BALANCE",0},
{0x282D36FF103D78DFULL,"_NETWORK_GET_STRING_CASH_BALANCE",0},
{0xAEC5F0119867E457ULL,"_NETWORK_IS_MONEY_BALANCE_NOT_LESS_THAN",18},
/*UISTICKYFEED*/
{0x00A15B94CBA4F76FULL,"_UI_STICKY_FEED_CLEAR_MESSAGE",1},
{0x815C4065AE6E6071ULL,"_UI_STICKY_FEED_CREATE_DEATH_FAIL_MESSAGE",22},
{0x9F2CC2439A04E7BAULL,"_UI_STICKY_FEED_CREATE_ERROR_MESSAGE",22},
{0x339E16B41780FC35ULL,"_UI_STICKY_FEED_CREATE_WARNING_MESSAGE",22},
{0x07954320D77F6A3DULL,"_UI_STICKY_FEED_GET_MESSAGE_STATE",1},
{0xF8806EC3FF840FDCULL,"_UI_STICKY_FEED_IS_ALERT_SCREEN_ACTIVE",0},
{0xC5C395C60B542A3CULL,"_UI_STICKY_FEED_IS_CHANNEL_ACTIVE",1},
{0xBC6F454E310124DAULL,"_UI_STICKY_FEED_UPDATE_MESSAGE",39},
/*COMPAPP*/
{0x29C733459A9011EBULL,0,106},
{0x74BCCEB233AD95B2ULL,0,9},
{0x7AF1BB4504EA5ED9ULL,0,0},
{0xB6FD96420C0126A1ULL,0,48},
{0xCCB4635A071FB62DULL,0,0},
/*GOOGLE_ANALYTICS*/
{0x87BBCC4360A9BDE3ULL,"_GOOGLE_ANALYTICS_END_EVENT",0},
{0xC6DE040378364798ULL,"_GOOGLE_ANALYTICS_POP_PAGE",14},
{0xD43A616AE3AC4EF6ULL,"_GOOGLE_ANALYTICS_PUSH_PAGE",14},
{0x1C54F031D7C0F7ACULL,"_GOOGLE_ANALYTICS_START_EVENT",307},
/*UIEVENTS*/
{0xE24E957294241444ULL,"EVENTS_UI_GET_MESSAGE",13},
{0x67ED5A7963F2F722ULL,"EVENTS_UI_IS_PENDING",4},
{0x90237103F27F7937ULL,"EVENTS_UI_PEEK_MESSAGE",13},
{0x8E8A2369F48EC839ULL,"EVENTS_UI_POP_MESSAGE",4},
/*SOCIALCLUBFEED*/
{0x068332D20CB6F897ULL,"SC_FEED_HUB_HAS_NEW_DATA",0},
{0xEFB64240F6B17817ULL,"_SC_FEED_SUBMIT_PRESET_MESSAGE",18},
};
#define RDO_N ((int)(sizeof(RDO) / sizeof(RDO[0])))
static uint64_t s_addr[RDO_N];
static uint16_t s_byHash[RDO_N];
static int s_resolved, s_found;
static int s_rootPage;
static int s_ns, s_nsPage;
static int s_base, s_sel = -1;
static int s_argI[RDO_ARGS], s_argP[RDO_ARGS];
static uint64_t s_argBuf[RDO_ARGS][4];
static uint64_t s_ret;
static char s_str[64] = "hello";
static char s_title[128], s_lbl[RDO_PER][96], s_argLbl[RDO_ARGS][64],
s_retLbl[48];
static void rdo_hex64(char *out, size_t cap, uint64_t v) {
snprintf(out, cap, "0x%08X%08X", (unsigned)(v >> 32), (unsigned)v);
}
static int rdo_argc(int id) { return (int)strlen(RDO_SIG[RDO[id].sig]); }
static void rdo_name(int id, char *out, size_t cap) {
if (RDO[id].name) snprintf(out, cap, "%s", RDO[id].name);
else { char h[24]; rdo_hex64(h, sizeof h, RDO[id].h); snprintf(out, cap,
"_%s", h); }
}
static int rdo_ns_of(int id) {
for (int i = 0; i < RDO_NS; i++)
if (id >= (int)RDO_NSFIRST[i] && id < (int)RDO_NSFIRST[i] +
(int)RDO_NSCOUNT[i]) return i;
return 0;
}
static int rdo_kind(int c) {
if (c == 2) return 1;
if (c == 3) return 2;
if (c == 8 || c == 9) return 3;
if ((c >= 10 && c <= 15) || c == 24) return 4;
return 0;
}
static void rdo_reset_args(void) {
memset(s_argI, 0, sizeof s_argI);
memset(s_argP, 0, sizeof s_argP);
memset(s_argBuf, 0, sizeof s_argBuf);
s_ret = 0;
snprintf(s_retLbl, sizeof s_retLbl, "ret = -");
}
static void rdo_resolve(void) {
if (s_resolved) return;
s_resolved = 1;
for (int i = 0; i < RDO_N; i++) s_byHash[i] = (uint16_t)i;
for (int i = 1; i < RDO_N; i++) {
uint16_t v = s_byHash[i]; uint64_t vh = RDO[v].h; int j = i - 1;
while (j >= 0 && RDO[s_byHash[j]].h > vh) { s_byHash[j + 1] =
s_byHash[j]; j--; }
s_byHash[j + 1] = v;
}
const uint8_t *base = (const uint8_t *)(uintptr_t)g_base;
if (!base) return;
uint64_t phoff = *(const uint64_t *)(base + 0x20);
uint16_t phent = *(const uint16_t *)(base + 0x36);
uint16_t phnum = *(const uint16_t *)(base + 0x38);
if (!phoff || phent < 0x38 || !phnum || phnum > 128) return;
for (int pass = 0; pass < 2 && s_found < RDO_N; pass++) {
for (int p = 0; p < phnum && s_found < RDO_N; p++) {
const uint8_t *ph = base + phoff + (uint64_t)p * phent;
if (*(const uint32_t *)ph != 1) continue;
uint64_t vaddr = *(const uint64_t *)(ph + 0x10);
uint64_t filesz = *(const uint64_t *)(ph + 0x20);
if (filesz < 16) continue;
const uint8_t *seg = base + vaddr;
for (uint64_t o = 0; o + 16 < filesz; o++) {
if (seg[o] != 0x48 || seg[o + 1] != 0xB9) continue;
if (pass == 0 && !(seg[o + 10] == 0x48 && seg[o + 11] == 0x8D
&& seg[o + 12] == 0x15)) continue;
uint64_t h; memcpy(&h, seg + o + 2, 8);
int lo = 0, hi = RDO_N - 1;
while (lo <= hi) {
int mid = (lo + hi) >> 1;
uint64_t mh = RDO[s_byHash[mid]].h;
if (mh == h) {
uint16_t id = s_byHash[mid];
if (!s_addr[id]) { s_addr[id] = vaddr + o; s_found++; }
break;
}
if (mh < h) lo = mid + 1; else hi = mid - 1;
}
}
}
}
}
static void rdo_ns_page(void);
static void rdo_native_page(void);
static void rdo_root_prev(void) { if (s_rootPage > 0) s_rootPage--; }
static void rdo_root_next(void) { if ((s_rootPage + 1) * RDO_NS_PER < RDO_NS)
s_rootPage++; }
static void rdo_prev(void) { if (s_nsPage > 0) s_nsPage--; }
static void rdo_next(void) { if ((s_nsPage + 1) * RDO_PER <
(int)RDO_NSCOUNT[s_ns]) s_nsPage++; }
#define RDO_NS_FN(i) static void rdo_ns_##i(void) { s_ns = (i); s_nsPage = 0; rdo_ns_page(); }
RDO_NS_FN(0) RDO_NS_FN(1) RDO_NS_FN(2) RDO_NS_FN(3) RDO_NS_FN(4) RDO_NS_FN(5)
RDO_NS_FN(6) RDO_NS_FN(7) RDO_NS_FN(8) RDO_NS_FN(9) RDO_NS_FN(10) RDO_NS_FN(11)
RDO_NS_FN(12) RDO_NS_FN(13) RDO_NS_FN(14) RDO_NS_FN(15) RDO_NS_FN(16)
RDO_NS_FN(17) RDO_NS_FN(18) RDO_NS_FN(19) RDO_NS_FN(20) RDO_NS_FN(21)
RDO_NS_FN(22) RDO_NS_FN(23) RDO_NS_FN(24) RDO_NS_FN(25) RDO_NS_FN(26)
static void (*const rdo_nsFn[RDO_NS])(void) = { rdo_ns_0, rdo_ns_1, rdo_ns_2,
rdo_ns_3, rdo_ns_4, rdo_ns_5, rdo_ns_6, rdo_ns_7, rdo_ns_8, rdo_ns_9,
rdo_ns_10, rdo_ns_11, rdo_ns_12, rdo_ns_13, rdo_ns_14, rdo_ns_15, rdo_ns_16,
rdo_ns_17, rdo_ns_18, rdo_ns_19, rdo_ns_20, rdo_ns_21, rdo_ns_22, rdo_ns_23,
rdo_ns_24, rdo_ns_25, rdo_ns_26 };
#define RDO_ROW_FN(i) static void rdo_row_##i(void) { int t = s_base + (i); if (s_sel != t) { s_sel = t; rdo_reset_args(); } rdo_native_page(); }
RDO_ROW_FN(0) RDO_ROW_FN(1) RDO_ROW_FN(2) RDO_ROW_FN(3) RDO_ROW_FN(4)
RDO_ROW_FN(5) RDO_ROW_FN(6) RDO_ROW_FN(7) RDO_ROW_FN(8) RDO_ROW_FN(9)
RDO_ROW_FN(10) RDO_ROW_FN(11) RDO_ROW_FN(12) RDO_ROW_FN(13) RDO_ROW_FN(14)
RDO_ROW_FN(15) RDO_ROW_FN(16)
static void (*const rdo_rowFn[RDO_PER])(void) = { rdo_row_0, rdo_row_1,
rdo_row_2, rdo_row_3, rdo_row_4, rdo_row_5, rdo_row_6, rdo_row_7, rdo_row_8,
rdo_row_9, rdo_row_10, rdo_row_11, rdo_row_12, rdo_row_13, rdo_row_14,
rdo_row_15, rdo_row_16 };
void rdo_root(void) {
rdo_resolve();
int npages = (RDO_NS + RDO_NS_PER - 1) / RDO_NS_PER;
if (s_rootPage >= npages) s_rootPage = 0;
int first = s_rootPage * RDO_NS_PER;
int n = RDO_NS - first; if (n > RDO_NS_PER) n = RDO_NS_PER;
snprintf(s_title, sizeof s_title, "RDO ONLINE %d/%d %d/%d", s_found, RDO_N,
s_rootPage + 1, npages);
ui_title(s_title);
for (int i = 0; i < n; i++) ui_submenu(RDO_NSNAME[first + i],
rdo_nsFn[first + i]);
if (s_rootPage > 0) ui_action("<< PREV", rdo_root_prev);
if (s_rootPage + 1 < npages) ui_action("NEXT >>", rdo_root_next);
}
static void rdo_ns_page(void) {
int first = (int)RDO_NSFIRST[s_ns], count = (int)RDO_NSCOUNT[s_ns];
int pages = (count + RDO_PER - 1) / RDO_PER;
if (s_nsPage >= pages) s_nsPage = 0;
s_base = first + s_nsPage * RDO_PER;
int n = first + count - s_base; if (n > RDO_PER) n = RDO_PER;
snprintf(s_title, sizeof s_title, "%s %d/%d (%d)", RDO_NSNAME[s_ns],
s_nsPage + 1, pages, count);
ui_title(s_title);
for (int i = 0; i < n; i++) {
int id = s_base + i;
char nm[72];
rdo_name(id, nm, sizeof nm);
snprintf(s_lbl[i], sizeof s_lbl[i], "%.72s (%d)", nm, rdo_argc(id));
ui_submenu(s_lbl[i], rdo_rowFn[i]);
}
if (s_nsPage > 0) ui_action("<< PREV", rdo_prev);
if (s_nsPage + 1 < pages) ui_action("NEXT >>", rdo_next);
}
static void rdo_do_call(void) {
if (s_sel < 0 || s_sel >= RDO_N) return;
const char *sig = RDO_SIG[RDO[s_sel].sig];
int argc = (int)strlen(sig);
uint64_t a[RDO_ARGS];
memset(a, 0, sizeof a);
for (int i = 0; i < argc && i < RDO_ARGS; i++) {
int code = sig[i] - 'a';
switch (rdo_kind(code)) {
case 1: { union { float f; uint32_t u; } cv; cv.f = (float)s_argI[i] /
100.0f; a[i] = cv.u; } break;
case 3: a[i] = s_argP[i] ? (uint64_t)(uintptr_t)s_str : 0; break;
case 4: a[i] = s_argP[i] ? (uint64_t)(uintptr_t)&s_argBuf[i][0] : 0;
break;
default: a[i] = (uint64_t)(int64_t)s_argI[i]; break;
}
}
uint64_t off = s_addr[s_sel];
if (!off) { rdo_resolve(); off = s_addr[s_sel]; }
if (!off) { ui_notify("native not found in this eboot"); return; }
s_ret = nat_call(g_base, off, a, (uint32_t)argc);
snprintf(s_retLbl, sizeof s_retLbl, "ret = 0x%08X%08X", (unsigned)(s_ret >>
32), (unsigned)s_ret);
ui_notify(s_retLbl);
}
static void rdo_native_page(void) {
if (s_sel < 0 || s_sel >= RDO_N) return;
const char *sig = RDO_SIG[RDO[s_sel].sig];
int argc = (int)strlen(sig);
char nm[72];
rdo_name(s_sel, nm, sizeof nm);
snprintf(s_title, sizeof s_title, "%s::%.60s",
RDO_NSNAME[rdo_ns_of(s_sel)], nm);
ui_title(s_title);
for (int i = 0; i < argc && i < RDO_ARGS; i++) {
int code = sig[i] - 'a';
const char *tn = (code >= 0 && code <= 24) ? RDO_TYPE[code] : "?";
switch (rdo_kind(code)) {
case 1: {
int v = s_argI[i], av = v < 0 ? -v : v;
snprintf(s_argLbl[i], sizeof s_argLbl[i], "%d %s=%s%d.%02d", i + 1,
tn, v < 0 ? "-" : "", av / 100, av % 100);
ui_scroll_int(s_argLbl[i], &s_argI[i], -100000, 100000, 5);
} break;
case 2:
snprintf(s_argLbl[i], sizeof s_argLbl[i], "%d %s=%s", i + 1, tn,
s_argI[i] ? "true" : "false");
ui_toggle(s_argLbl[i], &s_argI[i]);
break;
case 3:
snprintf(s_argLbl[i], sizeof s_argLbl[i], "%d %s=%s", i + 1, tn,
s_argP[i] ? s_str : "NULL");
ui_toggle(s_argLbl[i], &s_argP[i]);
break;
case 4:
snprintf(s_argLbl[i], sizeof s_argLbl[i], "%d %s=%s", i + 1, tn,
s_argP[i] ? "&buf" : "NULL");
ui_toggle(s_argLbl[i], &s_argP[i]);
break;
default:
snprintf(s_argLbl[i], sizeof s_argLbl[i], "%d %s=%d", i + 1, tn,
s_argI[i]);
ui_scroll_int(s_argLbl[i], &s_argI[i], -1000000, 1000000, 1);
break;
}
}
ui_action("== CALL NATIVE ==", rdo_do_call);
ui_action(s_retLbl, 0);
}
/* ================== [11] features.c ================== */
FeatureState r2m_feat = {0};
// pack a float into the low 32 bits of a native arg slot
static inline uint64_t fu(float f) { union { float f; uint32_t u; } x; x.f = f;
return (uint64_t)x.u; }
// rage scrVector3: components sit in their own 8-byte slots (x@0, y@8, z@16).
// VERIFY layout on-console
typedef struct { float x; uint32_t _p0; float y; uint32_t _p1; float z;
uint32_t _p2; } ScrVec3;
// firing-pattern joaat used by rapid fire. VERIFY
#define FIRING_PATTERN_FULL_AUTO 0xC6EE6B4Cu
// joaat("ADD_REASON_DEFAULT"). rdr2's inventory rejects an add with a zero
// reason, so
// GIVE_WEAPON_TO_PED silently does nothing without this - this was the core
// weapon bug.
#define ADD_REASON_DEFAULT 0x2CD419DCu
// canonical rdr2 weapon joaat hashes (build-independent, from
// femga/rdr3_discoveries weapons.lua)
static const uint32_t WEAPONS[] = {
0x169F59F7u, // revolver cattleman
0x16D655F7u, // revolver cattleman mexican
0x7BBD1FF6u, // revolver schofield
0x0797FBF5u, // revolver double action
0x83DD5617u, // revolver double action gambler
0x5B2D26B5u, // revolver lemat
0x020D13FFu, // pistol volcanic
0x657065D6u, // pistol semiauto
0x8580C63Eu, // pistol mauser
0x5B78B8DDu, // pistol m1899
0xF5175BA1u, // repeater carbine
0xA84762ECu, // repeater winchester
0x95B24592u, // repeater henry
0x7194721Eu, // repeater evans
0x63F46DE6u, // rifle springfield
0x772C8DD6u, // rifle boltaction
0xDDF7BC1Eu, // rifle varmint
0xE1D2B317u, // sniper rollingblock
0x53944780u, // sniper carcano
0x31B7B9FEu, // shotgun pump
0x6DFA071Bu, // shotgun doublebarrel
0x2250E150u, // shotgun doublebarrel exotic
0x1765A8F8u, // shotgun sawedoff
0x63CA782Au, // shotgun repeating
0x6D9BB970u, // shotgun semiauto
0x88A8505Cu, // bow
0xD2718D48u, // throwing knives
0xA5E972D7u, // tomahawk
0x7F23B6C7u, // tomahawk ancient
0x09E12A01u, // hatchet
0x2A5CF9D6u, // hatchet hunter
0xBCC63763u, // hatchet double bit
0xEF32A25Du, // cleaver
0x28950C71u, // machete
0xDB21AC8Cu, // knife
0x1086D041u, // knife jawbone
0x67DC3FDEu, // torch
0x7067E7A7u, // molotov
0xA64DAA5Eu, // dynamite
0x7A8A724Au, // lasso
};
#define NWEAPONS (sizeof(WEAPONS) / sizeof(WEAPONS[0]))
// no native classifies "semi-auto"; hardcode the three
static const uint32_t SEMIAUTO[] = { 0x657065D6u, 0x8580C63Eu, 0x6D9BB970u };
#define NSEMIAUTO (sizeof(SEMIAUTO) / sizeof(SEMIAUTO[0]))
// long guns only - the horse saddle holsters hold long arms + bow, not
// sidearms/throwables/melee
static const uint32_t LONGARMS[] = {
0xF5175BA1u, 0xA84762ECu, 0x95B24592u, 0x7194721Eu, // repeaters
0x63F46DE6u, 0x772C8DD6u, 0xDDF7BC1Eu, // rifles
0xE1D2B317u, 0x53944780u, // snipers
0x31B7B9FEu, 0x6DFA071Bu, 0x63CA782Au, 0x6D9BB970u, // shotguns
0x88A8505Cu, // bow
};
#define NLONGARMS (sizeof(LONGARMS) / sizeof(LONGARMS[0]))
// money amounts in dollars (the game stores cents); scroller picks one
static const int MONEY_AMOUNTS[] = { 10, 50, 100, 500, 1000, 5000, 10000, 50000
};
static const char *const MONEY_LABELS[] =
{ "$10","$50","$100","$500","$1000","$5000","$10000","$50000" };
#define NMONEY (sizeof(MONEY_AMOUNTS) / sizeof(MONEY_AMOUNTS[0]))
// weather types (joaat of the lowercased name)
static const uint32_t WEATHER_HASHES[] = {
0x614A1F91u,0x30FDAF5Cu,0xBB898D2Du,0x19D4F1D9u,0x995C7F44u,0x54A69840u,0xB677829Fu,
0x7C1C4A13u,0x75A9E268u,0xEFB6EFF6u,0x23FB812Bu,0x27EA2814u,0xD61BDE01u,0x5974E8E5u,0xB17F6111u,
};
static const char *const WEATHER_NAMES[] = {
"Sunny","Clouds","Overcast","Dark","Drizzle","Rain","Thunder",
"Storm","Hail","Snow","Snow Light","Blizzard","Fog","Misty","Sandstorm",
};
#define NWEATHER (sizeof(WEATHER_HASHES) / sizeof(WEATHER_HASHES[0]))
// horse tack components (real joaat from rdr3 scripts)
static const uint32_t TACK[] = { 0xC10B5450u, 0x587DD49Fu, 0xC6C381F5u,
0x5277E9BAu, 0x508B80B9u, 0x9FD99D7Du };
#define NTACK (sizeof(TACK) / sizeof(TACK[0]))
// the wittemore (arthur's debauchery suit). shop-item component hashes from
// femga/rdr3_discoveries cloth_hash_names.lua - SP male. vest+tie pick honor variants.
static const uint32_t WITTEMORE_BLUE[] = {
0xEB679BBFu, // coat - CLOTHING_SP_COAT_HEIST01_VARIATION_01
0x91B2F27Bu, // shirt - CLOTHING_SP_SHIRT_FANCY01_VARIATION_01 (same fancy
// set, no clip)
0x0E5E7EBCu, // pants - unnamed SP male
0x8112D739u, // boots - CLOTHING_ITEM_BOOTS_PZERO_002
0x5CB81FEBu, // vest - CLOTHING_HL_PLAYER_VEST_010_1 (blue, high honor)
0xDF4A0DD2u, // tie - necktie (blue)
};
static const uint32_t WITTEMORE_RED[] = {
0xEB679BBFu, 0x91B2F27Bu, 0x0E5E7EBCu, 0x8112D739u,
0x8117E8AAu, // vest - CLOTHING_HL_PLAYER_VEST_010_4 (red, low honor)
0x6743BFCBu, // tie - CLOTHING_HL_PLAYER_NECKTIE_002_1 (red)
};
#define NWITTEMORE (sizeof(WITTEMORE_BLUE) / sizeof(WITTEMORE_BLUE[0]))
// scroller state for the money / weather / time menus - exposed for config
// save/load
static int g_cfg_money_idx = 2, g_cfg_weather_idx = 0, g_cfg_hour = 12, g_cfg_minute =
0;
#define s_money_idx g_cfg_money_idx
#define s_weather_idx g_cfg_weather_idx
#define s_hour g_cfg_hour
#define s_minute g_cfg_minute
// forward decls
static void player_page(void);
static void weapon_page(void);
static void horse_page(void);
static void give_all_weapons(void);
static void max_upgrade_all_weapons(void);
static void give_all_ammo(void);
static void give_all_weapons_to_horse(void);
static void equip_semi_auto(void);
static void equip_best_weapons(void);
static void dual_wield_enable(void);
static void dual_wield_disable(void);
static void take_all_weapons(void);
static void self_kill(void);
static void clean_player(void);
static void outfit_page(void);
static void custom_outfit_page(void);
static void beard_page(void);
static void equip_wittemore_blue(void);
static void equip_wittemore_red(void);
static void apply_custom_outfit(void);
static void clean_shave(void);
static void bonding_max(void);
static void horse_shop(void);
static void money_page(void);
static void honor_page(void);
static void worldtime_page(void);
static void settings_page(void);
static void money_add(void);
static void money_remove(void);
static void apply_weather(void);
static void apply_time(void);
static int cur_player(void) { return (int)nat_call(g_base, OFF_PLAYER_ID, 0,
0); }
static int cur_ped(void) {
int p = (int)nat_call(g_base, OFF_PLAYER_PED_ID, 0, 0);
if (!p) p = (int)nat_call(g_base, OFF_GET_PLAYER_PED, (uint64_t[]){0xFF}, 1);
return p;
}
typedef struct {
int ped, god, stamina;
} PedProtection;
static PedProtection s_player_protection, s_horse_protection;
static int s_god_player = -1;
static int s_deadeye_player = -1;
static int entity_exists(uint64_t base, int entity) {
return entity && (int)nat_call(base, OFF_DOES_ENTITY_EXIST, (uint64_t[])
{(uint32_t)entity}, 1);
}
static void set_entity_god(uint64_t base, int ped, int on) {
nat_call(base, OFF_SET_ENTITY_INVINCIBLE, (uint64_t[]){(uint32_t)ped, on},
2);
nat_call(base, OFF_SET_ENTITY_CAN_BE_DAMAGED, (uint64_t[]){(uint32_t)ped, !
on}, 2);
nat_call(base, OFF_SET_ENTITY_PROOFS, (uint64_t[]){(uint32_t)ped, on ?
0xFFFFFFFFu : 0, on}, 3);
}
static void apply_ped_protection(uint64_t base, PedProtection *state, int ped,
int god, int stamina) {
if (!entity_exists(base, ped)) ped = 0;
if (state->ped != ped) {
// undo persistent effects before moving to another entity
if (entity_exists(base, state->ped)) {
if (state->god) set_entity_god(base, state->ped, 0);
if (state->stamina)
nat_call(base, OFF_SET_PED_RESET_FLAG, (uint64_t[]){(uint32_t)state->ped, PRF_INFINITE_STAMINA, 0}, 3);
}
*state = (PedProtection){.ped = ped};
}
if (!ped) return;
if (god || state->god) set_entity_god(base, ped, god);
// reset flags expire each frame; this blocks stamina use without refilling
// it
if (stamina || state->stamina)
nat_call(base, OFF_SET_PED_RESET_FLAG, (uint64_t[]){(uint32_t)ped,
PRF_INFINITE_STAMINA, stamina}, 3);
state->god = god;
state->stamina = stamina;
}
static void apply_player_protection(uint64_t base, int player, int ped) {
if (!entity_exists(base, ped)) ped = 0;
if (s_god_player >= 0 && (!r2m_feat.god || !ped || s_god_player != player)) {
nat_call(base, OFF_SET_PLAYER_INVINCIBLE, (uint64_t[])
{(uint32_t)s_god_player, 0}, 2);
s_god_player = -1;
}
if (r2m_feat.god && ped) {
nat_call(base, OFF_SET_PLAYER_INVINCIBLE, (uint64_t[]){(uint32_t)player,
1}, 2);
s_god_player = player;
}
apply_ped_protection(base, &s_player_protection, ped, r2m_feat.god,
r2m_feat.unlimited_stamina);
}
// ---- menu layout ----
void r2m_build_root(void) {
ui_title("Main");
ui_submenu("Player", player_page);
ui_submenu("Weapon Options", weapon_page);
ui_submenu("Horse Options", horse_page);
ui_submenu("Money", money_page);
ui_submenu("Weather & Time", worldtime_page);
ui_submenu("Settings", settings_page);
ui_submenu("RDO ONLINE", rdo_root);
}
static void settings_page(void) {
ui_title("Settings");
ui_action("Save Config", r2m_config_save);
ui_action("Delete Config", r2m_config_delete);
}
static void player_page(void) {
ui_title("Player");
ui_toggle("God Mode", &r2m_feat.god);
ui_toggle("Remove Satchel", &r2m_feat.no_satchel);
ui_toggle("Never Wanted", &r2m_feat.never_wanted);
ui_toggle("Super Run", &r2m_feat.super_run);
ui_toggle("Super Swim", &r2m_feat.super_swim);
ui_toggle("Super Jump", &r2m_feat.super_jump);
ui_toggle("Invisibility", &r2m_feat.invisible);
ui_toggle("Slow Motion", &r2m_feat.slow_motion);
ui_toggle("Unlimited Stamina", &r2m_feat.unlimited_stamina);
ui_toggle("Unlimited Deadeye", &r2m_feat.unlimited_deadeye);
ui_toggle("Player Ignore", &r2m_feat.player_ignore);
ui_submenu("Honor", honor_page);
ui_submenu("Outfits", outfit_page);
ui_action("Clean Player", clean_player);
ui_action("Self Kill", self_kill);
}
static void weapon_page(void) {
ui_title("Weapon Options");
ui_action("Give All Weapons", give_all_weapons);
ui_action("Give All Ammo", give_all_ammo);
ui_action("Give All Weapons To Horse", give_all_weapons_to_horse);
ui_action("Equip Semi-Auto", equip_semi_auto);
ui_action("Equip Best Weapons", equip_best_weapons);
ui_action("Dual Wield: Enable", dual_wield_enable);
ui_action("Dual Wield: Disable", dual_wield_disable);
ui_action("Take All Weapons", take_all_weapons);
ui_action("Max Upgrade All Weapons", max_upgrade_all_weapons);
ui_toggle("Infinite Ammo", &r2m_feat.infinite_ammo);
ui_toggle("One Hit Kill", &r2m_feat.one_hit_kill);
ui_toggle("Teleport Gun", &r2m_feat.teleport_gun);
ui_toggle("Rapid Fire (exp)", &r2m_feat.rapid_fire);
ui_toggle("Perfect Accuracy (exp)", &r2m_feat.perfect_accuracy);
ui_toggle("Explosive Bullet (exp)", &r2m_feat.explosive_bullet);
}
static void horse_page(void) {
ui_title("Horse Options");
ui_toggle("Unlimited Stamina", &r2m_feat.horse_unlimited_stamina);
ui_toggle("God Mode", &r2m_feat.horse_god);
ui_toggle("Invisibility", &r2m_feat.horse_invisible);
ui_toggle("Super Run", &r2m_feat.horse_super_run);
ui_action("Bonding Level Max", bonding_max);
ui_action("Upgrade Saddle & Tack", horse_shop);
}
// ---- per-frame apply ----
void r2m_apply_all(uint64_t base) {
static FeatureState prev; // last frame, for one-shot off/restore edges
int player = (int)nat_call(base, OFF_PLAYER_ID, 0, 0);
int ped = (int)nat_call(base, OFF_PLAYER_PED_ID, 0, 0);
if (!ped) ped = (int)nat_call(base, OFF_GET_PLAYER_PED, (uint64_t[]){0xFF},
1);
apply_player_protection(base, player, ped);
// remove satchel - self-limiting strip chain, gated on the component check
if (r2m_feat.no_satchel && ped &&
(int)nat_call(base, OFF__IS_META_PED_USING_COMPONENT, (uint64_t[])
{(uint32_t)ped, HASH_SATCHELS}, 2)) {
nat_call(base, OFF_REMOVE_TAG_FROM_META_PED, (uint64_t[]){(uint32_t)ped,
HASH_SATCHELS, 0}, 3);
nat_call(base, OFF__UPDATE_PED_VARIATION, (uint64_t[]){(uint32_t)ped, 0, 0,
0, 0, 0}, 6);
nat_call(base, OFF__SET_ACTIVE_META_PED_COMPONENTS_UPDATED, (uint64_t[])
{(uint32_t)ped, 0}, 2);
}
// never wanted - set caps on enable, wipe score every frame, restore on
// disable
if (r2m_feat.never_wanted) {
if (!prev.never_wanted) {
nat_call(base, OFF_SET_MAX_WANTED_LEVEL, (uint64_t[]){0}, 1);
nat_call(base, OFF__SET_DISABLE_PLAYER_WANTED_LEVEL, (uint64_t[])
{(uint32_t)player, 1}, 2);
nat_call(base, OFF__SET_LAW_DISABLED, (uint64_t[]){1}, 1);
nat_call(base, OFF_CLEAR_PLAYER_WANTED_LEVEL, (uint64_t[])
{(uint32_t)player}, 1);
nat_call(base, OFF_CLEAR_PLAYER_PAST_CRIMES, (uint64_t[])
{(uint32_t)player}, 1);
}
nat_call(base, OFF_CLEAR_WANTED_SCORE, (uint64_t[]){(uint32_t)player}, 1);
} else if (prev.never_wanted) {
nat_call(base, OFF_SET_MAX_WANTED_LEVEL, (uint64_t[]){6}, 1); // VERIFY
// default max
nat_call(base, OFF__SET_DISABLE_PLAYER_WANTED_LEVEL, (uint64_t[])
{(uint32_t)player, 0}, 2);
nat_call(base, OFF__SET_LAW_DISABLED, (uint64_t[]){0}, 1);
}
// super run - move_rate_override is animation-only (did nothing). a forward
// impulse each frame
// while actually running is what speeds the player up. y=+20 is entity-local
// forward, flag 1 = impulse.
if (r2m_feat.super_run && ped &&
!(int)nat_call(base, OFF_IS_PED_RAGDOLL, (uint64_t[]){(uint32_t)ped}, 1)
&&
((int)nat_call(base, OFF_IS_PED_RUNNING, (uint64_t[]){(uint32_t)ped},
1) ||
(int)nat_call(base, OFF_IS_PED_SPRINTING, (uint64_t[]){(uint32_t)ped},
1)))
nat_call(base, OFF_APPLY_FORCE_TO_ENTITY,
(uint64_t[]){(uint32_t)ped, 1, fu(0.0f), fu(20.0f), fu(0.0f), fu(0.0f),
fu(0.0f), fu(0.0f),
1, 1, 1, 1, 0, 1}, 14);
if (r2m_feat.super_swim) nat_call(base, OFF_SET_SWIM_MULTIPLIER_FOR_PLAYER,
(uint64_t[]){(uint32_t)player, fu(1.49f)}, 2);
if (r2m_feat.super_jump) nat_call(base, OFF_SET_SUPER_JUMP_THIS_FRAME,
(uint64_t[]){(uint32_t)player}, 1); // weak in rdr2
// invisibility
if (r2m_feat.invisible) nat_call(base, OFF_SET_ENTITY_VISIBLE,
(uint64_t[]){(uint32_t)ped, 0}, 2);
else if (prev.invisible) nat_call(base, OFF_SET_ENTITY_VISIBLE,
(uint64_t[]){(uint32_t)ped, 1}, 2);
// slow motion
if (r2m_feat.slow_motion) nat_call(base, OFF_SET_TIME_SCALE, (uint64_t[])
{fu(0.3f)}, 1);
else if (prev.slow_motion) nat_call(base, OFF_SET_TIME_SCALE, (uint64_t[])
{fu(1.0f)}, 1);
// unlimited deadeye - _MODIFY_INFINITE_TRAIL_VISION blocks drain on both
// deadeye and
// eagle eye like the engine's own cheat does. persist flag is on the player
// so it only
// needs an edge call; pin the core each frame so the gauge reads full.
if (r2m_feat.unlimited_deadeye && ped) {
if (s_deadeye_player >= 0 && s_deadeye_player != player)
nat_call(base, OFF__MODIFY_INFINITE_TRAIL_VISION, (uint64_t[])
{(uint32_t)s_deadeye_player, 0}, 2); // release old player
if (s_deadeye_player != player) {
nat_call(base, OFF__MODIFY_INFINITE_TRAIL_VISION, (uint64_t[])
{(uint32_t)player, 1}, 2);
s_deadeye_player = player;
}
nat_call(base, OFF__SET_ATTRIBUTE_CORE_VALUE, (uint64_t[]){(uint32_t)ped,
2, 100}, 3); // core 2 = deadeye
} else if (s_deadeye_player >= 0) {
nat_call(base, OFF__MODIFY_INFINITE_TRAIL_VISION, (uint64_t[])
{(uint32_t)s_deadeye_player, 0}, 2);
s_deadeye_player = -1;
}
// player ignore
if (r2m_feat.player_ignore) nat_call(base, OFF_SET_EVERYONE_IGNORE_PLAYER,
(uint64_t[]){(uint32_t)player, 1}, 2);
else if (prev.player_ignore) nat_call(base, OFF_SET_EVERYONE_IGNORE_PLAYER,
(uint64_t[]){(uint32_t)player, 0}, 2);
// infinite ammo - clip native stops reloads; reserve ammo is PER-WEAPON (hash arg), so loop
// over the weapon set. the old call passed weaponHash 0 which targets
// nothing, so reserve kept draining.
if (r2m_feat.infinite_ammo && ped) {
nat_call(base, OFF__SET_PED_INFINITE_AMMO_CLIP, (uint64_t[]){(uint32_t)ped,
1}, 2);
for (unsigned i = 0; i < NWEAPONS; i++)
nat_call(base, OFF_SET_PED_INFINITE_AMMO, (uint64_t[]){(uint32_t)ped, 1,
WEAPONS[i]}, 3);
} else if (prev.infinite_ammo && ped) {
nat_call(base, OFF__SET_PED_INFINITE_AMMO_CLIP, (uint64_t[]){(uint32_t)ped,
0}, 2);
for (unsigned i = 0; i < NWEAPONS; i++)
nat_call(base, OFF_SET_PED_INFINITE_AMMO, (uint64_t[]){(uint32_t)ped, 0,
WEAPONS[i]}, 3);
}
// one hit kill - damage modifier (simpler than looping instant-kill groups)
if (r2m_feat.one_hit_kill) nat_call(base,
OFF_SET_PLAYER_WEAPON_DAMAGE_MODIFIER, (uint64_t[]){(uint32_t)player,
fu(1000.0f)}, 2);
else if (prev.one_hit_kill) nat_call(base,
OFF_SET_PLAYER_WEAPON_DAMAGE_MODIFIER, (uint64_t[]){(uint32_t)player,
fu(1.0f)}, 2);
// rapid fire - experimental, these likely only govern ai firing. VERIFY
if (r2m_feat.rapid_fire) {
nat_call(base, OFF_SET_PED_SHOOT_RATE, (uint64_t[]){(uint32_t)ped, 1000},
2);
nat_call(base, OFF_SET_PED_FIRING_PATTERN, (uint64_t[]){(uint32_t)ped,
FIRING_PATTERN_FULL_AUTO}, 2);
}
// perfect accuracy - experimental, affects auto-aim/deadeye not manual aim.
// VERIFY
if (r2m_feat.perfect_accuracy) {
nat_call(base, OFF__SET_PLAYER_TOTAL_ACCURACY_MODIFIER, (uint64_t[])
{(uint32_t)player, fu(100.0f)}, 2);
nat_call(base, OFF_SET_PED_ACCURACY, (uint64_t[]){(uint32_t)ped, 100}, 2);
} else if (prev.perfect_accuracy) {
nat_call(base, OFF__SET_PLAYER_TOTAL_ACCURACY_MODIFIER, (uint64_t[])
{(uint32_t)player, fu(1.0f)}, 2);
}
// explosive bullet - detonate at each NEW shot impact. the last-impact coord persists, so
// dedupe or it re-blasts every frame at the same spot. type 25 = EXP_TAG_DYNAMITE (4 was molotov).
{
static float eb_lx, eb_ly, eb_lz; static int eb_primed;
if (r2m_feat.explosive_bullet && ped) {
if (!prev.explosive_bullet) eb_primed = 0; // fresh enable: baseline
// off a stale impact
ScrVec3 c; memset(&c, 0, sizeof c);
int hit = (int)nat_call(base, OFF_GET_PED_LAST_WEAPON_IMPACT_COORD,
(uint64_t[]){(uint32_t)ped, (uint64_t)
(uintptr_t)&c}, 2);
if (hit && (!eb_primed || c.x != eb_lx || c.y != eb_ly || c.z != eb_lz))
{
if (eb_primed)
nat_call(base, OFF_ADD_OWNED_EXPLOSION,
(uint64_t[]){(uint32_t)ped, fu(c.x), fu(c.y), fu(c.z), 25,
fu(1.0f), 1, 0, fu(1.0f)}, 9);
eb_lx = c.x; eb_ly = c.y; eb_lz = c.z; eb_primed = 1;
}
} else {
eb_primed = 0;
}
}
// teleport gun - jump to each NEW shot impact. the last-impact coord
// persists, so without a
// dedupe it yanks you back every frame; +1z keeps you from clipping into the
// ground.
{
static float tg_lx, tg_ly, tg_lz; static int tg_primed;
if (r2m_feat.teleport_gun && ped) {
if (!prev.teleport_gun) tg_primed = 0; // fresh enable: baseline, don't warp on a stale impact
ScrVec3 c; memset(&c, 0, sizeof c);
int hit = (int)nat_call(base, OFF_GET_PED_LAST_WEAPON_IMPACT_COORD,
(uint64_t[]){(uint32_t)ped, (uint64_t)
(uintptr_t)&c}, 2);
if (hit && (!tg_primed || c.x != tg_lx || c.y != tg_ly || c.z != tg_lz))
{
if (tg_primed)
nat_call(base, OFF_SET_ENTITY_COORDS,
(uint64_t[]){(uint32_t)ped, fu(c.x), fu(c.y), fu(c.z + 1.0f), 0, 0,
0, 0}, 8);
tg_lx = c.x; tg_ly = c.y; tg_lz = c.z; tg_primed = 1;
}
} else {
tg_primed = 0;
}
}
// ---- horse: resolve the mount, apply to it ----
int anyHorse = r2m_feat.horse_unlimited_stamina || r2m_feat.horse_god ||
r2m_feat.horse_invisible || r2m_feat.horse_super_run ||
prev.horse_god || prev.horse_invisible ||
prev.horse_unlimited_stamina;
int mount = 0;
if (anyHorse && ped &&
(int)nat_call(base, OFF_IS_PED_ON_MOUNT, (uint64_t[]){(uint32_t)ped}, 1))
{
mount = (int)nat_call(base, OFF_GET_MOUNT, (uint64_t[]){(uint32_t)ped}, 1);
}
int protectedHorse = mount;
if (!protectedHorse && ped && (r2m_feat.horse_god ||
r2m_feat.horse_unlimited_stamina)) {
// keep the last horse protected after dismounting
protectedHorse = s_horse_protection.ped;
if (!entity_exists(base, protectedHorse))
protectedHorse = (int)nat_call(base, OFF__GET_SADDLE_HORSE_FOR_PLAYER,
(uint64_t[]){(uint32_t)player}, 1);
}
apply_ped_protection(base, &s_horse_protection, protectedHorse,
r2m_feat.horse_god, r2m_feat.horse_unlimited_stamina);
if (mount) {
// invisibility - SET_ENTITY_VISIBLE(false) cascades to the attached rider
// and hides the player;
// alpha fades only the mount's own drawables, so the rider stays visible.
if (r2m_feat.horse_invisible) nat_call(base, OFF_SET_ENTITY_ALPHA,
(uint64_t[]){(uint32_t)mount, 0, 0}, 3);
else if (prev.horse_invisible) nat_call(base, OFF_RESET_ENTITY_ALPHA,
(uint64_t[]){(uint32_t)mount}, 1);
// super run - impulse each frame while the horse is actually galloping
// (move-rate was anim-only)
if (r2m_feat.horse_super_run &&
!(int)nat_call(base, OFF_IS_PED_RAGDOLL, (uint64_t[]){(uint32_t)mount},
1) &&
((int)nat_call(base, OFF_IS_PED_RUNNING, (uint64_t[])
{(uint32_t)mount}, 1) ||
(int)nat_call(base, OFF_IS_PED_SPRINTING, (uint64_t[])
{(uint32_t)mount}, 1)))
nat_call(base, OFF_APPLY_FORCE_TO_ENTITY,
(uint64_t[]){(uint32_t)mount, 1, fu(0.0f), fu(20.0f), fu(0.0f),
fu(0.0f), fu(0.0f), fu(0.0f),
1, 1, 1, 1, 0, 1}, 14);
}
// freeze time - pause/unpause the in-game clock on the toggle edge
if (r2m_feat.freeze_time && !prev.freeze_time) nat_call(base, OFF_PAUSE_CLOCK,
(uint64_t[]){1, 0}, 2);
else if (!r2m_feat.freeze_time && prev.freeze_time) nat_call(base,
OFF_PAUSE_CLOCK, (uint64_t[]){0, 0}, 2);
prev = r2m_feat;
}
// ---- one-shot actions ----
// one corrected GIVE_WEAPON_TO_PED call. inHand=1 forces it drawn, else
// holstered.
// args: ped, weapon, ammo, forceInHand, forceInHolster,
// attachPoint(0=primary),
// allowMultipleCopies(0 so re-give does not stack), 0.5f, 1.0f,
// // addReason(must be valid), ignoreUnlocks, degradation, p12
static void give_one_weapon(int ped, uint32_t w, int ammo, int inHand) {
// 11th arg = bIgnoreUnlocks MUST be 1: with 0, story/unlock-locked weapons
// are silently
// rejected (that was the partial give-all bug).
nat_call(g_base, OFF_GIVE_WEAPON_TO_PED,
(uint64_t[]){(uint32_t)ped, w, (uint32_t)ammo, inHand ? 1u : 0u, inHand ?
0u : 1u,
0, 0, fu(0.5f), fu(1.0f), ADD_REASON_DEFAULT, 1, fu(0.0f), 0},
13);
nat_call(g_base, OFF_SET_PED_AMMO, (uint64_t[]){(uint32_t)ped, w,
(uint32_t)ammo}, 3);
}
static void give_all_weapons(void) {
int ped = cur_ped(); if (!ped) return;
for (unsigned i = 0; i < NWEAPONS; i++)
give_one_weapon(ped, WEAPONS[i], 500, 0); // holster each; they land in
// the wheel
ui_notify("all weapons given");
}
// ---- max upgrade all weapons ----
// one functional "max" part per exclusive slot (longest barrel, extended clip/mag/tube, wide
// iron sight, grip/stock, scope on bolt rifles). cosmetic variants and FRAME_VERTDATA are left
// out (FRAME_VERTDATA breaks other parts' colors). component joaats from rdr3_discoveries.
static const uint32_t UC_CATTLEMAN[] = { 0xDC341AAFu, 0x7FD24272u,
0x1B0D8E5Bu };
static const uint32_t UC_SCHOFIELD[] = { 0xE4297827u, 0x3DC5FDB4u,
0x1AC7DA45u };
static const uint32_t UC_DBLACTION[] = { 0xF3F3B915u, 0x12CCC827u,
0x07B98DFAu };
static const uint32_t UC_LEMAT[] = { 0xDAF3F542u, 0xFFC04F8Cu,
0x1D3BC7CBu };
static const uint32_t UC_VOLCANIC[] = { 0x060E9CC0u, 0x50751553u,
0x9F63E06Fu };
static const uint32_t UC_SEMIPISTOL[] = { 0x1C1B73B5u, 0xAED91016u,
0x4996CF3Bu, 0x450D34A6u };
static const uint32_t UC_MAUSER[] = { 0x23EEE15Du, 0xD530C2F5u,
0x1A81703Bu, 0xB668EC21u };
static const uint32_t UC_M1899[] = { 0x6320A202u, 0xED5F4FD1u,
0x6E10FF97u, 0x1238DDA2u };
static const uint32_t UC_CARBINE[] = { 0x8E4EEB68u, 0xBE847594u,
0x841D047Eu, 0xF0155D7Bu };
static const uint32_t UC_WINCHESTER[] = { 0xC0039CB3u, 0x70E491BEu };
static const uint32_t UC_HENRY[] = { 0x70659657u, 0xBA8F2CB4u };
static const uint32_t UC_EVANS[] = { 0x992E47B8u, 0x19B9F165u };
static const uint32_t UC_SPRINGFIELD[] = { 0x65768D87u, 0x97DB6895u,
0x920B56D7u };
static const uint32_t UC_BOLTACTION[] = { 0x4E58B5E0u, 0x4E2B941Cu,
0x920B56D7u };
static const uint32_t UC_VARMINT[] = { 0xFCEE9E62u, 0x6F011007u,
0xB2B1CA8Du };
static const uint32_t UC_ROLLINGBLOCK[]= { 0x8D6E0798u, 0xDEE616DBu,
0x920B56D7u };
static const uint32_t UC_CARCANO[] = { 0x570DC440u, 0xEE3095C6u,
0x82A9B7B5u };
static const uint32_t UC_SG_PUMP[] = { 0xE8218EBCu, 0x16269609u,
0xADA238F1u, 0xF98B3538u };
static const uint32_t UC_SG_DOUBLE[] = { 0xA1371765u, 0xA2909F48u,
0x575F58BEu, 0x2D6A1AFCu };
static const uint32_t UC_SG_SAWED[] = { 0xF9AAA5A2u, 0xD2F83D2Du,
0xC69F8FC9u };
static const uint32_t UC_SG_REPEAT[] = { 0x59D6C67Fu, 0x95688A19u,
0xE963C18Fu };
static const uint32_t UC_SG_SEMI[] = { 0x79B1589Cu, 0xB57E782Du,
0x099EE88Fu };
typedef struct { uint32_t weapon; const uint32_t *comps; unsigned n; }
WeaponUpgrade;
#define UG(w, arr) { (w), (arr), (unsigned)(sizeof(arr) / sizeof((arr)[0])) }
static const WeaponUpgrade WEAPON_UPGRADES[] = {
UG(0x169F59F7u, UC_CATTLEMAN), UG(0x7BBD1FF6u, UC_SCHOFIELD),
UG(0x0797FBF5u, UC_DBLACTION), UG(0x5B2D26B5u, UC_LEMAT),
UG(0x020D13FFu, UC_VOLCANIC), UG(0x657065D6u, UC_SEMIPISTOL),
UG(0x8580C63Eu, UC_MAUSER), UG(0x5B78B8DDu, UC_M1899),
UG(0xF5175BA1u, UC_CARBINE), UG(0xA84762ECu, UC_WINCHESTER),
UG(0x95B24592u, UC_HENRY), UG(0x7194721Eu, UC_EVANS),
UG(0x63F46DE6u, UC_SPRINGFIELD), UG(0x772C8DD6u, UC_BOLTACTION),
UG(0xDDF7BC1Eu, UC_VARMINT), UG(0xE1D2B317u, UC_ROLLINGBLOCK),
UG(0x53944780u, UC_CARCANO), UG(0x31B7B9FEu, UC_SG_PUMP),
UG(0x6DFA071Bu, UC_SG_DOUBLE), UG(0x1765A8F8u, UC_SG_SAWED),
UG(0x63CA782Au, UC_SG_REPEAT), UG(0x6D9BB970u, UC_SG_SEMI),
};
#define NUPGRADES (sizeof(WEAPON_UPGRADES) / sizeof(WEAPON_UPGRADES[0]))
static void max_upgrade_all_weapons(void) {
int ped = cur_ped(); if (!ped) return;
for (unsigned i = 0; i < NUPGRADES; i++) {
const WeaponUpgrade *u = &WEAPON_UPGRADES[i];
give_one_weapon(ped, u->weapon, 500, 0); // must own the gun before a
// component attaches
// _GIVE_WEAPON_COMPONENT_TO_ENTITY(entity, componentHash, weaponHash,
// p3=1) - component THEN weapon
for (unsigned j = 0; j < u->n; j++)
nat_call(g_base, OFF__GIVE_WEAPON_COMPONENT_TO_ENTITY,
(uint64_t[]){(uint32_t)ped, u->comps[j], u->weapon, 1}, 4);
}
ui_notify("all weapons maxed");
}
static void give_all_ammo(void) {
int ped = cur_ped(); if (!ped) return;
for (unsigned i = 0; i < NWEAPONS; i++) {
uint32_t w = WEAPONS[i];
// own the weapon first - SET_PED_AMMO / GET_PED_AMMO_TYPE_FROM_WEAPON are no-ops on an unowned
// weapon (type resolves to 0), so the old refill never applied. give_one_weapon re-tops ammo.
give_one_weapon(ped, w, 500, 0);
nat_call(g_base, OFF__ENABLE_ALL_SPECIAL_AMMO_FOR_PED, (uint64_t[])
{(uint32_t)ped, w}, 2);
uint32_t at = (uint32_t)nat_call(g_base, OFF_GET_PED_AMMO_TYPE_FROM_WEAPON,
(uint64_t[]){(uint32_t)ped, w}, 2);
if (at) nat_call(g_base, OFF_SET_PED_AMMO_BY_TYPE, (uint64_t[])
{(uint32_t)ped, at, 500}, 3); // shared pool
nat_call(g_base, OFF_SET_PED_AMMO, (uint64_t[]){(uint32_t)ped, w, 500}, 3);
// per-weapon
}
ui_notify("ammo refilled");
}
// give the whole arsenal, then show the long guns on the horse saddle holsters
static void give_all_weapons_to_horse(void) {
int ped = cur_ped(); if (!ped) return;
if (!(int)nat_call(g_base, OFF_IS_PED_ON_MOUNT, (uint64_t[]){(uint32_t)ped},
1)) { ui_notify("mount a horse first"); return; }
int mount = (int)nat_call(g_base, OFF_GET_MOUNT, (uint64_t[]){(uint32_t)ped},
1);
if (!mount) { ui_notify("mount a horse first"); return; }
for (unsigned i = 0; i < NWEAPONS; i++) give_one_weapon(ped, WEAPONS[i], 500,
0);
nat_call(g_base, OFF__DELETE_WEAPON_OBJECTS_ON_HORSE, (uint64_t[])
{(uint32_t)mount}, 1); // clean rack first
// attach each long arm: (horse, weaponHash, ownerPed). saddle only shows ~2
// at once, rest stay owned
for (unsigned i = 0; i < NLONGARMS; i++)
nat_call(g_base, OFF__ATTACH_WEAPON_TO_HORSE_HOLSTER, (uint64_t[])
{(uint32_t)mount, LONGARMS[i], (uint32_t)ped}, 3);
ui_notify("weapons on the horse");
}
static void equip_semi_auto(void) {
int ped = cur_ped(); if (!ped) return;
give_one_weapon(ped, SEMIAUTO[0], 500, 1); // primary drawn (forces
// stream+draw now)
for (unsigned i = 1; i < NSEMIAUTO; i++) give_one_weapon(ped, SEMIAUTO[i],
500, 0);
nat_call(g_base, OFF_SET_CURRENT_PED_WEAPON, (uint64_t[]){(uint32_t)ped,
SEMIAUTO[0], 1, 0, 0, 0}, 6);
}
static void equip_best_weapons(void) {
int ped = cur_ped(); if (!ped) return;
int best = (int)nat_call(g_base, OFF_GET_BEST_PED_WEAPON, (uint64_t[])
{(uint32_t)ped, 0, 0}, 3);
if (best) nat_call(g_base, OFF_SET_CURRENT_PED_WEAPON, (uint64_t[])
{(uint32_t)ped, (uint32_t)best, 1, 0, 0, 0}, 6);
}
static void dual_wield_enable(void) { int ped = cur_ped(); if (ped)
nat_call(g_base, OFF__SET_ALLOW_DUAL_WIELD, (uint64_t[]){(uint32_t)ped, 1}, 2);
}
static void dual_wield_disable(void) { int ped = cur_ped(); if (ped)
nat_call(g_base, OFF__SET_ALLOW_DUAL_WIELD, (uint64_t[]){(uint32_t)ped, 0}, 2);
}
static void take_all_weapons(void) { int ped = cur_ped(); if (ped)
nat_call(g_base, OFF_REMOVE_ALL_PED_WEAPONS, (uint64_t[]){(uint32_t)ped, 1, 1},
3); }
// wipes dirt, blood (body + face), wound decals and wetness off the player
// ped.
// same chain the game's own bathing script runs (bathing.c): env dirt + decal zones +
// blood damage + the _SET_PED_DIRT_CLEANED finisher which is what actually scrubs clothes.
static void clean_player(void) {
int ped = cur_ped(); if (!ped) return;
nat_call(g_base, OFF_CLEAR_PED_ENV_DIRT, (uint64_t[]){(uint32_t)ped}, 1);
nat_call(g_base, OFF_CLEAR_PED_DAMAGE_DECAL_BY_ZONE,
(uint64_t[]){(uint32_t)ped, 10, (uint64_t)(uintptr_t)"ALL"}, 3);
nat_call(g_base, OFF_CLEAR_PED_BLOOD_DAMAGE, (uint64_t[]){(uint32_t)ped}, 1);
nat_call(g_base, OFF__CLEAR_PED_BLOOD_DAMAGE_FACIAL, (uint64_t[])
{(uint32_t)ped, 0}, 2);
// per-zone scrub for the zones CLEAR_PED_BLOOD_DAMAGE can miss
// (face/hands/legs)
for (uint32_t z = 0; z < 10; z++)
nat_call(g_base, OFF_CLEAR_PED_BLOOD_DAMAGE_BY_ZONE, (uint64_t[])
{(uint32_t)ped, z}, 2);
nat_call(g_base, OFF_CLEAR_PED_WETNESS, (uint64_t[]){(uint32_t)ped}, 1);
nat_call(g_base, OFF__SET_PED_DIRT_CLEANED, (uint64_t[]){(uint32_t)ped,
fu(0.0f), (uint64_t)-1, 1, 1}, 5);
nat_call(g_base, OFF__SET_PED_DAMAGE_CLEANLINESS, (uint64_t[]){(uint32_t)ped,
2}, 2);
ui_notify("player cleaned");
}
// outfit page - wardrobe-style actions. each applies the shop-item components
// straight
// onto the player ped (same flow the horse tack uses), then refreshes the
// variation.
static void outfit_page(void) {
ui_title("Outfits");
ui_action("The Wittemore (High Honor)", equip_wittemore_blue);
ui_action("The Wittemore (Low Honor)", equip_wittemore_red);
ui_submenu("Custom Clothing", custom_outfit_page);
ui_submenu("Beard & Face Hair", beard_page);
}
static int s_custom_idx[NOUTFIT_CATS];
static int s_beard_idx[NOUTFIT_BEARDS];
static void wear_component(int ped, uint32_t hash, int category) {
nat_call(g_base, OFF_REMOVE_SHOP_ITEM_FROM_PED_BY_CATEGORY,
(uint64_t[]){(uint32_t)ped, category, 0, 0}, 4);
nat_call(g_base, OFF__APPLY_SHOP_ITEM_TO_PED, (uint64_t[]){(uint32_t)ped,
hash, 1, 0, 0}, 5);
}
static void refresh_clothing(int ped) {
nat_call(g_base, OFF__UPDATE_PED_VARIATION, (uint64_t[]){(uint32_t)ped, 0, 1,
1, 1, 0}, 6);
nat_call(g_base, OFF__SET_ACTIVE_META_PED_COMPONENTS_UPDATED, (uint64_t[])
{(uint32_t)ped, 0}, 2);
}
static void apply_custom_category(int id) {
if (id < 0 || id >= (int)NOUTFIT_CATS) return;
int ped = cur_ped(); if (!ped) return;
const OutfitCategory *c = &OUTFIT_CATS[id];
if (c->n <= 0) return;
nat_call(g_base, OFF__REFRESH_META_PED_SHOP_ITEMS, (uint64_t[])
{(uint32_t)ped, 1}, 2);
wear_component(ped, c->hash[s_custom_idx[id]], c->category);
refresh_clothing(ped);
ui_notify("clothing applied");
}
static void apply_beard_category(int id) {
if (id < 0 || id >= (int)NOUTFIT_BEARDS) return;
int ped = cur_ped(); if (!ped) return;
const OutfitCategory *c = &OUTFIT_BEARDS[id];
if (c->n <= 0) return;
nat_call(g_base, OFF__REFRESH_META_PED_SHOP_ITEMS, (uint64_t[])
{(uint32_t)ped, 1}, 2);
wear_component(ped, c->hash[s_beard_idx[id]], c->category);
refresh_clothing(ped);
ui_notify("facial hair applied");
}
static void apply_custom_outfit(void) {
int ped = cur_ped(); if (!ped) return;
nat_call(g_base, OFF__REFRESH_META_PED_SHOP_ITEMS, (uint64_t[])
{(uint32_t)ped, 1}, 2);
for (unsigned i = 0; i < NOUTFIT_CATS; i++) {
const OutfitCategory *c = &OUTFIT_CATS[i];
if (c->n > 0) wear_component(ped, c->hash[s_custom_idx[i]], c->category);
}
nat_call(g_base, OFF__UPDATE_PED_VARIATION, (uint64_t[]){(uint32_t)ped, 0, 1,
1, 1, 0}, 6);
nat_call(g_base, OFF__SET_ACTIVE_META_PED_COMPONENTS_UPDATED, (uint64_t[])
{(uint32_t)ped, 0}, 2);
ui_notify("custom clothing applied");
}
static void custom_outfit_page(void) {
ui_title("Custom Clothing");
for (unsigned i = 0; i < NOUTFIT_CATS; i++) {
const OutfitCategory *c = &OUTFIT_CATS[i];
ui_scroll_opt_apply(c->label, &s_custom_idx[i], c->names, c->n,
apply_custom_category, (int)i);
}
ui_action("Apply All Clothing", apply_custom_outfit);
}
static void apply_beards(void) {
int ped = cur_ped(); if (!ped) return;
nat_call(g_base, OFF__REFRESH_META_PED_SHOP_ITEMS, (uint64_t[])
{(uint32_t)ped, 1}, 2);
for (unsigned i = 0; i < NOUTFIT_BEARDS; i++) {
const OutfitCategory *c = &OUTFIT_BEARDS[i];
if (c->n > 0) wear_component(ped, c->hash[s_beard_idx[i]], c->category);
}
nat_call(g_base, OFF__UPDATE_PED_VARIATION, (uint64_t[]){(uint32_t)ped, 0, 1,
1, 1, 0}, 6);
nat_call(g_base, OFF__SET_ACTIVE_META_PED_COMPONENTS_UPDATED, (uint64_t[])
{(uint32_t)ped, 0}, 2);
ui_notify("facial hair applied");
}
static void clean_shave(void) {
int ped = cur_ped(); if (!ped) return;
for (unsigned i = 0; i < NOUTFIT_BEARDS; i++)
nat_call(g_base, OFF_REMOVE_SHOP_ITEM_FROM_PED_BY_CATEGORY,
(uint64_t[]){(uint32_t)ped, OUTFIT_BEARDS[i].category, 0, 0}, 4);
nat_call(g_base, OFF__UPDATE_PED_VARIATION, (uint64_t[]){(uint32_t)ped, 0, 1,
1, 1, 0}, 6);
ui_notify("clean shave");
}
static void beard_page(void) {
ui_title("Beard & Face Hair");
for (unsigned i = 0; i < NOUTFIT_BEARDS; i++) {
const OutfitCategory *c = &OUTFIT_BEARDS[i];
ui_scroll_opt_apply(c->label, &s_beard_idx[i], c->names, c->n,
apply_beard_category, (int)i);
}
ui_action("Apply All Facial Hair", apply_beards);
ui_action("Clean Shave", clean_shave);
}
static void equip_wittemore(const uint32_t *comps) {
int ped = cur_ped(); if (!ped) return;
nat_call(g_base, OFF__REFRESH_META_PED_SHOP_ITEMS, (uint64_t[])
{(uint32_t)ped, 1}, 2);
// remove the active item and category; the category call alone can leave a
// player
// suspenders component cached until the next variation rebuild.
for (unsigned i = 0; i < sizeof(OF_SUSPENDERS) / sizeof(OF_SUSPENDERS[0]); i++)
nat_call(g_base, OFF__REMOVE_SHOP_ITEM_FROM_PED,
(uint64_t[]){(uint32_t)ped, OF_SUSPENDERS[i], 0, 0}, 4);
nat_call(g_base, OFF_REMOVE_SHOP_ITEM_FROM_PED_BY_CATEGORY,
(uint64_t[]){(uint32_t)ped, HASH_SUSPENDERS, 0, 0}, 4);
nat_call(g_base, OFF__UPDATE_PED_VARIATION, (uint64_t[]){(uint32_t)ped, 0, 1,
1, 1, 0}, 6);
for (unsigned i = 0; i < NWITTEMORE; i++)
nat_call(g_base, OFF__APPLY_SHOP_ITEM_TO_PED, (uint64_t[]){(uint32_t)ped,
comps[i], 1, 0, 0}, 5);
nat_call(g_base, OFF__UPDATE_PED_VARIATION, (uint64_t[]){(uint32_t)ped, 0, 1,
1, 1, 0}, 6);
nat_call(g_base, OFF__SET_ACTIVE_META_PED_COMPONENTS_UPDATED, (uint64_t[])
{(uint32_t)ped, 0}, 2);
ui_notify("wittemore equipped");
}
static void equip_wittemore_blue(void) { equip_wittemore(WITTEMORE_BLUE); }
static void equip_wittemore_red(void) { equip_wittemore(WITTEMORE_RED); }
static void self_kill(void) {
int player = cur_player();
int ped = cur_ped(); if (!ped) return;
// drop god first or the damage won't register
r2m_feat.god = 0;
apply_player_protection(g_base, player, ped);
nat_call(g_base, OFF_APPLY_DAMAGE_TO_PED, (uint64_t[]){(uint32_t)ped, 10000,
1, 0, (uint32_t)ped}, 5);
nat_call(g_base, OFF_SET_ENTITY_HEALTH, (uint64_t[]){(uint32_t)ped, 0, 0},
3);
}
static void bonding_max(void) {
int ped = cur_ped(); if (!ped) return;
int mount = 0;
if ((int)nat_call(g_base, OFF_IS_PED_ON_MOUNT, (uint64_t[]){(uint32_t)ped},
1))
mount = (int)nat_call(g_base, OFF_GET_MOUNT, (uint64_t[]){(uint32_t)ped},
1);
if (!mount) mount = (int)nat_call(g_base, OFF__GET_SADDLE_HORSE_FOR_PLAYER,
(uint64_t[]){(uint32_t)cur_player()}, 1);
if (!mount) { ui_notify("no horse found"); return; }
// the runtime bonding native alone snaps back; also write the backing
// attribute. PA_BONDING is
// attribute index 7, range 0-4 (4 = max).
nat_call(g_base, OFF_SET_ATTRIBUTE_BASE_RANK, (uint64_t[]){(uint32_t)mount,
7, 4}, 3);
nat_call(g_base, OFF__SET_MOUNT_BONDING_LEVEL, (uint64_t[]){(uint32_t)mount,
4}, 2);
ui_notify("bond maxed");
}
static void horse_shop(void) {
int ped = cur_ped(); if (!ped) return;
int mount = 0;
if ((int)nat_call(g_base, OFF_IS_PED_ON_MOUNT, (uint64_t[]){(uint32_t)ped},
1))
mount = (int)nat_call(g_base, OFF_GET_MOUNT, (uint64_t[]){(uint32_t)ped},
1);
if (!mount) mount = (int)nat_call(g_base, OFF__GET_SADDLE_HORSE_FOR_PLAYER,
(uint64_t[]){(uint32_t)cur_player()}, 1);
if (!mount) { ui_notify("no horse found"); return; }
nat_call(g_base, OFF__REFRESH_META_PED_SHOP_ITEMS, (uint64_t[])
{(uint32_t)mount, 0}, 2);
for (unsigned i = 0; i < NTACK; i++) {
nat_call(g_base, OFF__APPLY_SHOP_ITEM_TO_PED, (uint64_t[]){(uint32_t)mount,
TACK[i], 0, 0, 0}, 5); // sp
nat_call(g_base, OFF__APPLY_SHOP_ITEM_TO_PED, (uint64_t[]){(uint32_t)mount,
TACK[i], 0, 1, 0}, 5); // mp
}
nat_call(g_base, OFF__UPDATE_PED_VARIATION, (uint64_t[]){(uint32_t)mount, 0,
1, 1, 1, 0}, 6);
nat_call(g_base, OFF__SET_ACTIVE_META_PED_COMPONENTS_UPDATED, (uint64_t[])
{(uint32_t)mount, 0}, 2);
ui_notify("tack applied");
}
// ---- money / weather / time ----
static void money_page(void) {
ui_title("Money");
ui_scroll_opt("Amount", &s_money_idx, MONEY_LABELS, (int)NMONEY);
ui_action("Add Money", money_add);
ui_action("Remove Money", money_remove);
}
static void money_add(void) {
int cents = MONEY_AMOUNTS[s_money_idx] * 100;
nat_call(g_base, OFF__MONEY_INCREMENT_CASH_BALANCE, (uint64_t[])
{(uint32_t)cents, ADD_REASON_DEFAULT}, 2);
ui_notify("money added");
}
static void money_remove(void) {
int cents = MONEY_AMOUNTS[s_money_idx] * 100;
int bal = (int)nat_call(g_base, OFF__MONEY_GET_CASH_BALANCE, 0, 0); //
// balance in cents
if (cents > bal) cents = bal; // clamp
// at 0
if (cents > 0) nat_call(g_base, OFF__MONEY_DECREMENT_CASH_BALANCE,
(uint64_t[]){(uint32_t)cents}, 1);
ui_notify("money removed");
}
static void worldtime_page(void) {
ui_title("Weather & Time");
ui_scroll_opt("Weather", &s_weather_idx, WEATHER_NAMES, (int)NWEATHER);
ui_action("Apply Weather", apply_weather);
ui_scroll_int("Hour", &s_hour, 0, 23, 1);
ui_scroll_int("Minute", &s_minute, 0, 59, 1);
ui_action("Apply Time", apply_time);
ui_toggle("Freeze Time", &r2m_feat.freeze_time);
}
static void apply_weather(void) {
uint32_t w = WEATHER_HASHES[s_weather_idx];
nat_call(g_base, OFF_SET_CURR_WEATHER_STATE, (uint64_t[]){w, w, fu(0.0f), 1},
4); // instant snap
nat_call(g_base, OFF_SET_WEATHER_TYPE, (uint64_t[]){w, 1, 1, 1, fu(0.0f), 0},
6); // force it
ui_notify("weather set");
}
static void apply_time(void) {
nat_call(g_base, OFF_SET_CLOCK_TIME, (uint64_t[]){(uint32_t)s_hour,
(uint32_t)s_minute, 0}, 3);
ui_notify("time set");
}
// ---- honour ----
// The game has no honour native. The story scripts keep it in the saved-global
// slot
// Global_40.f_11095.f_35 (flat index 40+11095+35) and, after every change,
// mirror it into
// the HONOR_CURRENT stat (see rob_register.ysc func_40). Range is -240..240
// until the story
// unlocks -320..320 through bit 6 of Global_40.f_7857[0].
//
// Globals are reached through the script vm's block table (resolved from the
// vm global-load
// handler at 0x5d2a6cc): block = index >> 18, slot = index & 0x3ffff, 8 bytes
// per slot.
// Block pointers are only valid once the vm has marked the block loaded.
static int *global_slot(int index) {
uint32_t block = (uint32_t)index >> GLOBAL_BLOCK_SHIFT;
const volatile uint8_t *loaded = (const volatile uint8_t *)(uintptr_t)(g_base
+ OFF_GLOBAL_BLOCK_LOADED);
const volatile uint64_t *table = (const volatile uint64_t *)(uintptr_t)
(g_base + OFF_GLOBAL_BLOCK_TABLE);
uint64_t data;
if (!g_base || block >= GLOBAL_BLOCK_COUNT || !loaded[block]) return 0;
data = table[block];
if (!data) return 0;
return (int *)(uintptr_t)(data + (uint32_t)(index & GLOBAL_BLOCK_MASK) * 8);
}
static int s_honor_value, s_honor_ready;
static char s_honor_msg[48], s_honor_label[64];
static int honor_limit(void) {
volatile int *unlock = global_slot(GLOBAL_HONOR_UNLOCK_INDEX);
if (!unlock) return HONOR_NARROW_LIMIT; // save not loaded yet
return (*unlock & (1 << HONOR_WIDE_RANGE_BIT)) ? HONOR_WIDE_LIMIT :
HONOR_NARROW_LIMIT;
}
static int honor_get(void) {
volatile int *slot = global_slot(GLOBAL_HONOR_INDEX);
return slot ? *slot : 0;
}
static void honor_stat(int value) {
uint64_t stat_id[2] = { STAT_HASH_HONOR_CURRENT, 0 }; // {hash, 0}; handler
// reads [0] and [8]
uint64_t a[3] = { (uint64_t)(uintptr_t)stat_id, (uint64_t)(uint32_t)value,
1 };
nat_call(g_base, OFF_STAT_ID_SET_INT, a, 3);
}
static void honor_write(int value) {
int limit = honor_limit();
volatile int *slot = global_slot(GLOBAL_HONOR_INDEX);
if (value > limit) value = limit;
if (value < -limit) value = -limit;
if (!slot) { ui_notify("honor: save not loaded"); return; }
*slot = value;
honor_stat(value);
s_honor_value = value;
s_honor_ready = 1;
snprintf(s_honor_msg, sizeof s_honor_msg, "honor set to %d", value);
ui_notify(s_honor_msg);
}
static void honor_apply(void) { honor_write(s_honor_value); }
static void honor_max(void) { honor_write(honor_limit()); }
static void honor_min(void) { honor_write(-honor_limit()); }
static void honor_zero(void) { honor_write(0); }
static void honor_page(void) {
ui_title("Honor");
// defer the initial sync until a save is loaded and the vm has published block 0
if (!s_honor_ready && global_slot(GLOBAL_HONOR_INDEX)) {
s_honor_value = honor_get();
s_honor_ready = 1;
}
int limit = honor_limit();
snprintf(s_honor_label, sizeof s_honor_label, "Honor (now %d)", honor_get());
ui_scroll_int(s_honor_label, &s_honor_value, -limit, limit, 5);
ui_action("Apply Honor", honor_apply);
ui_action("Honor Max", honor_max);
ui_action("Honor Min", honor_min);
ui_action("Honor 0", honor_zero);
}
