#include "game_functions.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void front_initialize_bar_transitions(uint32 duration)
{
    sint32 divisor, step;
    uint32 index;
    FRONT_BAR *bar;
    FUNCTION_MARKER(0x800B2EB4, "FRONT.OVL");
    divisor = (sint16)duration;
    if (divisor == 0)
        abort();
    step = 4096 / divisor;
    front_statistics.bars.duration = (uint16)(duration);
    front_statistics.bars.count = (uint16)(0u);
    front_statistics.bars.scale_step = (uint16)(0u);
    front_statistics.bars.scale = (uint16)((uint32)step);
    front_statistics.bars.target_scale = (uint16)((uint32)step);
    for (index = 0u; index < 10u; ++index) {
        bar = &front_statistics.bars.rows[index];
        bar->stacked = (uint8)(0u);
        bar->label_only = (uint8)(0u);
    }
}

void front_reset_bar_transition(FRONT_BAR *bar, uint32 target)
{
    FUNCTION_MARKER(0x800B2F70, "FRONT.OVL");
    bar->origin = (uint16)(0u);
    bar->current = (uint16)(0u);
    bar->fraction = (uint16)(0u);
    bar->target = (uint16)(target);
}

uint32 front_start_bar_transition(FRONT_BAR *bar, uint32 target)
{
    FUNCTION_MARKER(0x800B2F84, "FRONT.OVL");
    front_reset_bar_transition(bar, (uint32)(sint32)(sint16)target);
    bar->label_only = (uint8)(1u);
    bar->current = (uint16)(target);
    return 1u;
}

uint32 front_append_bar_transition(uint32 target, const uint8 *color)
{
    uint32 count, value, blue;
    FRONT_BAR *previous;
    FRONT_BAR *current;
    sint32 last;
    FUNCTION_MARKER(0x800B2FCC, "FRONT.OVL");
    count = (uint32)front_statistics.bars.count;
    last = (sint16)(count - 1u);
    if (last < 0)
        diagnostic_report(0u, (intptr)0x80086F00u, (intptr)0x80086F14u);
    current = &front_statistics.bars.rows[(sint16)count];
    previous = &front_statistics.bars.rows[last];
    front_reset_bar_transition(current, (uint32)(sint32)(sint16)target);
    value = (uint32)previous->target;
    current->origin = (uint16)(value);
    value = (uint32)previous->x;
    current->x = (uint16)(value);
    value = (uint32)previous->y;
    current->y = (uint16)(value);
    current->color[0] = (uint8)(color[0]);
    current->color[1] = (uint8)(color[1]);
    blue = color[2];
    current->label = NULL;
    current->stacked = (uint8)(0u);
    current->color[2] = (uint8)(blue);
    previous->stacked = (uint8)(1u);
    count = (uint32)front_statistics.bars.count + 1u;
    front_statistics.bars.count = (uint16)(count);
    return count;
}

uint32 front_prepare_bar_scale(void)
{
    uint32 total, maximum, index, value;
    FRONT_BAR *bar;
    sint32 count;
    FUNCTION_MARKER(0x800B30EC, "FRONT.OVL");
    total = 0u;
    maximum = 0u;
    count = (sint32)(sint16)front_statistics.bars.count;
    bar = front_statistics.bars.rows;
    for (index = 0u; (sint32)index < count; ++index) {
        if ((uint32)bar->label_only == 0u)
            total += (uint32)bar->target;
        if ((uint32)bar->stacked == 0u) {
            value = (uint32)(sint32)(sint16)total;
            if (maximum < value)
                maximum = value;
            total = 0u;
        }
        ++bar;
    }
    front_statistics.bars.advance_limit = (uint16)(4096u);
    return 4096u;
}

sint32 front_bar_transition_extent(void)
{
    uint32 total, maximum, index, numerator;
    FRONT_BAR *bar;
    sint32 count, divisor, value;
    FUNCTION_MARKER(0x800B3184, "FRONT.OVL");
    total = 0u;
    maximum = 0u;
    count = (sint32)(sint16)front_statistics.bars.count;
    bar = front_statistics.bars.rows;
    for (index = 0u; (sint32)index < count; ++index) {
        if ((uint32)bar->label_only == 0u) {
            value = (sint32)(sint16)bar->current;
            divisor = (sint32)(sint16)front_statistics.bars.scale;
            numerator = (uint32)value << 12;
            if (divisor == 0)
                abort();
            total += (uint32)((sint32)numerator / divisor);
        }
        if ((uint32)bar->stacked == 0u) {
            if ((sint16)maximum < (sint16)total)
                maximum = total;
            total = 0u;
        }
        ++bar;
    }
    return (sint16)maximum;
}

void front_update_bar_scale(void)
{
    uint32 current, target;
    sint32 extent, value, step, difference, distance;
    FUNCTION_MARKER(0x800B3258, "FRONT.OVL");
    extent = (sint16)front_bar_transition_extent();
    if (extent >= 400) {
        value = (sint32)(sint16)front_statistics.bars.scale;
        step = value / 100;
        front_statistics.bars.target_scale = (uint16)((uint32)value << 1);
        front_statistics.bars.scale_step = (uint16)((uint32)step);
    }
    target = (uint32)front_statistics.bars.target_scale;
    current = (uint32)front_statistics.bars.scale;
    step = (sint32)(sint16)front_statistics.bars.scale_step;
    difference = (sint16)(target - current);
    distance = difference < 0 ? -difference : difference;
    if (distance < step) {
        front_statistics.bars.scale = (uint16)(target);
    } else {
        if (difference < 0)
            front_statistics.bars.scale = (uint16)(current - (uint32)step);
        if (difference > 0) {
            current = (uint32)front_statistics.bars.scale;
            front_statistics.bars.scale = (uint16)(current + (uint32)step);
        }
    }
}

void front_draw_bar_transition_labels(uint32 index)
{
    uint32 numerator, x, y, width, number;
    const char *text;
    FRONT_BAR *previous;
    FRONT_BAR *bar;
    sint32 selected, divisor, extent;
    char label[8];
    FUNCTION_MARKER(0x800B3354, "FRONT.OVL");
    selected = (sint16)index;
    bar = &front_statistics.bars.rows[selected];
    numerator = (uint32)((sint32)(sint16)bar->current + (sint32)(sint16)bar->origin) << 12;
    divisor = (sint32)(sint16)front_statistics.bars.scale;
    numerator += (uint32)(sint32)(sint16)bar->fraction;
    if (divisor == 0)
        abort();
    extent = (sint32)numerator / divisor;
    if ((uint32)bar->label_only == 1u) {
        width = front_text_width_native(bar->label);
        text = bar->label;
        x = (uint32)(sint32)(sint16)bar->x - width - 6u;
        y = (uint32)(sint32)(sint16)bar->y;
        front_draw_colored_text_native(text, x, y, 0x808080u);
        return;
    }
    previous = NULL;
    if (selected > 0 && (uint32)(bar - 1)->stacked == 1u)
        previous = bar - 1;
    number = (uint32)bar->current;
    if (previous != 0u)
        number += (uint32)previous->current;
    sprintf(label, "%d", (sint32)(sint16)number);
    if ((uint32)bar->stacked == 1u) {
        width = front_text_width_native(label);
        x = (uint32)(sint16)extent + (uint32)(sint32)(sint16)bar->x - (uint32)((sint32)width >> 1);
        y = (uint32)(sint32)(sint16)bar->y - 14u;
    } else {
        x = (uint32)(sint16)extent + (uint32)(sint32)(sint16)bar->x;
        y = (uint32)(sint32)(sint16)bar->y + 2u;
    }
    front_draw_colored_text_native(label, x, y, 0x808080u);
    text = bar->label;
    if (text != 0u) {
        y = (uint32)(sint32)(sint16)bar->y + 18u;
        x = (uint32)(sint32)(sint16)bar->x;
        front_draw_colored_text_native(text, x, y, 0x808080u);
    }
}

uint32 front_update_bar_transition(uint32 index)
{
    uint32 value;
    FRONT_BAR *previous;
    FRONT_BAR *bar;
    sint32 selected, current, target, scale, change, whole, fraction;
    FUNCTION_MARKER(0x800B352C, "FRONT.OVL");
    selected = (sint16)index;
    bar = &front_statistics.bars.rows[selected];
    previous = NULL;
    if (selected > 0 && (uint32)(bar - 1)->stacked == 1u)
        previous = bar - 1;
    if (previous != 0u) {
        current = (sint32)(sint16)previous->current;
        target = (sint32)(sint16)previous->target;
        if (target != current)
            return 0u;
        bar->origin = (uint16)((uint32)current);
    }
    target = (sint32)(sint16)front_statistics.bars.target_scale;
    current = (sint32)(sint16)front_statistics.bars.scale;
    if (target != current)
        return 1u;
    target = (sint32)(sint16)bar->target;
    current = (sint32)(sint16)bar->current;
    scale = (sint32)(sint16)front_statistics.bars.advance_limit;
    change = (sint32)((uint32)(target - current) << 12);
    if (change < -scale)
        change = -scale;
    if (change > scale)
        change = scale;
    whole = change / 4096;
    bar->current = (uint16)((uint32)current + (uint32)whole);
    value = (uint32)bar->fraction + (uint32)(change - whole * 4096);
    bar->fraction = (uint16)(value);
    fraction = (sint16)value;
    if (fraction >= 4096) {
        whole = fraction / 4096;
        fraction = (sint32)(sint16)bar->fraction;
        value = (uint32)bar->current;
        bar->current = (uint16)(value + (uint32)whole);
        bar->fraction = (uint16)((uint32)(fraction - (fraction / 4096) * 4096));
    }
    return 1u;
}

void front_draw_bar_transitions(FRONT_BAR_CHART *list)
{
    uint32 index, packet, numerator, value;
    FRONT_BAR *bar;
    sint32 divisor, quotient;
    uint16 x[7], y[7];
    FUNCTION_MARKER(0x800B3698, "FRONT.OVL");
    front_font.bank = 0x53u;
    front_update_bar_scale();
    index = 0u;
    if ((sint32)(sint16)front_statistics.bars.count <= 0)
        return;
    do {
        if ((sint16)front_update_bar_transition((uint32)(sint32)(sint16)index) != 0) {
            front_draw_bar_transition_labels((uint32)(sint32)(sint16)index);
            bar = &list->rows[(sint16)index];
            if ((uint32)bar->label_only == 0u) {
                numerator = (uint32)(sint32)(sint16)bar->origin << 12;
                divisor = (sint32)(sint16)front_statistics.bars.scale;
                if (divisor == 0)
                    abort();
                quotient = (sint32)numerator / divisor;
                x[0] = (uint16)((uint32)bar->x + (uint32)quotient - 6u);
                numerator = (uint32)((sint32)(sint16)bar->origin + (sint32)(sint16)bar->current) << 12;
                numerator += (uint32)(sint32)(sint16)bar->fraction;
                quotient = (sint32)numerator / divisor;
                x[1] = (uint16)((uint32)bar->x + (uint32)quotient - 6u);
                numerator = (uint32)(sint32)(sint16)bar->origin << 12;
                quotient = (sint32)numerator / divisor;
                x[2] = (uint16)((uint32)bar->x + (uint32)quotient);
                numerator = (uint32)((sint32)(sint16)bar->origin + (sint32)(sint16)bar->current) << 12;
                numerator += (uint32)(sint32)(sint16)bar->fraction;
                quotient = (sint32)numerator / divisor;
                x[3] = (uint16)((uint32)bar->x + (uint32)quotient);
            } else {
                x[0] = (uint16)((uint32)bar->x + (uint32)bar->origin - 6u);
                value = (uint32)bar->x + (uint32)bar->origin;
                x[1] = (uint16)((uint32)bar->current + value - 6u);
                x[2] = (uint16)((uint32)bar->x + (uint32)bar->origin);
                value = (uint32)bar->x + (uint32)bar->origin;
                x[3] = (uint16)((uint32)bar->current + value);
            }
            x[4] = x[0];
            x[5] = x[2];
            x[6] = x[3];
            value = (uint32)bar->y;
            y[0] = (uint16)(value - 6u);
            y[1] = y[0];
            y[2] = (uint16)(uint32)bar->y;
            y[3] = y[2];
            y[4] = (uint16)(value + 10u);
            value = (uint32)bar->y;
            packet = r_u32(0x801132B8u);
            y[5] = (uint16)(value + 16u);
            y[6] = y[5];
            w_u8(packet + 3u, 5u);
            w_u8(packet + 7u, 0x28u);
            w_u8(packet + 4u, (uint32)bar->color[0]);
            w_u8(packet + 5u, (uint32)bar->color[1]);
            w_u8(packet + 6u, (uint32)bar->color[2]);
            w_u16(packet + 8u, x[2]);
            w_u16(packet + 10u, y[2]);
            w_u16(packet + 12u, x[3]);
            w_u16(packet + 14u, y[3]);
            w_u16(packet + 16u, x[5]);
            w_u16(packet + 18u, y[5]);
            w_u16(packet + 20u, x[6]);
            w_u16(packet + 22u, y[6]);
            AddPrim(psx_addr(r_u32(0x801132BCu), 4u), psx_addr(packet, 24u));
            packet += 24u;
            w_u8(packet + 3u, 5u);
            w_u8(packet + 7u, 0x28u);
            w_u8(packet + 4u, (uint32)bar->color[0] >> 1);
            w_u8(packet + 5u, (uint32)bar->color[1] >> 1);
            w_u8(packet + 6u, (uint32)bar->color[2] >> 1);
            w_u16(packet + 8u, x[0]);
            w_u16(packet + 10u, y[0]);
            w_u16(packet + 12u, x[1]);
            w_u16(packet + 14u, y[1]);
            w_u16(packet + 16u, x[2]);
            w_u16(packet + 18u, y[2]);
            w_u16(packet + 20u, x[3]);
            w_u16(packet + 22u, y[3]);
            AddPrim(psx_addr(r_u32(0x801132BCu), 4u), psx_addr(packet, 24u));
            packet += 24u;
            w_u8(packet + 3u, 5u);
            w_u8(packet + 7u, 0x28u);
            w_u8(packet + 4u, ((uint32)bar->color[0] * 2u) / 3u);
            w_u8(packet + 5u, ((uint32)bar->color[1] * 2u) / 3u);
            w_u8(packet + 6u, ((uint32)bar->color[2] * 2u) / 3u);
            w_u16(packet + 8u, x[0]);
            w_u16(packet + 10u, y[0]);
            w_u16(packet + 12u, x[2]);
            w_u16(packet + 14u, y[2]);
            w_u16(packet + 16u, x[4]);
            w_u16(packet + 18u, y[4]);
            w_u16(packet + 20u, x[5]);
            w_u16(packet + 22u, y[5]);
            AddPrim(psx_addr(r_u32(0x801132BCu), 4u), psx_addr(packet, 24u));
            packet += 24u;
            w_u32(0x801132B8u, packet);
        }
        ++index;
    } while ((sint16)index < (sint32)(sint16)front_statistics.bars.count);
}

void front_initialize_ranking_statistics(void)
{
    uint32 table, destination, source, length, mesh, rank, number, count;
    FRONT_BAR *bar;
    uint32 first_width, second_width, third_width, maximum;
    uint8 color[3];
    const char *const *labels;
    const char *caption;
    FUNCTION_MARKER(0x800B3B90, "FRONT.OVL");
    number = r_u32(0x800F3150u);
    table = r_u32(0x800FB0F4u);
    destination = r_u32(table + 4u);
    source = r_u32(table + (number == 1u ? 8u : 12u));
    length = 0u;
    while (r_u8(source + length) != 0u)
        ++length;
    strcpy((char *)psx_addr(destination, (size_t)length + 1u), (const char *)psx_addr(source, (size_t)length + 1u));
    video_view.width = (uint32)(320u);
    w_u32(0x800F6F98u, 8u);
    front_prepare_control_model_bundle("RANKING.BND");
    mesh = mesh_import_primitives(model_table.records[0].mesh);
    w_u32(0x800FB120u, mesh);
    mesh = mesh_import_primitives(model_table.records[1].mesh);
    w_u32(0x800FB12Cu, mesh);
    mesh = mesh_import_primitives(model_table.records[2].mesh);
    w_u32(0x800FB130u, mesh);
    mesh = mesh_import_primitives(model_table.records[3].mesh);
    w_u32(0x800FB124u, mesh);
    mesh = mesh_import_primitives(model_table.records[4].mesh);
    w_u32(0x800FB128u, mesh);
    rank = front_campaign_rank();
    front_initialize_rank_models(rank);
    front_projection_distance = 250u;
    front_initialize_rank_lighting();
    front_font.bank = 83u;
    front_statistics.labels = front_statistics_label_text;
    front_statistics.visible = (uint32)(1u);
    front_initialize_bar_transitions(4u);
    bar = &front_statistics.bars.rows[(sint16)front_statistics.bars.count];
    number = campaign_stats.credited_losses[0];
    bar->x = (uint16)(100u);
    bar->y = (uint16)(225u);
    bar->color[0] = (uint8)(208u);
    bar->color[1] = (uint8)(64u);
    bar->color[2] = (uint8)(0u);
    labels = front_statistics.labels;
    bar->label = labels[1];
    front_reset_bar_transition(bar, (uint32)(sint32)(sint16)number);
    color[0] = 0u;
    color[1] = 0u;
    color[2] = 255u;
    count = (uint32)front_statistics.bars.count;
    number = campaign_stats.losses[0] - campaign_stats.credited_losses[0];
    front_statistics.bars.count = (uint16)(count + 1u);
    front_append_bar_transition((uint32)(sint32)(sint16)number, color);
    bar = &front_statistics.bars.rows[(sint16)front_statistics.bars.count];
    number = campaign_stats.credited_losses[1];
    bar->x = (uint16)(100u);
    bar->y = (uint16)(275u);
    bar->color[0] = (uint8)(208u);
    bar->color[1] = (uint8)(64u);
    bar->color[2] = (uint8)(0u);
    labels = front_statistics.labels;
    bar->label = labels[0];
    front_reset_bar_transition(bar, (uint32)(sint32)(sint16)number);
    color[0] = 0u;
    color[1] = 0u;
    color[2] = 255u;
    count = (uint32)front_statistics.bars.count;
    number = campaign_stats.losses[1] - campaign_stats.credited_losses[1];
    front_statistics.bars.count = (uint16)(count + 1u);
    front_append_bar_transition((uint32)(sint32)(sint16)number, color);
    bar = &front_statistics.bars.rows[(sint16)front_statistics.bars.count];
    number = campaign_stats.losses[2];
    bar->x = (uint16)(100u);
    bar->y = (uint16)(325u);
    bar->color[0] = (uint8)(0u);
    bar->color[1] = (uint8)(128u);
    bar->color[2] = (uint8)(0u);
    labels = front_statistics.labels;
    bar->label = labels[3];
    front_reset_bar_transition(bar, (uint32)(sint32)(sint16)number);
    count = (uint32)front_statistics.bars.count + 1u;
    number = campaign_stats.losses[3];
    bar = &front_statistics.bars.rows[(sint16)count];
    front_statistics.bars.count = (uint16)(count);
    bar->x = (uint16)(100u);
    bar->y = (uint16)(375u);
    bar->color[0] = (uint8)(0u);
    bar->color[1] = (uint8)(128u);
    bar->color[2] = (uint8)(0u);
    labels = front_statistics.labels;
    bar->label = labels[2];
    front_reset_bar_transition(bar, (uint32)(sint32)(sint16)number);
    count = (uint32)front_statistics.bars.count + 1u;
    bar = &front_statistics.bars.rows[(sint16)count];
    front_statistics.bars.count = (uint16)(count);
    bar->color[0] = (uint8)(208u);
    bar->color[1] = (uint8)(64u);
    bar->color[2] = (uint8)(0u);
    labels = front_statistics.labels;
    caption = labels[14];
    bar->label = caption;
    number = front_text_width_native(caption);
    bar->x = (uint16)(number + 106u);
    bar->y = (uint16)(185u);
    front_start_bar_transition(bar, 15u);
    count = (uint32)front_statistics.bars.count + 1u;
    front_statistics.bars.count = (uint16)(count);
    front_prepare_bar_scale();
    labels = front_statistics.labels;
    front_font.bank = 253u;
    first_width = front_text_width_native(labels[9]);
    labels = front_statistics.labels;
    second_width = front_text_width_native(labels[10]);
    maximum = (sint32)first_width < (sint32)second_width ? second_width : first_width;
    labels = front_statistics.labels;
    third_width = front_text_width_native(labels[11]);
    if ((sint32)maximum < (sint32)third_width)
        maximum = third_width;
    maximum += 46u;
    front_statistics.caption_x[0] = (uint32)(maximum - first_width);
    front_statistics.caption_x[1] = (uint32)(maximum - second_width);
    front_statistics.caption_x[2] = (uint32)(maximum - third_width);
    front_statistics.value_x = (uint32)(maximum);
}

void front_initialize_rank_lighting(void)
{
    MATRIX light;
    FUNCTION_MARKER(0x800B6A90, "FRONT.OVL");
    light.m[0][0] = 4096;
    light.m[1][0] = 0;
    light.m[2][0] = 0;
    light.m[0][1] = 0;
    light.m[1][1] = 4096;
    light.m[2][1] = 0;
    light.m[0][2] = 0;
    light.m[1][2] = 0;
    light.m[2][2] = 4096;
    SetLightMatrix(&light);
    SetBackColor(32, 32, 32);
    light_set_color(0u, 0u, 0u, 0u);
    light_set_direction(0u, 0u, 1000u, 1000u);
    light_set_color(1u, 64u, 64u, 64u);
    light_set_direction(1u, 1000u, (uint32)-1000, 1000u);
    light_set_color(2u, 0u, 0u, 0u);
}

uint32 front_campaign_rank(void)
{
    uint32 row, column, flags;
    sint32 first, second, rank;
    FUNCTION_MARKER(0x800B6B4C, "FRONT.OVL");
    first = 0;
    second = 0;
    for (row = 0u; row < 18u; ++row) {
        for (column = 0u; column < 6u; ++column) {
            flags = campaign_progress.mission_flags[row + 1u][column + 1u];
            if ((flags & 2u) != 0u)
                ++first;
            else if ((flags & 1u) != 0u)
                ++second;
        }
    }
    rank = (first - second) / 4 + 1;
    if (rank <= 0)
        rank = 1;
    if (rank >= 9)
        rank = 8;
    return (uint32)rank;
}

void front_initialize_rank_models(uint32 rank)
{
    uint32 horizontal, vertical, depth, first_mesh, second_mesh, count, row, record;
    FUNCTION_MARKER(0x800B6DD8, "FRONT.OVL");
    horizontal = 0u;
    vertical = 0u;
    depth = 0u;
    w_u32(0x800FB21Cu, rank);
    if ((sint32)rank >= 5) {
        rank -= 4u;
        horizontal = 3240u;
        vertical = (uint32)-1688;
        depth = (uint32)-4000;
    }
    w_u32(0x800FB144u, vertical - 1512u);
    w_u32(0x800FB148u, depth + 28000u);
    first_mesh = r_u32(0x800FB120u);
    second_mesh = r_u32(0x800FB128u);
    w_u32(0x800FB140u, 0u);
    w_u32(0x800FB14Cu, 512u);
    w_u32(0x800FB154u, horizontal);
    w_u32(0x800FB158u, (uint32)-1512);
    w_u32(0x800FB15Cu, 28000u);
    w_u32(0x800FB160u, 512u);
    w_u32(0x800FB150u, first_mesh);
    w_u32(0x800FB164u, second_mesh);
    count = 2u;
    if (horizontal != 0u) {
        count = 3u;
        first_mesh = r_u32(0x800FB124u);
        w_u32(0x800FB168u, 0u - horizontal);
        w_u32(0x800FB16Cu, (uint32)-1512);
        w_u32(0x800FB170u, 28000u);
        w_u32(0x800FB174u, 512u);
        w_u32(0x800FB178u, first_mesh);
    }
    vertical = 316u;
    depth = 32000u;
    record = 0x800FB140u + count * 20u;
    for (row = 1u; (sint32)row < (sint32)rank; ++row) {
        w_u32(record, horizontal);
        w_u32(record + 4u, vertical);
        w_u32(record + 8u, depth);
        w_u32(record + 12u, 512u);
        first_mesh = r_u32(0x800FB130u);
        ++count;
        w_u32(record + 16u, first_mesh);
        record += 20u;
        if (horizontal != 0u) {
            w_u32(record, 0u - horizontal);
            w_u32(record + 4u, vertical);
            w_u32(record + 8u, depth);
            w_u32(record + 12u, 512u);
            first_mesh = r_u32(0x800FB12Cu);
            ++count;
            w_u32(record + 16u, first_mesh);
            record += 20u;
        }
        vertical += 1416u;
        depth += 4000u;
    }
    w_u32(0x800FB13Cu, count);
}

void front_draw_ranking_statistics(void)
{
    uint32 width, rank;
    sint32 seconds, minutes, hours, value;
    char line[104];
    const char *const *labels;
    const char *caption;
    FUNCTION_MARKER(0x800B4050, "FRONT.OVL");
    labels = front_statistics.labels;
    front_font.bank = 253u;
    front_draw_colored_text_native(labels[12], 46u, 95u, 0x404040u);
    labels = front_statistics.labels;
    width = front_text_width_native(labels[12]);
    rank = r_u32(0x800FB21Cu);
    caption = front_statistics_rank_text[rank];
    front_draw_text_native(caption, width + 50u, 95u, 0x404040u, 1);
    front_draw_rank_models();
    seconds = (sint32)campaign_stats.ticks / 300;
    minutes = seconds / 60;
    hours = minutes / 60;
    labels = front_statistics.labels;
    caption = labels[9];
    sprintf(line, "%s : %d%d:%d%d:%d%d", caption, hours / 10, hours % 10, (minutes - hours * 60) / 10, minutes % 10, (seconds - minutes * 60) / 10, seconds % 10);
    front_draw_colored_text_native(line, 46u, 120u, 0x404040u);
    labels = front_statistics.labels;
    value = (sint32)campaign_stats.ejections;
    caption = labels[8];
    sprintf(line, "%s %d", caption, value);
    front_draw_colored_text_native(line, 46u, 140u, 0x404040u);
    if ((uint32)front_statistics.visible == 1u)
        front_draw_bar_transitions(&front_statistics.bars);
}

void front_draw_rank_models(void)
{
    uint32 table, active_table, tag, packet, count, index, record, value, offset_x, offset_y;
    MATRIX identity = {0};
    MATRIX transform;
    FUNCTION_MARKER(0x800B6FAC, "FRONT.OVL");
    video_view.geom_x = (sint32)(320u);
    video_view.geom_y = (sint32)(240u);
    system_set_projection_offset(320, 240);
    system_set_projection_distance((sint32)front_projection_distance);
    render_set_semi_trans(1);
    table = r_u32(0x801132BCu);
    active_table = r_u32(0x801132BCu);
    tag = r_u32(table + 0x7CCu);
    packet = r_u32(0x801132B8u);
    w_u32(0x800421ACu, active_table + 400u);
    count = r_u32(0x800FB13Cu);
    w_u32(0x80040690u, packet);
    w_u32(0x8004217Cu, tag);
    if ((sint32)count > 0) {
        index = 0u;
        record = 0x800FB140u;
        do {
            value = r_u32(record + 8u);
            if ((sint32)value >= 8001)
                w_u32(record + 8u, value - 200u);
            value = r_u32(record + 8u);
            if ((sint32)value < 8512) {
                value = r_u32(record + 12u);
                if ((sint32)value > 0)
                    w_u32(record + 12u, value - 64u);
            }
            matrix_set_identity_native(&identity);
            matrix_rotate_x(&transform, &identity, r_u32(record + 12u));
            transform.t[0] = r_s32(record);
            transform.t[1] = r_s32(record + 4u);
            transform.t[2] = r_s32(record + 8u);
            SetRotMatrix(&transform);
            SetTransMatrix(&transform);
            value = r_u32(record + 16u);
            ++index;
            mesh_render_fixed_alternate(value);
            count = r_u32(0x800FB13Cu);
            record += 20u;
        } while ((sint32)index < (sint32)count);
    }
    render_set_semi_trans(0);
    packet = r_u32(0x80040690u);
    offset_x = (uint32)video_view.center_x;
    offset_y = (uint32)video_view.center_y;
    w_u32(0x801132B8u, packet);
    video_view.geom_x = (sint32)(offset_x);
    video_view.geom_y = (sint32)(offset_y);
    system_set_projection_offset((sint32)offset_x, (sint32)offset_y);
    system_set_projection_distance(video_view.projection);
}

void front_initialize_mission_statistics(void)
{
    uint32 number, count, width;
    FRONT_BAR *bar;
    uint8 color[3];
    const char *const *labels;
    const char *caption;
    FUNCTION_MARKER(0x800B42AC, "FRONT.OVL");
    front_font.bank = 83u;
    front_statistics.labels = front_statistics_label_text;
    front_statistics.visible = (uint32)(1u);
    front_initialize_bar_transitions(40u);
    bar = &front_statistics.bars.rows[(sint16)front_statistics.bars.count];
    number = (uint32)(sint16)mission_stats.credited_losses[0];
    bar->x = (uint16)(100u);
    bar->y = (uint16)(225u);
    bar->color[0] = (uint8)(208u);
    bar->color[1] = (uint8)(64u);
    bar->color[2] = (uint8)(0u);
    labels = front_statistics.labels;
    bar->label = labels[1];
    front_reset_bar_transition(bar, number);
    color[0] = 0u;
    color[1] = 0u;
    color[2] = 255u;
    count = (uint32)front_statistics.bars.count;
    number = (uint32)(sint16)mission_stats.losses[0] - (uint32)(sint16)mission_stats.credited_losses[0];
    front_statistics.bars.count = (uint16)(count + 1u);
    front_append_bar_transition((uint32)(sint32)(sint16)number, color);
    bar = &front_statistics.bars.rows[(sint16)front_statistics.bars.count];
    number = (uint32)(sint16)mission_stats.credited_losses[1];
    bar->x = (uint16)(100u);
    bar->y = (uint16)(275u);
    bar->color[0] = (uint8)(208u);
    bar->color[1] = (uint8)(64u);
    bar->color[2] = (uint8)(0u);
    labels = front_statistics.labels;
    bar->label = labels[0];
    front_reset_bar_transition(bar, number);
    color[0] = 0u;
    color[1] = 0u;
    color[2] = 255u;
    count = (uint32)front_statistics.bars.count;
    number = (uint32)(sint16)mission_stats.losses[1] - (uint32)(sint16)mission_stats.credited_losses[1];
    front_statistics.bars.count = (uint16)(count + 1u);
    front_append_bar_transition((uint32)(sint32)(sint16)number, color);
    bar = &front_statistics.bars.rows[(sint16)front_statistics.bars.count];
    number = (uint32)(sint16)mission_stats.losses[2];
    bar->x = (uint16)(100u);
    bar->y = (uint16)(325u);
    bar->color[0] = (uint8)(0u);
    bar->color[1] = (uint8)(128u);
    bar->color[2] = (uint8)(0u);
    labels = front_statistics.labels;
    bar->label = labels[3];
    front_reset_bar_transition(bar, number);
    count = (uint32)front_statistics.bars.count + 1u;
    number = (uint32)(sint16)mission_stats.losses[3];
    bar = &front_statistics.bars.rows[(sint16)count];
    front_statistics.bars.count = (uint16)(count);
    bar->x = (uint16)(100u);
    bar->y = (uint16)(375u);
    bar->color[0] = (uint8)(0u);
    bar->color[1] = (uint8)(128u);
    bar->color[2] = (uint8)(0u);
    labels = front_statistics.labels;
    bar->label = labels[2];
    front_reset_bar_transition(bar, number);
    count = (uint32)front_statistics.bars.count + 1u;
    bar = &front_statistics.bars.rows[(sint16)count];
    front_statistics.bars.count = (uint16)(count);
    bar->color[0] = (uint8)(208u);
    bar->color[1] = (uint8)(64u);
    bar->color[2] = (uint8)(0u);
    labels = front_statistics.labels;
    caption = labels[14];
    bar->label = caption;
    width = front_text_width_native(caption);
    bar->x = (uint16)(width + 106u);
    bar->y = (uint16)(185u);
    front_start_bar_transition(bar, 15u);
    count = (uint32)front_statistics.bars.count + 1u;
    front_statistics.bars.count = (uint16)(count);
    front_prepare_bar_scale();
    labels = front_statistics.labels;
    front_font.bank = 253u;
    width = front_text_width_native(labels[9]);
    front_statistics.caption_x[0] = (uint32)(46u);
    front_statistics.value_x = (uint32)(width + 46u);
}

void front_draw_mission_statistics(void)
{
    uint32 width, rank, x;
    const char *format;
    sint32 seconds, minutes, hours;
    char line[104];
    const char *const *labels;
    const char *caption;
    FUNCTION_MARKER(0x800B45D8, "FRONT.OVL");
    labels = front_statistics.labels;
    front_font.bank = 253u;
    front_draw_colored_text_native(labels[12], 46u, 95u, 0x404040u);
    labels = front_statistics.labels;
    width = front_text_width_native(labels[12]);
    rank = r_u32(0x800FB21Cu);
    caption = front_statistics_rank_text[rank];
    front_draw_text_native(caption, width + 50u, 95u, 0x404040u, 1);
    labels = front_statistics.labels;
    x = (uint32)front_statistics.caption_x[0];
    front_draw_colored_text_native(labels[9], x, 120u, 0x404040u);
    seconds = (sint32)mission_stats.ticks / 300;
    minutes = seconds / 60;
    hours = minutes / 60;
    sprintf(line, " : %d%d:%d%d:%d%d", hours / 10, hours % 10, (minutes - hours * 60) / 10, minutes % 10, (seconds - minutes * 60) / 10, seconds % 10);
    x = (uint32)front_statistics.value_x;
    front_draw_colored_text_native(line, x, 120u, 0x404040u);
    if ((sint16)campaign_progress.current.chapter >= 2 && (sint16)campaign_progress.current.mission == 1) {
        labels = front_statistics.labels;
        format = labels[13];
        sprintf(line, format, front_settings.code);
        front_draw_colored_text_native(line, 46u, 152u, 0x404040u);
    }
    if ((uint32)front_statistics.visible == 1u)
        front_draw_bar_transitions(&front_statistics.bars);
}

uint32 front_initialize_database_audio(void)
{
    uint32 saved, position, sector, end_sector, sectors, database;
    CdlFILE file;
    FUNCTION_MARKER(0x800B4868, "FRONT.OVL");
    stream_init();
    saved = (uint32)(sint16)audio_settings.effects;
    audio_settings.effects = (uint16)(0u);
    front_database_audio.timer = 0u;
    front_database_audio.saved_effects = saved;
    if (CdSearchFile(&file, "\\INTRO.STX;1") != NULL) {
        position = (uint32)file.pos.minute | ((uint32)file.pos.second << 8) | ((uint32)file.pos.sector << 16) | ((uint32)file.pos.track << 24);
        w_u32(0x80110978u, position);
        sector = (uint32)system_cd_position_to_sector(&file.pos);
        w_u32(0x800FB800u, sector);
        end_sector = sector + (file.size >> 11);
        w_u32(0x800FB804u, end_sector);
        CdIntToPos((sint32)end_sector, (CdlLOC *)psx_addr(0x8011097Cu, sizeof(CdlLOC)));
        sectors = file.size >> 10;
        w_u32(0x80113210u, sectors);
        stream_request_position(0x80110978u, 1u, sectors);
    } else {
#ifndef NDEBUG
        printf("no xa file\n");
#endif
    }
    database = resource_load_sector_index("DATABASE.INF", "DATABASE.PAK");
    w_u32(0x800F708Cu, database);
    return database;
}

void front_update_database_audio_timer(void)
{
    uint32 value, timer, deadline;
    FUNCTION_MARKER(0x800B496C, "FRONT.OVL");
    if ((frame_buttons.pressed & 0x100u) != 0u) {
        value = front_database_audio.paused == 0u ? 1u : 0u;
        front_database_audio.paused = value;
        stream_control.paused = (uint32)(value);
    }
    if (front_database_audio.paused != 0u)
        return;
    if (stream_slots.active->state != 0u)
        return;
    timer = front_database_audio.timer;
    deadline = front_database_audio.deadline;
    front_database_audio.timer = timer + 1u;
    if (timer == deadline)
        front_database_audio.deadline = timer + 240u;
}

void front_free_database_audio(void)
{
    uint32 saved;
    FUNCTION_MARKER(0x800B4A08, "FRONT.OVL");
    stream_reset_all_queues();
    heap_free(r_u32(0x800F708Cu));
    saved = front_database_audio.saved_effects;
    audio_settings.effects = (uint16)(saved);
}

void front_select_database_mission(void)
{
    sint32 selected;
    char name[16];
    FUNCTION_MARKER(0x800B4A4C, "FRONT.OVL");
    selected = (sint16)front_flow.selected_action - 30;
    sprintf(name, "0_%d.CW", selected);
    memcpy(campaign_progress.filename, name, strlen(name) + 1u);
    campaign_progress.current.chapter = (uint16)(0u);
    campaign_progress.current.mission = (uint16)((uint32)selected);
    w_u32(0x800BD424u, 1u);
    front_clear_menu_transition();
}

void front_initialize_database_mission_list(void)
{
    uint32 index, value;
    FUNCTION_MARKER(0x800B4ABC, "FRONT.OVL");
    value = cheat_enabled[1];
    if (value == 0u) {
        for (index = 0u; index < 6u; ++index)
            front_menu.action_state[5 - index] = (uint8)(1u);
        for (index = 0u; index < 6u; ++index) {
            value = campaign_progress.mission_flags[0][index + 1u];
            front_menu.action_state[index] = (uint8)(0u);
            if (value == 0u)
                break;
        }
    }
    for (index = 0u; index < 6u; ++index) {
        if (campaign_progress.mission_flags[0][index + 1u] == 0u) {
            front_flow.selected_action = (uint16)(index + 31u);
            break;
        }
    }
    front_reset_mission_briefing();
}

void front_draw_database_mission_list(void)
{
    uint32 selected, previous, asset, record, sectors;
    FUNCTION_MARKER(0x800B4B84, "FRONT.OVL");
    selected = (uint32)(sint32)(sint16)front_flow.selected_action - 31u;
    previous = r_u32(0x800F3168u);
    if (selected != previous) {
        w_u32(0x800F3168u, selected);
        asset = r_u32(0x800BDE54u + (selected << 2));
        record = r_u32(0x800F708Cu) + asset * 24u;
        sectors = r_u32(record + 20u);
        asset = r_u32(record + 28u);
        stream_request_segments(record + 16u, sectors, asset, &audio_settings.voice, 1, 0u, NULL);
    }
    front_font.bank = 253u;
    front_draw_colored_text(0x800F31A0u + selected * 2652u, 46u, 64u, 0x808080u);
    front_reset_text_emphasis();
    front_font.bank = 83u;
}

void front_database_mission_idle(void)
{
    FUNCTION_MARKER(0x800B4C90, "FRONT.OVL");
}

void front_link_campaign_node(FRONT_MAP_NODE *node)
{
    uint32 visits, level, maximum, type, first, second;
    FRONT_MAP_NODE *candidate, *neighbors[2];
    uint32 index, children, parent;
    FRONT_MAP_NODE *neighbor;
    FUNCTION_MARKER(0x800B4C98, "FRONT.OVL");
    if (node == NULL)
        return;
    visits = node->visits;
    if (visits == 0u)
        return;
    level = node->level;
    node->visits = (uint32)(visits + 1u);
    maximum = front_campaign_map.maximum_level;
    type = node->kind;
    if ((sint32)maximum < (sint32)level)
        front_campaign_map.maximum_level = (uint32)(level);
    first = front_map_data[type].next[0];
    if (first >= 90u)
        first -= 70u;
    second = front_map_data[type].next[1];
    if (second >= 90u)
        second -= 70u;
    neighbors[0] = NULL;
    if (first - 1u < 99u) {
        candidate = &front_map_nodes[first];
        if (candidate->visits != 0u)
            neighbors[0] = candidate;
        else if (type == 18u && front_map_nodes[26].visits != 0u)
            neighbors[0] = &front_map_nodes[26];
    }
    neighbors[1] = NULL;
    if (second - 1u < 99u) {
        candidate = &front_map_nodes[second];
        if (candidate->visits != 0u)
            neighbors[1] = candidate;
    }
    for (index = 0u; index < 2u; ++index) {
        neighbor = neighbors[index];
        node->child[index == 0u ? 1 : 0] = neighbor;
        if (neighbor != NULL) {
            children = neighbor->parent_count;
            for (parent = 0u; parent < children; ++parent) {
                if (neighbor->parents[parent] == node)
                    break;
            }
            if (parent == children) {
                neighbor->parents[children] = node;
                neighbor->parent_count = children + 1u;
            }
            level = node->level + 1u;
            maximum = neighbor->level;
            if ((sint32)maximum < (sint32)level)
                neighbor->level = (uint32)(level);
        }
    }
    front_link_campaign_node(neighbors[0]);
    front_link_campaign_node(neighbors[1]);
}
