#ifndef WEAPONS_H
#define WEAPONS_H

#include "xport.h"
#include "psx.h"

enum
{
    PRIMARY_LIMIT = 6,
    SECONDARY_LIMIT = 9,
    WEAPON_SLOT_COUNT = PRIMARY_LIMIT + SECONDARY_LIMIT + 1
};

typedef void (*WEAPON_FIRE)(uint32 slot);

typedef struct WEAPON_SLOT
{
    uint32 release_delay, repeat, overheat_repeat;
    uint32 heat_up, cool_down, heat_limit;
    uint32 firing, heat, cooldown, type, ammunition;
    WEAPON_FIRE fire;
    sint16 targeting, lock_mode;
} WEAPON_SLOT;

typedef struct WEAPON_BANK
{
    uint32 first_slot, count, sel_slot;
    uint32 state, hold, fade, transition, disp_slot;
} WEAPON_BANK;

typedef struct PLAYER_WEAPONS
{
    WEAPON_SLOT slots[WEAPON_SLOT_COUNT];
    WEAPON_BANK primary, secondary;
    uint32 auxiliary, alternate_primary;
    uint32 primary_delay, charge_limit, charge_frames;
} PLAYER_WEAPONS;

extern PLAYER_WEAPONS player_weapons;
extern uint32 weapon_pal_step;

void weapons_reset(void);
void weapons_init_slots(void);
void weapons_drop_light_mine(uint32 slot);
void weapons_fire_rear_laser(uint32 slot);

#endif
