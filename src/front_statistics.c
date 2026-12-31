#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

static const char front_statistics_text_storage[24][29] = {
    "Navy Fighter Losses", "Navy Fleet Losses", "League Fighter Losses", "League Fleet Losses", "Pilot Fighter Kills", "Pilot Fleet Kills", "Friendly Fire Fighter Losses", "Friendly Fire Fleet Losses", "Craft Abandoned in Theater :", "Flight Time Logged", "This Mission", "Total", "Rank :", "Password : %s", "Pilot Kills", "", "BELIEVER", "FREEDOM FIGHTER", "CRUSADER", "UPHOLDER OF THE LAW", "PRESERVER OF LIFE", "PROTECTOR OF INNOCENCE", "DEFENDER OF JUSTICE", "SON OF THE LEAGUE",
};
static const char *const front_statistics_label_text[15] = {
    front_statistics_text_storage[0],
    front_statistics_text_storage[1],
    front_statistics_text_storage[2],
    front_statistics_text_storage[3],
    front_statistics_text_storage[4],
    front_statistics_text_storage[5],
    front_statistics_text_storage[6],
    front_statistics_text_storage[7],
    front_statistics_text_storage[8],
    front_statistics_text_storage[9],
    front_statistics_text_storage[10],
    front_statistics_text_storage[11],
    front_statistics_text_storage[12],
    front_statistics_text_storage[13],
    front_statistics_text_storage[14],
};
static const char *const front_statistics_rank_text[9] = {
    front_statistics_text_storage[15],
    front_statistics_text_storage[16],
    front_statistics_text_storage[17],
    front_statistics_text_storage[18],
    front_statistics_text_storage[19],
    front_statistics_text_storage[20],
    front_statistics_text_storage[21],
    front_statistics_text_storage[22],
    front_statistics_text_storage[23],
};

static void front_init_bar_transitions(uint32 duration)
{
    sint32 duration_ticks, initial_scale;
    uint32 bar_idx;
    FRONT_BAR *bar;
    FUNCTION_MARKER(0x800B2EB4, "FRONT.OVL");
    duration_ticks = (sint16)duration;
    if (duration_ticks == 0)
        abort();
    initial_scale = 4096 / duration_ticks;
    front_statistics.bars.duration = (uint16)duration;
    front_statistics.bars.count = (uint16)0;
    front_statistics.bars.scale_step = (uint16)0;
    front_statistics.bars.scale = (uint16)initial_scale;
    front_statistics.bars.target_scale = (uint16)initial_scale;
    for (bar_idx = 0; bar_idx < 10; ++bar_idx)
    {
        bar = &front_statistics.bars.rows[bar_idx];
        bar->stacked = (uint8)0;
        bar->label_only = (uint8)0;
    }
}

static void front_reset_bar_transition(FRONT_BAR *bar, uint32 target)
{
    FUNCTION_MARKER(0x800B2F70, "FRONT.OVL");
    bar->origin = (uint16)0;
    bar->cur = (uint16)0;
    bar->fraction = (uint16)0;
    bar->target = (uint16)target;
}

static uint32 front_start_bar_transition(FRONT_BAR *bar, uint32 target)
{
    FUNCTION_MARKER(0x800B2F84, "FRONT.OVL");
    front_reset_bar_transition(bar, (uint32)(sint32)(sint16)target);
    bar->label_only = (uint8)1;
    bar->cur = (uint16)target;
    return 1;
}

static uint32 front_append_bar_transition(uint32 target, const uint8 *color)
{
    uint32 bar_count;
    FRONT_BAR *prev_bar;
    FRONT_BAR *new_bar;
    sint32 prev_idx;
    FUNCTION_MARKER(0x800B2FCC, "FRONT.OVL");
    bar_count = front_statistics.bars.count;
    prev_idx = (sint16)(bar_count - 1);
    if (prev_idx < 0)
        diagnostic_report(0, (intptr)0x80086F00, (intptr)0x80086F14);
    new_bar = &front_statistics.bars.rows[(sint16)bar_count];
    prev_bar = &front_statistics.bars.rows[prev_idx];
    front_reset_bar_transition(new_bar, (uint32)(sint32)(sint16)target);
    new_bar->origin = prev_bar->target;
    new_bar->x = prev_bar->x;
    new_bar->y = prev_bar->y;
    new_bar->color[0] = color[0];
    new_bar->color[1] = color[1];
    new_bar->color[2] = color[2];
    new_bar->label = NULL;
    new_bar->stacked = (uint8)0;
    prev_bar->stacked = (uint8)1;
    bar_count = front_statistics.bars.count + 1;
    front_statistics.bars.count = (uint16)bar_count;
    return bar_count;
}

static uint32 front_prepare_bar_scale(void)
{
    uint32 stack_total, max_total, bar_idx, signed_total;
    FRONT_BAR *bar;
    sint32 bar_count;
    FUNCTION_MARKER(0x800B30EC, "FRONT.OVL");
    stack_total = 0;
    max_total = 0;
    bar_count = (sint32)(sint16)front_statistics.bars.count;
    bar = front_statistics.bars.rows;
    for (bar_idx = 0; (sint32)bar_idx < bar_count; ++bar_idx)
    {
        if ((uint32)bar->label_only == 0)
            stack_total += bar->target;
        if ((uint32)bar->stacked == 0)
        {
            signed_total = (sint32)(sint16)stack_total;
            if (max_total < signed_total)
                max_total = signed_total;
            stack_total = 0;
        }
        ++bar;
    }
    front_statistics.bars.advance_limit = (uint16)4096;
    return 4096;
}

static sint32 front_bar_transition_extent(void)
{
    uint32 stack_width, max_width, bar_idx, scaled_width;
    FRONT_BAR *bar;
    sint32 bar_count, chart_scale;
    FUNCTION_MARKER(0x800B3184, "FRONT.OVL");
    stack_width = 0;
    max_width = 0;
    bar_count = (sint32)(sint16)front_statistics.bars.count;
    bar = front_statistics.bars.rows;
    for (bar_idx = 0; (sint32)bar_idx < bar_count; ++bar_idx)
    {
        if ((uint32)bar->label_only == 0)
        {
            chart_scale = (sint32)(sint16)front_statistics.bars.scale;
            scaled_width = (uint32)((sint32)(sint16)bar->cur) << 12;
            if (chart_scale == 0)
                abort();
            stack_width += (uint32)((sint32)scaled_width / chart_scale);
        }
        if ((uint32)bar->stacked == 0)
        {
            if ((sint16)max_width < (sint16)stack_width)
                max_width = stack_width;
            stack_width = 0;
        }
        ++bar;
    }
    return (sint16)max_width;
}

static void front_update_bar_scale(void)
{
    sint32 cur_scale, scale_step, scale_delta;
    FUNCTION_MARKER(0x800B3258, "FRONT.OVL");
    if ((sint32)((sint16)front_bar_transition_extent()) >= 400)
    {
        cur_scale = (sint32)(sint16)front_statistics.bars.scale;
        front_statistics.bars.target_scale = (uint16)((uint32)cur_scale << 1);
        front_statistics.bars.scale_step = (uint16)(cur_scale / 100);
    }
    scale_step = (sint32)(sint16)front_statistics.bars.scale_step;
    scale_delta = (sint16)((uint32)front_statistics.bars.target_scale - (uint32)front_statistics.bars.scale);
    if ((scale_delta < 0 ? -scale_delta : scale_delta) < scale_step)
    {
        front_statistics.bars.scale = front_statistics.bars.target_scale;
    }
    else
    {
        if (scale_delta < 0)
            front_statistics.bars.scale = (uint16)((uint32)front_statistics.bars.scale - scale_step);
        if (scale_delta > 0)
        {
            front_statistics.bars.scale = (uint16)(front_statistics.bars.scale + (uint32)scale_step);
        }
    }
}

static void front_draw_bar_transition_labels(uint32 bar_idx)
{
    uint32 scaled_width, x, y, text_width, label_total;
    const char *caption;
    FRONT_BAR *prev_bar;
    FRONT_BAR *bar;
    sint32 row_idx, chart_scale, extent;
    char label[8];
    FUNCTION_MARKER(0x800B3354, "FRONT.OVL");
    row_idx = (sint16)bar_idx;
    bar = &front_statistics.bars.rows[row_idx];
    scaled_width = (uint32)(((sint16)bar->cur) + ((sint16)bar->origin)) << 12;
    chart_scale = (sint32)(sint16)front_statistics.bars.scale;
    scaled_width += (uint32)(sint32)(sint16)bar->fraction;
    if (chart_scale == 0)
        abort();
    extent = (sint32)scaled_width / chart_scale;
    if ((uint32)bar->label_only == 1)
    {
        text_width = front_text_width(bar->label);
        caption = bar->label;
        front_draw_colored_text(caption, ((sint16)bar->x) - text_width - 6, ((uint32)(sint32)(sint16)bar->y), 0x808080);
        return;
    }
    prev_bar = NULL;
    if (row_idx > 0 && (uint32)(bar - 1)->stacked == 1)
        prev_bar = bar - 1;
    label_total = bar->cur;
    if (prev_bar != 0)
        label_total += prev_bar->cur;
    sprintf(label, "%d", (sint32)(sint16)label_total);
    if ((uint32)bar->stacked == 1)
    {
        text_width = front_text_width(label);
        x = (uint32)(sint16)extent + ((sint16)bar->x) - ((sint32)text_width >> 1);
        y = ((sint16)bar->y) - 14u;
    }
    else
    {
        x = (uint32)(sint16)extent + ((sint16)bar->x);
        y = ((sint16)bar->y) + 2u;
    }
    front_draw_colored_text(label, x, y, 0x808080);
    caption = bar->label;
    if (caption != 0)
    {
        front_draw_colored_text(caption, ((uint32)(sint32)(sint16)bar->x), ((sint16)bar->y) + 18u, 0x808080);
    }
}

static uint32 front_update_bar_transition(uint32 bar_idx)
{
    uint32 fraction_sum;
    FRONT_BAR *prev_bar;
    FRONT_BAR *bar;
    sint32 row_idx, cur_amount, advance_limit, fixed_step, whole_step, fraction;
    FUNCTION_MARKER(0x800B352C, "FRONT.OVL");
    row_idx = (sint16)bar_idx;
    bar = &front_statistics.bars.rows[row_idx];
    prev_bar = NULL;
    if (row_idx > 0 && (uint32)(bar - 1)->stacked == 1)
        prev_bar = bar - 1;
    if (prev_bar != 0)
    {
        sint32 prev_amount = (sint32)(sint16)prev_bar->cur;
        if (((sint16)prev_bar->target) != prev_amount)
            return 0;
        bar->origin = (uint16)prev_amount;
    }
    if (((sint16)front_statistics.bars.target_scale) != ((sint16)front_statistics.bars.scale))
        return 1;
    cur_amount = (sint32)(sint16)bar->cur;
    advance_limit = (sint32)(sint16)front_statistics.bars.advance_limit;
    fixed_step = (uint32)(((sint16)bar->target) - cur_amount) << 12;
    if (fixed_step < -advance_limit)
        fixed_step = -advance_limit;
    if (fixed_step > advance_limit)
        fixed_step = advance_limit;
    whole_step = fixed_step / 4096;
    bar->cur = (uint16)(cur_amount + (uint32)whole_step);
    fraction_sum = (uint32)bar->fraction + (fixed_step - whole_step * 4096);
    bar->fraction = (uint16)fraction_sum;
    fraction = (sint16)fraction_sum;
    if (fraction >= 4096)
    {
        bar->cur = (uint16)(bar->cur + fraction / 4096);
        fraction = (sint32)(sint16)bar->fraction;
        bar->fraction = (uint16)((uint32)(fraction - fraction / 4096 * 4096));
    }
    return 1;
}

static void front_draw_bar_face(uint32 packet_offset, const FRONT_BAR *bar, const uint16 *x, const uint16 *y, uint32 v0, uint32 v1, uint32 v2, uint32 v3, uint32 shade, uint32 shade_divisor)
{
    POLY_F4 *poly = render_packet_at(&front_render.active->list, packet_offset, sizeof(*poly));
    const uint32 vertices[4] = {v0, v1, v2, v3};
    uint32 i;
    setPolyF4(poly);
    poly->rgbc.r = (uint8)(bar->color[0] * shade / shade_divisor);
    poly->rgbc.g = (uint8)(bar->color[1] * shade / shade_divisor);
    poly->rgbc.b = (uint8)(bar->color[2] * shade / shade_divisor);
    for (i = 0; i < 4; ++i)
    {
        poly->p[i].x = (sint16)x[vertices[i]];
        poly->p[i].y = (sint16)y[vertices[i]];
    }
    front_enqueue(0, poly);
}

static void front_draw_bar_transitions(FRONT_BAR_CHART *chart)
{
    uint32 bar_idx, packet_offset, scaled_width, bar_y;
    FRONT_BAR *bar;
    sint32 chart_scale;
    uint16 x[7], y[7];
    FUNCTION_MARKER(0x800B3698, "FRONT.OVL");
    front_font.bank = 0x53;
    front_update_bar_scale();
    bar_idx = 0;
    if (((sint16)front_statistics.bars.count) <= 0)
        return;
    do
    {
        if ((sint16)front_update_bar_transition((uint32)(sint32)(sint16)bar_idx) != 0)
        {
            front_draw_bar_transition_labels((uint32)(sint32)(sint16)bar_idx);
            bar = &chart->rows[(sint16)bar_idx];
            if ((uint32)bar->label_only == 0)
            {
                scaled_width = (uint32)(sint32)(sint16)bar->origin << 12;
                chart_scale = (sint32)(sint16)front_statistics.bars.scale;
                if (chart_scale == 0)
                    abort();
                x[0] = (uint16)((uint32)bar->x + (sint32)scaled_width / chart_scale - 6u);
                scaled_width = (uint32)(((sint16)bar->origin) + ((sint16)bar->cur)) << 12;
                scaled_width += (uint32)(sint32)(sint16)bar->fraction;
                x[1] = (uint16)((uint32)bar->x + (sint32)scaled_width / chart_scale - 6u);
                x[2] = (uint16)((uint32)bar->x + (sint32)((uint32)(sint32)(sint16)bar->origin << 12) / chart_scale);
                scaled_width = (uint32)(((sint16)bar->origin) + ((sint16)bar->cur)) << 12;
                scaled_width += (uint32)(sint32)(sint16)bar->fraction;
                x[3] = (uint16)((uint32)bar->x + (sint32)scaled_width / chart_scale);
            }
            else
            {
                x[0] = (uint16)(bar->x + bar->origin - 6);
                x[1] = (uint16)(bar->cur + (bar->x + bar->origin) - 6);
                x[2] = (uint16)(bar->x + bar->origin);
                x[3] = (uint16)(bar->cur + (bar->x + bar->origin));
            }
            x[4] = x[0];
            x[5] = x[2];
            x[6] = x[3];
            bar_y = bar->y;
            y[0] = (uint16)(bar_y - 6);
            y[1] = y[0];
            y[2] = bar->y;
            y[3] = y[2];
            y[4] = (uint16)(bar_y + 10);
            y[5] = (uint16)(bar->y + 16);
            y[6] = y[5];
            packet_offset = front_render.active->list.used;
            front_draw_bar_face(packet_offset, bar, x, y, 2, 3, 5, 6, 1, 1);
            packet_offset += (uint32)sizeof(POLY_F4);
            front_draw_bar_face(packet_offset, bar, x, y, 0, 1, 2, 3, 1, 2);
            packet_offset += (uint32)sizeof(POLY_F4);
            front_draw_bar_face(packet_offset, bar, x, y, 0, 2, 4, 5, 2, 3);
            front_render.active->list.used = packet_offset + (uint32)sizeof(POLY_F4);
        }
        ++bar_idx;
    } while ((sint16)bar_idx < ((sint16)front_statistics.bars.count));
}

static void front_init_rank_lighting(void)
{
    MATRIX light;
    FUNCTION_MARKER(0x800B6A90, "FRONT.OVL");
    light.m[0][0] = ONE;
    light.m[1][0] = 0;
    light.m[2][0] = 0;
    light.m[0][1] = 0;
    light.m[1][1] = ONE;
    light.m[2][1] = 0;
    light.m[0][2] = 0;
    light.m[1][2] = 0;
    light.m[2][2] = ONE;
    SetLightMatrix(&light);
    SetBackColor(32, 32, 32);
    light_set_color(0, 0, 0, 0);
    light_set_dir(0, 0, 1000, 1000);
    light_set_color(1, 64, 64, 64);
    light_set_dir(1, 1000, (uint32)-1000, 1000);
    light_set_color(2, 0, 0, 0);
}

void front_init_ranking_statistics(void)
{
    uint32 loss_count, bar_count;
    FRONT_BAR *bar;
    uint32 flight_time_width, mission_width, total_width, caption_right;
    uint8 uncredited_color[3];
    const char *const *labels;
    const char *pilot_kills_label;
    FUNCTION_MARKER(0x800B3B90, "FRONT.OVL");
    uint32 campaign_ended = front_flow.campaign_ended;
    strcpy(front_menu.strings[1], front_menu.strings[campaign_ended == 1 ? 2 : 3]);
    video_view.width = 320;
    front_preview.vertical_scale = 8;
    front_prepare_model_bundle("RANKING.BND");
    front_load_rank_meshes();
    front_init_rank_models(front_campaign_rank());
    front_proj_distance = 250;
    front_init_rank_lighting();
    front_font.bank = 83;
    front_statistics.labels = front_statistics_label_text;
    front_statistics.visible = 1;
    front_init_bar_transitions(4);
    bar = &front_statistics.bars.rows[(sint16)front_statistics.bars.count];
    loss_count = campaign_stats.credited_losses[0];
    bar->x = (uint16)100;
    bar->y = (uint16)225;
    bar->color[0] = (uint8)208;
    bar->color[1] = (uint8)64;
    bar->color[2] = (uint8)0;
    labels = front_statistics.labels;
    bar->label = labels[1];
    front_reset_bar_transition(bar, (uint32)(sint32)(sint16)loss_count);
    uncredited_color[0] = 0;
    uncredited_color[1] = 0;
    uncredited_color[2] = 255;
    loss_count = campaign_stats.losses[0] - campaign_stats.credited_losses[0];
    front_statistics.bars.count = (uint16)(front_statistics.bars.count + 1);
    front_append_bar_transition((uint32)(sint32)(sint16)loss_count, uncredited_color);
    bar = &front_statistics.bars.rows[(sint16)front_statistics.bars.count];
    loss_count = campaign_stats.credited_losses[1];
    bar->x = (uint16)100;
    bar->y = (uint16)275;
    bar->color[0] = (uint8)208;
    bar->color[1] = (uint8)64;
    bar->color[2] = (uint8)0;
    labels = front_statistics.labels;
    bar->label = labels[0];
    front_reset_bar_transition(bar, (uint32)(sint32)(sint16)loss_count);
    uncredited_color[0] = 0;
    uncredited_color[1] = 0;
    uncredited_color[2] = 255;
    loss_count = campaign_stats.losses[1] - campaign_stats.credited_losses[1];
    front_statistics.bars.count = (uint16)(front_statistics.bars.count + 1);
    front_append_bar_transition((uint32)(sint32)(sint16)loss_count, uncredited_color);
    bar = &front_statistics.bars.rows[(sint16)front_statistics.bars.count];
    loss_count = campaign_stats.losses[2];
    bar->x = (uint16)100;
    bar->y = (uint16)325;
    bar->color[0] = (uint8)0;
    bar->color[1] = (uint8)128;
    bar->color[2] = (uint8)0;
    labels = front_statistics.labels;
    bar->label = labels[3];
    front_reset_bar_transition(bar, (uint32)(sint32)(sint16)loss_count);
    bar_count = front_statistics.bars.count + 1;
    loss_count = campaign_stats.losses[3];
    bar = &front_statistics.bars.rows[(sint16)bar_count];
    front_statistics.bars.count = (uint16)bar_count;
    bar->x = (uint16)100;
    bar->y = (uint16)375;
    bar->color[0] = (uint8)0;
    bar->color[1] = (uint8)128;
    bar->color[2] = (uint8)0;
    labels = front_statistics.labels;
    bar->label = labels[2];
    front_reset_bar_transition(bar, (uint32)(sint32)(sint16)loss_count);
    bar_count = front_statistics.bars.count + 1;
    bar = &front_statistics.bars.rows[(sint16)bar_count];
    front_statistics.bars.count = (uint16)bar_count;
    bar->color[0] = (uint8)208;
    bar->color[1] = (uint8)64;
    bar->color[2] = (uint8)0;
    labels = front_statistics.labels;
    pilot_kills_label = labels[14];
    bar->label = pilot_kills_label;
    bar->x = (uint16)(front_text_width(pilot_kills_label) + 106);
    bar->y = (uint16)185;
    front_start_bar_transition(bar, 15);
    front_statistics.bars.count = (uint16)(front_statistics.bars.count + 1);
    front_prepare_bar_scale();
    labels = front_statistics.labels;
    front_font.bank = 253;
    flight_time_width = front_text_width(labels[9]);
    labels = front_statistics.labels;
    mission_width = front_text_width(labels[10]);
    caption_right = (sint32)flight_time_width < (sint32)mission_width ? mission_width : flight_time_width;
    labels = front_statistics.labels;
    total_width = front_text_width(labels[11]);
    if ((sint32)caption_right < (sint32)total_width)
        caption_right = total_width;
    caption_right += 46;
    front_statistics.caption_x[0] = caption_right - flight_time_width;
    front_statistics.caption_x[1] = caption_right - mission_width;
    front_statistics.caption_x[2] = caption_right - total_width;
    front_statistics.stat_x = caption_right;
}

void front_draw_ranking_statistics(void)
{
    uint32 rank_label_width;
    sint32 seconds, minutes, hours, ejections;
    char stat_line[104];
    const char *const *labels;
    const char *caption;
    FUNCTION_MARKER(0x800B4050, "FRONT.OVL");
    labels = front_statistics.labels;
    front_font.bank = 253;
    front_draw_colored_text(labels[12], 46, 95, 0x404040);
    labels = front_statistics.labels;
    rank_label_width = front_text_width(labels[12]);
    caption = front_statistics_rank_text[front_statistics.rank];
    front_draw_text_with_blend(caption, rank_label_width + 50, 95, 0x404040, 1);
    front_draw_rank_models();
    seconds = (sint32)campaign_stats.ticks / 300;
    minutes = seconds / 60;
    hours = minutes / 60;
    labels = front_statistics.labels;
    caption = labels[9];
    sprintf(stat_line, "%s : %d%d:%d%d:%d%d", caption, hours / 10, hours % 10, (minutes - hours * 60) / 10, minutes % 10, (seconds - minutes * 60) / 10, seconds % 10);
    front_draw_colored_text(stat_line, 46, 120, 0x404040);
    labels = front_statistics.labels;
    ejections = campaign_stats.ejections;
    caption = labels[8];
    sprintf(stat_line, "%s %d", caption, ejections);
    front_draw_colored_text(stat_line, 46, 140, 0x404040);
    if (front_statistics.visible == 1)
        front_draw_bar_transitions(&front_statistics.bars);
}

static void front_init_mission_statistics(void)
{
    uint32 loss_count, bar_count, flight_time_width;
    FRONT_BAR *bar;
    uint8 uncredited_color[3];
    const char *const *labels;
    const char *pilot_kills_label;
    FUNCTION_MARKER(0x800B42AC, "FRONT.OVL");
    front_font.bank = 83;
    front_statistics.labels = front_statistics_label_text;
    front_statistics.visible = 1;
    front_init_bar_transitions(40);
    bar = &front_statistics.bars.rows[(sint16)front_statistics.bars.count];
    loss_count = (uint32)(sint16)mission_stats.credited_losses[0];
    bar->x = (uint16)100;
    bar->y = (uint16)225;
    bar->color[0] = (uint8)208;
    bar->color[1] = (uint8)64;
    bar->color[2] = (uint8)0;
    labels = front_statistics.labels;
    bar->label = labels[1];
    front_reset_bar_transition(bar, loss_count);
    uncredited_color[0] = 0;
    uncredited_color[1] = 0;
    uncredited_color[2] = 255;
    loss_count = (uint32)(sint16)mission_stats.losses[0] - (uint32)(sint16)mission_stats.credited_losses[0];
    front_statistics.bars.count = (uint16)(front_statistics.bars.count + 1);
    front_append_bar_transition((uint32)(sint32)(sint16)loss_count, uncredited_color);
    bar = &front_statistics.bars.rows[(sint16)front_statistics.bars.count];
    loss_count = (uint32)(sint16)mission_stats.credited_losses[1];
    bar->x = (uint16)100;
    bar->y = (uint16)275;
    bar->color[0] = (uint8)208;
    bar->color[1] = (uint8)64;
    bar->color[2] = (uint8)0;
    labels = front_statistics.labels;
    bar->label = labels[0];
    front_reset_bar_transition(bar, loss_count);
    uncredited_color[0] = 0;
    uncredited_color[1] = 0;
    uncredited_color[2] = 255;
    loss_count = (uint32)(sint16)mission_stats.losses[1] - (uint32)(sint16)mission_stats.credited_losses[1];
    front_statistics.bars.count = (uint16)(front_statistics.bars.count + 1);
    front_append_bar_transition((uint32)(sint32)(sint16)loss_count, uncredited_color);
    bar = &front_statistics.bars.rows[(sint16)front_statistics.bars.count];
    loss_count = (uint32)(sint16)mission_stats.losses[2];
    bar->x = (uint16)100;
    bar->y = (uint16)325;
    bar->color[0] = (uint8)0;
    bar->color[1] = (uint8)128;
    bar->color[2] = (uint8)0;
    labels = front_statistics.labels;
    bar->label = labels[3];
    front_reset_bar_transition(bar, loss_count);
    bar_count = front_statistics.bars.count + 1;
    loss_count = (uint32)(sint16)mission_stats.losses[3];
    bar = &front_statistics.bars.rows[(sint16)bar_count];
    front_statistics.bars.count = (uint16)bar_count;
    bar->x = (uint16)100;
    bar->y = (uint16)375;
    bar->color[0] = (uint8)0;
    bar->color[1] = (uint8)128;
    bar->color[2] = (uint8)0;
    labels = front_statistics.labels;
    bar->label = labels[2];
    front_reset_bar_transition(bar, loss_count);
    bar_count = front_statistics.bars.count + 1;
    bar = &front_statistics.bars.rows[(sint16)bar_count];
    front_statistics.bars.count = (uint16)bar_count;
    bar->color[0] = (uint8)208;
    bar->color[1] = (uint8)64;
    bar->color[2] = (uint8)0;
    labels = front_statistics.labels;
    pilot_kills_label = labels[14];
    bar->label = pilot_kills_label;
    bar->x = (uint16)(front_text_width(pilot_kills_label) + 106);
    bar->y = (uint16)185;
    front_start_bar_transition(bar, 15);
    front_statistics.bars.count = (uint16)(front_statistics.bars.count + 1);
    front_prepare_bar_scale();
    labels = front_statistics.labels;
    front_font.bank = 253;
    flight_time_width = front_text_width(labels[9]);
    front_statistics.caption_x[0] = 46;
    front_statistics.stat_x = flight_time_width + 46;
}

static void front_draw_mission_statistics(void)
{
    uint32 rank_label_width;
    const char *password_format;
    sint32 seconds, minutes, hours;
    char stat_line[104];
    const char *const *labels;
    const char *rank_title;
    FUNCTION_MARKER(0x800B45D8, "FRONT.OVL");
    labels = front_statistics.labels;
    front_font.bank = 253;
    front_draw_colored_text(labels[12], 46, 95, 0x404040);
    labels = front_statistics.labels;
    rank_label_width = front_text_width(labels[12]);
    rank_title = front_statistics_rank_text[front_statistics.rank];
    front_draw_text_with_blend(rank_title, rank_label_width + 50, 95, 0x404040, 1);
    labels = front_statistics.labels;
    front_draw_colored_text(labels[9], front_statistics.caption_x[0], 120, 0x404040);
    seconds = (sint32)mission_stats.ticks / 300;
    minutes = seconds / 60;
    hours = minutes / 60;
    sprintf(stat_line, " : %d%d:%d%d:%d%d", hours / 10, hours % 10, (minutes - hours * 60) / 10, minutes % 10, (seconds - minutes * 60) / 10, seconds % 10);
    front_draw_colored_text(stat_line, front_statistics.stat_x, 120, 0x404040);
    if ((sint16)campaign_progress.cur.chapter >= 2 && (sint16)campaign_progress.cur.mission == 1)
    {
        labels = front_statistics.labels;
        password_format = labels[13];
        sprintf(stat_line, password_format, front_settings.code);
        front_draw_colored_text(stat_line, 46, 152, 0x404040);
    }
    if (front_statistics.visible == 1)
        front_draw_bar_transitions(&front_statistics.bars);
}

void front_init_mission_results(void)
{
    const char *prompt;
    uint32 clear_training_prompt;
    FUNCTION_MARKER(0x800B6BEC, "FRONT.OVL");
    front_configure_layer(0, 5, 0xA9);
    front_configure_layer(1, 3, 0xA8);
    front_menu.action_state[1] = (uint8)((sint16)campaign_progress.cur.chapter >= 2 && (sint16)campaign_progress.cur.mission == 1 ? 0 : 2);
    clear_training_prompt = 0;
    if (front_flow.campaign_ended == 1)
    {
        prompt = front_menu.strings[3];
    }
    else if (front_flow.training_prompt == 1)
    {
        prompt = front_menu.strings[5];
        clear_training_prompt = 1;
    }
    else
    {
        prompt = front_menu.strings[4];
    }
    strcpy(front_menu.strings[1], prompt);
    if (clear_training_prompt != 0)
        front_flow.training_prompt = 0;
    video_view.width = 320;
    front_preview.vertical_scale = 8;
    front_prepare_model_bundle("RANKING.BND");
    front_load_rank_meshes();
    front_init_rank_models(front_campaign_rank());
    front_proj_distance = 250;
    front_init_rank_lighting();
    front_init_mission_statistics();
}

void front_draw_mission_results(void)
{
    const char *last_mission_title;
    uint32 chapter, mission;
    FUNCTION_MARKER(0x800B7168, "FRONT.OVL");
    chapter = (uint32)(sint16)campaign_progress.last.chapter;
    front_font.bank = 253;
    mission = (uint32)(sint16)campaign_progress.last.mission;
    last_mission_title = briefing_mission(chapter, mission)->title;
    front_draw_colored_text(last_mission_title, 46, 64, 0x808080);
    front_draw_rank_models();
    front_draw_mission_statistics();
}

void front_free_mission_results(void)
{
    FUNCTION_MARKER(0x800B71E4, "FRONT.OVL");
    front_free_preview_models();
    for (uint32 mesh_idx = 0; mesh_idx < 5; ++mesh_idx)
    {
        MODEL_GEOMETRY *mesh = &front_statistics.rank_meshes[mesh_idx];
        model_free_converted_mesh(mesh);
    }
    front_statistics.rank_model_count = 0;
    heap_free(front_preview.ship_reservation);
    front_preview.ship_reservation = 0;
    front_preview.ship_count = 0;
}
