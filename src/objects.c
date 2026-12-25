#include "game_functions.h"
#include <stdlib.h>
#include <string.h>

OBJECT_POOL object_pool;
TARGET_GEOMETRY target_geometry;

uint32 object_lookup(uint32 identifier)
{
    FUNCTION_MARKER(0x80024590, "SLUS_005.43");
    if (identifier >= OBJECT_CATEGORY_COUNT)
        return 0;
    if (identifier)
        return object_pool.categories[identifier].head;
    return object_pool.active_head;
}

uint32 object_initialize_pool(void)
{
    uint32 object = 0x80046180;
    uint32 previous = 0;
    FUNCTION_MARKER(0x80024734, "SLUS_005.43");
    object_pool.allocated = 0;
    object_pool.pending_count = 0;
    while (object < 0x8004E52C)
    {
        w_u32(object, 0);
        w_u32(object + 0x1D0, previous);
        previous = object;
        w_u32(object + 0x1D8, 0);
        w_u32(object + 0x1DC, 0);
        object += 0x27C;
        w_u32(object - 0xA8, object);
    }
    object_pool.free_head = 0x80046180;
    w_u32(object + 0x1D0, previous);
    w_u32(object + 0x1D4, 0);
    object_pool.active_head = 0;
    object_pool.active_tail = 0;
    memset(object_pool.categories, 0, sizeof(object_pool.categories));
    return 0;
}

uint32 object_list_prepend(uint32 object, uint32 list)
{
    uint32 head;
    FUNCTION_MARKER(0x800245C0, "SLUS_005.43");
    if (list >= OBJECT_CATEGORY_COUNT)
        abort();
    head = object_pool.categories[list].head;
    w_u32(object + 472, 0);
    if (head)
        w_u32(head + 472, object);
    w_u32(object + 476, head);
    object_pool.categories[list].head = object;
    return head;
}

uint32 object_list_remove(uint32 object, uint32 list)
{
    uint32 previous;
    uint32 next;
    FUNCTION_MARKER(0x80024634, "SLUS_005.43");
    if (list >= OBJECT_CATEGORY_COUNT)
        abort();
    previous = r_u32(object + 472);
    next = r_u32(object + 476);
    if (previous)
        w_u32(previous + 476, next);
    else
    {
        object_pool.categories[list].head = next;
        if (next)
            w_u32(next + 472, 0);
    }
    if (next)
        w_u32(next + 472, previous);
    else
    {
        object_pool.categories[list].tail = previous;
        if (previous)
            w_u32(previous + 476, 0);
    }
    w_u32(object + 472, 0);
    w_u32(object + 476, 0);
    return list << 3;
}

uint32 object_link_chain(uint32 object)
{
    uint32 head;
    uint32 result;
    FUNCTION_MARKER(0x800246A0, "SLUS_005.43");
    head = object_pool.free_head;
    if (head)
    {
        w_u32(object + 464, r_u32(head + 464));
        w_u32(head + 464, object);
    }
    result = object_pool.free_head;
    object_pool.free_head = object;
    w_u32(object + 468, result);
    return result;
}

uint32 object_unlink_chain(uint32 object)
{
    uint32 previous;
    uint32 next;
    FUNCTION_MARKER(0x800246DC, "SLUS_005.43");
    previous = r_u32(object + 464);
    next = r_u32(object + 468);
    if (previous)
        w_u32(previous + 468, next);
    else
    {
        object_pool.active_head = next;
        if (next)
            w_u32(next + 464, 0);
    }
    if (next)
        w_u32(next + 464, previous);
    else
    {
        object_pool.active_tail = previous;
        if (previous)
            w_u32(previous + 468, 0);
    }
    return next;
}

uint32 object_allocate(uint32 list)
{
    uint32 object;
    uint32 next;
    uint32 tail;
    FUNCTION_MARKER(0x800247F8, "SLUS_005.43");
    ++object_pool.allocated;
    list &= 255;
    if (list >= OBJECT_CATEGORY_COUNT)
    {
        diagnostic_report(list, 0x80011C14, (intptr)0x80011C1C);
        abort();
    }
    object = object_pool.free_head;
    if (!object)
    {
        diagnostic_report(1200, 0x80011C20, (intptr)0x80011C1C);
        abort();
    }
    next = r_u32(object + 468);
    object_pool.free_head = next;
    if (next)
        w_u32(next + 464, 0);
    tail = object_pool.active_tail;
    w_u32(object + 468, 0);
    w_u32(object + 464, tail);
    if (tail)
        w_u32(tail + 468, object);
    else
        object_pool.active_head = object;
    object_pool.active_tail = object;
    w_u8(object + 618, list);
    if (list)
        object_list_prepend(object, list);
    else
    {
        w_u32(object + 476, 0);
        w_u32(object + 472, 0);
    }
    return object;
}

uint32 object_flush_removed(void)
{
    uint32 index;
    uint32 object;
    uint32 list;
    uint32 count;
    uint32 allocated;
    FUNCTION_MARKER(0x80024944, "SLUS_005.43");
    count = object_pool.pending_count;
    index = 0;
    if (count)
    {
        do
        {
            object = object_pool.pending[index & 0xFFFF];
            w_u32(object, 0);
            w_u32(object + 116, 0xFFFFFFFF);
            object_unlink_chain(object);
            object_link_chain(object);
            list = r_u8(object + 618);
            if (list)
                object_list_remove(object, list);
            ++index;
            allocated = object_pool.allocated;
            count = object_pool.pending_count;
            object_pool.allocated = allocated - 1;
        } while ((index & 0xFFFF) < count);
    }
    object_pool.pending_count = 0;
    return index & 0xFFFF;
}

uint32 object_update_all(void)
{
    uint32 object;
    uint32 callback;
    FUNCTION_MARKER(0x80024A08, "SLUS_005.43");
    object = object_pool.active_head;
    while (object)
    {
        callback = r_u32(object + 72);
        psx_dispatch_guest_call(callback, 1, object, 0, 0);
        object = r_u32(object + 468);
    }
    return object_flush_removed();
}

uint32 object_init(uint32 object)
{
    FUNCTION_MARKER(0x80012530, "SLUS_005.43");
    w_u32(object + 8, 0);
    w_u32(object + 12, 0);
    w_u32(object + 16, 0);
    w_u32(object + 0x114, 0);
    w_u32(object + 0x3C, 0x8002DA68);
    w_u32(object + 4, 0);
    w_u32(object + 0xA0, 0);
    w_u32(object + 0x54, 0);
    w_u32(object + 0x58, 0);
    w_u32(object + 0x44, 0);
    w_u32(object + 0x5C, 0);
    w_u32(object + 0x4C, 0);
    w_u32(object + 0x178, 0);
    w_u32(object + 0x170, 0);
    w_u32(object + 0x1A8, 0);
    w_u32(object + 0x20, 0);
    w_u32(object + 0x24, 0);
    w_u32(object + 0x28, 0);
    w_u32(object + 0x214, 0);
    w_u32(object + 0x218, 0);
    w_u32(object + 0x21C, 0);
    w_u16(object + 0x224, 0);
    w_u16(object + 0x226, 0);
    w_u16(object + 0x228, 0);
    w_u32(object + 0xE0, -123);
    w_u32(object + 0x23C, 0);
    w_u32(object + 0x40, 0);
    w_u32(object + 0x9C, 1);
    w_u8(object + 0x26D, 0);
    w_u16(object + 0x264, 0);
    w_u16(object + 0x268, 0);
    w_u32(object + 0x20C, 0);
    w_u32(object + 0x84, -3);
    w_u32(object + 0x70, r_u32(object + 0x70) | 0x100000);
    w_u16(object + 0x24C, 60);
    matrix_set_identity(object + 0x11C);
    w_u32(object + 0x28, 0);
    w_u32(object + 0x24, 0);
    w_u32(object + 0x20, 0);
    w_u32(object + 0x1B8, 0);
    w_u32(object + 0x200, 0);
    w_u32(object + 0x204, 0);
    w_u16(object + 0x1C4, 0);
    w_u32(object + 0x1CC, 0);
    w_u32(object + 0x208, 0);
    w_u8(object + 0x26E, 0);
    w_u8(object + 0x26F, 0);
    w_u8(object + 0x270, 0);
    w_u32(object + 0x210, 0);
    return object;
}

uint32 object_advance_counter_twice(uint32 object)
{
    uint32 result;
    FUNCTION_MARKER(0x80024904, "SLUS_005.43");
    result = r_u32(object + 0x20) + 2;
    w_u32(object + 0x20, result);
    return result;
}

uint32 object_advance_counter_pair(uint32 object)
{
    uint32 first;
    uint32 second;
    FUNCTION_MARKER(0x80024918, "SLUS_005.43");
    first = r_u32(object + 0x20);
    second = r_u32(object + 0x24);
    ++first;
    ++second;
    w_u32(object + 0x20, first);
    w_u32(object + 0x24, second);
    return first;
}

void object_noop_first(void)
{
    FUNCTION_MARKER(0x80024934, "SLUS_005.43");
    /* Original body is JR RA followed by NOP */
}

void object_noop_second(void)
{
    FUNCTION_MARKER(0x8002493C, "SLUS_005.43");
    /* Original body is JR RA followed by NOP */
}

uint32 front_create_model_object(sint32 model_index, uint32 x, uint32 y, uint32 z, uint32 type)
{
    MODEL_RECORD *model;
    uint32 object;
    uint32 value;
    FRONT_MODEL_BOUNDS *bounds;
    sint32 shift;
    uint32 owner;
    uint32 serial;
    FUNCTION_MARKER(0x8008F8D4, "FRONT.OVL");
    object = object_allocate(type - 1 < 9 ? type & 255 : 0);
    XASSERT((uint32)model_index < MODEL_CAPACITY);
    model = &model_table.records[(uint32)model_index];
    w_u32(object, type);
    w_u32(object + 0xA4, 0);
    w_u32(object + 0x74, model_index);
    value = model->mesh;
    w_u32(object + 0x64, value);
    value = model->imported;
    w_u32(object + 0x114, 32);
    w_u32(object + 0x2C, 0xFFFFFFFF);
    w_u32(object + 0x30, 0xFFFFFFFF);
    w_u32(object + 0x34, 0xFFFFFFFF);
    w_u32(object + 0x90, x);
    w_u32(object + 8, x);
    w_u32(object + 0x94, y);
    w_u32(object + 0xC, y);
    w_u32(object + 0x98, z);
    w_u32(object + 0x10, z);
    w_u32(object + 0x20, 0);
    w_u32(object + 0x24, 0);
    w_u32(object + 0x28, 0);
    w_u32(object + 0x6C, 0);
    w_u32(object + 0x68, value);
    w_u32(object + 0x3C, model_index < 2 ? 0x8002493C : 0x8002D2BC);
    w_u32(object + 0xD4, 0x808080);
    bounds = &front_preview.bounds[0];
    w_u32(object + 0x38, 0x8002B8FC);
    w_u32(object + 0x40, 0x8002493C);
    w_u32(object + 0x44, 0x8002493C);
    w_u32(object + 0x50, 0x8002493C);
    w_u32(object + 0x4C, 0x8002493C);
    w_u32(object + 0x5C, 0x8002493C);
    w_u32(object + 0x48, 0x8002493C);
    w_u32(object + 0xA0, 0);
    w_u32(object + 0x1E0, 0);
    w_u32(object + 0x168, 0);
    w_u32(object + 0x160, 0);
    w_u32(object + 0x1A0, 0);
    w_u32(object + 0x198, 0);
    w_u32(object + 0x70, 10);
    shift = bounds->scale_shift;
    owner = (uint32)video_view.far_depth;
    w_u8(object + 0x26C, 1);
    w_u8(object + 0x26B, 1);
    serial = object_pool.next_generation;
    w_u16(object + 0x250, 0);
    w_u16(object + 0x252, 0);
    w_u16(object + 0x254, 0);
    w_u32(object + 0x6C, 0);
    w_u32(object + 4, 0);
    w_u32(object + 0xD8, owner);
    w_u32(object + 0x84, shift);
    w_u16(object + 0x24A, serial);
    object_pool.next_generation = (uint16)(serial + 1);
    return object;
}

uint32 game_create_object(uint32 model, uint32 x, uint32 y, uint32 z, uint32 kind)
{
    uint32 pool, object, mesh, clock, motion, serial, index;
    FUNCTION_MARKER(0x800ADD70, "GAME.OVL");
    pool = kind - 1u < 9u ? kind & 255u : 0u;
    object = object_allocate(pool);
    w_u32(object, kind);
    w_u32(object + 0xA4u, 0u);
    w_u32(object + 0x74u, model);
    clock = frame_number;
    if (model == MODEL_JUMPGATE || model == MODEL_WARPGATE)
        mesh = 0;
    else
    {
        if (model >= MODEL_CAPACITY)
            abort();
        mesh = model_table.records[model].mesh;
    }
    w_u32(object + 0x90u, x);
    w_u32(object + 8u, x);
    w_u32(object + 0x94u, y);
    w_u32(object + 12u, y);
    w_u32(object + 0x98u, z);
    w_u32(object + 16u, z);
    w_u32(object + 0x20u, 0u);
    w_u32(object + 0x24u, 0u);
    w_u32(object + 0x28u, 0u);
    w_u32(object + 0x2Cu, 0xFFFFFFFFu);
    w_u32(object + 0x30u, 0xFFFFFFFFu);
    w_u32(object + 0x34u, 0xFFFFFFFFu);
    w_u32(object + 0xFCu, 0u);
    w_u32(object + 0x14u, 0u);
    w_u32(object + 0x100u, 0u);
    w_u32(object + 0x18u, 0u);
    w_u32(object + 0x104u, 0u);
    w_u32(object + 0x1Cu, 0u);
    w_u32(object + 0x15Cu, 0u);
    w_u32(object + 0xF8u, clock);
    w_u32(object + 0x64u, mesh);
    if ((sint32)model > 0) {
        w_u32(object + 0x3Cu, 0x8002D2BCu);
        w_u32(object + 0x38u, 0x8002B8FCu);
    } else {
        w_u32(object + 0x3Cu, 0x8002493Cu);
        w_u32(object + 0x38u, 0x8002493Cu);
    }
    w_u8(object + 0x270u, 0u);
    motion = (uint32)video_view.far_depth;
    w_u32(object + 0xD4u, 0x808080u);
    w_u32(object + 0x40u, 0x8002493Cu);
    w_u32(object + 0x60u, 0x8002493Cu);
    w_u32(object + 0x44u, 0x8002493Cu);
    w_u32(object + 0x50u, 0x8002493Cu);
    w_u32(object + 0x4Cu, 0x8002493Cu);
    w_u32(object + 0x5Cu, 0x8002493Cu);
    w_u32(object + 0x48u, 0x800ADFC0u);
    w_u32(object + 0x70u, 10u);
    w_u32(object + 0x110u, 0u);
    w_u32(object + 0x114u, 0u);
    w_u32(object + 0x68u, 0u);
    w_u32(object + 0x22Cu, 0u);
    w_u32(object + 0xA0u, 0u);
    w_u32(object + 0x1E0u, 0u);
    w_u32(object + 0x168u, 0u);
    w_u32(object + 0x160u, 0u);
    w_u32(object + 0x178u, 0u);
    w_u32(object + 0x1B0u, 0u);
    w_u32(object + 0x1A0u, 0u);
    w_u32(object + 0x198u, 0u);
    w_u32(object + 0x84u, 0u);
    for (index = 0u; index < 6u; ++index)
    {
        w_u16(object + 0x250u + index * 2u, 0u);
    }
    w_u32(object + 0x1E4u, DAMAGE_NONE);
    w_u32(object + 0x6Cu, 0u);
    w_u32(object + 0xD8u, motion);
    w_u32(object + 0x20Cu, 0u);
    w_u8(object + 0x26Cu, 1u);
    w_u8(object + 0x26Bu, 1u);
    w_u8(object + 0x274u, 0u);
    serial = object_pool.next_generation;
    w_u32(object + 0xA0u, 1u);
    w_u32(object + 4u, 0u);
    w_u32(object + 0xDCu, 0u);
    w_u32(object + 0x278u, 0u);
    w_u16(object + 0x24Cu, 0u);
    w_u32(object + 0x118u, 0u);
    w_u16(object + 0x24Au, serial);
    object_pool.next_generation = (uint16)(serial + 1u);
    return object;
}

uint32 game_mark_object_for_removal(uint32 object)
{
    uint32 state, count, index;
    FUNCTION_MARKER(0x800ADFC0, "GAME.OVL");
    state = r_u32(object);
    w_u16(object + 0x24Au, 0u);
    if (state != 0u) {
        w_u32(object + 0x9Cu, 1u);
        w_u32(object, 0u);
        w_u32(object + 0x40u, 0x800ADF8Cu);
        return 0x800ADF8Cu;
    }
    count = object_pool.pending_count;
    for (index = 0; index < count; ++index)
    {
        if (object_pool.pending[index] == object)
            return index << 2;
    }
    if (count >= OBJECT_CAPACITY)
    {
        diagnostic_report(1200u, (intptr)0x80075E8Cu, (intptr)0x80075EA4u);
        abort();
    }
    object_pool.pending_count = count + 1;
    object_pool.pending[count] = object;
    return count << 2;
}

uint32 game_update_object_removal(uint32 object)
{
    uint32 remaining;
    FUNCTION_MARKER(0x800ADF8C, "GAME.OVL");
    remaining = r_u32(object + 0x9Cu) - 1u;
    w_u32(object + 0x9Cu, remaining);
    if ((sint32)remaining <= 0)
        return game_mark_object_for_removal(object);
    return remaining;
}
