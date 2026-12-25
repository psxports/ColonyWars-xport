#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

CONTROLLER_STATE controllers;
DEMO_INPUT demo_input;
static CONTROLLER_PACKET port_packets[PAD_PORT_COUNT];
static CONTROLLER_COMMAND port_commands[PAD_PORT_COUNT];

typedef char controller_packet_size_check[sizeof(CONTROLLER_PACKET) == 32 ? 1 : -1];
typedef char controller_bindings_size_check[sizeof(CONTROLLER_BINDINGS) == 48 ? 1 : -1];

static const CONTROLLER_BINDINGS default_profiles[PAD_PROFILE_COUNT] = {
    {
        {0x8000, 0x2000, 0x1000, 0x4000, 1, 2, 4, 8, 128, 64, 16, 32, 1, 2, 0},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0
    },
    {
        {0, 0, 0, 0, 0x8000, 0x2000, 2, 8, 16, 128, 32, 64, 0x5000, 0x5000, 0},
        {{2, 127, 16, 127}, {1, 127, 16, 127}, {0, 127, 16, 127}, {0, 127, 16, 127}}, 0
    },
    {
        {0, 0, 0, 0, 1, 2, 4, 8, 32, 64, 16, 128, 1, 2, 0},
        {{0, 127, 25, 127}, {0, 127, 25, 127}, {2, 127, 25, 127}, {1, 127, 25, 127}}, 0
    },
};

sint32 pad_init_config(void)
{
    FUNCTION_MARKER(0x80029EE4, "SLUS_005.43");
    memcpy(controllers.profiles, default_profiles, sizeof(controllers.profiles));
    return 255;
}

CONTROLLER_BINDINGS *controller_profile(uint8 type)
{
    static const uint8 types[PAD_DEVICE_COUNT] = {'A', 'S', 's'};
    uint32 index;
    for (index = 0; index < PAD_DEVICE_COUNT; ++index)
    {
        if (types[index] == type)
            return &controllers.profiles[index];
    }
    return NULL;
}

void controller_reset(void)
{
    memset(&controllers, 0, sizeof(controllers));
    controllers.previous_type = 0xFF;
    memset(port_packets, 0, sizeof(port_packets));
    memset(port_commands, 0, sizeof(port_commands));
    memset(&demo_input, 0, sizeof(demo_input));
    demo_input.mode = 1;
}

sint32 pad_initialize(void)
{
    sint32 result;
    FUNCTION_MARKER(0x8002A340, "SLUS_005.43");
    memset(controllers.command, 0, sizeof(controllers.command));
    memset(port_commands, 0, sizeof(port_commands));
    ExitCriticalSection();
    ChangeClearPAD(0);
    InitPADNative((uint8 *)&port_packets[0], sizeof(port_packets[0]),
        (uint8 *)&port_packets[1], sizeof(port_packets[1]));
    memset(controllers.output, 0, sizeof(controllers.output));
    controllers.command[0].type = 0x73;
    controllers.command[0].enabled = 1;
    controllers.command[1] = controllers.command[0];
    port_commands[0] = controllers.command[0];
    port_commands[1] = controllers.command[0];
    StartPAD();
    ChangeClearPAD(0);
    VSync(0);
    result = pad_update(0);
    controllers.disconnected = 0;
    return result;
}

uint32 pad_set_axis(sint32 axis, sint32 value, uint32 pad)
{
    uint32 offset;
    uint32 positive;
    uint32 negative;
    FUNCTION_MARKER(0x8002A480, "SLUS_005.43");
    switch (axis)
    {
    case 1:
        negative = CONTROL_PITCH_NEGATIVE;
        positive = CONTROL_PITCH_POSITIVE;
        break;
    case 2:
        negative = CONTROL_YAW_NEGATIVE;
        positive = CONTROL_YAW_POSITIVE;
        break;
    case 3:
        negative = CONTROL_ROLL_NEGATIVE;
        positive = CONTROL_ROLL_POSITIVE;
        break;
    case 4:
        negative = CONTROL_THRUST_NEGATIVE;
        positive = CONTROL_THRUST_POSITIVE;
        break;
    default:
        return axis < 3 ? 1 : 4;
    }
    if (!value)
        return pad * 5;
    XASSERT(pad < PAD_PORT_COUNT);
    offset = pad * 21;
    if (value < 0)
        controllers.output[pad].motion[negative] = (uint8)(0u - (uint32)value);
    else
        controllers.output[pad].motion[positive] = (uint8)value;
    return offset;
}

sint32 pad_scale_axis(sint32 center, sint32 dead_zone, sint32 limit, uint32 sample)
{
    uint32 delta;
    uint32 magnitude;
    uint32 negative_limit;
    sint32 divisor;
    sint32 numerator;
    FUNCTION_MARKER(0x8002A620, "SLUS_005.43");
    delta = (sample & 255) - (uint32)center;
    magnitude = (sint32)delta < 0 ? 0 - delta : delta;
    if ((sint32)magnitude < dead_zone)
        delta = 0;
    if ((sint32)delta > 0)
    {
        delta -= (uint32)dead_zone;
        if (limit < (sint32)delta)
            delta = (uint32)limit;
    }
    else if ((sint32)delta < 0)
    {
        negative_limit = 0 - (uint32)limit;
        delta += (uint32)dead_zone;
        if ((sint32)delta < (sint32)negative_limit)
            delta = negative_limit;
    }
    numerator = (sint32)(delta << 7);
    if (limit == dead_zone)
        return numerator;
    divisor = (sint32)((uint32)limit - (uint32)dead_zone);
    if (divisor == -1 && numerator == (sint32)0x80000000)
        trap(0x5D);
    return (sint32)((sint64)numerator / divisor);
}

sint32 input_append_rec(uint32 value)
{
    uint32 index;
    uint32 offset;
    uint32 count;
    FUNCTION_MARKER(0x80015534, "SLUS_005.43");
    index = demo_input.sample_index;
    offset = index - DEMO_FIRST_WORD;
    demo_input.sample_index = (uint16)(index + 1);
    count = demo_input.sample_count;
    if (offset < demo_input.sample_capacity)
        demo_input.samples[offset] = (uint16)value;
    ++count;
    demo_input.sample_count = count;
    if (count == DEMO_RECORD_COUNT)
        demo_input.finished = 1;
    return 1;
}

uint32 input_next_rec(sint32 cancel)
{
    uint32 count;
    uint32 index;
    uint32 offset;
    uint32 result;
    FUNCTION_MARKER(0x800154C8, "SLUS_005.43");
    if (cancel)
    {
        demo_input.finished = 1;
        return 0;
    }
    count = demo_input.sample_count;
    if ((sint32)count >= DEMO_PLAYBACK_COUNT)
    {
        demo_input.finished = 1;
        return 0;
    }
    index = demo_input.sample_index;
    offset = index - DEMO_FIRST_WORD;
    demo_input.sample_count = count + 1;
    result = offset < demo_input.sample_capacity ? demo_input.samples[offset] : 0;
    demo_input.sample_index = (uint16)(index + 1);
    return result;
}

sint32 pad_update_replay(uint32 pad)
{
    uint32 mode;
    uint32 sample = 0;
    uint32 type;
    uint32 buttons = 0;
    CONTROLLER_OUTPUT *output;
    uint32 prev;
    uint32 center;
    uint32 dead_zone;
    uint32 limit;
    uint32 analog;
    sint32 axis0;
    sint32 axis1;
    sint32 axis2;
    sint32 axis3;
    FUNCTION_MARKER(0x8002B124, "SLUS_005.43");
    XASSERT(pad < PAD_PORT_COUNT);
    mode = demo_input.mode;
    if (mode & 2)
    {
        sample = controllers.current[pad].buttons;
        type = controllers.current[pad].type;
        if (type == 'S' || type == 's' || type == 'A')
            buttons = ~(((sample & 255) << 8) | (sample >> 8));
        sample = (uint16)input_next_rec((sint16)buttons);
        buttons = 0;
    }
    else if (mode & 1)
    {
        sample = controllers.current[pad].buttons;
        input_append_rec(sample);
    }
    output = &controllers.output[pad];
    output->held[CONTROL_CAMERA_SECOND] = 0;
    output->held[CONTROL_CAMERA_FIRST] = 0;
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
    type = demo_input.packet.type;
    if (type == 'S' || type == 's' || type == 'A')
        buttons = ~(((sample & 255) << 8) | (sample >> 8));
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
        prev = output->held[CONTROL_NEXT_PRIMARY];
        output->held[CONTROL_NEXT_PRIMARY] = 127;
        output->pressed[CONTROL_NEXT_PRIMARY] = prev ^ 127;
    }
    else
    {
        output->pressed[CONTROL_NEXT_PRIMARY] = 0;
        output->held[CONTROL_NEXT_PRIMARY] = 0;
    }
    if (buttons & demo_input.bindings.mask[9])
    {
        prev = output->held[CONTROL_FIRE_PRIMARY];
        output->held[CONTROL_FIRE_PRIMARY] = 127;
        output->pressed[CONTROL_FIRE_PRIMARY] = prev ^ 127;
    }
    else
    {
        output->pressed[CONTROL_FIRE_PRIMARY] = 0;
        output->held[CONTROL_FIRE_PRIMARY] = 0;
    }
    if (buttons & demo_input.bindings.mask[10])
    {
        prev = output->held[CONTROL_NEXT_SECONDARY];
        output->held[CONTROL_NEXT_SECONDARY] = 127;
        output->pressed[CONTROL_NEXT_SECONDARY] = prev ^ 127;
    }
    else
    {
        output->pressed[CONTROL_NEXT_SECONDARY] = 0;
        output->held[CONTROL_NEXT_SECONDARY] = 0;
    }
    if (buttons & demo_input.bindings.mask[11])
    {
        prev = output->held[CONTROL_FIRE_SECONDARY];
        output->held[CONTROL_FIRE_SECONDARY] = 127;
        output->pressed[CONTROL_FIRE_SECONDARY] = prev ^ 127;
    }
    else
    {
        output->pressed[CONTROL_FIRE_SECONDARY] = 0;
        output->held[CONTROL_FIRE_SECONDARY] = 0;
    }
    if (buttons & demo_input.bindings.mask[12])
        output->held[CONTROL_CAMERA_FIRST] = 127;
    if (buttons & demo_input.bindings.mask[13])
        output->held[CONTROL_CAMERA_SECOND] = 127;
    if (buttons & demo_input.bindings.mask[14])
        output->extra = 127;
    type = demo_input.packet.type;
    if (type == 'S' || type == 's')
    {
        center = demo_input.bindings.axis[0].center;
        dead_zone = demo_input.bindings.axis[0].dead_zone;
        limit = demo_input.bindings.axis[0].limit;
        analog = demo_input.packet.axis[0];
        axis0 = pad_scale_axis(center, dead_zone, limit, analog);
        center = demo_input.bindings.axis[1].center;
        dead_zone = demo_input.bindings.axis[1].dead_zone;
        limit = demo_input.bindings.axis[1].limit;
        analog = demo_input.packet.axis[1];
        axis1 = pad_scale_axis(center, dead_zone, limit, analog);
        center = demo_input.bindings.axis[2].center;
        dead_zone = demo_input.bindings.axis[2].dead_zone;
        limit = demo_input.bindings.axis[2].limit;
        analog = demo_input.packet.axis[2];
        axis2 = pad_scale_axis(center, dead_zone, limit, analog);
        center = demo_input.bindings.axis[3].center;
        dead_zone = demo_input.bindings.axis[3].dead_zone;
        limit = demo_input.bindings.axis[3].limit;
        analog = demo_input.packet.axis[3];
        axis3 = pad_scale_axis(center, dead_zone, limit, analog);
        pad_set_axis(demo_input.bindings.axis[0].direction, axis0, pad);
        pad_set_axis(demo_input.bindings.axis[1].direction, axis1, pad);
        pad_set_axis(demo_input.bindings.axis[2].direction, axis2, pad);
        pad_set_axis(demo_input.bindings.axis[3].direction, axis3, pad);
    }
    return (sint16)buttons;
}

sint32 pad_update(uint32 pad)
{
    const CONTROLLER_PACKET *packet;
    uint32 a;
    uint32 b;
    uint32 c;
    uint32 d;
    CONTROLLER_OUTPUT *output;
    uint32 type;
    const CONTROLLER_BINDINGS *config;
    uint32 buttons = 0;
    uint32 prev;
    sint32 axis0;
    sint32 axis1;
    sint32 axis2;
    sint32 axis3;
    FUNCTION_MARKER(0x8002A6C8, "SLUS_005.43");
    XASSERT(pad < PAD_PORT_COUNT);
    if (port_packets[0].status)
        controllers.disconnected = 1;
    controllers.current[0] = port_packets[0];
    controllers.current[1] = port_packets[1];
    port_commands[0] = controllers.command[0];
    port_commands[1] = controllers.command[1];

    packet = &controllers.current[pad];
    if (!packet->status && packet->buttons != 0xFFFF)
    {
        front_attract.idle_frames = (uint32)(0);
        front_attract.cycle = (uint32)(0);
    }
    if (demo_input.mode & 3)
        return pad_update_replay(pad);
    output = &controllers.output[pad];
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
    type = packet->type;
    if (type != controllers.previous_type)
    {
        controllers.previous_type = (uint8)type;
        controllers.active = controller_profile(packet->type);
    }
    type = packet->type;
    if (type == 'S' || type == 's' || type == 'A')
    {
        a = packet->buttons & 255u;
        b = packet->buttons >> 8;
        buttons = ~((a << 8) | b);
    }
    config = controllers.active;
    if (!config)
        return (sint16)buttons;

    if (buttons & config->mask[0])
        output->motion[CONTROL_YAW_NEGATIVE] = 127;
    if (buttons & config->mask[1])
        output->motion[CONTROL_YAW_POSITIVE] = 127;
    if (buttons & config->mask[2])
        output->motion[CONTROL_PITCH_NEGATIVE] = 127;
    if (buttons & config->mask[3])
        output->motion[CONTROL_PITCH_POSITIVE] = 127;
    if (buttons & config->mask[4])
        output->motion[CONTROL_ROLL_NEGATIVE] = 127;
    if (buttons & config->mask[5])
        output->motion[CONTROL_ROLL_POSITIVE] = 127;
    if (buttons & config->mask[6])
        output->motion[CONTROL_THRUST_POSITIVE] = 127;
    if (buttons & config->mask[7])
        output->motion[CONTROL_THRUST_NEGATIVE] = 127;

    if (buttons & config->mask[8])
    {
        prev = output->held[CONTROL_NEXT_PRIMARY];
        output->held[CONTROL_NEXT_PRIMARY] = 127;
        output->pressed[CONTROL_NEXT_PRIMARY] = prev ^ 127;
    }
    else
    {
        output->pressed[CONTROL_NEXT_PRIMARY] = 0;
        output->held[CONTROL_NEXT_PRIMARY] = 0;
    }
    if (buttons & config->mask[9])
    {
        prev = output->held[CONTROL_FIRE_PRIMARY];
        output->held[CONTROL_FIRE_PRIMARY] = 127;
        output->pressed[CONTROL_FIRE_PRIMARY] = prev ^ 127;
    }
    else
    {
        output->pressed[CONTROL_FIRE_PRIMARY] = 0;
        output->held[CONTROL_FIRE_PRIMARY] = 0;
    }
    if (buttons & config->mask[10])
    {
        prev = output->held[CONTROL_NEXT_SECONDARY];
        output->held[CONTROL_NEXT_SECONDARY] = 127;
        output->pressed[CONTROL_NEXT_SECONDARY] = prev ^ 127;
    }
    else
    {
        output->pressed[CONTROL_NEXT_SECONDARY] = 0;
        output->held[CONTROL_NEXT_SECONDARY] = 0;
    }
    if (buttons & config->mask[11])
    {
        prev = output->held[CONTROL_FIRE_SECONDARY];
        output->held[CONTROL_FIRE_SECONDARY] = 127;
        output->pressed[CONTROL_FIRE_SECONDARY] = prev ^ 127;
    }
    else
    {
        output->pressed[CONTROL_FIRE_SECONDARY] = 0;
        output->held[CONTROL_FIRE_SECONDARY] = 0;
    }
    if (buttons & config->mask[12])
    {
        prev = output->held[CONTROL_CAMERA_FIRST];
        output->held[CONTROL_CAMERA_FIRST] = 127;
        output->pressed[CONTROL_CAMERA_FIRST] = prev ^ 127;
    }
    else
    {
        output->pressed[CONTROL_CAMERA_FIRST] = 0;
        output->held[CONTROL_CAMERA_FIRST] = 0;
    }
    if (buttons & config->mask[13])
    {
        prev = output->held[CONTROL_CAMERA_SECOND];
        output->held[CONTROL_CAMERA_SECOND] = 127;
        output->pressed[CONTROL_CAMERA_SECOND] = prev ^ 127;
    }
    else
    {
        output->pressed[CONTROL_CAMERA_SECOND] = 0;
        output->held[CONTROL_CAMERA_SECOND] = 0;
    }
    if (buttons & config->mask[14])
        output->extra = 127;
    type = packet->type;
    if (type == 'S' || type == 's')
    {
        a = packet->axis[0];
        b = config->axis[0].center;
        c = config->axis[0].dead_zone;
        d = config->axis[0].limit;
        axis0 = pad_scale_axis(b, c, d, a);
        a = packet->axis[1];
        b = config->axis[1].center;
        c = config->axis[1].dead_zone;
        d = config->axis[1].limit;
        axis1 = pad_scale_axis(b, c, d, a);
        a = packet->axis[2];
        b = config->axis[2].center;
        c = config->axis[2].dead_zone;
        d = config->axis[2].limit;
        axis2 = pad_scale_axis(b, c, d, a);
        a = packet->axis[3];
        b = config->axis[3].center;
        c = config->axis[3].dead_zone;
        d = config->axis[3].limit;
        axis3 = pad_scale_axis(b, c, d, a);
        pad_set_axis(config->axis[0].direction, axis0, pad);
        pad_set_axis(config->axis[1].direction, axis1, pad);
        pad_set_axis(config->axis[2].direction, axis2, pad);
        pad_set_axis(config->axis[3].direction, axis3, pad);
    }
    return (sint16)buttons;
}

void game_begin_input_recording(void)
{
    FUNCTION_MARKER(0x8009A354, "GAME.OVL");
    demo_input.sample_index = 0;
    demo_input.packet = controllers.current[0];
    demo_input.sample_capacity = DEMO_SAMPLE_CAPACITY;
    controllers.active = controller_profile(controllers.current[0].type);
    if (controllers.active)
        demo_input.bindings = *controllers.active;
    demo_input.sample_count = 0;
    demo_input.sample_index = DEMO_FIRST_WORD;
}

void game_load_demo_input(char *level_name)
{
    char name[] = "RDEMO0.REC";
    uint8 *data;
    uint32 size;
    uint32 loaded;
    FUNCTION_MARKER(0x8009A53C, "GAME.OVL");
    demo_input.sample_index = 0;
    demo_input.sample_capacity = 0;
    if (demo_input.selection >= 5)
    {
        diagnostic_report(demo_input.selection, (intptr)"demo", (intptr)"");
        abort();
    }
    name[5] = (char)('0' + demo_input.selection);
    if (video_standard)
        memcpy(name + 6, ".PAL", 5);

    size = disc_file_size(name);
    if (size < (DEMO_FIRST_WORD + DEMO_PLAYBACK_COUNT) * 2 || size > DEMO_MAX_BYTES)
    {
        diagnostic_report(size ? 1200 : 1000, (intptr)"ERR L DEMO", (intptr)"");
        abort();
    }
    data = (uint8 *)malloc(size);
    if (!data)
        abort();
    loaded = resource_load_into_native(name, data, size);
    if (loaded != size)
    {
        free(data);
        diagnostic_report(1200, (intptr)"ERR L DEMO", (intptr)"");
        abort();
    }

    campaign_progress.current.chapter = data[0];
    campaign_progress.current.mission = data[1];
    sprintf(level_name, "%d_%d.CW", (int)data[0], (int)data[1]);
    memcpy(&demo_input.packet, data + 12, sizeof(demo_input.packet));
    memcpy(&demo_input.bindings, data + 44, sizeof(demo_input.bindings));
    /* the original uses the 92-byte header length as a word index */
    memcpy(demo_input.samples, data + DEMO_FIRST_WORD * 2, DEMO_PLAYBACK_COUNT * sizeof(uint16));
    free(data);
    demo_input.sample_capacity = DEMO_PLAYBACK_COUNT;
    demo_input.sample_count = 0;
    demo_input.sample_index = DEMO_FIRST_WORD;
}

void game_reset_demo_selection(void)
{
    uint32 flags;
    FUNCTION_MARKER(0x8009AAA8, "GAME.OVL");
    flags = demo_input.mode;
    if ((flags & 3u) == 0u)
        return;
    flags = demo_input.mode;
    if ((flags & 1u) != 0u)
        game_finish_demo_input();
    if ((flags & 3u) != 0u)
        demo_input.sample_capacity = 0;
    campaign_progress.current.mission = (uint16)(20u);
    campaign_progress.current.chapter = (uint16)(20u);
    campaign_progress.next.mission = (uint16)(1u);
    campaign_progress.next.chapter = (uint16)(1u);
    sprintf(campaign_progress.filename, "1_1.CW");
}
