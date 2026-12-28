#include <stdlib.h>

#include "game_functions.h"

static GAME_OBJECT *weapons_create_projectile(GAME_OBJECT *owner, GAME_OBJECT *target, const SVECTOR *mount, uint32 trail);
static GAME_OBJECT *weapons_create_mole_missile(GAME_OBJECT *owner, GAME_OBJECT *target, const SVECTOR *mount, uint32 trail);
static GAME_OBJECT *weapons_create_motion_missile(GAME_OBJECT *owner, GAME_OBJECT *target, const SVECTOR *mount, uint32 unused_mode);
static GAME_OBJECT *weapons_create_burst_torpedo(GAME_OBJECT *owner, const SVECTOR *mount);

PLAYER_WEAPONS player_weapons;
uint32 weapon_pal_step;

static const SVECTOR player_missile_mount = {0, 800, 0, 0};
static const SVECTOR ai_missile_mount = {0};

void weapons_reset(void)
{
    weapon_pal_step = 0;
    player_weapons = (PLAYER_WEAPONS){0};
    player_weapons.secondary.sel_slot = 4;
    player_weapons.secondary.disp_slot = 2;
    player_weapons.charge_limit = 30;
}

static const SVECTOR left_mount[2] = {
    {-1000, 966, 150,  0},
    {-857,  657, -150, 0},
};
static const SVECTOR right_mount[2] = {
    {1000, 966, 150,  0},
    {857,  657, -150, 0},
};
static const SVECTOR scatter_left_mount[2] = {
    {-857, 0,  -150, 0},
    {-857, 34, 150,  0},
};
static const SVECTOR scatter_right_mount[2] = {
    {857, 0,  150, 0},
    {857, 34, 150, 0},
};
static const SVECTOR center_mount[2] = {
    {0, 657, 150, 0},
    {0, 34,  150, 0},
};
static const SVECTOR rear_mount[2] = {
    {0, 1000, -7500, 0},
    {0, 1034, -7500, 0},
};

static EFFECT *weapons_create_player_rear_laser(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset)
{
    uint32 vy, vz, px, py, pz;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B1AF8, "GAME.OVL");
    effect = weapons_create_shot(owner, target, offset, &combat_settings.shots.player_hull);
    effect->pal = &streak_colors[STREAK_HULL];
    effect->maximum_shift = 2;
    effect->damage_src = DAMAGE_PLAYER_LASER;
    vy = effect->vel.vy;
    effect->vel.vx = 0u - effect->vel.vx;
    vz = effect->vel.vz;
    effect->vel.vy = 0 - vy;
    px = effect->pos.vx;
    px += effect->vel.vx;
    effect->vel.vz = 0 - vz;
    py = effect->pos.vy;
    effect->pos.vx = px;
    pz = effect->pos.vz;
    effect->pos.vy = py + effect->vel.vy;
    effect->pos.vz = pz + effect->vel.vz;
    return effect;
}

static EFFECT *weapons_create_player_hull_laser(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset)
{
    uint32 x, y, z, vx;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B1A84, "GAME.OVL");
    effect = weapons_create_shot(owner, target, offset, &combat_settings.shots.player_hull);
    x = effect->pos.vx;
    vx = effect->vel.vx;
    effect->pal = &streak_colors[STREAK_HULL];
    effect->maximum_shift = 2;
    effect->damage_src = DAMAGE_PLAYER_LASER;
    y = effect->pos.vy;
    effect->pos.vx = x + vx;
    z = effect->pos.vz;
    effect->pos.vy = y + effect->vel.vy;
    effect->pos.vz = z + effect->vel.vz;
    return effect;
}

static EFFECT *weapons_create_player_antishield_laser(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset)
{
    uint32 x, y, z, vx;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B1C84, "GAME.OVL");
    effect = weapons_create_shot(owner, target, offset, &combat_settings.shots.player_anti_shield);
    x = effect->pos.vx;
    vx = effect->vel.vx;
    effect->pal = &streak_colors[STREAK_ANTI_SHIELD];
    effect->maximum_shift = 2;
    effect->damage_src = DAMAGE_PLAYER_ANTI_SHIELD_LASER;
    y = effect->pos.vy;
    effect->pos.vx = x + vx;
    z = effect->pos.vz;
    effect->pos.vy = y + effect->vel.vy;
    effect->pos.vz = z + effect->vel.vz;
    return effect;
}

static EFFECT *weapons_create_player_scatter(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset)
{
    uint32 seed, next_seed, vx, vy, vz, z;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B1B90, "GAME.OVL");
    effect = weapons_create_shot(owner, target, offset, &combat_settings.shots.player_scatter);
    seed = random_streams.scene_seed;
    vx = effect->vel.vx;
    vz = effect->vel.vz;
    effect->pal = &streak_colors[STREAK_SCATTER];
    effect->maximum_shift = 2;
    effect->damage_src = DAMAGE_PLAYER_SCATTER;
    next_seed = (sint32)seed >> 1 ^ seed << 3;
    effect->vel.vx = vx - 63 + (next_seed & 127);
    random_streams.scene_seed = next_seed;
    seed = (sint32)next_seed >> 1 ^ next_seed << 3;
    vy = effect->vel.vy;
    vz -= 63;
    random_streams.scene_seed = seed;
    effect->vel.vy = vy - 63 + (seed & 127);
    next_seed = (sint32)seed >> 1 ^ seed << 3;
    random_streams.scene_seed = next_seed;
    vz += next_seed & 127;
    effect->pos.vx = ((uint32)effect->pos.vx) + ((uint32)effect->vel.vx);
    vy = effect->vel.vy;
    effect->vel.vz = vz;
    z = effect->pos.vz;
    effect->pos.vy += vy;
    effect->pos.vz = z + effect->vel.vz;
    return effect;
}

static void weapons_draw_cockpit_flash(void)
{
    glow_draw_proj_ring(64, video_view.height, 96, 0xFF8060, 0);
    glow_draw_proj_ring(64, video_view.height, 128, 0xFF0000, 0);
    glow_draw_proj_ring(448, video_view.height, 96, 0xFF8060, 0);
    glow_draw_proj_ring(448, video_view.height, 128, 0xFF0000, 0);
}

static EFFECT *weapons_create_player_plasma(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset)
{
    uint32 alternate_view, max_shift, vy, owner_accel_z, z;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B1CF8, "GAME.OVL");
    effect = weapons_create_shot(owner, target, offset, &combat_settings.shots.player_plasma);
    if (effect == NULL)
        return NULL;
    alternate_view = camera_state.alternate_follow;
    effect->pal = &streak_colors[STREAK_HULL];

    if (alternate_view == 0 && (sint32)camera_state.mode < 4)
    {
        weapons_draw_cockpit_flash();
        max_shift = 1;
    }
    else
    {
        max_shift = 3;
    }
    effect->maximum_shift = max_shift;
    vy = effect->vel.vy;
    effect->vel.vx = ((uint32)effect->vel.vx) + ((uint32)owner->motion.acceleration.vx);
    effect->vel.vy = vy + owner->motion.acceleration.vy;
    owner_accel_z = owner->motion.acceleration.vz;
    effect->pos.vx = ((uint32)effect->pos.vx) + ((uint32)effect->vel.vx);
    effect->damage_src = DAMAGE_PLAYER_PLASMA;
    z = effect->pos.vz;
    effect->vel.vz += owner_accel_z;
    effect->pos.vy = ((uint32)effect->pos.vy) + ((uint32)effect->vel.vy);
    effect->pos.vz = z + effect->vel.vz;
    return effect;
}

static EFFECT *weapons_create_player_emp(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset)
{
    uint32 alternate_view, max_shift, vx, vy, vz, owner_accel_z, z;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B1E68, "GAME.OVL");
    effect = weapons_create_shot(owner, target, offset, &combat_settings.shots.emp);
    if (effect == NULL)
        return NULL;
    effect->color = 0x40FF5A00;
    alternate_view = camera_state.alternate_follow;
    effect->alternate_color = 0x40FFC800;
    effect->damage_src = DAMAGE_PLAYER_EMP;
    if (alternate_view == 0 && (sint32)camera_state.mode < 4)
    {
        weapons_draw_cockpit_flash();
        max_shift = 1;
    }
    else
    {
        max_shift = 3;
    }
    effect->maximum_shift = max_shift;
    effect->vel.vx = ((uint32)effect->vel.vx) + ((uint32)owner->motion.acceleration.vx);
    vx = effect->vel.vx;
    vz = effect->vel.vz;
    effect->vel.vy = ((uint32)effect->vel.vy) + ((uint32)owner->motion.acceleration.vy);
    owner_accel_z = owner->motion.acceleration.vz;
    effect->pos.vx += vx;
    vy = effect->vel.vy;
    effect->vel.vz = vz + owner_accel_z;
    z = effect->pos.vz;
    effect->pos.vy += vy;
    effect->pos.vz = z + effect->vel.vz;
    return effect;
}

static void weapons_emit_rear_laser(void)
{
    const sint16 *modes;
    GAME_OBJECT *player;
    uint32 camera_mode;
    FUNCTION_MARKER(0x8007F244, "GAME.OVL");
    camera_mode = camera_state.mode;
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    if (modes[11] != 0)
    {
        player = object_pool.player;
        weapons_create_player_rear_laser(player, player, rear_mount[camera_mode != 3]);
    }
    sound_start_voice_at(sound_sample_handles[26], (uint32)audio_settings.effects >> 3 & 255, 0, 0, 128, 0, 20);
}

static void weapons_emit_hull_laser(void)
{
    const sint16 *modes;
    GAME_OBJECT *player;
    uint32 mount_idx, volume;
    EFFECT *right_shot;
    EFFECT *left_shot;
    EFFECT *center_shot = NULL;
    sint32 mount_mode, sample;
    FUNCTION_MARKER(0x8007F0CC, "GAME.OVL");
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    mount_mode = modes[9];
    mount_idx = camera_state.mode != 3;
    if (mount_mode != 0)
    {
        if (mount_mode == 1 || mount_mode == 3)
        {
            player = object_pool.player;
            center_shot = weapons_create_player_hull_laser(player, player, center_mount[mount_idx]);
        }
        if (mount_mode != 1)
        {
            player = object_pool.player;
            left_shot = weapons_create_player_hull_laser(player, player, left_mount[mount_idx]);
            player = object_pool.player;
            right_shot = weapons_create_player_hull_laser(player, player, right_mount[mount_idx]);
            if (mount_mode == 2)
                left_shot->linked_shot = right_shot;
            if (mount_mode == 3)
                center_shot->linked_shot = right_shot;
        }
    }
    scr_flash.weapon_r = 64;
    scr_flash.weapon_g = 16;
    sample = sound_sample_handles[26];
    volume = audio_settings.effects;
    scr_flash.weapon_b = 0;
    sound_start_voice_at(sample, volume >> 3 & 255, 0, 0, 128, 0, 20);
}

static void weapons_emit_plasma(void)
{
    const sint16 *modes;
    GAME_OBJECT *player;
    uint32 mount_idx;
    EFFECT *right_shot;
    EFFECT *left_shot;
    EFFECT *center_shot = NULL;
    sint32 mount_mode;
    FUNCTION_MARKER(0x8007F490, "GAME.OVL");
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    mount_mode = modes[8];
    mount_idx = camera_state.mode != 3;
    if (mount_mode != 0)
    {
        if (mount_mode == 1 || mount_mode == 3)
        {
            player = object_pool.player;
            center_shot = weapons_create_player_plasma(player, player, center_mount[mount_idx]);
        }
        if (mount_mode != 1)
        {
            player = object_pool.player;
            left_shot = weapons_create_player_plasma(player, player, left_mount[mount_idx]);
            player = object_pool.player;
            right_shot = weapons_create_player_plasma(player, player, right_mount[mount_idx]);
            if (mount_mode == 2)
                left_shot->linked_shot = right_shot;
            if (mount_mode == 3)
                center_shot->linked_shot = right_shot;
        }
    }
    sound_start_voice_at(sound_sample_handles[29], (uint32)audio_settings.effects >> 2 & 255, 0, 0, 64, 0, 20);
    scr_flash.weapon_r = 32;
    scr_flash.weapon_g = 10;
    scr_flash.weapon_b = 64;
}

static void weapons_emit_antishield_laser(void)
{
    const sint16 *modes;
    GAME_OBJECT *player;
    uint32 mount_idx;
    EFFECT *right_shot;
    EFFECT *left_shot;
    EFFECT *center_shot = NULL;
    sint32 mount_mode;
    FUNCTION_MARKER(0x8007F744, "GAME.OVL");
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    mount_mode = modes[10];
    mount_idx = camera_state.mode != 3;
    if (mount_mode != 0)
    {
        if (mount_mode == 1 || mount_mode == 3)
        {
            player = object_pool.player;
            center_shot = weapons_create_player_antishield_laser(player, player, center_mount[mount_idx]);
        }
        if (mount_mode != 1)
        {
            player = object_pool.player;
            left_shot = weapons_create_player_antishield_laser(player, player, left_mount[mount_idx]);
            player = object_pool.player;
            right_shot = weapons_create_player_antishield_laser(player, player, right_mount[mount_idx]);
            if (mount_mode == 2)
                left_shot->linked_shot = right_shot;
            if (mount_mode == 3)
                center_shot->linked_shot = right_shot;
        }
    }
    sound_start_voice_at(sound_sample_handles[26], (uint32)audio_settings.effects >> 3 & 255, 0, 0, 80, 0, 20);
    scr_flash.weapon_g = 16;
    scr_flash.weapon_r = 0;
    scr_flash.weapon_b = 80;
}

static void weapons_emit_scatter(void)
{
    const sint16 *modes;
    GAME_OBJECT *player;
    uint32 mount_idx;
    sint32 mount_mode;
    FUNCTION_MARKER(0x8007F2FC, "GAME.OVL");
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    mount_mode = modes[12];
    mount_idx = camera_state.mode != 3;
    if (mount_mode != 0)
    {
        if (mount_mode == 1 || mount_mode == 3)
        {
            player = object_pool.player;
            weapons_create_player_scatter(player, player, center_mount[mount_idx]);
        }
        if (mount_mode != 1)
        {
            player = object_pool.player;
            weapons_create_player_scatter(player, player, left_mount[mount_idx]);
            player = object_pool.player;
            weapons_create_player_scatter(player, player, right_mount[mount_idx]);
        }
        if (mount_mode == 4)
        {
            player = object_pool.player;
            weapons_create_player_scatter(player, player, scatter_left_mount[mount_idx]);
            player = object_pool.player;
            weapons_create_player_scatter(player, player, scatter_right_mount[mount_idx]);
        }
    }
    sound_start_voice_at(sound_sample_handles[25], (uint32)audio_settings.effects >> 2 & 255, 0, 0, 256, 0, 20);
    scr_flash.weapon_r = 64;
    scr_flash.weapon_g = 16;
    scr_flash.weapon_b = 0;
}

static void weapons_emit_emp(void)
{
    const sint16 *modes;
    GAME_OBJECT *player;
    uint32 mount_idx;
    EFFECT *right_shot;
    EFFECT *left_shot;
    EFFECT *center_shot = NULL;
    sint32 mount_mode;
    FUNCTION_MARKER(0x8007F60C, "GAME.OVL");
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    mount_mode = modes[13];
    mount_idx = camera_state.mode != 3;
    if (mount_mode == 1 || mount_mode == 3)
    {
        player = object_pool.player;
        center_shot = weapons_create_player_emp(player, player, center_mount[mount_idx]);
    }
    if (mount_mode != 1)
    {
        player = object_pool.player;
        left_shot = weapons_create_player_emp(player, player, left_mount[mount_idx]);
        player = object_pool.player;
        right_shot = weapons_create_player_emp(player, player, right_mount[mount_idx]);
        if (mount_mode == 2)
            left_shot->linked_shot = right_shot;
        if (mount_mode == 3)
            center_shot->linked_shot = right_shot;
    }
    scr_flash.weapon_g = 16;
    scr_flash.weapon_r = 0;
    scr_flash.weapon_b = 64;
}

static void weapons_fire_primary(uint32 slot, void (*emit)(void))
{
    WEAPON_SLOT *weapon;
    uint32 heat, standard;
    weapon = &player_weapons.slots[slot];
    if (weapon->firing != 0)
    {
        heat = weapon->heat;
        standard = video_standard;
        heat += weapon->heat_up;
        weapon->heat = heat;
        if (standard != 0 && weapon_pal_step != 0)
            weapon->heat = heat + weapon->heat_up;
        if ((sint32)weapon->heat_limit < (sint32)weapon->heat)
            weapon->heat = weapon->heat_limit;
    }
    if (weapon->cooldown == 0)
    {
        emit();
        if (weapon->firing != 0)
            weapon->cooldown = weapon->repeat;
        if ((sint32)weapon->heat >= (sint32)weapon->heat_limit)
            weapon->cooldown = weapon->overheat_repeat;
    }
    if (weapon->firing == 0)
    {
        weapon->firing = 1;
        weapon->cooldown = weapon->repeat;
    }
}

void weapons_drop_light_mine(uint32 slot)
{
    GAME_OBJECT *player, *target, *projectile, *linked;
    FUNCTION_MARKER(0x8007EF74, "GAME.OVL");
    player = object_pool.player;
    target = game_flight.targeting.sel;
    player_weapons.slots[slot].cooldown = 30;
    projectile = weapons_create_projectile(player, target, &player_missile_mount, 0);
    player = object_pool.player;
    projectile->damage_src = DAMAGE_PLAYER_LIGHT_MINE;
    projectile->kind = 212;
    projectile->draw = (OBJECT_CALLBACK){NULL, game_draw_laser_projectile, NULL};
    projectile->draw_prims = (OBJECT_CALLBACK){effects_draw_pulsing_burst, NULL, NULL};
    projectile->update = (OBJECT_CALLBACK){game_update_auxiliary_projectile, NULL, NULL};
    projectile->action_timer = 120;
    projectile->motion.acceleration.vx = ((uint32)(-player->rot.m[2][0] >> 5));
    projectile->motion.acceleration.vy = ((uint32)(-player->rot.m[2][1] >> 5));
    projectile->motion.acceleration.vz = ((uint32)(-player->rot.m[2][2] >> 5));
    projectile->motion.vel.x = 0;
    projectile->motion.vel.y = 0;
    projectile->motion.vel.z = 0;
    sound_play_sample_full(14);
    player = object_pool.player;
    target = player->incoming.object;
    if (target == NULL)
        return;
    if ((uint32)target->generation != player->incoming.generation)
        return;
    linked = target->target.object;
    if (linked != player)
        return;
    target->target.object = projectile;
    target = linked->incoming.object;
    target->target.generation = projectile->generation;
}

void weapons_fire_rear_laser(uint32 slot)
{
    FUNCTION_MARKER(0x8007E474, "GAME.OVL");
    weapons_fire_primary(slot, weapons_emit_rear_laser);
}

static void weapons_fire_hull_laser(uint32 slot)
{
    FUNCTION_MARKER(0x8007E354, "GAME.OVL");
    weapons_fire_primary(slot, weapons_emit_hull_laser);
}

static void weapons_fire_scatter(uint32 slot)
{
    FUNCTION_MARKER(0x8007E594, "GAME.OVL");
    weapons_fire_primary(slot, weapons_emit_scatter);
}

static void weapons_fire_plasma(uint32 slot)
{
    FUNCTION_MARKER(0x8007E6B4, "GAME.OVL");
    weapons_fire_primary(slot, weapons_emit_plasma);
}

static void weapons_fire_emp(uint32 slot)
{
    FUNCTION_MARKER(0x8007E7D4, "GAME.OVL");
    weapons_fire_primary(slot, weapons_emit_emp);
}

static void weapons_fire_antishield_laser(uint32 slot)
{
    FUNCTION_MARKER(0x8007E8F4, "GAME.OVL");
    weapons_fire_primary(slot, weapons_emit_antishield_laser);
}

static void weapons_fire_tracker_missile(uint32 slot)
{
    GAME_OBJECT *player, *target, *projectile;
    FUNCTION_MARKER(0x8007EA14, "GAME.OVL");
    player = object_pool.player;
    target = game_flight.targeting.sel;
    player_weapons.slots[slot].cooldown = 30;
    projectile = weapons_create_projectile(player, target, &player_missile_mount, 1);
    projectile->damage_src = DAMAGE_PLAYER_TRACKER_MISSILE;
    sound_play_sample_full(21);
}

static void weapons_fire_mole_missile(uint32 slot)
{
    GAME_OBJECT *player, *target, *projectile;
    FUNCTION_MARKER(0x8007EA8C, "GAME.OVL");
    player = object_pool.player;
    target = game_flight.targeting.sel;
    player_weapons.slots[slot].cooldown = 30;
    projectile = weapons_create_mole_missile(player, target, &player_missile_mount, 3);
    projectile->damage_src = DAMAGE_PLAYER_MOLE_MISSILE;
    projectile->target.object = NULL;
    sound_play_sample_full(21);
}

static void weapons_fire_motion_missile(uint32 slot)
{
    WEAPON_SLOT *weapon;
    GAME_OBJECT *player, *target, *projectile;
    FUNCTION_MARKER(0x8007EB08, "GAME.OVL");
    weapon = &player_weapons.slots[slot];
    player = object_pool.player;
    target = game_flight.targeting.sel;
    weapon->cooldown = 30;
    projectile = weapons_create_motion_missile(player, target, &player_missile_mount, weapon->targeting);
    projectile->damage_src = DAMAGE_PLAYER_MOTION_MISSILE;
    sound_play_sample_full(21);
}

static void weapons_fire_antishield_missile(uint32 slot)
{
    GAME_OBJECT *player, *target, *projectile;
    FUNCTION_MARKER(0x8007EB80, "GAME.OVL");
    player = object_pool.player;
    target = game_flight.targeting.sel;
    player_weapons.slots[slot].cooldown = 30;
    projectile = weapons_create_projectile(player, target, &player_missile_mount, 2);
    projectile->damage_src = DAMAGE_PLAYER_ANTI_SHIELD_MISSILE;
    sound_play_sample_full(21);
}

static void weapons_fire_stun_missile(uint32 slot)
{
    GAME_OBJECT *player, *target, *projectile;
    FUNCTION_MARKER(0x8007EBF8, "GAME.OVL");
    player = object_pool.player;
    target = game_flight.targeting.sel;
    player_weapons.slots[slot].cooldown = 30;
    projectile = weapons_create_projectile(player, target, &player_missile_mount, 0);
    projectile->damage_src = DAMAGE_PLAYER_STUN_MISSILE;
    projectile->kind = 209;
    projectile->draw = (OBJECT_CALLBACK){NULL, game_draw_laser_projectile, NULL};
    projectile->draw_prims = (OBJECT_CALLBACK){game_draw_projectile_arcs, NULL, NULL};
    sound_play_sample_full(21);
}

static void weapons_fire_burst_torpedo(uint32 slot)
{
    GAME_OBJECT *player, *projectile;
    FUNCTION_MARKER(0x8007EC90, "GAME.OVL");
    player = object_pool.player;
    player_weapons.slots[slot].cooldown = 30;
    projectile = weapons_create_burst_torpedo(player, &player_missile_mount);
    projectile->damage_src = DAMAGE_PLAYER_BURST_BOLT;
    projectile->target.object = NULL;
    sound_play_sample_full(21);
}

static void weapons_apply_torpedo_recoil(GAME_OBJECT *player)
{
    player->motion.vel.coords[0] -= ((uint32)player->rot.m[2][0]) << 6;
    player->motion.vel.coords[1] -= ((uint32)player->rot.m[2][1]) << 6;
    player->motion.vel.coords[2] -= ((uint32)player->rot.m[2][2]) << 6;
}

static void weapons_fire_plasma_torpedo(uint32 slot)
{
    GAME_OBJECT *player, *target, *projectile;
    FUNCTION_MARKER(0x8007ED04, "GAME.OVL");
    player = object_pool.player;
    target = game_flight.targeting.sel;
    player_weapons.slots[slot].cooldown = 30;
    projectile = weapons_create_projectile(player, target, &player_missile_mount, 0);
    player = object_pool.player;
    projectile->damage_src = DAMAGE_PLAYER_PLASMA_TORPEDO;
    projectile->kind = 205;
    projectile->draw = (OBJECT_CALLBACK){NULL, game_draw_laser_projectile, NULL};
    projectile->target.object = NULL;
    projectile->draw_prims = (OBJECT_CALLBACK){game_draw_projectile_sparks, NULL, NULL};
    weapons_apply_torpedo_recoil(player);
    sound_play_sample_full(21);
}

static void weapons_fire_antishield_torpedo(uint32 slot)
{
    GAME_OBJECT *player, *target, *projectile;
    FUNCTION_MARKER(0x8007EDE4, "GAME.OVL");
    player = object_pool.player;
    target = game_flight.targeting.sel;
    player_weapons.slots[slot].cooldown = 30;
    projectile = weapons_create_projectile(player, target, &player_missile_mount, 0);
    player = object_pool.player;
    projectile->damage_src = DAMAGE_PLAYER_ANTI_SHIELD_TORPEDO;
    projectile->kind = 206;
    projectile->draw = (OBJECT_CALLBACK){NULL, game_draw_laser_projectile, NULL};
    projectile->target.object = NULL;
    projectile->draw_prims = (OBJECT_CALLBACK){effects_draw_burst, NULL, NULL};
    weapons_apply_torpedo_recoil(player);
    sound_play_sample_full(21);
}

static void weapons_fire_grapple(uint32 slot)
{
    GAME_OBJECT *prev_link, *target, *player;
    uint32 flags, target_y, distance;
    FUNCTION_MARKER(0x8007EECC, "GAME.OVL");
    prev_link = game_flight.targeting.linked;
    if (prev_link != NULL)
    {
        flags = prev_link->flags;
        if ((flags & 0x40000) != 0)
            prev_link->flags = flags ^ 0x40000;
    }
    target = game_flight.targeting.sel;
    if ((target->flags & 0x40000) != 0)
        return;
    flags = target->flags;
    target_y = target->motion.coords[1];
    game_flight.targeting.linked = target;
    target->flags = flags | 0x40000;
    player = object_pool.player;
    distance = vector_len_approx((sint32)(target->motion.coords[0] - player->motion.coords[0]), (sint32)(target_y - player->motion.coords[1]), (sint32)(target->motion.coords[2] - player->motion.coords[2]));
    game_flight.targeting.link_distance = distance;
    game_flight.targeting.link_goal = distance;
}

static void weapons_set_laser(uint32 slot, uint32 mode_idx, const LASER_SETTINGS *settings, WEAPON_FIRE fire, uint32 type)
{
    WEAPON_SLOT *weapon;
    const sint16 *modes;
    uint32 heat_step, cooling_step;
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    heat_step = modes[mode_idx] == 1 ? 15 : modes[mode_idx] == 2 ? 20 : 35;
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    cooling_step = modes[mode_idx] == 2 ? 30 : 35;
    weapon = &player_weapons.slots[slot];
    weapon->release_delay = settings->single_speed;
    weapon->repeat = settings->repeat;
    weapon->overheat_repeat = settings->overheat_repeat;
    if (cheat_enabled[3] != 0)
        weapon->heat_up = 0;
    else
        weapon->heat_up = heat_step;
    weapon->heat_limit = 1600;
    weapon->fire = fire;
    weapon->cool_down = cooling_step;
    weapon->targeting = 0;
    weapon->lock_mode = 0;
    weapon->firing = 0;
    weapon->cooldown = 0;
    weapon->heat = 0;
    weapon->type = type;
}

static void weapons_init_antishield_laser(uint32 slot)
{
    FUNCTION_MARKER(0x8007D8E0, "GAME.OVL");
    weapons_set_laser(slot, 10, &combat_settings.anti_shield_laser, weapons_fire_antishield_laser, 2);
}

static void weapons_init_hull_laser(uint32 slot)
{
    FUNCTION_MARKER(0x8007D568, "GAME.OVL");
    weapons_set_laser(slot, 9, &combat_settings.laser, weapons_fire_hull_laser, 1);
}

static void weapons_init_rear_laser(uint32 slot)
{
    WEAPON_SLOT *weapon;
    uint32 cooling_step;
    FUNCTION_MARKER(0x8007D770, "GAME.OVL");
    weapon = &player_weapons.slots[slot];
    weapon->release_delay = combat_settings.laser.single_speed;
    weapon->repeat = combat_settings.laser.repeat;
    weapon->overheat_repeat = combat_settings.laser.overheat_repeat;
    if (cheat_enabled[3] != 0)
    {
        weapon->heat_up = 0;
    }
    else
    {
        weapon->heat_up = combat_settings.laser.heat_up;
    }
    cooling_step = combat_settings.laser.cool_down;
    weapon->heat_limit = 1600;
    weapon->fire = weapons_fire_rear_laser;
    weapon->targeting = 0;
    weapon->lock_mode = 0;
    weapon->firing = 0;
    weapon->cooldown = 0;
    weapon->heat = 0;
    weapon->type = 1;
    weapon->cool_down = cooling_step;
}

static void weapons_set_plasma_or_emp(uint32 slot, WEAPON_FIRE fire, uint32 type)
{
    WEAPON_SLOT *weapon;
    weapon = &player_weapons.slots[slot];
    weapon->release_delay = combat_settings.laser.single_speed;
    weapon->repeat = combat_settings.laser.repeat;
    weapon->overheat_repeat = combat_settings.laser.overheat_repeat;
    if (cheat_enabled[3] != 0)
        weapon->heat_up = 0;
    else
        weapon->heat_up = 30;
    weapon->cool_down = 30;
    weapon->heat_limit = 1600;
    weapon->fire = fire;
    weapon->targeting = 0;
    weapon->lock_mode = 0;
    weapon->firing = 0;
    weapon->cooldown = 0;
    weapon->heat = 0;
    weapon->type = type;
}

static void weapons_init_plasma(uint32 slot)
{
    FUNCTION_MARKER(0x8007DAE8, "GAME.OVL");
    weapons_set_plasma_or_emp(slot, weapons_fire_plasma, 4);
}

static void weapons_init_emp(uint32 slot)
{
    FUNCTION_MARKER(0x8007DC48, "GAME.OVL");
    weapons_set_plasma_or_emp(slot, weapons_fire_emp, 3);
}

static void weapons_init_scatter(uint32 slot)
{
    WEAPON_SLOT *weapon;
    FUNCTION_MARKER(0x8007DDA8, "GAME.OVL");
    weapon = &player_weapons.slots[slot];
    weapon->release_delay = combat_settings.laser.single_speed;
    weapon->repeat = (sint32)combat_settings.laser.repeat >> 1;
    weapon->overheat_repeat = combat_settings.laser.overheat_repeat;
    if (cheat_enabled[3] != 0)
        weapon->heat_up = 0;
    else
        weapon->heat_up = 25;
    weapon->cool_down = 25;
    weapon->heat_limit = 1600;
    weapon->fire = weapons_fire_scatter;
    weapon->targeting = 0;
    weapon->lock_mode = 0;
    weapon->firing = 0;
    weapon->cooldown = 0;
    weapon->heat = 0;
    weapon->type = 5;
}

static void weapons_set_secondary(uint32 slot, WEAPON_FIRE fire, sint16 targeting, uint32 type, sint16 lock_mode)
{
    WEAPON_SLOT *weapon;
    weapon = &player_weapons.slots[slot];
    weapon->fire = fire;
    weapon->targeting = targeting;
    weapon->type = type;
    weapon->lock_mode = lock_mode;
}

static void weapons_init_tracker_missile(uint32 slot)
{
    FUNCTION_MARKER(0x8007DF0C, "GAME.OVL");
    weapons_set_secondary(slot, weapons_fire_tracker_missile, 1, 10, 1);
}

static void weapons_init_mole_missile(uint32 slot)
{
    FUNCTION_MARKER(0x8007DF78, "GAME.OVL");
    weapons_set_secondary(slot, weapons_fire_mole_missile, 2, 15, 1);
}

static void weapons_init_antishield_missile(uint32 slot)
{
    FUNCTION_MARKER(0x8007DFE8, "GAME.OVL");
    weapons_set_secondary(slot, weapons_fire_antishield_missile, 1, 16, 1);
}

static void weapons_init_motion_missile(uint32 slot)
{
    FUNCTION_MARKER(0x8007E054, "GAME.OVL");
    weapons_set_secondary(slot, weapons_fire_motion_missile, 1, 8, 1);
}

static void weapons_init_stun_missile(uint32 slot)
{
    FUNCTION_MARKER(0x8007E0C0, "GAME.OVL");
    weapons_set_secondary(slot, weapons_fire_stun_missile, 1, 9, 1);
}

static void weapons_init_plasma_torpedo(uint32 slot)
{
    FUNCTION_MARKER(0x8007E12C, "GAME.OVL");
    weapons_set_secondary(slot, weapons_fire_plasma_torpedo, 2, 11, 2);
}

static void weapons_init_antishield_torpedo(uint32 slot)
{
    FUNCTION_MARKER(0x8007E198, "GAME.OVL");
    weapons_set_secondary(slot, weapons_fire_antishield_torpedo, 2, 12, 2);
}

static void weapons_init_burst_torpedo(uint32 slot)
{
    FUNCTION_MARKER(0x8007E204, "GAME.OVL");
    weapons_set_secondary(slot, weapons_fire_burst_torpedo, 2, 13, 2);
}

static void weapons_init_grapple(uint32 slot)
{
    FUNCTION_MARKER(0x8007E270, "GAME.OVL");
    weapons_set_secondary(slot, weapons_fire_grapple, 3, 6, 1);
}

void weapons_init_slots(void)
{
    const sint16 *modes;
    uint32 craft_idx, slot, primary_count, shield_laser_mode, mission_key;
    FUNCTION_MARKER(0x80078054, "GAME.OVL");
    craft_idx = game_flight.craft_idx;
    player_weapons.primary.count = 0;
    player_weapons.primary.first_slot = 0;
    modes = player_craft[craft_idx].weapon_modes;
    shield_laser_mode = modes[10];
    player_weapons.alternate_primary = 0;
    if (shield_laser_mode != 0)
    {
        weapons_init_antishield_laser(0);
        slot = player_weapons.primary.count;
        player_weapons.slots[slot].ammunition = 50;
        player_weapons.primary.count += 1;
    }
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    if (((uint32)modes[9]) != 0)
    {
        weapons_init_hull_laser(player_weapons.primary.count);
        slot = player_weapons.primary.count;
        player_weapons.slots[slot].ammunition = 50;
        player_weapons.primary.count += 1;
    }
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    if (((uint32)modes[11]) != 0)
    {
        weapons_init_rear_laser(player_weapons.primary.count);
        slot = player_weapons.primary.count;
        player_weapons.slots[slot].ammunition = 50;
        player_weapons.alternate_primary = slot;
        player_weapons.primary.count += 1;
    }
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    if (((uint32)modes[8]) != 0)
    {
        weapons_init_plasma(player_weapons.primary.count);
        slot = player_weapons.primary.count;
        player_weapons.slots[slot].ammunition = 50;
        player_weapons.primary.count += 1;
    }
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    if (((uint32)modes[13]) != 0)
    {
        weapons_init_emp(player_weapons.primary.count);
        slot = player_weapons.primary.count;
        player_weapons.slots[slot].ammunition = 50;
        player_weapons.primary.count += 1;
    }
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    if (((uint32)modes[12]) != 0)
    {
        weapons_init_scatter(player_weapons.primary.count);
        slot = player_weapons.primary.count;
        player_weapons.slots[slot].ammunition = 50;
        player_weapons.primary.count += 1;
    }
    primary_count = player_weapons.primary.count;
    craft_idx = game_flight.craft_idx;
    player_weapons.secondary.count = 0;
    modes = player_craft[craft_idx].weapon_modes;
    player_weapons.secondary.first_slot = primary_count;
    if (modes[2] != 0)
    {
        weapons_init_antishield_missile(primary_count);
        slot = player_weapons.secondary.first_slot + player_weapons.secondary.count;
        player_weapons.slots[slot].ammunition = 2;
        player_weapons.secondary.count += 1;
    }
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    if (modes[1] != 0)
    {
        weapons_init_tracker_missile(player_weapons.secondary.first_slot + player_weapons.secondary.count);
        slot = player_weapons.secondary.first_slot + player_weapons.secondary.count;
        player_weapons.slots[slot].ammunition = 2;
        player_weapons.secondary.count += 1;
    }
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    if (modes[3] != 0)
    {
        weapons_init_motion_missile(player_weapons.secondary.first_slot + player_weapons.secondary.count);
        slot = player_weapons.secondary.first_slot + player_weapons.secondary.count;
        player_weapons.slots[slot].ammunition = 2;
        player_weapons.secondary.count += 1;
    }
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    if (modes[0] != 0)
    {
        weapons_init_stun_missile(player_weapons.secondary.first_slot + player_weapons.secondary.count);
        slot = player_weapons.secondary.first_slot + player_weapons.secondary.count;
        player_weapons.slots[slot].ammunition = 2;
        player_weapons.secondary.count += 1;
    }
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    if (modes[5] != 0)
    {
        weapons_init_antishield_torpedo(player_weapons.secondary.first_slot + player_weapons.secondary.count);
        slot = player_weapons.secondary.first_slot + player_weapons.secondary.count;
        player_weapons.slots[slot].ammunition = 1;
        player_weapons.secondary.count += 1;
    }
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    if (modes[7] != 0)
    {
        weapons_init_plasma_torpedo(player_weapons.secondary.first_slot + player_weapons.secondary.count);
        slot = player_weapons.secondary.first_slot + player_weapons.secondary.count;
        player_weapons.slots[slot].ammunition = 1;
        player_weapons.secondary.count += 1;
    }
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    if (modes[6] != 0)
    {
        weapons_init_burst_torpedo(player_weapons.secondary.first_slot + player_weapons.secondary.count);
        slot = player_weapons.secondary.first_slot + player_weapons.secondary.count;
        player_weapons.slots[slot].ammunition = 1;
        player_weapons.secondary.count += 1;
    }
    mission_key = campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16;
    if (mission_key == 0x10004 || mission_key == 0x1000B)
    {
        weapons_init_mole_missile(player_weapons.secondary.first_slot + player_weapons.secondary.count);
        slot = player_weapons.secondary.first_slot + player_weapons.secondary.count;
        player_weapons.slots[slot].ammunition = 9999;
        player_weapons.secondary.count += 1;
    }
    modes = player_craft[game_flight.craft_idx].weapon_modes;
    if (modes[16] != 0)
    {
        weapons_init_grapple(player_weapons.secondary.first_slot + player_weapons.secondary.count);
        slot = player_weapons.secondary.first_slot + player_weapons.secondary.count;
        player_weapons.slots[slot].ammunition = 50;
        player_weapons.secondary.count += 1;
    }
    player_weapons.secondary.sel_slot = player_weapons.secondary.first_slot;
    player_weapons.secondary.disp_slot = player_weapons.secondary.first_slot;
    slot = player_weapons.secondary.first_slot + player_weapons.secondary.count;
    player_weapons.primary.sel_slot = player_weapons.primary.first_slot;
    player_weapons.primary.disp_slot = player_weapons.primary.first_slot;
    player_weapons.auxiliary = slot;
    player_weapons.slots[slot].ammunition = 5;
}

static uint32 weapons_set_mount_pos(GAME_OBJECT *owner, SVECTOR offset, GAME_OBJECT *projectile)
{
    uint32 mount_z;
    FUNCTION_MARKER(0x800A47E4, "GAME.OVL");
    if (owner == object_pool.player)
        matrix_apply_transposed_short(&owner->rot, &offset, &projectile->motion.pos);
    else
        ApplyMatrix(&owner->rot, &offset, &projectile->motion.pos);
    projectile->motion.coords[0] += owner->motion.coords[0];
    projectile->motion.coords[1] += owner->motion.coords[1];
    mount_z = projectile->motion.coords[2];
    mount_z += owner->motion.coords[2];
    projectile->motion.coords[2] = mount_z;
    return mount_z;
}

static void weapons_place_projectile(GAME_OBJECT *owner, GAME_OBJECT *projectile, const SVECTOR *mount)
{
    if (mount != NULL)
    {
        weapons_set_mount_pos(owner, *mount, projectile);
    }
    else
    {
        projectile->motion.coords[0] = owner->motion.coords[0];
        projectile->motion.coords[1] = owner->motion.coords[1];
        projectile->motion.coords[2] = owner->motion.coords[2];
    }
    object_extract_angles(projectile, owner);
}

static void weapons_launch_projectile(GAME_OBJECT *owner, GAME_OBJECT *projectile)
{
    uint32 forward_y, forward_z;
    game_get_object_forward(owner, &projectile->motion.acceleration);
    forward_z = projectile->motion.acceleration.vz;
    projectile->motion.acceleration.vx = (sint32)((uint32)projectile->motion.acceleration.vx) >> 3;
    forward_y = projectile->motion.acceleration.vy;
    projectile->motion.acceleration.vz = (sint32)forward_z >> 3;
    projectile->motion.vel.z = projectile->motion.acceleration.vz;
    projectile->motion.acceleration.vy = (sint32)forward_y >> 3;
    projectile->motion.vel.x = projectile->motion.acceleration.vx;
    projectile->motion.vel.y = projectile->motion.acceleration.vy;
}

static GAME_OBJECT *weapons_create_projectile(GAME_OBJECT *owner, GAME_OBJECT *target, const SVECTOR *mount, uint32 trail)
{
    GAME_OBJECT *projectile, *player;
    uint32 owner_generation;
    FUNCTION_MARKER(0x8007FA2C, "GAME.OVL");
    projectile = object_create(0, 0, 0, 0, (owner->kind == 3 ? 4 : owner->kind == 1 ? 2 : 5));
    projectile->damage_src = DAMAGE_TRACKER_MISSILE;
    weapons_place_projectile(owner, projectile, mount);
    projectile->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    projectile->kind = 207;
    projectile->src.object = owner;
    owner_generation = owner->generation;
    player = object_pool.player;
    projectile->target.object = target;
    projectile->src.generation = (uint16)owner_generation;
    projectile->target.generation = (uint16)(uint32)(target ? target->generation : 0);
    projectile->motion.speed = 200;
    projectile->action_timer = 5;
    projectile->action.projectile_delay = target == player ? 30 : 0;
    projectile->update = (OBJECT_CALLBACK){game_update_weapon_projectile, NULL, NULL};
    projectile->on_death = (OBJECT_CALLBACK){game_destroy_weapon_projectile, NULL, NULL};
    projectile->remove = (OBJECT_CALLBACK){game_destroy_weapon_projectile, NULL, NULL};
    weapons_launch_projectile(owner, projectile);
    if (target != NULL)
    {
        if (target->kind != 0)
        {
            target->incoming.object = projectile;
            target->incoming.generation = projectile->generation;
        }
    }
    game_attach_object_trail(projectile, trail);
    return projectile;
}

static GAME_OBJECT *weapons_create_mole_missile(GAME_OBJECT *owner, GAME_OBJECT *target, const SVECTOR *mount, uint32 trail)
{
    GAME_OBJECT *projectile;
    uint32 target_generation;
    FUNCTION_MARKER(0x8007FC04, "GAME.OVL");
    projectile = object_create(0, 0, 0, 0, (owner->kind == 3 ? 4 : owner->kind == 1 ? 2 : 5));
    projectile->damage_src = DAMAGE_MOLE_MISSILE;
    weapons_place_projectile(owner, projectile, mount);
    projectile->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    projectile->kind = 211;
    projectile->src.object = owner;
    projectile->src.generation = owner->generation;
    projectile->target.object = target;
    target_generation = target ? target->generation : 0;
    projectile->motion.speed = 800;
    projectile->action_timer = 30;
    projectile->update = (OBJECT_CALLBACK){game_update_weapon_projectile, NULL, NULL};
    projectile->on_death = (OBJECT_CALLBACK){game_collide_mission_projectile, NULL, NULL};
    projectile->remove = (OBJECT_CALLBACK){game_destroy_mission_projectile, NULL, NULL};
    projectile->target.generation = (uint16)target_generation;
    weapons_launch_projectile(owner, projectile);
    if (target != NULL && target->kind != 0)
    {
        target->incoming.object = projectile;
        target->incoming.generation = projectile->generation;
    }
    game_attach_object_trail(projectile, trail);
    return projectile;
}

static GAME_OBJECT *weapons_create_motion_missile(GAME_OBJECT *owner, GAME_OBJECT *target, const SVECTOR *mount, uint32 unused_mode)
{
    GAME_OBJECT *projectile, *player;
    uint32 target_generation, basis_component, row, column;
    FUNCTION_MARKER(0x8007FF84, "GAME.OVL");
    projectile = object_create(0, 0, 0, 0, (owner->kind == 3 ? 4 : owner->kind == 1 ? 2 : 5));
    projectile->damage_src = DAMAGE_MOTION_MISSILE;
    weapons_place_projectile(owner, projectile, mount);
    projectile->draw = (OBJECT_CALLBACK){NULL, game_draw_laser_projectile, NULL};
    projectile->draw_prims = (OBJECT_CALLBACK){game_draw_orbiting_projectile_effect, NULL, NULL};
    projectile->kind = 210;
    projectile->src.object = owner;
    projectile->src.generation = owner->generation;
    projectile->target.object = target;
    target_generation = target ? target->generation : 0;
    projectile->motion.speed = 400;
    projectile->action_timer = 120;
    projectile->update = (OBJECT_CALLBACK){game_update_speed_gated_projectile, NULL, NULL};
    projectile->on_death = (OBJECT_CALLBACK){game_destroy_weapon_projectile, NULL, NULL};
    projectile->remove = (OBJECT_CALLBACK){game_destroy_weapon_projectile, NULL, NULL};
    projectile->target.generation = (uint16)target_generation;
    weapons_launch_projectile(owner, projectile);
    if (target != NULL && target->kind != 0)
    {
        target->incoming.object = projectile;
        target->incoming.generation = projectile->generation;
    }
    player = object_pool.player;
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            basis_component = (uint16)(owner == player ? owner->rot.m[row][column] : owner->rot.m[column][row]);
            projectile->rot.m[column][row] = (sint16)basis_component;
        }
    }
    return projectile;
}

static GAME_OBJECT *weapons_create_burst_torpedo(GAME_OBJECT *owner, const SVECTOR *mount)
{
    GAME_OBJECT *projectile;
    uint32 owner_generation;
    FUNCTION_MARKER(0x8007F8BC, "GAME.OVL");
    projectile = object_create(0, 0, 0, 0, (owner->kind == 3 ? 4 : owner->kind == 1 ? 2 : 5));
    weapons_place_projectile(owner, projectile, mount);
    projectile->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    projectile->kind = 207;
    projectile->src.object = owner;
    owner_generation = owner->generation;
    projectile->motion.speed = 1600;
    projectile->action_timer = 40;
    projectile->update = (OBJECT_CALLBACK){projectile_update_burst_torpedo, NULL, NULL};
    projectile->on_death = (OBJECT_CALLBACK){game_split_projectile, NULL, NULL};
    projectile->remove = (OBJECT_CALLBACK){game_destroy_weapon_projectile, NULL, NULL};
    projectile->src.generation = (uint16)owner_generation;
    weapons_launch_projectile(owner, projectile);
    game_attach_object_trail(projectile, 1);
    return projectile;
}

static GAME_OBJECT *weapons_create_ai_plasma_torpedo(GAME_OBJECT *owner, GAME_OBJECT *target, const SVECTOR *mount)
{
    GAME_OBJECT *projectile;
    uint32 target_generation;
    FUNCTION_MARKER(0x80080214, "GAME.OVL");
    projectile = object_create(0, 0, 0, 0, (owner->kind == 3 ? 4 : owner->kind == 1 ? 2 : 5));
    projectile->damage_src = DAMAGE_PLASMA_TORPEDO;
    weapons_place_projectile(owner, projectile, mount);
    projectile->draw = (OBJECT_CALLBACK){NULL, game_draw_laser_projectile, NULL};
    projectile->draw_prims = (OBJECT_CALLBACK){game_draw_orbiting_projectile_effect, NULL, NULL};
    projectile->kind = 0xCF;
    projectile->src.object = owner;
    projectile->src.generation = owner->generation;
    projectile->target.object = target;
    target_generation = target ? target->generation : 0;
    projectile->motion.speed = 200;
    projectile->action_timer = 5;
    projectile->update = (OBJECT_CALLBACK){game_update_weapon_projectile, NULL, NULL};
    projectile->on_death = (OBJECT_CALLBACK){game_destroy_weapon_projectile, NULL, NULL};
    projectile->remove = (OBJECT_CALLBACK){game_destroy_weapon_projectile, NULL, NULL};
    projectile->target.generation = (uint16)target_generation;
    weapons_launch_projectile(owner, projectile);
    if (target != NULL && target->kind != 0)
    {
        target->incoming.object = projectile;
        target->incoming.generation = projectile->generation;
    }
    return projectile;
}

static GAME_OBJECT *weapons_create_ai_antishield_missile(GAME_OBJECT *owner, GAME_OBJECT *target, const SVECTOR *mount, uint32 trail)
{
    GAME_OBJECT *projectile;
    uint32 target_generation;
    FUNCTION_MARKER(0x8007FDC8, "GAME.OVL");
    projectile = object_create(0, 0, 0, 0, (owner->kind == 3 ? 4 : owner->kind == 1 ? 2 : 5));
    projectile->damage_src = DAMAGE_ANTI_SHIELD_MISSILE;
    weapons_place_projectile(owner, projectile, mount);
    projectile->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    projectile->kind = 0xCF;
    projectile->src.object = owner;
    projectile->src.generation = owner->generation;
    projectile->target.object = target;
    target_generation = target ? target->generation : 0;
    projectile->motion.speed = 800;
    projectile->action_timer = 5;
    projectile->update = (OBJECT_CALLBACK){game_update_weapon_projectile, NULL, NULL};
    projectile->on_death = (OBJECT_CALLBACK){game_destroy_weapon_projectile, NULL, NULL};
    projectile->remove = (OBJECT_CALLBACK){game_destroy_weapon_projectile, NULL, NULL};
    projectile->target.generation = (uint16)target_generation;
    weapons_launch_projectile(owner, projectile);
    if (target != NULL && target->kind != 0)
    {
        target->incoming.object = projectile;
        target->incoming.generation = projectile->generation;
    }
    game_attach_object_trail(projectile, trail);
    return projectile;
}

static const AI_GUN_CFG gun_profiles[] = {
    {1, {{5, 60, 3}, {5, 37, 2}, {5, 30, 2}},   {{-4500, 0, 5200, 0}}                                         },
    {2, {{2, 37, 11}, {2, 34, 10}, {2, 30, 9}}, {{-5000, -4500, 400, 0}, {5000, -4500, 400, 0}}               },
    {2, {{2, 37, 11}, {2, 34, 10}, {2, 30, 9}}, {{-5000, 5000, 400, 0}, {5000, 5000, 400, 0}}                 },
    {1, {{2, 37, 11}, {2, 34, 10}, {2, 30, 9}}, {{-5000, 5000, 400, 0}}                                       },
    {2, {{3, 21, 8}, {3, 17, 6}, {3, 15, 6}},   {{-2800, 0, 3200, 0}, {2800, 0, 3200, 0}}                     },
    {2, {{3, 21, 8}, {3, 17, 6}, {3, 15, 6}},   {{-2800, 0, 3200, 0}, {2800, 0, 3200, 0}}                     },
    {1, {{4, 21, 8}, {4, 17, 6}, {4, 15, 6}},   {{0, 0, 9200, 0}}                                             },
    {1, {{4, 21, 8}, {4, 17, 6}, {4, 15, 6}},   {{0, 0, 9200, 0}}                                             },
    {2, {{2, 37, 11}, {2, 34, 10}, {2, 30, 9}}, {{-5200, 0, 4500, 0}, {5200, 0, 4500, 0}}                     },
    {1, {{2, 37, 11}, {2, 34, 10}, {2, 30, 9}}, {{0, 0, -8000, 0}}                                            },
    {2, {{2, 37, 11}, {2, 34, 10}, {2, 30, 9}}, {{-5200, 0, 4500, 0}, {5200, 0, 4500, 0}}                     },
    {2, {{3, 37, 15}, {3, 25, 10}, {3, 22, 9}}, {{-6200, 5000, 5100, 0}, {6200, 5000, 5100, 0}}               },
    {2, {{3, 37, 15}, {3, 25, 10}, {3, 22, 9}}, {{-6200, -5000, 5100, 0}, {6200, -5000, 5100, 0}}             },
    {2, {{5, 60, 3}, {5, 37, 2}, {5, 30, 2}},   {{-6200, -5000, 5100, 0}, {6200, -5000, 5100, 0}}             },
    {2, {{4, 18, 7}, {4, 17, 6}, {4, 15, 6}},   {{-3500, 0, 8500, 0}, {3500, 0, 8500, 0}}                     },
    {1, {{3, 37, 15}, {3, 25, 10}, {3, 22, 9}}, {{-4500, 0, 5200, 0}}                                         },
    {2, {{4, 18, 7}, {4, 17, 6}, {4, 15, 6}},   {{-3500, 0, 8500, 0}, {3500, 0, 8500, 0}}                     },
    {2, {{4, 18, 7}, {4, 17, 6}, {4, 15, 6}},   {{-3500, 0, 8500, 0}, {3500, 0, 8500, 0}}                     },
    {1, {{4, 21, 8}, {4, 17, 6}, {4, 15, 6}},   {{0, 800, 6000, 0}}                                           },
    {1, {{4, 21, 8}, {4, 17, 6}, {4, 15, 6}},   {{0, 800, 6000, 0}}                                           },
    {2, {{3, 21, 8}, {3, 17, 6}, {3, 15, 6}},   {{-5000, -500, 5000, 0}, {5000, -500, 5000, 0}}               },
    {2, {{3, 21, 8}, {3, 17, 6}, {3, 15, 6}},   {{-5000, -500, 5000, 0}, {5000, -500, 5000, 0}}               },
    {2, {{2, 37, 11}, {2, 34, 10}, {2, 30, 9}}, {{-5000, 0, 4000, 0}, {5000, 0, 4000, 0}}                     },
    {1, {{2, 37, 11}, {2, 34, 10}, {2, 30, 9}}, {{0, 0, 20000, 0}}                                            },
    {2, {{2, 37, 11}, {2, 34, 10}, {2, 30, 9}}, {{-5000, 0, 4000, 0}, {5000, 0, 4000, 0}}                     },
    {3, {{3, 37, 15}, {3, 25, 10}, {3, 22, 9}}, {{-9000, 0, 8000, 0}, {9000, 0, 8000, 0}, {0, -9000, 8000, 0}}},
    {3, {{3, 37, 15}, {3, 25, 10}, {3, 22, 9}}, {{-9000, 0, 8000, 0}, {9000, 0, 8000, 0}, {0, -9000, 8000, 0}}},
    {1, {{5, 60, 3}, {5, 37, 2}, {5, 30, 2}},   {{-9000, 0, 8000, 0}}                                         },
    {2, {{2, 37, 11}, {2, 34, 10}, {2, 30, 9}}, {{-9000, -6000, 4000, 0}, {9000, -6000, 4000, 0}}             },
    {2, {{2, 37, 11}, {2, 34, 10}, {2, 30, 9}}, {{-9000, 6000, 4000, 0}, {9000, 6000, 4000, 0}}               },
    {1, {{2, 37, 11}, {2, 34, 10}, {2, 30, 9}}, {{9000, -6000, 4000, 0}}                                      },
    {2, {{1, 30, 18}, {2, 30, 18}, {3, 15, 9}}, {{-2000, 0, 5000, 0}, {2000, 0, 5000, 0}}                     },
    {2, {{1, 30, 18}, {2, 30, 18}, {3, 15, 9}}, {{-2000, 0, 5000, 0}, {2000, 0, 5000, 0}}                     },
    {2, {{1, 30, 18}, {2, 30, 18}, {3, 15, 9}}, {{-2000, 0, 5000, 0}, {2000, 0, 5000, 0}}                     },
    {1, {{1, 30, 18}, {2, 30, 18}, {3, 15, 9}}, {{-2000, 0, 5000, 0}}                                         },
    {1, {{4, 21, 8}, {4, 17, 6}, {4, 15, 6}},   {{0, 800, 6000, 0}}                                           },
    {1, {{4, 21, 8}, {4, 17, 6}, {4, 15, 6}},   {{0, 800, 6000, 0}}                                           },
};

static const AI_LAUNCHER_CFG launcher_profiles[] = {
    {750, 90, 1, 50000, 80,   80  },
    {750, 90, 1, 50000, 80,   80  },
    {750, 90, 3, 75000, 2048, 2048},
    {150, 30, 1, 50000, 80,   80  },
    {300, 60, 1, 50000, 80,   80  },
    {150, 1,  3, 75000, 2048, 2048},
};

static const AI_GRID_CFG grid_profiles[] = {
    {90, 60, 10, 3, 175000, 1, 2 },
    {90, 60, 10, 3, 175000, 1, 3 },
    {90, 60, 10, 3, 175000, 2, 4 },
    {90, 60, 10, 3, 175000, 2, 5 },
    {90, 60, 10, 3, 175000, 2, 4 },
    {90, 60, 10, 3, 175000, 1, 3 },
    {90, 60, 10, 3, 175000, 1, 3 },
    {90, 60, 10, 3, 175000, 2, 4 },
    {90, 60, 10, 3, 175000, 3, 5 },
    {90, 60, 10, 3, 175000, 2, 4 },
    {90, 60, 10, 3, 175000, 3, 5 },
    {90, 60, 10, 3, 175000, 1, 2 },
    {90, 60, 10, 3, 175000, 1, 1 },
    {90, 60, 10, 3, 175000, 1, 1 },
    {90, 60, 10, 3, 175000, 1, 1 },
    {90, 60, 10, 3, 175000, 1, 1 },
    {90, 60, 10, 3, 175000, 1, 1 },
    {90, 60, 10, 3, 175000, 2, 3 },
    {90, 60, 10, 3, 175000, 2, 3 },
    {90, 60, 10, 3, 175000, 1, 1 },
    {90, 60, 10, 3, 175000, 2, 3 },
    {90, 60, 10, 3, 175000, 1, 2 },
    {90, 60, 10, 3, 175000, 1, 3 },
    {90, 60, 10, 3, 175000, 2, 4 },
    {90, 60, 10, 3, 175000, 2, 5 },
    {90, 60, 10, 3, 175000, 3, 6 },
    {90, 60, 10, 3, 175000, 5, 10},
    {90, 60, 10, 3, 175000, 2, 4 },
    {90, 60, 10, 3, 175000, 1, 3 },
    {90, 60, 10, 3, 175000, 1, 3 },
    {90, 60, 10, 3, 175000, 2, 4 },
    {90, 60, 10, 3, 175000, 1, 1 },
    {90, 60, 10, 3, 175000, 1, 1 },
    {90, 60, 10, 3, 175000, 1, 1 },
    {90, 60, 10, 3, 175000, 2, 3 },
};

static const uint32 link_profiles[] = {
    150,
    150,
};

const SHIP_LOADOUT ship_loadouts[] = {
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[0],  &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[1],  &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[2],  &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[3],  &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[4],  &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[5],  &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[6],  &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[7],  &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[8],  &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[9],  &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[10], &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[11], &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[12], NULL             },
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[13], NULL             },
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[14], NULL             },
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[15], &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[16], &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[17], &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[18], &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[19], NULL             },
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[20], &link_profiles[0]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[21], &link_profiles[1]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[22], &link_profiles[1]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[23], &link_profiles[1]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[24], &link_profiles[1]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[25], &link_profiles[1]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[26], &link_profiles[1]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[27], &link_profiles[1]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[28], &link_profiles[1]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[29], &link_profiles[1]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[30], &link_profiles[1]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[31], NULL             },
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[32], NULL             },
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[33], NULL             },
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      NULL,               &link_profiles[1]},
    {{NULL, NULL, NULL, NULL, NULL, NULL},                                                     {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      &grid_profiles[34], &link_profiles[1]},
    {{NULL, NULL, NULL, NULL, NULL, &gun_profiles[0]},                                         {NULL, &launcher_profiles[0], NULL, NULL, NULL, &launcher_profiles[0], NULL, NULL, &launcher_profiles[2]},                                   NULL,               NULL             },
    {{NULL, NULL, NULL, &gun_profiles[2], &gun_profiles[1], &gun_profiles[3]},                 {NULL, &launcher_profiles[0], NULL, NULL, &launcher_profiles[0], &launcher_profiles[1], &launcher_profiles[1], NULL, &launcher_profiles[2]}, NULL,               NULL             },
    {{&gun_profiles[4], NULL, &gun_profiles[5], NULL, NULL, NULL},                             {&launcher_profiles[0], NULL, &launcher_profiles[0], NULL, &launcher_profiles[0], NULL, NULL, NULL, &launcher_profiles[2]},                  NULL,               NULL             },
    {{&gun_profiles[6], NULL, &gun_profiles[7], NULL, NULL, NULL},                             {NULL, NULL, &launcher_profiles[0], NULL, NULL, NULL, NULL, NULL, &launcher_profiles[2]},                                                    NULL,               NULL             },
    {{&gun_profiles[8], &gun_profiles[9], &gun_profiles[10], NULL, NULL, NULL},                {NULL, NULL, NULL, NULL, NULL, &launcher_profiles[1], &launcher_profiles[1], &launcher_profiles[1], &launcher_profiles[2]},                  NULL,               NULL             },
    {{NULL, NULL, &gun_profiles[12], &gun_profiles[11], NULL, &gun_profiles[13]},              {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &launcher_profiles[2]},                                                                     NULL,               NULL             },
    {{&gun_profiles[14], NULL, &gun_profiles[16], &gun_profiles[17], NULL, &gun_profiles[15]}, {&launcher_profiles[0], NULL, &launcher_profiles[0], NULL, NULL, NULL, &launcher_profiles[1], NULL, &launcher_profiles[2]},                  NULL,               NULL             },
    {{&gun_profiles[18], NULL, &gun_profiles[19], NULL, NULL, NULL},                           {NULL, NULL, &launcher_profiles[3], NULL, NULL, NULL, NULL, NULL, &launcher_profiles[5]},                                                    NULL,               NULL             },
    {{&gun_profiles[20], NULL, &gun_profiles[21], NULL, NULL, NULL},                           {&launcher_profiles[3], NULL, &launcher_profiles[3], NULL, &launcher_profiles[3], NULL, NULL, NULL, &launcher_profiles[5]},                  NULL,               NULL             },
    {{&gun_profiles[22], &gun_profiles[23], &gun_profiles[24], NULL, NULL, NULL},              {NULL, NULL, NULL, NULL, NULL, NULL, &launcher_profiles[4], &launcher_profiles[4], &launcher_profiles[5]},                                   NULL,               NULL             },
    {{&gun_profiles[25], NULL, &gun_profiles[26], NULL, NULL, &gun_profiles[27]},              {NULL, &launcher_profiles[3], NULL, NULL, NULL, &launcher_profiles[4], NULL, NULL, &launcher_profiles[5]},                                   NULL,               NULL             },
    {{NULL, NULL, NULL, &gun_profiles[29], &gun_profiles[28], &gun_profiles[30]},              {NULL, &launcher_profiles[4], NULL, NULL, &launcher_profiles[4], &launcher_profiles[4], &launcher_profiles[4], NULL, &launcher_profiles[5]}, NULL,               NULL             },
    {{&gun_profiles[31], NULL, &gun_profiles[32], &gun_profiles[33], NULL, &gun_profiles[34]}, {&launcher_profiles[4], NULL, NULL, NULL, NULL, NULL, &launcher_profiles[4], NULL, &launcher_profiles[5]},                                   NULL,               NULL             },
    {{&gun_profiles[35], NULL, &gun_profiles[36], NULL, NULL, NULL},                           {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},                                                                                      NULL,               NULL             },
};

void weapons_configure_ship(GAME_OBJECT *object, const SHIP_LOADOUT *loadout)
{
    SHIP_SYSTEMS *systems;
    AI_GRID *grid;
    uint32 reservation, idx, model_idx, jitter, stagger;
    FUNCTION_MARKER(0x800EB168, "GAME.OVL");
    reservation = heap_alloc_back(0x484);
    if (!reservation)
        abort();
    systems = &object->systems;
    systems->reservation = reservation;
    for (idx = 0; idx < AI_GUN_COUNT; ++idx)
    {
        systems->guns[idx].profile = NULL;
    }
    for (idx = 0; idx < AI_LAUNCHER_COUNT; ++idx)
    {
        systems->launchers[idx].profile = NULL;
    }
    grid = &systems->grid;
    grid->mode = 0;
    grid->profile = NULL;
    systems->link_enabled = 0;
    for (idx = 0; idx < AI_GUN_COUNT; ++idx)
    {
        AI_GUN *gun = &systems->guns[idx];
        sint32 timing_idx;
        if (!loadout->guns[idx])
            continue;
        gun->profile = loadout->guns[idx];
        timing_idx = (sint16)object->intelligence;
        XASSERT(timing_idx >= 0);
        if (timing_idx >= 3)
            timing_idx = 2;
        gun->timing = &gun->profile->timing[timing_idx];
        gun->shots = 0;
        gun->ready = 1;
        gun->last_shot = frame_number - 10000;
    }
    for (idx = 0; idx < AI_LAUNCHER_COUNT; ++idx)
    {
        AI_LAUNCHER *launcher = &systems->launchers[idx];
        const AI_LAUNCHER_CFG *profile = loadout->launchers[idx];
        if (!profile)
            continue;
        launcher->profile = profile;
        launcher->shots = 0;
        launcher->tracking = 0;
        launcher->ready = 0;
        launcher->last_shot = frame_number - 10000;
    }
    if (loadout->grid)
    {
        model_idx = object->model_idx;
        XASSERT(model_idx < MODEL_CAPACITY);
        if (!model_table.recs[model_idx].grid.reservation)
        {
            diagnostic_report(0, 0x80076BD4, 0x80076BD0);
            return;
        }
        grid->profile = loadout->grid;
        grid->mode = 1;
        grid->target_count = 0;
        grid->refresh_frame = frame_number - 60;
        grid->player_load = 0;
        for (idx = 0; idx < AI_TARGET_LIMIT; ++idx)
        {
            grid->candidates[idx] = (AI_CANDIDATE){0, 0, 0, 1};
        }
        stagger = 0;
        for (idx = 0; idx < grid->profile->count; ++idx)
        {
            AI_TURRET *turret = &grid->turrets[idx];
            turret->enabled = 1;
            jitter = random_between(1, 4);
            turret->delay = (uint16)((grid->profile->delay << 1) + jitter);
            jitter = random_between(2, 6);
            turret->recovery = (uint16)((grid->profile->recovery << 1) + jitter);
            turret->interval = (uint16)(grid->profile->interval << 1);
            turret->burst_limit = grid->profile->shots;
            turret->target = NULL;
            turret->generation = 0;
            turret->assignment_frame = 0;
            turret->shots = 0;
            turret->ready = 0;
            turret->last_shot = frame_number + stagger;
            stagger += 60;
        }
    }
    if (loadout->link)
    {
        systems->link_enabled = 1;
        systems->link_parameter = *loadout->link;
        systems->link_ready = 0;
        systems->link_frame = frame_number;
    }
}

EFFECT *weapons_create_shot(GAME_OBJECT *owner, GAME_OBJECT *unused_target, SVECTOR offset, const SHOT_PROFILE *profile)
{
    FUNCTION_MARKER(0x800B1514, "GAME.OVL");
    GAME_OBJECT *player;
    uint32 world_z, forward_component, scale, shift, offset_y, offset_z;
    const sint16 *forward_y;
    EFFECT *effect;
    effect = effects_alloc(profile->type, owner);
    if (owner == object_pool.player)
    {
        matrix_apply_transposed_short(&owner->rot, &offset, &effect->pos);
    }
    else
    {
        ApplyMatrix(&owner->rot, &offset, &effect->pos);
        scale = (sint32)(sint16)owner->render.scale_shift;
        offset_z = effect->pos.vz;
        if ((sint32)scale < 0)
        {
            shift = (0 - scale) & 31;
            effect->pos.vx = ((uint32)((sint32)(uint32)effect->pos.vx >> shift));
            offset_y = effect->pos.vy;
            effect->pos.vz = ((uint32)((sint32)offset_z >> shift));
            effect->pos.vy = ((uint32)((sint32)offset_y >> shift));
        }
        else
        {
            shift = scale & 31;
            effect->pos.vx = (uint32)effect->pos.vx << shift;
            offset_y = effect->pos.vy;
            effect->pos.vz = offset_z << shift;
            effect->pos.vy = offset_y << shift;
        }
    }
    effect->pos.vx += owner->motion.coords[0];
    effect->pos.vy += owner->motion.coords[1];
    world_z = effect->pos.vz;
    world_z += owner->motion.coords[2];
    effect->pos.vz = world_z;
    player = object_pool.player;
    effect->category = (uint16)profile->category;
    effect->lifetime = profile->lifetime;
    if (owner == player)
    {
        forward_component = owner->rot.m[2][0];
        forward_y = &owner->rot.m[2][1];
    }
    else
    {
        forward_component = owner->rot.m[0][2];
        forward_y = &owner->rot.m[1][2];
    }
    effect->vel.vx = ((uint32)((sint32)(forward_component * profile->speed) >> 12));
    forward_component = (sint32)*forward_y;
    effect->vel.vy = ((uint32)((sint32)(forward_component * profile->speed) >> 12));
    effect->vel.vz = ((uint32)((sint32)(owner->rot.m[2][2] * profile->speed) >> 12));
    effect->streak.x = (sint16)(uint16)(effect->vel.vx * profile->streak_scale);
    effect->streak.y = (sint16)(uint16)(effect->vel.vy * profile->streak_scale);
    effect->streak.z = (sint16)(uint16)(effect->vel.vz * profile->streak_scale);
    return effect;
}

void weapons_init_defaults(void)
{
    FUNCTION_MARKER(0x80082CCC, "GAME.OVL");
    player_defaults.weapon_defaults[0] = 1;
    player_defaults.shield = 250;
    player_defaults.hull = 350;
    combat_settings.shots.player_hull.speed = 600;
    combat_settings.shots.player_anti_shield.speed = 600;
    player_defaults.weapon_defaults[1] = 0;
    player_defaults.weapon_defaults[2] = 0;
    combat_settings.shots.hull.speed = 900;
    combat_settings.shots.anti_shield.speed = 900;
}

static uint32 weapons_probe_target_path(GAME_OBJECT *src, uint32 unused_distance, const VECTOR *origin, const VECTOR *dir)
{
    const MODEL_COLLISION *col;
    VECTOR relative, t;
    GAME_OBJECT *object;
    uint32 category_idx, model_idx, radius, sample, along;
    uint32 relative_x, relative_y, relative_z;
    FUNCTION_MARKER(0x800AF4C8, "GAME.OVL");
    for (category_idx = 0; category_idx < 2; ++category_idx)
    {
        object = object_lookup(category_idx == 0 ? 3 : 1);
        while (object != NULL)
        {
            if ((object->flags & 16) != 0 && object != src)
            {
                model_idx = object->model_idx;
                XASSERT(model_idx < MODEL_CAPACITY);
                col = model_table.recs[model_idx].col;
                XASSERT(col != NULL);
                radius = col->radius;
                along = 0;
                for (sample = 0; sample < 5; ++sample)
                {
                    relative_x = object->motion.coords[0];
                    relative_x = (sint32)(relative_x - ((uint32)origin->vx + (uint32)((sint32)(dir->vx * along) >> 12))) >> (object->render.scale_shift & 31);
                    relative_y = object->motion.coords[1];
                    relative_y = (sint32)(relative_y - ((uint32)origin->vy + (uint32)((sint32)(dir->vy * along) >> 12))) >> (object->render.scale_shift & 31);
                    relative_z = object->motion.coords[2];
                    relative_z = (sint32)(relative_z - ((uint32)origin->vz + (uint32)((sint32)(dir->vz * along) >> 12))) >> (object->render.scale_shift & 31);
                    if ((sint32)((sint32)relative_x < 0 ? 0 - relative_x : relative_x) < (sint32)radius)
                    {
                        if ((sint32)((sint32)relative_y < 0 ? 0 - relative_y : relative_y) < (sint32)radius)
                        {
                            if ((sint32)((sint32)relative_z < 0 ? 0 - relative_z : relative_z) < (sint32)radius)
                            {
                                relative.vx = relative_x;
                                relative.vy = relative_y;
                                relative.vz = relative_z;
                                matrix_apply_transposed(&src->rot, &relative, &t);
                            }
                        }
                    }
                    along += 0x88B8;
                }
            }
            object = object->category_next;
        }
    }
    return 1;
}

void weapons_choose_mount_vertex(GAME_OBJECT *src, GAME_OBJECT *target, SVECTOR *output)
{
    VECTOR relative, local;
    const MODEL_VERTEX_GRID *grid;
    uint32 model_idx, src_x, target_x, column_offset, jitter, scale;
    uint32 longitudinal, angular_y, angular_x, column, sector, numerator, jitter_axis, phase;
    const MODEL_GEOMETRY *mesh;
    const SVECTOR *vertex;
    uint32 vertex_idx, vertex_z;
    sint32 half_extent, denominator;
    FUNCTION_MARKER(0x800AF120, "GAME.OVL");
    model_idx = src->model_idx;
    src_x = src->motion.coords[0];
    target_x = target->motion.coords[0];
    XASSERT(model_idx < MODEL_CAPACITY);
    grid = &model_table.recs[model_idx].grid;
    XASSERT(grid->reservation != 0);
    relative.vx = target_x - src_x;
    relative.vy = target->motion.coords[1] - src->motion.coords[1];
    relative.vz = target->motion.coords[2] - src->motion.coords[2];
    matrix_apply_transposed(&src->rot, &relative, &local);
    scale = src->render.scale_shift;
    if ((sint32)scale > 0)
    {
        local.vx >>= scale & 31;
        local.vy >>= src->render.scale_shift & 31;
        local.vz >>= src->render.scale_shift & 31;
    }
    else if ((sint32)scale < 0)
    {
        local.vx = (uint32)local.vx << ((0 - scale) & 31);
        scale = src->render.scale_shift;
        if ((sint32)scale < 0)
            scale = 0 - scale;
        local.vy = (uint32)local.vy << (scale & 31);
        scale = src->render.scale_shift;
        if ((sint32)scale < 0)
            scale = 0 - scale;
        local.vz = (uint32)local.vz << (scale & 31);
    }
    if (grid->axis == 0)
    {
        longitudinal = local.vx;
        angular_x = local.vy;
        angular_y = local.vz;
    }
    else if (grid->axis == 1)
    {
        longitudinal = local.vy;
        angular_x = local.vx;
        angular_y = local.vz;
    }
    else
    {
        longitudinal = local.vz;
        angular_x = local.vy;
        angular_y = local.vx;
    }
    half_extent = (sint32)grid->extent >> 1;
    if ((sint32)longitudinal <= (sint32)(0u - grid->extent) >> 1)
        column = 0;
    else if ((sint32)longitudinal >= half_extent)
        column = 15;
    else
    {
        if ((sint32)longitudinal < 0)
        {
            column_offset = 0u - half_extent - longitudinal;
            if ((sint32)column_offset < 0)
                column_offset = 0 - column_offset;
        }
        else if ((sint32)longitudinal > 0)
            column_offset = half_extent + longitudinal;
        else
            column_offset = half_extent;
        denominator = grid->extent;
        numerator = column_offset << 4;
        if (denominator == 0)
            xport_mips_break(7);
        if (numerator == 0x80000000 && denominator == -1)
            xport_mips_break(0x5D);
        column = (sint32)numerator / denominator;
        if ((sint32)column >= 16)
            column = 15;
        if ((sint32)column < 0)
            column = 0;
    }
    sector = ratan2((sint32)angular_y, (sint32)angular_x) >> 8;
    if ((sint32)sector < 0)
        sector += 15;
    jitter_axis = random_between(0, 2) & 255;
    phase = model_target_phase;
    if (jitter_axis == 0)
        sector += (phase & 1) != 0 ? 0 - 3u : 3;
    else if (jitter_axis == 1)
        column += (phase & 1) != 0 ? 0 - 3u : 3;
    else
    {
        jitter = (phase & 1) != 0 ? 0 - 4u : 4;
        column += jitter;
        sector += jitter;
    }
    if ((sint32)sector < 0)
        sector = 0;
    if ((sint32)sector >= 16)
        sector = 15;
    if ((sint32)column < 0)
        column = 0;
    if ((sint32)column >= 16)
        column = 15;
    model_idx = src->model_idx;
    XASSERT(model_idx < MODEL_CAPACITY);
    mesh = &model_table.recs[model_idx].mesh;
    vertex_idx = grid->vertex[column][sector];
    XASSERT(vertex_idx < mesh->vertex_count);
    vertex = &mesh->vertices[vertex_idx];
    output->vx = (sint16)(uint32)((uint16)vertex->vx);
    output->vy = (sint16)(uint32)((uint16)vertex->vy);
    vertex_z = (uint16)vertex->vz;
    model_target_phase += 1;
    output->vz = (sint16)vertex_z;
}

static uint32 weapons_target_in_range(GAME_OBJECT *src, GAME_OBJECT *target, uint32 range)
{
    SVECTOR vertex;
    VECTOR origin, difference, dir;
    uint32 scale, scaled_radius, dx, dy, dz, distance, model_idx, radius;
    FUNCTION_MARKER(0x800EC57C, "GAME.OVL");
    weapons_choose_mount_vertex(src, target, &vertex);
    ApplyMatrix(&src->rot, &vertex, &origin);
    origin.vx = ((uint32)origin.vx << (src->render.scale_shift & 31)) + src->motion.coords[0];
    origin.vy = ((uint32)origin.vy << (src->render.scale_shift & 31)) + src->motion.coords[1];
    origin.vz = ((uint32)origin.vz << (src->render.scale_shift & 31)) + src->motion.coords[2];
    dx = target->motion.coords[0] - origin.vx;
    difference.vx = dx;
    dy = target->motion.coords[1] - origin.vy;
    difference.vy = dy;
    dz = target->motion.coords[2] - origin.vz;
    difference.vz = dz;
    distance = vector_len_approx((sint32)dx, (sint32)dy, (sint32)dz);
    scale = src->render.scale_shift;
    target_geometry.distance = distance;
    model_idx = src->model_idx;
    XASSERT(model_idx < MODEL_CAPACITY);
    radius = model_table.recs[model_idx].radius;
    if ((sint32)scale > 0)
        scaled_radius = radius << (scale & 31);
    else
    {
        if ((sint32)scale < 0)
            scale = 0 - scale;
        scaled_radius = (sint32)radius >> (scale & 31);
    }
    gameplay_scratch = range + scaled_radius;
    if ((sint32)gameplay_scratch < (sint32)target_geometry.distance)
        return 0;
    vector_normalize_dir(&dir, &difference);
    return weapons_probe_target_path(src, target_geometry.distance, &origin, &dir) != 0;
}

static void weapons_update_guns(SHIP_SYSTEMS *systems)
{
    uint32 idx, last_shot, frame, elapsed;
    for (idx = 0; idx < AI_GUN_COUNT; ++idx)
    {
        AI_GUN *gun = &systems->guns[idx];
        if (!gun->profile)
            continue;
        last_shot = gun->last_shot;
        last_shot -= weapon_pal_step;
        frame = frame_number;
        gun->last_shot = last_shot;
        elapsed = frame - last_shot;
        if (gun->ready == 1)
        {
            if (elapsed == 1)
            {
                gun->ready = 0;
                gun->shots += 1;
            }
        }
        else
        {
            if ((sint32)elapsed >= (sint32)gun->timing->recovery)
            {
                gun->shots = 0;
                gun->ready = 1;
            }
            else
            {
                if ((sint32)gun->shots < (sint32)gun->timing->shots)
                {
                    if ((sint32)elapsed >= (sint32)gun->timing->interval)
                        gun->ready = 1;
                }
            }
        }
    }
}

static void weapons_update_launchers(GAME_OBJECT *object, SHIP_SYSTEMS *systems)
{
    uint32 idx, frame, outside_arc;
    sint32 aim_angle, aim_limit;
    for (idx = 0; idx < AI_LAUNCHER_COUNT; ++idx)
    {
        AI_LAUNCHER *launcher = &systems->launchers[idx];
        frame = frame_number;
        if (!launcher->profile)
            continue;
        if (launcher->ready == 1)
        {
            if (frame - launcher->last_shot == 1)
            {
                launcher->ready = 0;
                launcher->tracking = 0;
                launcher->shots += 1;
            }
            continue;
        }
        if ((sint32)launcher->shots >= (sint32)launcher->profile->shot_limit)
            continue;
        aim_angle = (sint16)object->motion.aim_yaw;
        aim_limit = launcher->profile->yaw_limit;
        if (aim_angle < 0)
            aim_angle = -aim_angle;
        outside_arc = aim_limit < aim_angle;
        if (outside_arc == 0)
        {
            aim_angle = (sint16)object->motion.aim_pitch;
            aim_limit = launcher->profile->pitch_limit;
            if (aim_angle < 0)
                aim_angle = -aim_angle;
            outside_arc = aim_limit < aim_angle;
        }
        if (outside_arc != 0 && idx != AI_DECOY)
            launcher->tracking = 0;
        else
        {
            if ((sint32)launcher->profile->range < (sint32)object->target_distance)
                launcher->tracking = 0;
            else
            {
                launcher->tracking += 1;
            }
        }
        if ((sint32)launcher->tracking >= (sint32)launcher->profile->lock_frames)
        {
            if (frame - launcher->last_shot >= launcher->profile->cooldown)
                launcher->ready = 1;
        }
    }
}

static void weapons_update_candidates(GAME_OBJECT *object, AI_GRID *grid)
{
    GAME_OBJECT *player, *candidate_object;
    AI_CANDIDATE *candidate;
    AI_TURRET *turret;
    uint32 idx, ship_kind, flags, candidate_count, turret_count;
    for (idx = 0; idx < AI_TARGET_LIMIT; ++idx)
    {
        grid->candidates[idx] = (AI_CANDIDATE){0, 0, 0, 1};
    }
    grid->player_load = 0;
    grid->target_count = 0;
    ship_kind = object->kind;
    flags = 0;
    if (ship_kind == (uint32)object_pool.player_side)
        flags = object->flags;
    if (ship_kind != (uint32)object_pool.player_side || (flags & 0x10000000) != 0)
    {
        if (god_mode == 0)
        {
            player = object_pool.player;
            if (weapons_target_in_range(object, player, grid->profile->range) != 0)
            {
                candidate_count = grid->target_count;
                player = object_pool.player;
                candidate = &grid->candidates[candidate_count];
                candidate->object = player;
                candidate->generation = player->generation;
                candidate->inactive = 0;
                grid->target_count = (uint8)(candidate_count + 1);
            }
        }
    }
    ship_kind = object->kind;
    candidate_object = object_lookup(ship_kind == 3 ? 1 : 3);
    while (candidate_object != NULL)
    {
        if ((candidate_object->flags & 0x14) == 0 && candidate_object->kind != 0)
        {
            if (candidate_object != object_pool.player)
            {
                if (weapons_target_in_range(object, candidate_object, grid->profile->range) != 0)
                {
                    candidate_count = grid->target_count;
                    candidate = &grid->candidates[candidate_count];
                    candidate->object = candidate_object;
                    candidate->generation = candidate_object->generation;
                    candidate->inactive = 0;
                    candidate_count = candidate_count + 1 & 255;
                    grid->target_count = (uint8)candidate_count;
                    if (candidate_count >= 9)
                        break;
                }
            }
        }
        candidate_object = candidate_object->category_next;
    }
    turret_count = grid->profile->count;
    for (idx = 0; idx < turret_count; ++idx)
    {
        turret = &grid->turrets[idx];
        if (turret->enabled != 0)
            turret->target = NULL;
        turret->ready = 0;
    }
}

static void weapons_update_turrets(AI_GRID *grid, uint32 scan_idx, uint32 refreshed)
{
    AI_TURRET *turret;
    AI_CANDIDATE *candidate;
    GAME_OBJECT *candidate_object, *assigned;
    uint32 turret_count, candidate_count, turret_idx, assign_player, assignment_delay;
    uint32 min_load, best_idx, chosen_idx, elapsed;
    turret_count = grid->profile->count;
    for (turret_idx = 0; turret_idx < turret_count; ++turret_idx)
    {
        turret = &grid->turrets[turret_idx];
        if (turret->enabled == 0)
            goto next_control_weapon;
        assigned = turret->target;
        if (assigned != NULL)
        {
            if (refreshed == 0 && assigned->kind != 0)
            {
                if ((uint32)assigned->generation == (uint32)turret->generation)
                {
                    if ((sint32)(frame_number - turret->assignment_frame) < (sint32)(uint32)turret->delay)
                        goto maintain_control_weapon;
                }
            }
            assigned = turret->target;
            if (assigned != NULL)
            {
                candidate_count = grid->target_count;
                scan_idx = 0;
                candidate = grid->candidates;
                while (scan_idx < candidate_count)
                {
                    candidate_object = candidate->object;
                    assigned = turret->target;
                    if (candidate_object == assigned)
                    {
                        if ((uint32)candidate->load != 0)
                            candidate->load = (uint8)(candidate->load - 1);
                    }
                    candidate_count = grid->target_count;
                    ++scan_idx;
                    ++candidate;
                }
                assigned = turret->target;
                if (assigned == object_pool.player)
                {
                    grid->player_load = (uint8)(grid->player_load - 1);
                }
                turret->target = NULL;
            }
        }
        candidate_object = grid->candidates[0].object;
        if (candidate_object == object_pool.player)
        {
            assign_player = (uint32)grid->target_count == 1;
            if (assign_player == 0)
            {
                assign_player = (uint32)grid->player_load < (uint32)grid->profile->limit;
            }
            if (assign_player != 0)
            {
                // the original charges the slot after the scan, including the spare tenth slot
                candidate = &grid->candidates[scan_idx];
                turret->target = candidate_object;
                candidate->load = (uint8)(candidate->load + 1);
            }
        }
        assigned = turret->target;
        if (assigned == NULL)
        {
            min_load = 4;
            candidate_object = grid->candidates[0].object;
            candidate_count = grid->target_count;
            scan_idx = candidate_object == object_pool.player;
            best_idx = 0xFFFFFFFF;
            candidate = &grid->candidates[scan_idx];
            while (scan_idx < candidate_count)
            {
                if ((uint32)candidate->load <= min_load)
                {
                    min_load = candidate->load;
                    best_idx = scan_idx;
                }
                ++scan_idx;
                ++candidate;
            }
            chosen_idx = (sint32)(sint8)best_idx;
            if (chosen_idx < grid->target_count && grid->candidates[chosen_idx].load < 3)
            {
                candidate = &grid->candidates[chosen_idx];
                candidate_object = candidate->object;
                turret->target = candidate_object;
                candidate->load = (uint8)(candidate->load + 1);
            }
            assigned = turret->target;
            if (assigned == NULL)
                goto clear_control_weapon;
        }
        turret->generation = assigned->generation;
        assignment_delay = random_between(5, 15);
        turret->assignment_frame = frame_number + assignment_delay;
        assigned = turret->target;
        if (assigned == object_pool.player)
        {
            grid->player_load = (uint8)(grid->player_load + 1);
        }
    maintain_control_weapon:
        assigned = turret->target;
        if (assigned == NULL)
            goto clear_control_weapon;
        elapsed = frame_number - turret->last_shot;
        if ((uint32)turret->ready == 1)
        {
            if (elapsed == 1)
            {
                turret->shots = (uint8)(turret->shots + 1);
            }
            goto clear_control_weapon;
        }
        if ((sint32)elapsed >= (sint32)(uint32)turret->recovery)
        {
            turret->shots = 0;
            turret->ready = 1;
        }
        else
        {
            if ((uint32)turret->shots < (uint32)turret->burst_limit)
            {
                if ((sint32)elapsed >= (sint32)(uint32)turret->interval)
                    turret->ready = 1;
            }
        }
        goto next_control_weapon;
    clear_control_weapon:
        turret->ready = 0;
    next_control_weapon:
        turret_count = grid->profile->count;
    }
}

void weapons_update_readiness(void)
{
    SHIP_SYSTEMS *systems;
    AI_GRID *grid;
    AI_CANDIDATE *candidate;
    GAME_OBJECT *object, *candidate_object;
    uint32 pal_step, refreshed = 0, category_idx, candidate_count, scan_idx, link_delay;
    FUNCTION_MARKER(0x800EA5EC, "GAME.OVL");
    pal_step = 0;
    if (video_standard != 0)
    {
        if ((frame_number & 3) == 0)
            pal_step = 1;
    }
    weapon_pal_step = pal_step;
    for (category_idx = 0; category_idx < 2; ++category_idx)
    {
        object = object_lookup(category_idx == 0 ? 1 : 3);
        if (object == object_pool.player)
            object = object->next;
        while (object != NULL)
        {
            if (object->kind == 0)
                goto next_weapon_object;
            systems = &object->systems;
            if (!systems->reservation)
                goto next_weapon_object;
            weapons_update_guns(systems);
            weapons_update_launchers(object, systems);
            grid = &systems->grid;
            if (!grid->mode || !grid->profile)
                goto weapon_control_done;
            if (frame_number - grid->refresh_frame >= 60)
            {
                grid->refresh_frame = frame_number;
                refreshed = 1;
                weapons_update_candidates(object, grid);
            }
            candidate_count = grid->target_count;
            if (candidate_count >= 10)
                diagnostic_report(candidate_count, (intptr)0x80076BC0, (intptr)0x80076BD0);
            candidate_count = grid->target_count;
            scan_idx = 0;
            candidate = grid->candidates;
            if (candidate_count != 0)
            {
                do
                {
                    candidate_object = candidate->object;
                    if (candidate_object->kind == 0)
                        candidate->inactive = 1;
                    candidate_count = grid->target_count;
                    ++scan_idx;
                    ++candidate;
                } while (scan_idx < candidate_count);
                candidate_count = grid->target_count;
            }
            if (candidate_count == 0)
                goto weapon_control_done;
            weapons_update_turrets(grid, scan_idx, refreshed);
            if (refreshed != 0)
                refreshed = 0;
        weapon_control_done:
            if (systems->link_enabled != 0)
            {
                if (systems->link_ready == 1)
                {
                    if (frame_number < systems->link_frame)
                        systems->link_ready = 0;
                }
                else
                {
                    link_delay = systems->link_frame - frame_number;
                    gameplay_scratch = link_delay;
                    if ((sint32)link_delay <= 0)
                        systems->link_ready = 1;
                }
            }
        next_weapon_object:
            object = object->category_next;
            if (object == object_pool.player)
                object = object->next;
        }
    }
    model_target_phase += 1;
}

void weapons_get_mount_offset(GAME_OBJECT *src, GAME_OBJECT *target, VECTOR *output)
{
    SVECTOR vertex;
    FUNCTION_MARKER(0x80084CF4, "GAME.OVL");
    if (src->systems.reservation == 0)
    {
        output->vx = 0;
        output->vy = 0;
        output->vz = 0;
        return;
    }
    weapons_choose_mount_vertex(src, target, &vertex);
    output->vx = vertex.vx;
    output->vy = vertex.vy;
    output->vz = vertex.vz;
}

static void weapons_draw_camera_glow(const VECTOR *pos, OBJECT_MOTION *camera)
{
    const uint32 *camera_coords;
    SVECTOR vertex;
    sint32 packed_xy, proj, flags;
    uint32 x, y, z, shifts = 0, depth, radius;
    FUNCTION_MARKER(0x800AEB44, "GAME.OVL");
    camera_coords = camera->coords;
    x = pos->vx - camera_coords[0];
    y = pos->vy - camera_coords[1];
    z = pos->vz - camera_coords[2];
    for (;;)
    {
        if ((sint32)((sint32)x < 0 ? 0 - x : x) < 16385 && (sint32)((sint32)y < 0 ? 0 - y : y) < 16385 && (sint32)((sint32)z < 0 ? 0 - z : z) < 16385)
            break;
        ++shifts;
        x = (sint32)x >> 1;
        y = (sint32)y >> 1;
        z = (sint32)z >> 1;
    }
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    vertex.vx = (sint16)x;
    vertex.vy = (sint16)y;
    vertex.vz = (sint16)z;
    SetTransMatrix(&camera_state.render);
    SetRotMatrix(&camera_state.render);
    depth = RotTransPers(&vertex, &packed_xy, &proj, &flags);
    if (depth == 0)
        return;
    depth <<= (shifts & 255) + 2 & 31;
    depth >>= 4;
    if (depth == 0)
        depth = 1;
    radius = 64000 / depth;
    if ((sint32)radius < 16)
        radius = 16;
    if ((sint32)radius >= 129)
        radius = 128;
    render_ellipse_fan(((uint32)(sint32)(sint16)packed_xy), ((uint32)(sint32)(sint16)((uint32)packed_xy >> 16)), radius, 0x2080, 0);
    render_ellipse_fan(((uint32)(sint32)(sint16)packed_xy), ((uint32)(sint32)(sint16)((uint32)packed_xy >> 16)), radius >> 1, 0x8888, 0);
}

void weapons_draw_muzzle_glow(const VECTOR *pos)
{
    FUNCTION_MARKER(0x800AEB3C, "GAME.OVL");
    weapons_draw_camera_glow(pos, camera_state.active);
}

static void weapons_fire_ai_antishield_torpedo(GAME_OBJECT *object)
{
    GAME_OBJECT *target, *projectile;
    uint32 vx, vy;
    FUNCTION_MARKER(0x800803C4, "GAME.OVL");
    target = object->target.object;
    projectile = weapons_create_projectile(object, target, &ai_missile_mount, 0);
    projectile->damage_src = DAMAGE_ANTI_SHIELD_TORPEDO;
    projectile->kind = 0xCE;
    projectile->draw = (OBJECT_CALLBACK){NULL, game_draw_laser_projectile, NULL};
    projectile->draw_prims = (OBJECT_CALLBACK){effects_draw_burst, NULL, NULL};
    vx = object->motion.vel.x;
    vx -= (uint32)object->rot.m[0][2] << 6;
    object->motion.vel.x = vx;
    vy = object->motion.vel.y;
    vy -= (uint32)object->rot.m[1][2] << 6;
    object->motion.vel.y = vy;
    object->motion.vel.coords[2] -= (uint32)object->rot.m[2][2] << 6;
}

void weapons_update_automatic_fire(GAME_OBJECT *object)
{
    SHIP_SYSTEMS *systems;
    AI_GRID *grid;
    GAME_OBJECT *target;
    uint32 turret_idx;
    EFFECT *projectile;
    FUNCTION_MARKER(0x800EC484, "GAME.OVL");
    systems = &object->systems;
    grid = &systems->grid;
    if ((sint32)object->sensor > 0)
        beam_update_auto_fire(object);
    if (grid->mode != 1 || !systems->reservation || !grid->profile)
        return;
    if ((object->flags & 0x00400000) != 0)
        return;
    for (turret_idx = 0; turret_idx < grid->profile->count; ++turret_idx)
    {
        AI_TURRET *turret = &grid->turrets[turret_idx];
        if (turret->enabled && turret->ready)
        {
            target = turret->target;
            projectile = game_create_aimed_projectile(object, target, object->flags & 0x10000);
            if (projectile != NULL)
                turret->last_shot = frame_number;
        }
    }
}

static void weapons_drop_ai_decoy(GAME_OBJECT *object)
{
    GAME_OBJECT *target, *projectile, *threat, *threat_target;
    uint32 forward_z;
    FUNCTION_MARKER(0x800804B8, "GAME.OVL");
    target = object->target.object;
    projectile = weapons_create_projectile(object, target, &ai_missile_mount, 0);
    projectile->damage_src = DAMAGE_LIGHT_MINE;
    projectile->kind = 0xD4;
    projectile->draw = (OBJECT_CALLBACK){NULL, game_draw_laser_projectile, NULL};
    projectile->draw_prims = (OBJECT_CALLBACK){effects_draw_pulsing_burst, NULL, NULL};
    projectile->update = (OBJECT_CALLBACK){game_update_auxiliary_projectile, NULL, NULL};
    projectile->action_timer = 120;
    projectile->motion.acceleration.vx = (sint32)(0 - (uint32)(sint32)object->rot.m[0][2]) >> 5;
    projectile->motion.acceleration.vy = (sint32)(0 - (uint32)(sint32)object->rot.m[1][2]) >> 5;
    forward_z = object->rot.m[2][2];
    projectile->motion.vel.x = 0;
    projectile->motion.vel.y = 0;
    projectile->motion.vel.z = 0;
    forward_z = 0 - forward_z;
    projectile->motion.acceleration.vz = (sint32)forward_z >> 5;
    threat = object->incoming.object;
    if (threat == NULL)
        return;
    if ((uint32)threat->generation != (uint32)object->incoming.generation)
        return;
    threat_target = threat->target.object;
    if (threat_target != object)
        return;
    threat->target.object = projectile;
    threat = threat_target->incoming.object;
    threat->target.generation = projectile->generation;
}

void weapons_try_decoy(GAME_OBJECT *object)
{
    SHIP_SYSTEMS *systems;
    AI_LAUNCHER *launcher;
    uint32 choice;
    FUNCTION_MARKER(0x800EC414, "GAME.OVL");
    systems = &object->systems;
    choice = random_between(1, 2);
    launcher = &systems->launchers[AI_DECOY];
    if (choice == 1 || !systems->reservation || !launcher->profile || launcher->ready == 0)
        return;
    weapons_drop_ai_decoy(object);
    launcher->last_shot = frame_number;
}

static void weapons_try_plasma_torpedo(GAME_OBJECT *object)
{
    AI_LAUNCHER *launcher;
    GAME_OBJECT *target;
    FUNCTION_MARKER(0x800EC298, "GAME.OVL");
    launcher = &object->systems.launchers[AI_PLASMA];
    if (!launcher->profile)
    {
        diagnostic_report(object->identifier, 0x80076DC4, 0);
        return;
    }
    if (launcher->ready == 0)
        return;
    target = object->target.object;
    weapons_create_ai_plasma_torpedo(object, target, &ai_missile_mount);
    launcher->last_shot = frame_number;
}

static void weapons_try_burst_torpedo(GAME_OBJECT *object)
{
    AI_LAUNCHER *launcher;
    FUNCTION_MARKER(0x800EC31C, "GAME.OVL");
    launcher = &object->systems.launchers[AI_BURST];
    if (!launcher->profile)
    {
        diagnostic_report(object->identifier, 0x80076DE8, 0);
        return;
    }
    if (launcher->ready == 0)
        return;
    weapons_create_burst_torpedo(object, NULL);
    launcher->last_shot = frame_number;
}

static void weapons_try_antishield_torpedo(GAME_OBJECT *object)
{
    AI_LAUNCHER *launcher;
    FUNCTION_MARKER(0x800EC398, "GAME.OVL");
    launcher = &object->systems.launchers[AI_SHIELD_TORPEDO];
    if (!launcher->profile)
    {
        diagnostic_report(object->identifier, 0x80076E0C, 0);
        return;
    }
    if (launcher->ready == 0)
        return;
    weapons_fire_ai_antishield_torpedo(object);
    launcher->last_shot = frame_number;
}

static void weapons_sync_missile_cooldowns(GAME_OBJECT *object)
{
    SHIP_SYSTEMS *systems;
    uint32 launcher_idx;
    FUNCTION_MARKER(0x800EC724, "GAME.OVL");
    systems = &object->systems;
    if (!systems->reservation)
        return;
    for (launcher_idx = AI_TRACKER; launcher_idx <= AI_SHIELD_MISSILE; ++launcher_idx)
    {
        AI_LAUNCHER *launcher = &systems->launchers[launcher_idx];
        if (!launcher->profile)
            continue;
        launcher->tracking = 0;
        if (launcher->last_shot != frame_number)
            launcher->ready = 0;
        launcher->last_shot = frame_number;
    }
}

static void weapons_try_tracker_missile(GAME_OBJECT *object)
{
    AI_LAUNCHER *launcher;
    GAME_OBJECT *target;
    FUNCTION_MARKER(0x800EBFCC, "GAME.OVL");
    launcher = &object->systems.launchers[AI_TRACKER];
    if (!launcher->profile)
    {
        diagnostic_report(object->identifier, 0x80076D14, 0);
        return;
    }
    if (launcher->ready == 0)
        return;
    target = object->target.object;
    weapons_create_projectile(object, target, &ai_missile_mount, 1);
    launcher->last_shot = frame_number;
    weapons_sync_missile_cooldowns(object);
}

static void weapons_try_motion_missile(GAME_OBJECT *object)
{
    AI_LAUNCHER *launcher;
    GAME_OBJECT *target;
    FUNCTION_MARKER(0x800EC060, "GAME.OVL");
    launcher = &object->systems.launchers[AI_MOTION];
    if (!launcher->profile)
    {
        diagnostic_report(object->identifier, 0x80076D38, 0);
        return;
    }
    if (launcher->ready == 0)
        return;
    target = object->target.object;
    weapons_create_motion_missile(object, target, &ai_missile_mount, 1);
    launcher->last_shot = frame_number;
    weapons_sync_missile_cooldowns(object);
}

static GAME_OBJECT *weapons_create_ai_stun_missile(GAME_OBJECT *object)
{
    GAME_OBJECT *target, *projectile;
    FUNCTION_MARKER(0x80080464, "GAME.OVL");
    target = object->target.object;
    projectile = weapons_create_projectile(object, target, &ai_missile_mount, 0);
    projectile->damage_src = DAMAGE_ANTI_SHIELD_TORPEDO;
    projectile->kind = 0xD1;
    projectile->draw = (OBJECT_CALLBACK){NULL, game_draw_laser_projectile, NULL};
    projectile->draw_prims = (OBJECT_CALLBACK){game_draw_projectile_arcs, NULL, NULL};
    return projectile;
}

static void weapons_try_stun_missile(GAME_OBJECT *object)
{
    AI_LAUNCHER *launcher;
    FUNCTION_MARKER(0x800EC0F4, "GAME.OVL");
    launcher = &object->systems.launchers[AI_STUN];
    if (!launcher->profile)
    {
        diagnostic_report(object->identifier, 0x80076D5C, 0);
        return;
    }
    if (launcher->ready == 0)
        return;
    weapons_create_ai_stun_missile(object);
    launcher->last_shot = frame_number;
    weapons_sync_missile_cooldowns(object);
}

static void weapons_try_antishield_missile(GAME_OBJECT *object)
{
    AI_LAUNCHER *launcher;
    GAME_OBJECT *target;
    FUNCTION_MARKER(0x800EC204, "GAME.OVL");
    launcher = &object->systems.launchers[AI_SHIELD_MISSILE];
    if (!launcher->profile)
    {
        diagnostic_report(object->identifier, 0x80076D9C, 0);
        return;
    }
    if (launcher->ready == 0)
        return;
    target = object->target.object;
    weapons_create_ai_antishield_missile(object, target, &ai_missile_mount, 2);
    launcher->last_shot = frame_number;
    weapons_sync_missile_cooldowns(object);
}

static EFFECT *weapons_create_ai_rear_laser(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset)
{
    FUNCTION_MARKER(0x800B19D8, "GAME.OVL");
    uint32 vz, vy;
    EFFECT *effect;
    effect = weapons_create_shot(owner, target, offset, &combat_settings.shots.hull);
    effect->pal = &streak_colors[STREAK_HULL];
    effect->maximum_shift = 3;
    effect->damage_src = DAMAGE_LASER;
    vz = effect->vel.vz;
    effect->vel.vx = 0 - ((uint32)effect->vel.vx);
    vy = effect->vel.vy;
    effect->vel.vz = 0 - vz;
    effect->vel.vy = 0 - vy;
    return effect;
}

typedef EFFECT *(*WEAPON_SHOT)(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset);

static void weapons_fire_independent_mounts(GAME_OBJECT *object, AI_GUN *gun, WEAPON_SHOT create_shot)
{
    SVECTOR offset;
    GAME_OBJECT *target;
    uint32 mount_idx;
    mount_idx = 0;
    if ((sint32)gun->profile->count > 0)
    {
        do
        {
            target = object->target.object;
            offset = gun->profile->mounts[mount_idx];
            create_shot(object, target, offset);
            mount_idx += 1;
        } while ((sint32)mount_idx < (sint32)gun->profile->count);
    }
    gun->last_shot = frame_number;
}

static void weapons_fire_linked_mounts(GAME_OBJECT *object, AI_GUN *gun, WEAPON_SHOT create_shot)
{
    SVECTOR offset;
    GAME_OBJECT *target;
    uint32 mount_count;
    EFFECT *shot2;
    EFFECT *shot1;
    EFFECT *shot0;
    mount_count = gun->profile->count;
    if (mount_count == 1 || mount_count == 2 || mount_count == 3)
    {
        target = object->target.object;
        offset = gun->profile->mounts[0];
        shot0 = create_shot(object, target, offset);
        if (mount_count >= 2)
        {
            target = object->target.object;
            offset = gun->profile->mounts[1];
            shot1 = create_shot(object, target, offset);
            if (mount_count == 2)
            {
                shot0->linked_shot = shot1;
            }
            else
            {
                target = object->target.object;
                offset = gun->profile->mounts[2];
                shot2 = create_shot(object, target, offset);
                shot0->linked_shot = shot2;
                shot1->linked_shot = shot2;
            }
        }
    }
    else
    {
        diagnostic_report(object->identifier, 0x80076C54, 0x80076BD0);
    }
    gun->last_shot = frame_number;
}

static void weapons_try_rear_lasers(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800EB9F0, "GAME.OVL");
    AI_GUN *gun;
    gun = &object->systems.guns[AI_REAR];
    if (!gun->profile)
    {
        diagnostic_report(object->identifier, 0x80076C64, 0);
        return;
    }
    if (gun->ready == 0)
        return;
    weapons_fire_independent_mounts(object, gun, weapons_create_ai_rear_laser);
}

static EFFECT *weapons_create_ai_scatter_laser(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset)
{
    MATRIX yaw_matrix = {0}, spread_matrix = {0};
    uint32 forward_component;
    EFFECT *effect;
    sint32 angle;
    FUNCTION_MARKER(0x800B177C, "GAME.OVL");
    effect = weapons_create_shot(owner, target, offset, &combat_settings.shots.scatter);
    effect->pal = &streak_colors[STREAK_SCATTER];
    angle = random_between(-56, 56);
    matrix_rotate_y(&yaw_matrix, &owner->rot, angle);
    angle = random_between(-56, 56);
    matrix_rotate_x(&spread_matrix, &yaw_matrix, angle);
    forward_component = spread_matrix.m[0][2];
    forward_component = (((forward_component << 5) - forward_component) << 2) + forward_component;
    effect->vel.vx = (sint32)forward_component >> 8;
    forward_component = spread_matrix.m[1][2];
    forward_component = (((forward_component << 5) - forward_component) << 2) + forward_component;
    effect->vel.vy = (sint32)forward_component >> 8;
    forward_component = spread_matrix.m[2][2];
    effect->damage_src = DAMAGE_SCATTER;
    forward_component = (((forward_component << 5) - forward_component) << 2) + forward_component;
    effect->vel.vz = (sint32)forward_component >> 8;
    return effect;
}

static void weapons_try_scatter_lasers(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800EBF00, "GAME.OVL");
    AI_GUN *gun;
    gun = &object->systems.guns[AI_SCATTER];
    if (!gun->profile)
    {
        diagnostic_report(object->identifier, 0x80076CF0, 0);
        return;
    }
    if (gun->ready == 0)
        return;
    weapons_fire_independent_mounts(object, gun, weapons_create_ai_scatter_laser);
}

static EFFECT *weapons_create_ai_emp_laser(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset)
{
    FUNCTION_MARKER(0x800B1884, "GAME.OVL");
    EFFECT *effect;
    effect = weapons_create_shot(owner, target, offset, &combat_settings.shots.emp);
    effect->alternate_color = 0x40FFC800;
    effect->color = 0x40FF5A00;
    effect->damage_src = DAMAGE_EMP;
    return effect;
}

static void weapons_try_emp_lasers(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800EBC58, "GAME.OVL");
    AI_GUN *gun;
    gun = &object->systems.guns[AI_EMP];
    if (!gun->profile)
    {
        diagnostic_report(object->identifier, 0x80076CAC, 0);
        return;
    }
    if (gun->ready == 0)
        return;
    weapons_fire_linked_mounts(object, gun, weapons_create_ai_emp_laser);
}

static EFFECT *weapons_create_ai_ki_plasma_laser(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset)
{
    uint32 vx, owner_accel_z;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B18CC, "GAME.OVL");
    effect = weapons_create_shot(owner, target, offset, &combat_settings.shots.ki_plasma);
    if (effect == NULL)
        return NULL;
    vx = effect->vel.vx;
    effect->pal = &streak_colors[STREAK_HULL];

    vx += owner->motion.acceleration.vx;
    effect->vel.vx = vx;
    vx = effect->vel.vx;
    effect->vel.vy = ((uint32)effect->vel.vy) + ((uint32)owner->motion.acceleration.vy);
    owner_accel_z = owner->motion.acceleration.vz;
    effect->pos.vx += vx << 1;
    effect->damage_src = DAMAGE_PLASMA;
    effect->vel.vz += owner_accel_z;
    effect->pos.vy = ((uint32)effect->pos.vy) + (((uint32)effect->vel.vy) << 1);
    effect->pos.vz = ((uint32)effect->pos.vz) + (((uint32)effect->vel.vz) << 1);
    return effect;
}

static void weapons_try_ki_plasma_lasers(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800EBDAC, "GAME.OVL");
    AI_GUN *gun;
    gun = &object->systems.guns[AI_KI_PLASMA];
    if (!gun->profile)
    {
        diagnostic_report(object->identifier, 0x80076CCC, 0);
        return;
    }
    if (gun->ready == 0)
        return;
    weapons_fire_linked_mounts(object, gun, weapons_create_ai_ki_plasma_laser);
}

static void weapons_try_hull_lasers(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800EB8A4, "GAME.OVL");
    AI_GUN *gun;
    gun = &object->systems.guns[AI_HULL];
    if (!gun->profile)
    {
        diagnostic_report(object->identifier, 0x80076C34, 0);
        return;
    }
    if (gun->ready == 0)
        return;
    weapons_fire_linked_mounts(object, gun, weapons_create_ai_hull_laser);
}

static EFFECT *weapons_create_ai_antishield_laser(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset)
{
    FUNCTION_MARKER(0x800B1A40, "GAME.OVL");
    EFFECT *effect;
    effect = weapons_create_shot(owner, target, offset, &combat_settings.shots.anti_shield);
    effect->pal = &streak_colors[STREAK_ANTI_SHIELD];
    effect->maximum_shift = 3;
    effect->damage_src = DAMAGE_ANTI_SHIELD_LASER;
    return effect;
}

static void weapons_try_antishield_lasers(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800EBABC, "GAME.OVL");
    AI_GUN *gun;
    gun = &object->systems.guns[AI_ANTISHIELD];
    if (!gun->profile)
    {
        diagnostic_report(object->identifier, 0x80076C84, 0);
        return;
    }
    if (gun->ready == 0)
        return;
    weapons_fire_linked_mounts(object, gun, weapons_create_ai_antishield_laser);
}

static void weapons_try_primary_lasers(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800EBC10, "GAME.OVL");
    GAME_OBJECT *target;
    target = object->target.object;
    if ((sint32)target->shield > 0)
        weapons_try_antishield_lasers(object);
    else
        weapons_try_hull_lasers(object);
}

void weapons_engage_target(GAME_OBJECT *object)
{
    AI_LAUNCHER *launchers;
    AI_GUN *guns;
    GAME_OBJECT *target, *player;
    uint32 nearby_yaw, nearby_pitch, target_yaw, target_pitch;
    sint32 aligned = 0, allow_missile;
    FUNCTION_MARKER(0x800DE274, "GAME.OVL");
    target = object->target.object;
    guns = object->systems.guns;
    launchers = object->systems.launchers;
    target_measure_angles(object, target, 0);
    if (object->kind == 3 && (object->flags & 16) == 0)
    {
        const NEARBY_SHIP *nearby = &object->nearby;
        if (nearby->reservation != 0 && nearby->object != NULL)
        {
            if ((sint32)nearby->distance < (sint32)target_geometry.distance)
            {
                nearby_yaw = (sint32)(sint16)nearby->yaw;
                nearby_yaw = (sint32)nearby_yaw < 0 ? 0 - nearby_yaw : nearby_yaw;
                if ((sint32)nearby_yaw < 440)
                {
                    nearby_pitch = (sint32)(sint16)nearby->pitch;
                    nearby_pitch = (sint32)nearby_pitch < 0 ? 0 - nearby_pitch : nearby_pitch;
                    if ((sint32)nearby_pitch < 440)
                        return;
                }
            }
        }
    }
    if (guns[AI_REAR].profile != NULL)
    {
        target_yaw = target_geometry.base_yaw;
        target_yaw = (sint32)target_yaw < 0 ? 0 - target_yaw : target_yaw;
        if ((sint32)target_yaw >= 1601)
        {
            target_pitch = target_geometry.base_pitch;
            target_pitch = (sint32)target_pitch < 0 ? 0 - target_pitch : target_pitch;
            if ((sint32)target_pitch < 512 && (sint32)target_geometry.distance <= 99999)
                weapons_try_rear_lasers(object);
        }
    }
    target_yaw = target_geometry.base_yaw;
    target_yaw = (sint32)target_yaw < 0 ? 0 - target_yaw : target_yaw;
    if ((sint32)target_yaw < 128)
    {
        target_pitch = target_geometry.base_pitch;
        target_pitch = (sint32)target_pitch < 0 ? 0 - target_pitch : target_pitch;
        if ((sint32)target_pitch < 128 && (sint32)target_geometry.distance <= 99999)
            aligned = 1;
    }
    if (aligned == 0 && (target->flags & 16) == 0)
        goto target_missiles;
    if (guns[AI_KI_PLASMA].profile != NULL)
    {
        weapons_try_ki_plasma_lasers(object);
    }
    else if (guns[AI_SCATTER].profile != NULL)
    {
        weapons_try_scatter_lasers(object);
    }
    else if ((sint32)target->sensor > 0 && guns[AI_EMP].profile != NULL && (frame_number & 0x258) < 150)
    {
        weapons_try_emp_lasers(object);
    }
    else if ((sint16)object->disable_mode != 1)
    {
        weapons_try_primary_lasers(object);
    }
    if ((target->flags & 16) == 0)
        goto target_missiles;
    player = object_pool.player;
    if (target != player && random_between(1, 100) != 1)
        return;
    if ((sint32)target->shield > 0 && launchers[AI_SHIELD_TORPEDO].profile != NULL && launchers[AI_SHIELD_TORPEDO].ready != 0)
    {
        weapons_try_antishield_torpedo(object);
        return;
    }
    if (launchers[AI_PLASMA].profile != NULL && launchers[AI_PLASMA].ready != 0)
    {
        weapons_try_plasma_torpedo(object);
        return;
    }
    if (launchers[AI_BURST].profile != NULL)
        weapons_try_burst_torpedo(object);
    return;
target_missiles:
    player = object_pool.player;
    allow_missile = 0;
    if (target == player && random_between(1, 2) == 1)
        allow_missile = 1;
    if (allow_missile == 0 && random_between(1, 400) != 1)
        return;
    if ((sint32)target->sensor > 0 && launchers[AI_STUN].profile != NULL && launchers[AI_STUN].ready != 0)
    {
        if (object->target.object != object_pool.player)
        {
            weapons_try_stun_missile(object);
            return;
        }
    }
    if ((sint16)object->disable_mode == 1)
        return;
    if ((sint32)target->shield > 0 && launchers[AI_SHIELD_MISSILE].profile != NULL && launchers[AI_SHIELD_MISSILE].ready != 0)
    {
        weapons_try_antishield_missile(object);
        return;
    }
    if (launchers[AI_MOTION].profile != NULL && launchers[AI_MOTION].ready != 0)
    {
        weapons_try_motion_missile(object);
        return;
    }
    if (launchers[AI_TRACKER].profile != NULL)
        weapons_try_tracker_missile(object);
}

EFFECT *weapons_create_ai_hull_laser(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset)
{
    FUNCTION_MARKER(0x800B1994, "GAME.OVL");
    EFFECT *effect;
    effect = weapons_create_shot(owner, target, offset, &combat_settings.shots.hull);
    effect->pal = &streak_colors[STREAK_HULL];
    effect->maximum_shift = 3;
    effect->damage_src = DAMAGE_LASER;
    return effect;
}
