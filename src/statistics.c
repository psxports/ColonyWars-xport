#include "game_functions.h"
#include "hd.h"

CAMPAIGN_STATS campaign_stats;
MISSION_STATS mission_stats;

static void stats_inc_losses(uint16 *total, uint16 *credited, GAME_OBJECT *attacker, EFFECT *projectile)
{
    GAME_OBJECT *attack_owner;
    uint32 loss_count;
    loss_count = *total;
    *total = (uint16)(loss_count + 1);
    if (projectile != NULL)
    {
        attack_owner = projectile->owner;
        if (attack_owner == object_pool.player)
            goto credit_player_loss;
    }
    if (attacker == NULL)
        return;
    attack_owner = attacker->src.object;
    if (attack_owner != object_pool.player)
        return;
credit_player_loss:
    loss_count = *credited;
    *credited = (uint16)(loss_count + 1);
}

void stats_log_destruction(GAME_OBJECT *object, GAME_OBJECT *attacker, EFFECT *projectile)
{
    FUNCTION_MARKER(0x800A1490, "GAME.OVL");
    if (object->kind == 3)
    {
        if ((object->flags & 16) != 0)
            stats_inc_losses(&mission_stats.losses[0], &mission_stats.credited_losses[0], attacker, projectile);
        else
            stats_inc_losses(&mission_stats.losses[1], &mission_stats.credited_losses[1], attacker, projectile);
    }
    if (object->kind == 1)
    {
        if ((object->flags & 16) != 0)
            stats_inc_losses(&mission_stats.losses[2], &mission_stats.credited_losses[2], attacker, projectile);
        else
            stats_inc_losses(&mission_stats.losses[3], &mission_stats.credited_losses[3], attacker, projectile);
    }
}

uint32 front_campaign_rank(void)
{
    uint32 chapter_idx, mission_idx, mission_flags;
    sint32 wins, losses, rank;
    FUNCTION_MARKER(0x800B6B4C, "FRONT.OVL");
    wins = 0;
    losses = 0;
    for (chapter_idx = 0; chapter_idx < 18; ++chapter_idx)
    {
        for (mission_idx = 0; mission_idx < 6; ++mission_idx)
        {
            mission_flags = campaign_progress.mission_flags[chapter_idx + 1][mission_idx + 1];
            if ((mission_flags & 2) != 0)
                ++wins;
            else if ((mission_flags & 1) != 0)
                ++losses;
        }
    }
    rank = (wins - losses) / 4 + 1;
    if (rank <= 0)
        rank = 1;
    if (rank >= 9)
        rank = 8;
    return rank;
}

void front_load_rank_meshes(void)
{
    MODEL_GEOMETRY *meshes = front_statistics.rank_meshes;
    for (uint32 mesh_idx = 0; mesh_idx < 5; ++mesh_idx)
    {
        model_discard_arrays(&meshes[mesh_idx]);
    }
    meshes[0] = mesh_import_prims(&model_table.recs[0]);
    meshes[3] = mesh_import_prims(&model_table.recs[1]);
    meshes[4] = mesh_import_prims(&model_table.recs[2]);
    meshes[1] = mesh_import_prims(&model_table.recs[3]);
    meshes[2] = mesh_import_prims(&model_table.recs[4]);
}

void front_init_rank_models(uint32 rank)
{
    FRONT_RANK_MODEL *models = front_statistics.rank_models;
    const MODEL_GEOMETRY *meshes = front_statistics.rank_meshes;
    uint32 column_x = 0, row_y = 0, row_depth = 0, model_count, row;
    FUNCTION_MARKER(0x800B6DD8, "FRONT.OVL");
    XASSERT(rank >= 1 && rank <= 8);
    front_statistics.rank = rank;
    if ((sint32)rank >= 5)
    {
        rank -= 4;
        column_x = 3240;
        row_y = -1688;
        row_depth = -4000;
    }
    models[0] = (FRONT_RANK_MODEL){0, row_y - 1512, row_depth + 28000, 512, &meshes[0]};
    models[1] = (FRONT_RANK_MODEL){column_x, (uint32)-1512, 28000, 512, &meshes[2]};
    model_count = 2;
    if (column_x)
    {
        models[model_count++] = (FRONT_RANK_MODEL){0 - column_x, (uint32)-1512, 28000, 512, &meshes[1]};
    }
    row_y = 316;
    row_depth = 32000;
    for (row = 1; (sint32)row < (sint32)rank; ++row)
    {
        models[model_count++] = (FRONT_RANK_MODEL){column_x, row_y, row_depth, 512, &meshes[4]};
        if (column_x)
            models[model_count++] = (FRONT_RANK_MODEL){0 - column_x, row_y, row_depth, 512, &meshes[3]};
        row_y += 1416;
        row_depth += 4000;
    }
    front_statistics.rank_model_count = model_count;
}

void front_draw_rank_models(void)
{
    uint32 model_count, model_idx, offset_x, offset_y;
    uint32 *active_ot;
    MATRIX identity = {0};
    MATRIX matrix;
    FUNCTION_MARKER(0x800B6FAC, "FRONT.OVL");
    video_view.geom_x = 320;
    video_view.geom_y = 240;
    system_set_proj_offset(320, 240);
    system_set_proj_distance((sint32)front_proj_distance);
    render_set_semi_trans(1);
    active_ot = hd_active() ? NULL : front_render.active->ot;
    render_state.ot_base = hd_active() ? NULL : active_ot + 100;
    render_state.ot_count = FRONT_BUCKETS - 100;
    model_count = front_statistics.rank_model_count;
    render_state.list = &front_render.active->list;
    if ((sint32)model_count > 0)
    {
        model_idx = 0;
        do
        {
            FRONT_RANK_MODEL *rank_model = &front_statistics.rank_models[model_idx];
            if ((sint32)rank_model->depth >= 8001)
                rank_model->depth -= 200;
            if ((sint32)rank_model->depth < 8512)
            {
                if ((sint32)rank_model->angle > 0)
                    rank_model->angle -= 64;
            }
            matrix_set_identity(&identity);
            matrix_rotate_x(&matrix, &identity, rank_model->angle);
            matrix.t[0] = rank_model->x;
            matrix.t[1] = rank_model->y;
            matrix.t[2] = rank_model->depth;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            ++model_idx;
            mesh_render_overlay(rank_model->mesh);
            model_count = front_statistics.rank_model_count;
        } while ((sint32)model_idx < (sint32)model_count);
    }
    render_set_semi_trans(0);
    offset_x = video_view.center_x;
    offset_y = video_view.center_y;
    video_view.geom_x = offset_x;
    video_view.geom_y = offset_y;
    system_set_proj_offset((sint32)offset_x, (sint32)offset_y);
    system_set_proj_distance(video_view.proj);
}
