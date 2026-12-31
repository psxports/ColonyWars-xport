#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static void game_finish_demo_input(void);

CONTROLLER_STATE pads;
DEMO_INPUT demo_input;
static CONTROLLER_PACKET port_packets[PAD_PORT_COUNT];
static CONTROLLER_COMMAND port_commands[PAD_PORT_COUNT];

typedef char controller_packet_size_check[sizeof(CONTROLLER_PACKET) == 32 ? 1 : -1];
typedef char controller_bindings_size_check[sizeof(CONTROLLER_BINDINGS) == 48 ? 1 : -1];

static const CONTROLLER_BINDINGS default_profiles[PAD_PROFILE_COUNT] = {
    {{0x8000, 0x2000, 0x1000, 0x4000, 1, 2, 4, 8, 128, 64, 16, 32, 1, 2, 0}, {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},                     0},
    {{0, 0, 0, 0, 0x8000, 0x2000, 2, 8, 16, 128, 32, 64, 0x5000, 0x5000, 0}, {{2, 127, 16, 127}, {1, 127, 16, 127}, {0, 127, 16, 127}, {0, 127, 16, 127}}, 0},
    {{0, 0, 0, 0, 1, 2, 4, 8, 32, 64, 16, 128, 1, 2, 0},                     {{0, 127, 25, 127}, {0, 127, 25, 127}, {2, 127, 25, 127}, {1, 127, 25, 127}}, 0},
};

sint32 pad_init_profiles(void)
{
    FUNCTION_MARKER(0x80029EE4, "SLUS_005.43");
    memcpy(pads.profiles, default_profiles, sizeof(pads.profiles));
    return 255;
}

static CONTROLLER_BINDINGS *pad_find_profile(uint8 type)
{
    static const uint8 device_types[PAD_DEVICE_COUNT] = {'A', 'S', 's'};
    uint32 profile_idx;
    for (profile_idx = 0; profile_idx < PAD_DEVICE_COUNT; ++profile_idx)
    {
        if (device_types[profile_idx] == type)
            return &pads.profiles[profile_idx];
    }
    return NULL;
}

void pad_init_state(void)
{
    pads.prev_type = 0xFF;
    demo_input.mode = 1;
}

sint32 pad_init_ports(void)
{
    sint32 initial_buttons;
    FUNCTION_MARKER(0x8002A340, "SLUS_005.43");
    memset(pads.command, 0, sizeof(pads.command));
    memset(port_commands, 0, sizeof(port_commands));
    ExitCriticalSection();
    ChangeClearPAD(0);
    InitPADNative((uint8 *)&port_packets[0], sizeof(port_packets[0]), (uint8 *)&port_packets[1], sizeof(port_packets[1]));
    memset(pads.output, 0, sizeof(pads.output));
    pads.command[0].type = 0x73;
    pads.command[0].enabled = 1;
    pads.command[1] = pads.command[0];
    port_commands[0] = pads.command[0];
    port_commands[1] = pads.command[0];
    StartPAD();
    ChangeClearPAD(0);
    frame_advance(1);
    initial_buttons = pad_update(0);
    pads.disconnected = 0;
    return initial_buttons;
}

static uint32 pad_set_axis(sint32 axis, sint32 deflection, uint32 pad)
{
    uint32 output_offset;
    uint32 positive_dir;
    uint32 negative_dir;
    FUNCTION_MARKER(0x8002A480, "SLUS_005.43");
    switch (axis)
    {
        case 1:
            negative_dir = CONTROL_PITCH_NEGATIVE;
            positive_dir = CONTROL_PITCH_POSITIVE;
            break;
        case 2:
            negative_dir = CONTROL_YAW_NEGATIVE;
            positive_dir = CONTROL_YAW_POSITIVE;
            break;
        case 3:
            negative_dir = CONTROL_ROLL_NEGATIVE;
            positive_dir = CONTROL_ROLL_POSITIVE;
            break;
        case 4:
            negative_dir = CONTROL_THRUST_NEGATIVE;
            positive_dir = CONTROL_THRUST_POSITIVE;
            break;
        default:
            return axis < 3 ? 1 : 4;
    }
    if (!deflection)
        return pad * 5;
    XASSERT(pad < PAD_PORT_COUNT);
    output_offset = pad * 21;
    if (deflection < 0)
        pads.output[pad].motion[negative_dir] = (uint8)(0u - deflection);
    else
        pads.output[pad].motion[positive_dir] = (uint8)deflection;
    return output_offset;
}

static sint32 pad_scale_axis(sint32 center, sint32 dead_zone, sint32 limit, uint32 sample)
{
    uint32 delta;
    uint32 negative_limit;
    sint32 divisor;
    sint32 numerator;
    FUNCTION_MARKER(0x8002A620, "SLUS_005.43");
    delta = (sample & 255) - center;
    if ((sint32)((sint32)delta < 0 ? 0 - delta : delta) < dead_zone)
        delta = 0;
    if ((sint32)delta > 0)
    {
        delta -= dead_zone;
        if (limit < (sint32)delta)
            delta = limit;
    }
    else if ((sint32)delta < 0)
    {
        negative_limit = 0 - (uint32)limit;
        delta += dead_zone;
        if ((sint32)delta < (sint32)negative_limit)
            delta = negative_limit;
    }
    numerator = delta << 7;
    if (limit == dead_zone)
        return numerator;
    divisor = (uint32)limit - (uint32)dead_zone;
    if (divisor == -1 && numerator == (sint32)0x80000000)
        trap(0x5D);
    return (sint32)((sint64)numerator / divisor);
}

static sint32 input_append_rec(uint32 raw_buttons)
{
    uint32 sample_idx;
    uint32 sample_count;
    FUNCTION_MARKER(0x80015534, "SLUS_005.43");
    sample_idx = (uint32)demo_input.sample_word_idx - DEMO_FIRST_WORD;
    demo_input.sample_word_idx = (uint16)(demo_input.sample_word_idx + 1);
    sample_count = demo_input.sample_count;
    if (sample_idx < demo_input.sample_capacity)
        demo_input.samples[sample_idx] = (uint16)raw_buttons;
    ++sample_count;
    demo_input.sample_count = sample_count;
    if (sample_count == DEMO_RECORD_COUNT)
        demo_input.finished = 1;
    return 1;
}

static uint32 input_next_rec(sint32 cancel)
{
    uint32 sample_idx;
    FUNCTION_MARKER(0x800154C8, "SLUS_005.43");
    if (cancel)
    {
        demo_input.finished = 1;
        return 0;
    }
    if ((sint32)demo_input.sample_count >= DEMO_PLAYBACK_COUNT)
    {
        demo_input.finished = 1;
        return 0;
    }
    sample_idx = (uint32)demo_input.sample_word_idx - DEMO_FIRST_WORD;
    demo_input.sample_count += 1;
    demo_input.sample_word_idx = (uint16)(demo_input.sample_word_idx + 1);
    return (sample_idx < demo_input.sample_capacity ? demo_input.samples[sample_idx] : 0);
}

static sint32 pad_update_replay(uint32 pad)
{
    uint32 sample = 0;
    uint32 device_type;
    uint32 buttons = 0;
    CONTROLLER_OUTPUT *output;
    uint32 prev_held;
    sint32 axis0;
    sint32 axis1;
    sint32 axis2;
    sint32 axis3;
    FUNCTION_MARKER(0x8002B124, "SLUS_005.43");
    XASSERT(pad < PAD_PORT_COUNT);
    if (demo_input.mode & 2)
    {
        uint32 live_sample = pads.cur[pad].buttons;
        uint32 live_type = pads.cur[pad].type;
        uint32 cancel_buttons = 0;
        if (live_type == 'S' || live_type == 's' || live_type == 'A')
            cancel_buttons = ~((live_sample & 255) << 8 | live_sample >> 8);
        sample = (uint16)input_next_rec((sint16)cancel_buttons);
        buttons = 0;
    }
    else if (demo_input.mode & 1)
    {
        sample = pads.cur[pad].buttons;
        input_append_rec(sample);
    }
    output = &pads.output[pad];
    output->held[CONTROL_CAMERA_CHORD1] = 0;
    output->held[CONTROL_CAMERA_CHORD0] = 0;
    output->motion[CONTROL_THRUST_NEGATIVE] = 0;
    output->motion[CONTROL_THRUST_POSITIVE] = 0;
    output->motion[CONTROL_ROLL_POSITIVE] = 0;
    output->motion[CONTROL_ROLL_NEGATIVE] = 0;
    output->motion[CONTROL_PITCH_POSITIVE] = 0;
    output->motion[CONTROL_PITCH_NEGATIVE] = 0;
    output->motion[CONTROL_YAW_POSITIVE] = 0;
    output->motion[CONTROL_YAW_NEGATIVE] = 0;
    if (demo_input.packet.status)
        return 0;
    device_type = demo_input.packet.type;
    if (device_type == 'S' || device_type == 's' || device_type == 'A')
        buttons = ~((sample & 255) << 8 | sample >> 8);
    if (buttons & demo_input.bindings.mask[0])
        output->motion[CONTROL_YAW_NEGATIVE] = 127;
    if (buttons & demo_input.bindings.mask[1])
        output->motion[CONTROL_YAW_POSITIVE] = 127;
    if (buttons & demo_input.bindings.mask[2])
        output->motion[CONTROL_PITCH_NEGATIVE] = 127;
    if (buttons & demo_input.bindings.mask[3])
        output->motion[CONTROL_PITCH_POSITIVE] = 127;
    if (buttons & demo_input.bindings.mask[4])
        output->motion[CONTROL_ROLL_NEGATIVE] = 127;
    if (buttons & demo_input.bindings.mask[5])
        output->motion[CONTROL_ROLL_POSITIVE] = 127;
    if (buttons & demo_input.bindings.mask[6])
        output->motion[CONTROL_THRUST_POSITIVE] = 127;
    if (buttons & demo_input.bindings.mask[7])
        output->motion[CONTROL_THRUST_NEGATIVE] = 127;
    if (buttons & demo_input.bindings.mask[8])
    {
        prev_held = output->held[CONTROL_NEXT_PRIMARY];
        output->held[CONTROL_NEXT_PRIMARY] = 127;
        output->pressed[CONTROL_NEXT_PRIMARY] = prev_held ^ 127;
    }
    else
    {
        output->pressed[CONTROL_NEXT_PRIMARY] = 0;
        output->held[CONTROL_NEXT_PRIMARY] = 0;
    }
    if (buttons & demo_input.bindings.mask[9])
    {
        prev_held = output->held[CONTROL_FIRE_PRIMARY];
        output->held[CONTROL_FIRE_PRIMARY] = 127;
        output->pressed[CONTROL_FIRE_PRIMARY] = prev_held ^ 127;
    }
    else
    {
        output->pressed[CONTROL_FIRE_PRIMARY] = 0;
        output->held[CONTROL_FIRE_PRIMARY] = 0;
    }
    if (buttons & demo_input.bindings.mask[10])
    {
        prev_held = output->held[CONTROL_NEXT_SECONDARY];
        output->held[CONTROL_NEXT_SECONDARY] = 127;
        output->pressed[CONTROL_NEXT_SECONDARY] = prev_held ^ 127;
    }
    else
    {
        output->pressed[CONTROL_NEXT_SECONDARY] = 0;
        output->held[CONTROL_NEXT_SECONDARY] = 0;
    }
    if (buttons & demo_input.bindings.mask[11])
    {
        prev_held = output->held[CONTROL_FIRE_SECONDARY];
        output->held[CONTROL_FIRE_SECONDARY] = 127;
        output->pressed[CONTROL_FIRE_SECONDARY] = prev_held ^ 127;
    }
    else
    {
        output->pressed[CONTROL_FIRE_SECONDARY] = 0;
        output->held[CONTROL_FIRE_SECONDARY] = 0;
    }
    if (buttons & demo_input.bindings.mask[12])
        output->held[CONTROL_CAMERA_CHORD0] = 127;
    if (buttons & demo_input.bindings.mask[13])
        output->held[CONTROL_CAMERA_CHORD1] = 127;
    if (buttons & demo_input.bindings.mask[14])
        output->aux_button = 127;
    device_type = demo_input.packet.type;
    if (device_type == 'S' || device_type == 's')
    {
        axis0 = pad_scale_axis(demo_input.bindings.axis[0].center, demo_input.bindings.axis[0].dead_zone, demo_input.bindings.axis[0].limit, demo_input.packet.axis[0]);
        axis1 = pad_scale_axis(demo_input.bindings.axis[1].center, demo_input.bindings.axis[1].dead_zone, demo_input.bindings.axis[1].limit, demo_input.packet.axis[1]);
        axis2 = pad_scale_axis(demo_input.bindings.axis[2].center, demo_input.bindings.axis[2].dead_zone, demo_input.bindings.axis[2].limit, demo_input.packet.axis[2]);
        axis3 = pad_scale_axis(demo_input.bindings.axis[3].center, demo_input.bindings.axis[3].dead_zone, demo_input.bindings.axis[3].limit, demo_input.packet.axis[3]);
        pad_set_axis(demo_input.bindings.axis[0].dir, axis0, pad);
        pad_set_axis(demo_input.bindings.axis[1].dir, axis1, pad);
        pad_set_axis(demo_input.bindings.axis[2].dir, axis2, pad);
        pad_set_axis(demo_input.bindings.axis[3].dir, axis3, pad);
    }
    return (sint16)buttons;
}

sint32 pad_update(uint32 pad)
{
    const CONTROLLER_PACKET *packet;
    CONTROLLER_OUTPUT *output;
    uint32 device_type;
    const CONTROLLER_BINDINGS *bindings;
    uint32 buttons = 0;
    uint32 prev_held;
    sint32 axis0;
    sint32 axis1;
    sint32 axis2;
    sint32 axis3;
    FUNCTION_MARKER(0x8002A6C8, "SLUS_005.43");
    XASSERT(pad < PAD_PORT_COUNT);
    if (port_packets[0].status)
        pads.disconnected = 1;
    pads.cur[0] = port_packets[0];
    pads.cur[1] = port_packets[1];
    port_commands[0] = pads.command[0];
    port_commands[1] = pads.command[1];

    packet = &pads.cur[pad];
    if (!packet->status && packet->buttons != 0xFFFF)
    {
        front_attract.idle_frames = 0;
        front_attract.cycle = 0;
    }
    if (demo_input.mode & 3)
        return pad_update_replay(pad);
    output = &pads.output[pad];
    output->motion[CONTROL_THRUST_NEGATIVE] = 0;
    output->motion[CONTROL_THRUST_POSITIVE] = 0;
    output->motion[CONTROL_ROLL_POSITIVE] = 0;
    output->motion[CONTROL_ROLL_NEGATIVE] = 0;
    output->motion[CONTROL_PITCH_POSITIVE] = 0;
    output->motion[CONTROL_PITCH_NEGATIVE] = 0;
    output->motion[CONTROL_YAW_POSITIVE] = 0;
    output->motion[CONTROL_YAW_NEGATIVE] = 0;
    if (packet->status)
        return 0;
    device_type = packet->type;
    if (device_type != pads.prev_type)
    {
        pads.prev_type = (uint8)device_type;
        pads.active = pad_find_profile(packet->type);
    }
    device_type = packet->type;
    if (device_type == 'S' || device_type == 's' || device_type == 'A')
    {
        buttons = ~((packet->buttons & 255u) << 8 | packet->buttons >> 8);
    }
    bindings = pads.active;
    if (!bindings)
        return (sint16)buttons;

    if (buttons & bindings->mask[0])
        output->motion[CONTROL_YAW_NEGATIVE] = 127;
    if (buttons & bindings->mask[1])
        output->motion[CONTROL_YAW_POSITIVE] = 127;
    if (buttons & bindings->mask[2])
        output->motion[CONTROL_PITCH_NEGATIVE] = 127;
    if (buttons & bindings->mask[3])
        output->motion[CONTROL_PITCH_POSITIVE] = 127;
    if (buttons & bindings->mask[4])
        output->motion[CONTROL_ROLL_NEGATIVE] = 127;
    if (buttons & bindings->mask[5])
        output->motion[CONTROL_ROLL_POSITIVE] = 127;
    if (buttons & bindings->mask[6])
        output->motion[CONTROL_THRUST_POSITIVE] = 127;
    if (buttons & bindings->mask[7])
        output->motion[CONTROL_THRUST_NEGATIVE] = 127;

    if (buttons & bindings->mask[8])
    {
        prev_held = output->held[CONTROL_NEXT_PRIMARY];
        output->held[CONTROL_NEXT_PRIMARY] = 127;
        output->pressed[CONTROL_NEXT_PRIMARY] = prev_held ^ 127;
    }
    else
    {
        output->pressed[CONTROL_NEXT_PRIMARY] = 0;
        output->held[CONTROL_NEXT_PRIMARY] = 0;
    }
    if (buttons & bindings->mask[9])
    {
        prev_held = output->held[CONTROL_FIRE_PRIMARY];
        output->held[CONTROL_FIRE_PRIMARY] = 127;
        output->pressed[CONTROL_FIRE_PRIMARY] = prev_held ^ 127;
    }
    else
    {
        output->pressed[CONTROL_FIRE_PRIMARY] = 0;
        output->held[CONTROL_FIRE_PRIMARY] = 0;
    }
    if (buttons & bindings->mask[10])
    {
        prev_held = output->held[CONTROL_NEXT_SECONDARY];
        output->held[CONTROL_NEXT_SECONDARY] = 127;
        output->pressed[CONTROL_NEXT_SECONDARY] = prev_held ^ 127;
    }
    else
    {
        output->pressed[CONTROL_NEXT_SECONDARY] = 0;
        output->held[CONTROL_NEXT_SECONDARY] = 0;
    }
    if (buttons & bindings->mask[11])
    {
        prev_held = output->held[CONTROL_FIRE_SECONDARY];
        output->held[CONTROL_FIRE_SECONDARY] = 127;
        output->pressed[CONTROL_FIRE_SECONDARY] = prev_held ^ 127;
    }
    else
    {
        output->pressed[CONTROL_FIRE_SECONDARY] = 0;
        output->held[CONTROL_FIRE_SECONDARY] = 0;
    }
    if (buttons & bindings->mask[12])
    {
        prev_held = output->held[CONTROL_CAMERA_CHORD0];
        output->held[CONTROL_CAMERA_CHORD0] = 127;
        output->pressed[CONTROL_CAMERA_CHORD0] = prev_held ^ 127;
    }
    else
    {
        output->pressed[CONTROL_CAMERA_CHORD0] = 0;
        output->held[CONTROL_CAMERA_CHORD0] = 0;
    }
    if (buttons & bindings->mask[13])
    {
        prev_held = output->held[CONTROL_CAMERA_CHORD1];
        output->held[CONTROL_CAMERA_CHORD1] = 127;
        output->pressed[CONTROL_CAMERA_CHORD1] = prev_held ^ 127;
    }
    else
    {
        output->pressed[CONTROL_CAMERA_CHORD1] = 0;
        output->held[CONTROL_CAMERA_CHORD1] = 0;
    }
    if (buttons & bindings->mask[14])
        output->aux_button = 127;
    device_type = packet->type;
    if (device_type == 'S' || device_type == 's')
    {
        axis0 = pad_scale_axis(bindings->axis[0].center, bindings->axis[0].dead_zone, bindings->axis[0].limit, packet->axis[0]);
        axis1 = pad_scale_axis(bindings->axis[1].center, bindings->axis[1].dead_zone, bindings->axis[1].limit, packet->axis[1]);
        axis2 = pad_scale_axis(bindings->axis[2].center, bindings->axis[2].dead_zone, bindings->axis[2].limit, packet->axis[2]);
        axis3 = pad_scale_axis(bindings->axis[3].center, bindings->axis[3].dead_zone, bindings->axis[3].limit, packet->axis[3]);
        pad_set_axis(bindings->axis[0].dir, axis0, pad);
        pad_set_axis(bindings->axis[1].dir, axis1, pad);
        pad_set_axis(bindings->axis[2].dir, axis2, pad);
        pad_set_axis(bindings->axis[3].dir, axis3, pad);
    }
    return (sint16)buttons;
}

static void game_begin_input_recording(void)
{
    FUNCTION_MARKER(0x8009A354, "GAME.OVL");
    demo_input.sample_word_idx = 0;
    demo_input.packet = pads.cur[0];
    demo_input.sample_capacity = DEMO_SAMPLE_CAPACITY;
    pads.active = pad_find_profile(pads.cur[0].type);
    if (pads.active)
        demo_input.bindings = *pads.active;
    demo_input.sample_count = 0;
    demo_input.sample_word_idx = DEMO_FIRST_WORD;
}

static void game_load_demo_input(char *level_name)
{
    char demo_filename[] = "RDEMO0.REC";
    uint8 *file_data;
    uint32 file_size;
    FUNCTION_MARKER(0x8009A53C, "GAME.OVL");
    demo_input.sample_word_idx = 0;
    demo_input.sample_capacity = 0;
    if (demo_input.selection >= 5)
    {
        diagnostic_report(demo_input.selection, (intptr) "demo", (intptr) "");
        abort();
    }
    demo_filename[5] = (char)('0' + demo_input.selection);
    if (video_standard)
        memcpy(demo_filename + 6, ".PAL", 5);

    file_size = disc_file_size(demo_filename);
    if (file_size < (DEMO_FIRST_WORD + DEMO_PLAYBACK_COUNT) * 2 || file_size > DEMO_MAX_BYTES)
    {
        diagnostic_report(file_size ? 1200 : 1000, (intptr) "ERR L DEMO", (intptr) "");
        abort();
    }
    file_data = (uint8 *)malloc(file_size);
    if (!file_data)
        abort();
    if (res_load_into(demo_filename, file_data, file_size) != file_size)
    {
        free(file_data);
        diagnostic_report(1200, (intptr) "ERR L DEMO", (intptr) "");
        abort();
    }

    campaign_progress.cur.chapter = file_data[0];
    campaign_progress.cur.mission = file_data[1];
    sprintf(level_name, "%d_%d.CW", (int)file_data[0], (int)file_data[1]);
    memcpy(&demo_input.packet, file_data + 12, sizeof(demo_input.packet));
    memcpy(&demo_input.bindings, file_data + 44, sizeof(demo_input.bindings));
    /* the original uses the 92-byte header length as a word index */
    memcpy(demo_input.samples, file_data + DEMO_FIRST_WORD * 2, DEMO_PLAYBACK_COUNT * sizeof(uint16));
    free(file_data);
    demo_input.sample_capacity = DEMO_PLAYBACK_COUNT;
    demo_input.sample_count = 0;
    demo_input.sample_word_idx = DEMO_FIRST_WORD;
}

void game_reset_demo_selection(void)
{
    uint32 flags;
    FUNCTION_MARKER(0x8009AAA8, "GAME.OVL");
    if ((demo_input.mode & 3) == 0)
        return;
    flags = demo_input.mode;
    if ((flags & 1) != 0)
        game_finish_demo_input();
    if ((flags & 3) != 0)
        demo_input.sample_capacity = 0;
    campaign_progress.cur.mission = (uint16)20;
    campaign_progress.cur.chapter = (uint16)20;
    campaign_progress.next.mission = (uint16)1;
    campaign_progress.next.chapter = (uint16)1;
    sprintf(campaign_progress.filename, "1_1.CW");
}

static void game_draw_demo_input_status(void)
{
    uint32 standard;
    const char *text;
    FUNCTION_MARKER(0x8009A9DC, "GAME.OVL");
    game_font.bank = 0;
    draw_set_color_rgb(128, 32, 32);
    if (demo_input.mode & 1)
    {
        standard = video_standard;
        game_font.x = 250;
        game_font.y = 30;
        if (standard != 0)
            game_font.y = 31;
        text = "RECORDING";
    }
    else if (demo_input.mode & 2)
    {
        standard = video_standard;
        game_font.x = 200;
        game_font.y = 30;
        if (standard != 0)
            game_font.y = 31;
        text = "DEMO MODE";
    }
    else
    {
        return;
    }
    font_draw_cur(text);
}

void game_init_demo_input(char *level_name)
{
    GAME_OBJECT *status_object;
    uint32 flags;
    FUNCTION_MARKER(0x8009A29C, "GAME.OVL");
    flags = demo_input.mode;
    frame_reset_origin = 0;
    frame_number = 0;
    demo_input.finished = 0;
    if ((flags & 3) == 0)
        return;
    flags = demo_input.mode;
    camera_state.mode = 3;
    game_flight.cockpit_enabled = 1;
    disp_options.view_mode = 0;
    if (flags & 2)
        game_load_demo_input(level_name);
    else if (flags & 1)
        game_begin_input_recording();
    status_object = object_create(0, 0, 0, 0, 0);
    status_object->update = (OBJECT_CALLBACK){NULL, NULL, game_draw_demo_input_status};
}

static void game_finish_demo_input(void)
{
    FUNCTION_MARKER(0x8009A534, "GAME.OVL");
    // Original routine only returns
    return;
}
