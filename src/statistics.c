#include "game_functions.h"

CAMPAIGN_STATS campaign_stats;
MISSION_STATS mission_stats;

static void game_increment_object_loss_counter(uint16 *total, uint16 *credited, uint32 attacker, EFFECT *projectile)
{
    uint32 value, source, player;
    value = *total;
    *total = (uint16)(value + 1u);
    if (projectile != NULL) {
        source = projectile->owner;
        player = r_u32(0x80040FDCu);
        if (source == player)
            goto credit_player_loss;
    }
    if (attacker == 0u)
        return;
    source = r_u32(attacker + 0x160u);
    player = r_u32(0x80040FDCu);
    if (source != player)
        return;
credit_player_loss:
    value = *credited;
    *credited = (uint16)(value + 1u);
}

void game_record_destroyed_object(uint32 object, uint32 attacker, EFFECT *projectile)
{
    uint32 kind, flags;
    FUNCTION_MARKER(0x800A1490, "GAME.OVL");
    kind = r_u32(object);
    if (kind == 3u) {
        flags = r_u32(object + 0x114u);
        if ((flags & 16u) != 0u)
            game_increment_object_loss_counter(&mission_stats.losses[0], &mission_stats.credited_losses[0], attacker, projectile);
        else
            game_increment_object_loss_counter(&mission_stats.losses[1], &mission_stats.credited_losses[1], attacker, projectile);
        kind = r_u32(object);
    }
    if (kind == 1u) {
        flags = r_u32(object + 0x114u);
        if ((flags & 16u) != 0u)
            game_increment_object_loss_counter(&mission_stats.losses[2], &mission_stats.credited_losses[2], attacker, projectile);
        else
            game_increment_object_loss_counter(&mission_stats.losses[3], &mission_stats.credited_losses[3], attacker, projectile);
    }
}
