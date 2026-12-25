#include "game_functions.h"
#include <stdlib.h>
#include <string.h>

/* zero lifetime selects the pair immediately following a ramp */
const STREAK_COLOR streak_colors[81] = {
    {0x00FFFFu, 0x0000FFu}, {0x00EEEEu, 0x0000EEu}, {0x00DDDDu, 0x0000DDu},
    {0x00CCCCu, 0x0000CCu}, {0x00BBBBu, 0x0000BBu}, {0x00AAAAu, 0x0000AAu},
    {0x009999u, 0x000099u}, {0x008888u, 0x000088u}, {0x007777u, 0x000077u},
    {0x006666u, 0x000066u}, {0x005555u, 0x000055u}, {0x004444u, 0x000044u},
    {0x003333u, 0x000033u}, {0x002222u, 0x000022u}, {0x001111u, 0x000011u},
    {0x000000u, 0x000000u}, {0xFFFFFFu, 0xFF0080u}, {0xEEEEEEu, 0xEE0077u},
    {0xDDDDDDu, 0xDD0070u}, {0xCCCCCCu, 0xCC0067u}, {0xBBBBBBu, 0xBB0060u},
    {0xAAAAAAu, 0xAA0057u}, {0x999999u, 0x990050u}, {0x888888u, 0x880047u},
    {0x777777u, 0x770040u}, {0x666666u, 0x660037u}, {0x555555u, 0x550030u},
    {0x444444u, 0x440027u}, {0x333333u, 0x330020u}, {0x222222u, 0x220017u},
    {0x111111u, 0x110010u}, {0x000000u, 0x000007u}, {0xFFFFFFu, 0x0000FFu},
    {0xEEEEEEu, 0x0000EEu}, {0xDDDDDDu, 0x0000DDu}, {0xCCCCCCu, 0x0000CCu},
    {0xBBBBBBu, 0x0000BBu}, {0xAAAAAAu, 0x0000AAu}, {0x999999u, 0x000099u},
    {0x888888u, 0x000088u}, {0x777777u, 0x000077u}, {0x666666u, 0x000066u},
    {0x555555u, 0x000055u}, {0x444444u, 0x000044u}, {0x333333u, 0x000033u},
    {0x222222u, 0x000022u}, {0x111111u, 0x000011u}, {0x000000u, 0x000000u},
    {0x00FFFFu, 0x00AA00u}, {0x00EEEEu, 0x009E00u}, {0x00DDDDu, 0x009300u},
    {0x00CCCCu, 0x008900u}, {0x00BBBBu, 0x007E00u}, {0x00AAAAu, 0x007300u},
    {0x009999u, 0x006900u}, {0x008888u, 0x005E00u}, {0x007777u, 0x005400u},
    {0x006666u, 0x004900u}, {0x005555u, 0x003F00u}, {0x004444u, 0x003400u},
    {0x003333u, 0x002A00u}, {0x002222u, 0x001F00u}, {0x001111u, 0x001500u},
    {0x000000u, 0x000A00u}, {0xEEEEEEu, 0xFF8800u}, {0xEEEEEEu, 0xEE7F00u},
    {0xDDDDDDu, 0xDD7600u}, {0xCCCCCCu, 0xCC6D00u}, {0xBBBBBBu, 0xBB6400u},
    {0xAAAAAAu, 0xAA5B00u}, {0x999999u, 0x995200u}, {0x888888u, 0x884900u},
    {0x777777u, 0x774000u}, {0x666666u, 0x663700u}, {0x555555u, 0x552E00u},
    {0x444444u, 0x442500u}, {0x333333u, 0x331C00u}, {0x222222u, 0x221300u},
    {0x111111u, 0x110800u}, {0x000000u, 0x000000u}, {0x000000u, 0x0000C8u}
};

const sint32 mine_detail_distances[2] = {300000, -1};
const sint32 asteroid_detail_distances[4] = {40000, 70000, 200000, -1};

EFFECT_POOL effect_pool;

void effects_reset(void)
{
    memset(&effect_pool, 0, sizeof(effect_pool));
}

void game_initialize_effect_pool(void)
{
    static SHOT_PROFILE *const profiles[] = {
        &combat_settings.shots.player_hull, &combat_settings.shots.player_anti_shield,
        &combat_settings.shots.turret, &combat_settings.shots.hull,
        &combat_settings.shots.anti_shield, &combat_settings.shots.emp
    };
    sint32 quotient[6], divisor;
    uint32 index;
    EFFECT *node, *previous;
    FUNCTION_MARKER(0x800AFFA4, "GAME.OVL");
    previous = NULL;
    for (index = 0; index + 1 < EFFECT_CAPACITY; ++index)
    {
        node = &effect_pool.nodes[index];
        node->previous = previous;
        previous = node;
        node->category = 0;
        node->next_of_type = NULL;
        node->previous_of_type = NULL;
        node->next = node + 1;
    }
    node = &effect_pool.nodes[index];
    node->previous = previous;
    node->next = NULL;
    effect_pool.free_head = effect_pool.nodes;
    effect_pool.active_head = NULL;
    memset(effect_pool.by_type, 0, sizeof(effect_pool.by_type));
    for (index = 0; index < 6; ++index)
    {
        divisor = (sint32)profiles[index]->speed;
        if (divisor == 0)
            xport_mips_break(7);
        quotient[index] = 150000 / divisor;
    }
    effect_pool.active_count = 0;
    effect_pool.pending_count = 0;
    profiles[0]->lifetime = (uint32)quotient[0];
    profiles[1]->lifetime = (uint32)quotient[1];
    profiles[2]->lifetime = (uint32)quotient[2];
    profiles[0]->lifetime = (uint32)quotient[0];
    profiles[1]->lifetime = (uint32)quotient[1];
    profiles[3]->lifetime = (uint32)quotient[3];
    profiles[4]->lifetime = (uint32)quotient[4];
    profiles[5]->lifetime = (uint32)quotient[5];
}

EFFECT *game_allocate_effect(uint32 type, uint32 owner)
{
    uint32 value, identifier, removed;
    EFFECT *next;
    EFFECT *head;
    EFFECT *effect;
    sint32 category;
    FUNCTION_MARKER(0x800B01CC, "GAME.OVL");
    effect = effect_pool.free_head;
    if (effect != NULL)
    {
        next = effect->next;
        head = effect_pool.active_head;
        effect_pool.free_head = next;
        if (next != NULL)
            next->previous = NULL;
        effect->next = head;
        effect->previous = NULL;
        if (head != NULL)
            head->previous = effect;
        XASSERT(type < EFFECT_TYPES);
        effect->type = (uint16)type;
        effect->previous_of_type = NULL;
        effect->next_of_type = effect_pool.by_type[type];
        effect_pool.active_head = effect;
        if (effect->next_of_type)
            effect->next_of_type->previous_of_type = effect;
        effect_pool.by_type[type] = effect;
        value = effect_pool.active_count;
        effect->radius = (uint16)(2800u);
        effect->contact = NULL;
        effect->flags = (uint16)(1u);
        effect->scale = (uint16)(2u);
        effect->heap_reservation = 0u;
        effect_pool.active_count = value + 1u;
        if (owner != 0u)
        {
            effect->owner = owner;
            identifier = r_u16(owner + 0x24Au);
            effect->owner_id = (uint16)identifier;
            value = r_u32(owner);
            effect->excluded_kind = (uint16)value;
        }
        else
        {
            effect->owner = 0u;
            effect->owner_id = (uint16)(0u);
            effect->excluded_kind = (uint16)(0u);
        }
    }
    else
    {
        effect = effect_pool.active_head;
        removed = 0u;
        while (effect != NULL)
        {
            category = (sint16)effect->category;
            if (category == 107 && (sint32)effect->lifetime < 60)
            {
                value = active_fragments;
                ++removed;
                active_fragments = value - 1u;
                game_mark_effect_for_removal(effect);
                category = (sint16)effect->category;
            }
            value = combat_settings.shots.turret.category;
            if ((uint32)category == value && (sint32)effect->lifetime < 30)
            {
                game_mark_effect_for_removal(effect);
                ++removed;
            }
            effect = effect->next;
        }
        if ((removed << 16) == 0u)
            diagnostic_report(123u, 0x80075EC4u, 0x80075EDCu);
        /* callers require a live slot and an empty queue cannot free one */
        if ((sint32)effect_pool.pending_count <= 0)
            abort();
        game_process_effect_removals();
        effect = game_allocate_effect(type, owner);
    }

    effect->linked_shot = NULL;
    effect->collision_checked = (uint16)(0u);
    return effect;
}

void game_mark_effect_for_removal(EFFECT *effect)
{
    uint32 count;
    FUNCTION_MARKER(0x800B1478, "GAME.OVL");
    if ((sint16)effect->category == 0)
        return;
    count = effect_pool.pending_count;
    effect->category = (uint16)(0u);
    XASSERT(count < EFFECT_CAPACITY);
    effect_pool.pending[count] = effect;
    effect_pool.pending_count = count + 1u;
}

void game_unlink_effect_type(EFFECT *effect)
{
    uint32 type;
    EFFECT *next;
    EFFECT *previous;
    FUNCTION_MARKER(0x800B13DC, "GAME.OVL");
    previous = effect->previous_of_type;
    if (previous != NULL)
    {
        next = effect->next_of_type;
        if (next != NULL)
        {
            previous->next_of_type = next;
            next = effect->next_of_type;
            previous = effect->previous_of_type;
            next->previous_of_type = previous;
        }
        else
        {
            previous->next_of_type = NULL;
        }
    }
    else
    {
        next = effect->next_of_type;
        if (next != NULL)
        {
            next->previous_of_type = NULL;
            type = (uint32)(sint32)(sint16)effect->type;
            next = effect->next_of_type;
            effect_pool.by_type[type] = next;
        }
        else
        {
            type = (uint32)(sint32)(sint16)effect->type;
            effect_pool.by_type[type] = NULL;
        }
    }
    effect->next_of_type = NULL;
    effect->previous_of_type = NULL;
}

void game_process_effect_removals(void)
{
    uint32 index, allocation, count;
    EFFECT *next;
    EFFECT *previous;
    EFFECT *head;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B12A4, "GAME.OVL");
    count = effect_pool.pending_count;
    if ((sint32)count <= 0)
        return;
    index = 0u;
    do
    {
        effect = effect_pool.pending[index & 65535u];
        allocation = effect->heap_reservation;
        if (allocation != 0u)
            heap_free(allocation);
        previous = effect->previous;
        if (previous != NULL)
        {
            next = effect->next;
            if (next != NULL)
            {
                previous->next = next;
                next = effect->next;
                previous = effect->previous;
                next->previous = previous;
            }
            else
            {
                previous->next = NULL;
            }
        }
        else
        {
            next = effect->next;
            if (next != NULL)
            {
                next->previous = NULL;
                effect_pool.active_head = effect->next;
            }
            else
            {
                effect_pool.active_head = NULL;
            }
        }
        effect_pool.active_count = effect_pool.active_count - 1u;
        game_unlink_effect_type(effect);
        head = effect_pool.free_head;
        count = effect_pool.pending_count;
        ++index;
        effect_pool.free_head = effect;
        effect->next = head;
        if (head != NULL)
            head->previous = effect;
    } while ((sint32)(index & 65535u) < (sint32)count);
    effect_pool.pending_count = 0;
}

void game_update_scene_effects(void)
{
    EFFECT *head;
    FUNCTION_MARKER(0x800B20E8, "GAME.OVL");
    head = effect_pool.by_type[1];
    effect_pool.pending_count = 0u;
    game_update_line_effects(head);
    head = effect_pool.by_type[2];
    game_draw_camera_effects(head);
    head = effect_pool.by_type[5];
    game_draw_camera_effects(head);
    head = effect_pool.by_type[4];
    game_update_particle_effects(head);
    if (r_u32(0x80031134u) == 0u)
        game_collide_scene_effects();
}

void game_finish_effect_updates(void)
{
    EFFECT *effect;
    FUNCTION_MARKER(0x800B2164, "GAME.OVL");
    effect = effect_pool.by_type[3];
    game_update_effect_chain(effect);
    game_process_effect_removals();
}
