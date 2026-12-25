#include "game_functions.h"
#include <stdlib.h>
#include <string.h>

void front_update_ship_comparison(void)
{
    uint32 state;
    uint32 selected;
    uint32 value;
    uint32 index;
    uint32 entry;
    uint32 sectors;
    uint32 asset;
    FUNCTION_MARKER(0x8009456C, "FRONT.OVL");
    state = front_preview.phase;
    selected = r_u32(0x800F6FA0);
    if (state == 1)
    {
        value = r_u32(0x800F6FC0) + 11;
        w_u32(0x800F6FC0, value);
        if ((sint32)value > 160)
            w_u32(0x800F6FC0, 160);
        value = r_u32(0x800F6FF8) + 11;
        w_u32(0x800F6FF8, value);
        if ((sint32)value > 160)
            w_u32(0x800F6FF8, 160);
        value = r_u32(0x800F6FC0);
        if (value == 160 && r_u32(0x800F6FF8) == value)
        {
            front_preview.phase = (uint32)(0);
            for (index = 0; index < 2; ++index)
            {
                value = r_u8(0x800BC4B4 + (selected << 1) + index);
                entry = r_u32(0x800F708C) + value * 24;
                sectors = r_u32(entry + 0x14);
                asset = r_u32(entry + 0x1C);
                stream_enqueue_segments(entry + 0x10, sectors, asset, &audio_settings.voice, 0, (const char *)psx_addr(0x8008690C, 1));
            }
        }
    }
    if ((sint16)front_flow.closing == 1 || front_preview.phase - 5 < 2)
    {
        value = r_u32(0x800F6FC0) - 12;
        w_u32(0x800F6FC0, value);
        if ((sint32)value < 0)
            w_u32(0x800F6FC0, 0);
        value = r_u32(0x800F6FF8) - 12;
        w_u32(0x800F6FF8, value);
        if ((sint32)value < 0)
            w_u32(0x800F6FF8, 0);
    }
    state = front_preview.phase;
    if (state < 2 || state - 2 < 2 || state - 5 < 2)
    {
        front_update_viewer_objects();
        camera_dispatch();
        if (r_s32(0x800F6F98) > 0)
            front_draw_viewer_objects();
    }
    front_font.bank = 83;
    front_draw_ship_statistics();
    front_draw_distance_scales();
    front_draw_viewer_backgrounds();
}

void front_free_preview_models(void)
{
    MODEL_RECORD *record;
    uint32 index = 0;
    uint32 address;
    FUNCTION_MARKER(0x80095A70, "FRONT.OVL");
    if ((sint32)front_preview.model_count > 0)
    {
        do
        {
            XASSERT(index < MODEL_CAPACITY);
            record = &model_table.records[index];
            heap_free(record->mesh - 12);
            if (record->collision)
                heap_free(record->collision->reservation);
            ++index;
        } while ((sint32)index < (sint32)front_preview.model_count);
    }
    address = r_u32(0x800BC61C);
    front_preview.model_count = (uint32)(0);
    resource_free_bundle(address);
    address = model_table.heap_reservation;
    w_u32(0x800BC61C, 0);
    heap_free(address);
    heap_free(front_preview.bounds_reservation);
}

static uint32 front_ship_is_available(uint32 slot)
{
    uint32 index = r_u32(0x800F700C) + slot;
    sint32 stage = (sint16)campaign_progress.checkpoint.chapter;
    uint32 offset = index << 2;
    uint32 ship_stage = r_u8(0x800BC524 + offset);
    if ((sint32)ship_stage < stage)
        return 1;
    if ((sint32)ship_stage == stage && (sint32)r_u8(0x800BC525 + offset) < (sint16)campaign_progress.checkpoint.mission)
        return 1;
    if (!ship_stage && !r_u8(0x800BC525 + offset))
        return 1;
    if ((sint32)ship_stage == stage && (sint32)r_u8(0x800BC525 + offset) == (sint16)campaign_progress.checkpoint.mission &&
        !r_u8(0x800BC527 + offset))
        return 1;
    if (cheat_enabled[1] != 1)
        return 0;
    index = r_u32(0x800F700C) + slot;
    return r_u8(0x800BC524 + (index << 2)) < 20;
}

void front_select_ship_view(void)
{
    uint32 state;
    uint32 buttons;
    uint32 selected;
    uint32 model;
    uint32 object;
    FRONT_MODEL_BOUNDS *bounds;
    uint32 record;
    uint32 numerator;
    uint32 denominator;
    uint32 quotient;
    uint32 target;
    uint32 difference;
    uint32 step;
    uint32 magnitude;
    uint32 value;
    FUNCTION_MARKER(0x800947D4, "FRONT.OVL");
    state = front_preview.phase;
    if (state < 2 || state - 2 < 2)
    {
        buttons = frame_buttons.pressed;
        if (buttons & 0x8000)
        {
            front_preview.label_fade = (uint32)(10);
            front_preview.phase = (uint32)(5);
            stream_clear_queue();
        }
        else if ((buttons & 0x2000) || r_s32(0x8010D0D8) >= 13)
        {
            front_preview.label_fade = (uint32)(10);
            front_preview.phase = (uint32)(6);
            stream_clear_queue();
        }
    }
    state = front_preview.phase;
    if (state - 7 < 2)
    {
        if (r_s32(0x800F2D20) >= 10)
        {
            if (front_ship_is_available(0) && r_u32(0x800F2D20) != 11)
            {
                SsSetSerialVol(0, 0, 0);
                front_free_preview_models();
                selected = r_u32(0x800F700C);
                w_u32(0x8010D0D8, selected);
                w_u32(0x800F6FA0, selected);
                front_load_preview_models(0);
                value = front_preview.first_model;
                w_u32(0x800F6FDC, 0xFFFFFFFE);
                w_u32(0x800F6FA4, value);
                front_init_model_preview();
                disc_wait_stream();
                VSync(0);
                VSync(0);
                selected = r_u32(0x800F6FA0);
                object = r_u32(0x800F6F9C);
                model = r_u32(0x800F6FA4);
                value = r_u8(0x800BC526 + (selected << 2));
                w_u32(object + 0xA8, value);
                XASSERT(model < FRONT_MODEL_CAPACITY);
                bounds = &front_preview.bounds[model];
                numerator = bounds->depth * 250;
                denominator = bounds->half_extent << 2;
                if (!denominator || (numerator == 0x80000000 && denominator == 0xFFFFFFFF))
                    abort();
                quotient = (uint32)((sint32)numerator / (sint32)denominator);
                record = r_u32(0x800BC6D0) + selected * 1148;
                denominator = r_u32(record + 0x40);
                numerator = quotient << 13;
                if (!denominator || (numerator == 0x80000000 && denominator == 0xFFFFFFFF))
                    abort();
                target = (uint32)((sint32)numerator / (sint32)denominator);
                difference = target - r_u32(0x800F6FAC);
                w_u32(0x800F6FA8, 0);
                w_u32(0x800F6FB0, target);
                step = (uint32)((sint32)difference / 60);
                w_u32(0x800F6FB4, step);
                magnitude = (sint32)step < 0 ? 0 - step : step;
                if ((sint32)magnitude > 0)
                    sound_play_sample(8);
                if ((sint16)front_flow.closing != 1)
                {
                    bounds = &front_preview.bounds[model];
                    value = (uint32)bounds->spin_step;
                    w_u32(0x800F6F98, 8);
                    w_u32(0x800F6FA8, value);
                }
                front_preview.label_fade = (uint32)(9);
                w_u16(0x800FB828, 9);
                value = r_u32(0x800F6FCC);
                front_preview.phase = (uint32)(1);
                w_u8(0x800FB942, 0);
                w_u8(0x800FB941, 0);
                w_u8(0x800FB940, 0);
                w_u32(0x800F7010, 0);
                w_u32(0x800F6FC0, 0);
                w_u16(0x800FB838, 0xFFFF);
                w_u16(0x800FB848, 0xFFFF);
                w_u32(0x800F6FC4, value + 60);
            }
            else
            {
                value = r_u32(0x800F700C) + r_u32(0x800F7010);
                w_u32(0x800F700C, value);
                if ((sint32)value >= 13)
                    w_u32(0x800F700C, 0);
                value = r_u32(0x800F700C);
                if ((sint32)value < 0)
                    w_u32(0x800F700C, 12);
            }
            w_u32(0x800F2D20, 0);
        }
        value = r_u32(0x800F2D20) + 1;
        w_u32(0x800F2D20, value);
    }
    else if ((sint16)front_flow.closing == 1 || state - 5 < 2)
    {
        value = r_u32(0x800F6F98) - 1;
        w_u32(0x800F6F98, value);
        if (value == 0xFFFFFFF6)
        {
            if (state == 5)
            {
                front_preview.phase = (uint32)(7);
                w_u32(0x800F7010, 0xFFFFFFFF);
            }
            if (front_preview.phase == 6)
            {
                front_preview.phase = (uint32)(8);
                w_u32(0x800F7010, 1);
            }
            w_u32(0x800F2D20, 11);
        }
    }
    else
    {
        value = r_u32(0x800F6F98);
        if ((sint32)value < 8)
            w_u32(0x800F6F98, value + 1);
    }
    if ((sint16)front_flow.closing == 1)
        front_preview.reuse_configuration = (uint8)(0);
}

void front_select_ship_comparison(void)
{
    uint32 state;
    uint32 buttons;
    uint32 selected;
    uint32 loaded = 0;
    uint32 value;
    uint32 slot;
    uint32 offset;
    uint32 model;
    uint32 object;
    FRONT_MODEL_BOUNDS *bounds;
    uint32 record;
    uint32 numerator;
    uint32 denominator;
    uint32 quotient;
    uint32 target;
    uint32 difference;
    uint32 step;
    uint32 magnitude;
    uint32 count;
    FUNCTION_MARKER(0x80094D94, "FRONT.OVL");
    state = front_preview.phase;
    if (state < 2 || state - 2 < 2)
    {
        buttons = frame_buttons.pressed;
        if (buttons & 0x8000)
        {
            front_preview.label_fade = (uint32)(10);
            front_preview.phase = (uint32)(5);
            stream_clear_queue();
        }
        else if ((buttons & 0x2000) || r_s32(0x8010D0D8) < 13)
        {
            front_preview.label_fade = (uint32)(10);
            front_preview.phase = (uint32)(6);
            stream_clear_queue();
        }
    }
    state = front_preview.phase;
    if (state - 7 < 2)
    {
        if (r_s32(0x800F2D24) >= 10)
        {
            w_u16(0x800FB828, 0xFFFF);
            w_u16(0x800FB838, 0xFFFF);
            w_u16(0x800FB848, 0xFFFF);
            if (front_ship_is_available(0) && r_u32(0x800F2D24) != 11)
            {
                selected = r_u32(0x800F700C);
                w_u32(0x8010D0D8, selected);
                w_u32(0x800F6FA0, selected);
                w_u32(0x800F6FD8, selected + 1);
                loaded = 1;
                front_free_preview_models();
                front_load_preview_models(0);
                value = front_preview.first_model;
                w_u16(0x800FB838, 9);
                w_u32(0x800F6FA4, value);
            }
            if (front_ship_is_available(1) && r_u32(0x800F2D24) != 11)
            {
                selected = r_u32(0x800F700C);
                w_u32(0x8010D0D8, selected);
                w_u32(0x800F6FD8, selected + 1);
                if (!loaded)
                {
                    w_u32(0x800F6FA0, selected);
                    w_u32(0x800F6FA4, 0xFFFFFFFF);
                    front_free_preview_models();
                    front_load_preview_models(1);
                    value = front_preview.first_model;
                }
                else
                    value = front_load_slot_bundle(1);
                w_u32(0x800F6FDC, value);
                w_u16(0x800FB848, 9);
                loaded = 1;
            }
            if (!loaded)
            {
                value = r_u32(0x800F700C);
                if ((sint32)value < 13)
                    value = 13;
                else
                    value += r_u32(0x800F7010) << 1;
                w_u32(0x800F700C, value);
                count = r_u32(0x800BC6C8);
                value = r_u32(0x800F700C);
                if ((sint32)value >= (sint32)(count - 1))
                    w_u32(0x800F700C, 13);
                value = r_u32(0x800F700C);
                if ((sint32)value < 13)
                    w_u32(0x800F700C, count - 2);
            }
            else
            {
                front_init_model_preview();
                disc_wait_stream();
                VSync(0);
                VSync(0);
                for (slot = 0; slot < 2; ++slot)
                {
                    offset = slot * 56;
                    model = r_u32(0x800F6FA4 + offset);
                    if ((sint32)model >= 0)
                    {
                        selected = r_u32(0x800F6FA0 + offset);
                        object = r_u32(0x800F6F9C + offset);
                        value = r_u8(0x800BC526 + (selected << 2));
                        w_u32(object + 0xA8, value);
                        XASSERT(model < FRONT_MODEL_CAPACITY);
                        bounds = &front_preview.bounds[model];
                        numerator = bounds->depth * 250;
                        denominator = bounds->half_extent << 2;
                        if (!denominator || (numerator == 0x80000000 && denominator == 0xFFFFFFFF))
                            abort();
                        quotient = (uint32)((sint32)numerator / (sint32)denominator);
                        record = r_u32(0x800BC6D0) + selected * 1148;
                        denominator = r_u32(record + 0x40);
                        numerator = quotient << 13;
                        if (!denominator || (numerator == 0x80000000 && denominator == 0xFFFFFFFF))
                            abort();
                        target = (uint32)((sint32)numerator / (sint32)denominator);
                        difference = target - r_u32(0x800F6FAC + offset);
                        w_u32(0x800F6FA8 + offset, 0);
                        w_u32(0x800F6FB0 + offset, target);
                        step = (uint32)((sint32)difference / 60);
                        w_u32(0x800F6FB4 + offset, step);
                        w_u8(0x800F6FCA + offset, 255);
                        w_u8(0x800F6FC9 + offset, 255);
                        value = r_u32(0x800F6FB4 + offset);
                        w_u8(0x800F6FC8 + offset, 255);
                        magnitude = (sint32)value < 0 ? 0 - value : value;
                        if ((sint32)magnitude > 0)
                            sound_play_sample(8);
                        if ((sint16)front_flow.closing != 1)
                        {
                            bounds = &front_preview.bounds[model];
                            value = (uint32)bounds->spin_step;
                            w_u32(0x800F6FA8 + offset, value);
                            w_u32(0x800F6F98, 0);
                        }
                        selected = r_u32(0x8010D0D8) + slot;
                        record = r_u32(0x800BC6D0) + selected * 1148;
                        bounds = &front_preview.bounds[model];
                        value = (uint32)bounds->radius;
                        w_u32(record + 0x30, value);
                    }
                    w_u32(0x800F6FC0 + offset, 0);
                    w_u32(0x800F6FC4 + offset, 160);
                }
                w_u32(0x800F6FCC, 100);
                w_u32(0x800F6FD0, 185);
                w_u32(0x800F7004, 540);
                w_u32(0x800F7008, 310);
                front_preview.phase = (uint32)(1);
                front_preview.label_fade = (uint32)(9);
                w_u8(0x800FB942, 0);
                w_u8(0x800FB941, 0);
                w_u8(0x800FB940, 0);
                w_u32(0x800F7010, 0);
            }
            w_u32(0x800F2D24, 0);
        }
        value = r_u32(0x800F2D24) + 1;
        w_u32(0x800F2D24, value);
    }
    else if ((sint16)front_flow.closing == 1 || state - 5 < 2)
    {
        value = r_u32(0x800F6F98) - 1;
        w_u32(0x800F6F98, value);
        if (value == 0xFFFFFFF6)
        {
            if (state == 5)
            {
                front_preview.phase = (uint32)(7);
                w_u32(0x800F7010, 0xFFFFFFFF);
            }
            if (front_preview.phase == 6)
            {
                front_preview.phase = (uint32)(8);
                w_u32(0x800F7010, 1);
            }
            w_u32(0x800F2D24, 11);
        }
    }
    else
    {
        value = r_u32(0x800F6F98);
        if ((sint32)value < 8)
            w_u32(0x800F6F98, value + 1);
    }
    if ((sint16)front_flow.closing == 1)
        front_preview.reuse_configuration = (uint8)(0);
}

uint32 front_request_next_ship(void)
{
    FUNCTION_MARKER(0x80095B48, "FRONT.OVL");
    w_u32(0x800F7010, 1);
    front_preview.reuse_configuration = (uint8)(1);
    return 1;
}

uint32 front_request_previous_ship(void)
{
    FUNCTION_MARKER(0x80095B68, "FRONT.OVL");
    w_u32(0x800F7010, 0xFFFFFFFF);
    front_preview.reuse_configuration = (uint8)(1);
    return 1;
}

void front_update_ship_screen(void)
{
    uint32 state;
    uint32 slot;
    uint32 component;
    uint32 offset;
    uint32 value;
    uint32 step;
    uint32 target;
    FUNCTION_MARKER(0x8009565C, "FRONT.OVL");
    if ((sint16)front_flow.closing)
        front_preview.label_fade = (uint32)(11);
    else
    {
        state = front_preview.label_fade;
        if (state == 9)
        {
            for (slot = 0; slot < 3; ++slot)
            {
                offset = slot << 4;
                if (r_s16(0x800FB828 + offset) == -1)
                    continue;
                for (component = 0; component < 3; ++component)
                {
                    value = r_u8(0x800FB830 + offset + component);
                    step = r_u8(0x800FB82D + offset + component);
                    target = r_u8(0x800FB82A + offset + component);
                    value += step;
                    w_u8(0x800FB830 + offset + component, value > target ? target : value);
                }
            }
            if (r_u16(0x800FB830) == r_u16(0x800FB82A) &&
                r_u8(0x800FB832) == r_u8(0x800FB82C))
                front_preview.label_fade = (uint32)(11);
        }
        else if (state == 10)
        {
            for (slot = 0; slot < 3; ++slot)
            {
                offset = slot << 4;
                if (r_s16(0x800FB828 + offset) == -1)
                    continue;
                for (component = 0; component < 3; ++component)
                {
                    value = r_u8(0x800FB830 + offset + component);
                    step = r_u8(0x800FB82D + offset + component);
                    value -= step;
                    w_u8(0x800FB830 + offset + component, (sint32)value < 0 ? 0 : value);
                }
            }
        }
    }
    if (r_s32(0x800F700C) < 13)
        front_update_ship_view();
    else
        front_update_ship_comparison();
    if ((sint16)front_flow.selected_action == 31)
        front_select_ship_view();
    else
        front_select_ship_comparison();
    front_draw_viewer_controls();
    state = front_preview.phase;
    front_draw_previous_ship_arrow(90, 364, state == 7 || state == 5);
    state = front_preview.phase;
    front_draw_next_ship_arrow(158, 364, state == 8 || state == 6);
}

void front_free_cached_text(void)
{
    uint32 first;
    FUNCTION_MARKER(0x800B6588, "FRONT.OVL");
    first = r_u32(0x8010D0F8);
    w_u32(0x8010D110, 0);
    w_u32(0x8010D108, 0);
    w_u32(0x8010D10C, 0);
    w_u32(0x8010D104, 0);
    heap_free(first);
    heap_free(r_u32(0x8010D0FC));
    heap_free(r_u32(0x8010D114));
}

uint32 front_close_ship_screen(void)
{
    FUNCTION_MARKER(0x80095B88, "FRONT.OVL");
    front_free_cached_text();
    front_flow.accept_enabled = (uint16)(1);
    front_preview.reuse_configuration = (uint8)(0);
    object_update_all();
    object_initialize_pool();
    front_free_preview_models();
    heap_free(r_u32(0x800BC6D0));
    w_u32(0x800BC6D0, 0);
    front_configure_background_light(0, 320, 240, 0, 9);
    front_configure_background_light(1, 40, 40, 0x105010, 9);
    front_configure_background_light(2, 600, 440, 0x501010, 9);
    return stream_clear_queue();
}

void front_draw_viewer_controls(void)
{
    uint32 index;
    uint32 angle;
    uint32 state;
    uint32 speed;
    uint32 phase;
    uint32 history[4];
    FUNCTION_MARKER(0x800ADD68, "FRONT.OVL");
    for (index = 0; index < 4; ++index)
    {
        angle = r_u32(0x800FB7B8 + index * 4);
        front_draw_control_segment(50, 380, angle, 1);
        angle = r_u32(0x800FB7B8 + index * 4);
        front_draw_control_segment(50, 380, angle + 2048, 1);
    }
    angle = r_u32(0x800FB7C8);
    front_draw_control_segment(50, 380, angle, 0);
    angle = r_u32(0x800FB7C8);
    front_draw_control_segment(50, 380, angle + 2048, 0);
    state = stream_control.state;
    if (state == 6 || state == 2)
    {
        speed = r_u32(0x800FB7B4);
        if ((sint32)speed < 70)
            w_u32(0x800FB7B4, speed + 1);
    }
    else
    {
        speed = r_u32(0x800FB7B4);
        if ((sint32)speed > 0)
            w_u32(0x800FB7B4, speed - 1);
    }
    phase = r_u32(0x800FB7B0);
    speed = r_u32(0x800FB7B4);
    for (index = 0; index < 4; ++index)
        history[index] = r_u32(0x800FB7BC + index * 4);
    phase += speed;
    w_u32(0x800FB7B0, phase);
    for (index = 0; index < 4; ++index)
        w_u32(0x800FB7B8 + index * 4, history[index]);
    w_u32(0x800FB7C8, phase);
}

void front_draw_control_segment(uint32 x, uint32 y, uint32 angle, uint32 trail)
{
    uint32 packet;
    uint32 width;
    uint32 height;
    uint32 depth;
    uint32 cosine;
    uint32 sine;
    uint32 px[4];
    uint32 py[4];
    uint32 vertex_x[4];
    uint32 vertex_y[4];
    uint32 index;
    uint32 sum;
    uint32 difference;
    uint32 shift;
    uint32 value;
    uint32 table;
    uint16 page;
    uint16 clut;
    FUNCTION_MARKER(0x800ADEC8, "FRONT.OVL");
    packet = r_u32(0x801132B8);
    width = (uint32)texture_atlas[479].advance;
    height = (uint32)texture_atlas[479].height;
    depth = (uint32)texture_atlas[479].depth;
    px[0] = 0;
    px[1] = 0 - width;
    px[2] = 0;
    px[3] = 0 - width;
    py[0] = 0xFFFFFFE0;
    py[1] = 0xFFFFFFE0;
    py[2] = height - 32;
    py[3] = height - 32;
    shift = (2 - depth) & 31;
    w_u8(packet + 3, 9);
    w_u8(packet + 7, 0x2C);
    w_u8(packet + 4, trail ? 8 : 24);
    w_u8(packet + 5, trail ? 16 : 48);
    w_u8(packet + 6, trail ? 16 : 48);
    cosine = (uint32)rcos((sint32)angle);
    sine = (uint32)rsin((sint32)angle);
    for (index = 0; index < 4; ++index)
    {
        sum = py[index] * cosine + px[index] * sine;
        difference = px[index] * cosine - py[index] * sine;
        vertex_x[index] = x - (uint32)((sint32)sum >> 12);
        vertex_y[index] = y + (uint32)((sint32)difference >> 12);
    }
    w_u16(packet + 8, vertex_x[0]);
    w_u16(packet + 10, vertex_y[0]);
    w_u16(packet + 16, vertex_x[1]);
    w_u16(packet + 24, vertex_x[2]);
    w_u16(packet + 26, vertex_y[2]);
    w_u16(packet + 32, vertex_x[3]);
    w_u16(packet + 34, vertex_y[3]);
    w_u16(packet + 18, vertex_y[1]);
    page = GetTPage((sint32)depth, 1, texture_atlas[479].x, texture_atlas[479].y);
    w_u16(packet + 22, page);
    clut = GetClut(texture_atlas[479].clut_x, texture_atlas[479].clut_y);
    value = r_u8(packet + 7);
    w_u16(packet + 14, clut);
    w_u8(packet + 7, value | 2);
    value = (uint16)texture_atlas[479].x;
    w_u8(packet + 12, (value & 63) << shift);
    w_u8(packet + 13, (uint16)texture_atlas[479].y);
    value = r_u8(packet + 12);
    width = (uint32)texture_atlas[479].width;
    w_u8(packet + 28, value);
    value = r_u8(packet + 12);
    value += width << shift;
    height = r_u8(packet + 13);
    w_u8(packet + 20, value - 1);
    value = r_u8(packet + 13);
    w_u8(packet + 21, height);
    height = (uint8)texture_atlas[479].height;
    w_u8(packet + 29, value + height - 1);
    value = r_u8(packet + 20);
    height = r_u8(packet + 29);
    w_u8(packet + 36, value);
    w_u8(packet + 37, height);
    table = r_u32(0x801132BC) + 4;
    AddPrim(psx_addr(table, 4), psx_addr(packet, 40));
    w_u32(0x801132B8, packet + 40);
}

static void front_draw_ship_arrow(uint32 x, uint32 y, uint32 active, uint32 phase_address, uint32 reverse)
{
    uint32 phase;
    sint32 height;
    sint32 period;
    uint32 packet;
    uint32 depth;
    uint32 width;
    uint32 shift;
    uint32 strip;
    uint32 bytes;
    uint32 edge_x;
    uint32 edge_y;
    uint32 saved_x;
    uint32 saved_y;
    uint32 value;
    uint32 texture_width;
    uint32 red;
    uint32 cyan;
    uint32 table;
    uint32 x1;
    uint32 y1;
    uint32 x2;
    uint32 y2;
    uint32 x3;
    uint32 y3;
    uint32 u1;
    uint32 v1;
    uint32 u2;
    uint32 v2;
    uint32 u3;
    uint32 v3;
    uint16 page;
    uint16 clut;
    height = texture_atlas[482].advance;
    phase = r_u32(phase_address) + active;
    period = (sint16)(height / 3);
    if (!period || (phase == 0x80000000 && period == -1))
        abort();
    phase = (uint32)((sint32)phase % period);
    packet = r_u32(0x801132B8);
    depth = (uint32)texture_atlas[482].depth;
    width = (uint32)(height >> 2);
    w_u32(phase_address, phase);
    shift = (2 - depth) & 31;
    red = active == 1 ? 64 : 32;
    cyan = active == 1 ? 128 : 64;
    for (strip = 0; strip < 3; ++strip)
    {
        if (strip < 2)
        {
            bytes = 52;
            SetPolyGT4((POLY_GT4 *)psx_addr(packet, 52));
            if (!strip)
            {
                w_u8(packet + 4, 0);
                w_u8(packet + 5, 0);
                w_u8(packet + 6, 0);
                w_u8(packet + 28, 0);
                w_u8(packet + 29, 0);
                w_u8(packet + 30, 0);
                w_u8(packet + 16, red);
                w_u8(packet + 17, cyan);
                w_u8(packet + 18, cyan);
                w_u8(packet + 40, red);
                w_u8(packet + 41, cyan);
                w_u8(packet + 42, cyan);
            }
            else
            {
                w_u8(packet + 16, 0);
                w_u8(packet + 17, 0);
                w_u8(packet + 18, 0);
                w_u8(packet + 40, 0);
                w_u8(packet + 41, 0);
                w_u8(packet + 42, 0);
                w_u8(packet + 4, red);
                w_u8(packet + 5, cyan);
                w_u8(packet + 6, cyan);
                w_u8(packet + 28, red);
                w_u8(packet + 29, cyan);
                w_u8(packet + 30, cyan);
            }
            x1 = 20; y1 = 22; x2 = 32; y2 = 34; x3 = 44; y3 = 46;
            u1 = 24; v1 = 25; u2 = 36; v2 = 37; u3 = 48; v3 = 49;
            edge_x = strip ? x + width + width : x;
        }
        else
        {
            bytes = 40;
            SetPolyFT4((POLY_FT4 *)psx_addr(packet, 40));
            w_u8(packet + 4, red);
            w_u8(packet + 5, cyan);
            w_u8(packet + 6, cyan);
            x1 = 16; y1 = 18; x2 = 24; y2 = 26; x3 = 32; y3 = 34;
            u1 = 20; v1 = 21; u2 = 28; v2 = 29; u3 = 36; v3 = 37;
            edge_x = x + width;
        }
        w_u16(packet + 8, edge_x);
        edge_x = r_u16(packet + 8);
        w_u16(packet + 10, y);
        saved_y = r_u16(packet + 10);
        saved_x = r_u16(packet + 8);
        edge_x += width;
        if (strip == 1)
            --edge_x;
        w_u16(packet + x1, edge_x);
        edge_y = r_u16(packet + 10);
        w_u16(packet + y1, saved_y);
        w_u16(packet + x2, saved_x);
        value = (uint16)texture_atlas[482].height;
        edge_y += value - 1;
        edge_x = r_u16(packet + x1);
        w_u16(packet + y2, edge_y);
        edge_y = r_u16(packet + y2);
        w_u16(packet + x3, edge_x);
        w_u16(packet + y3, edge_y);
        page = GetTPage((sint32)depth, 1, texture_atlas[482].x, texture_atlas[482].y);
        w_u16(packet + (strip < 2 ? 26 : 22), page);
        clut = GetClut(texture_atlas[482].clut_x, texture_atlas[482].clut_y);
        w_u16(packet + 14, clut);
        if ((!reverse && strip == 1) || (reverse && strip == 0))
        {
            texture_width = (uint32)(texture_atlas[482].advance / 3);
            value = (uint16)texture_atlas[482].x;
            phase = r_u32(phase_address);
            value = ((value & 63) << shift) + phase + width + width - texture_width;
        }
        else
        {
            value = (uint16)texture_atlas[482].x;
            phase = r_u32(phase_address);
            value = ((value & 63) << shift) + phase;
            if (strip == 2)
                value += width - (reverse ? 1 : 0);
        }
        if (!reverse)
        {
            w_u8(packet + 12, value);
            value = (uint16)texture_atlas[482].y;
            saved_x = r_u8(packet + 12);
            w_u8(packet + 13, value);
            value = r_u8(packet + 12);
            saved_y = r_u8(packet + 13);
            w_u8(packet + u2, saved_x);
            value += width - (strip == 1 ? 1 : 0);
            w_u8(packet + u1, value);
            w_u8(packet + v1, saved_y);
        }
        else
        {
            w_u8(packet + u1, value);
            if (strip == 1)
            {
                value = (uint16)texture_atlas[482].y;
                w_u8(packet + 13, value);
                value = r_u8(packet + u1);
                value += width - 1;
            }
            else
            {
                value = r_u8(packet + u1);
                saved_y = (uint16)texture_atlas[482].y;
                value += width + (strip == 2 ? 1 : 0);
                w_u8(packet + 13, saved_y);
            }
            w_u8(packet + 12, value);
            saved_y = r_u8(packet + 13);
            saved_x = r_u8(packet + 12);
            w_u8(packet + v1, saved_y);
            w_u8(packet + u2, saved_x);
        }
        height = (uint8)texture_atlas[482].height;
        value = r_u8(packet + u1);
        w_u8(packet + u3, value);
        value = r_u8(packet + 13);
        w_u8(packet + v2, value + (uint32)height - 1);
        value = r_u8(packet + 7);
        saved_y = r_u8(packet + v2);
        w_u8(packet + 7, value | 2);
        w_u8(packet + v3, saved_y);
        table = r_u32(0x801132BC);
        AddPrim(psx_addr(table, 4), psx_addr(packet, bytes));
        packet += bytes;
        w_u32(0x801132B8, packet);
    }
}

void front_draw_previous_ship_arrow(uint32 x, uint32 y, uint32 active)
{
    FUNCTION_MARKER(0x80095D90, "FRONT.OVL");
    front_draw_ship_arrow(x, y, active, 0x800F2D2C, 0);
}

void front_draw_next_ship_arrow(uint32 x, uint32 y, uint32 active)
{
    FUNCTION_MARKER(0x800962AC, "FRONT.OVL");
    front_draw_ship_arrow(x, y, active, 0x800F2D30, 1);
}

void front_parse_campaign_filename(const char *text)
{
    char filename[24];
    char *separator;
    char *mission;
    sint32 value;
    FUNCTION_MARKER(0x8009A354, "FRONT.OVL");
    strcpy(filename, text);
    campaign_progress.next.chapter = (uint16)(0);
    campaign_progress.current.chapter = (uint16)(0);
    campaign_progress.next.mission = (uint16)(0);
    campaign_progress.current.mission = (uint16)(0);
    separator = strchr(filename, '_');
    if (separator)
    {
        *separator = 0;
        value = atoi(filename);
        mission = separator + 1;
        campaign_progress.next.chapter = (uint16)((uint32)value);
        campaign_progress.current.chapter = (uint16)((uint32)value);
        separator = strchr(mission, '.');
        if (separator)
        {
            *separator = 0;
            value = atoi(mission);
            campaign_progress.next.mission = (uint16)((uint32)value);
            campaign_progress.current.mission = (uint16)((uint32)value);
        }
    }
    if (campaign_progress.current.chapter >= 19)
    {
        campaign_progress.next.chapter = (uint16)(0);
        campaign_progress.current.chapter = (uint16)(0);
    }
    if (campaign_progress.current.mission >= 7)
    {
        campaign_progress.next.mission = (uint16)(0);
        campaign_progress.current.mission = (uint16)(0);
    }
}

void front_screen_slide_idle(void)
{
    FUNCTION_MARKER(0x8009BDC0, "FRONT.OVL");
    /* Original function only returns */
}

uint32 front_wait_event_bank_a(void)
{
    FUNCTION_MARKER(0x8009D0C8, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 2;
}

uint32 front_wait_event_bank_a_secondary(void)
{
    FUNCTION_MARKER(0x8009D14C, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 2;
}

uint32 front_wait_event_bank_b(void)
{
    FUNCTION_MARKER(0x8009D1D0, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 2;
}

uint32 front_poll_event_bank_b(void)
{
    FUNCTION_MARKER(0x8009D25C, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 0;
}

uint32 front_poll_event_bank_a(void)
{
    FUNCTION_MARKER(0x8009D2B4, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 0;
}

uint32 front_query_card_state(uint32 port)
{
    FUNCTION_MARKER(0x8009D548, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 2;
}

uint32 front_wait_card_check_event(void)
{
    FUNCTION_MARKER(0x8009D624, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 2;
}

uint32 front_request_card_load(uint32 port)
{
    FUNCTION_MARKER(0x8009D6A8, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 0;
}

uint32 front_refresh_card_status(uint32 port)
{
    FUNCTION_MARKER(0x8009D304, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    w_u8(0x800F2D8C + port, 2);
    w_u8(0x800F2D8A + port, 0);
    return 1;
}

uint32 front_erase_card(sint32 channel)
{
    FUNCTION_MARKER(0x8009D460, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 0;
}

void front_encode_card_title(const char *text, uint8 *encoded)
{
    uint32 lead = 0;
    uint32 trail = 0;
    uint32 character;
    FUNCTION_MARKER(0x8009D6E4, "FRONT.OVL");
    character = (uint8)*text;
    while (character)
    {
        if ((character >= 'A' && character <= 'Z') || (character >= '0' && character <= '9'))
        {
            trail = character + 31;
            lead = 0x82;
        }
        else if (character >= 'a' && character <= 'z')
        {
            trail = (uint8)*text + 32;
            lead = 0x82;
        }
        else if (character == ' ' || character == ':')
        {
            trail = character == ' ' ? 0x40 : 0x46;
            lead = 0x81;
        }
        encoded[0] = (uint8)lead;
        encoded[1] = (uint8)trail;
        encoded += 2;
        character = (uint8)*++text;
    }
    encoded[0] = 0;
    encoded[1] = 0;
}
