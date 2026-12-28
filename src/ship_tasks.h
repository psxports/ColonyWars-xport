#ifndef SHIP_TASKS_H
#define SHIP_TASKS_H

#include "objects.h"

void ship_task_mark_skipped(GAME_OBJECT *object, uint32 slot_idx);
void cfg_select_task_list(const char *const *arguments, uint32 command_idx);
void cfg_append_task_id(const char *const *arguments, uint32 command_idx);
void cfg_begin_task_commands(void);
void cfg_append_task_command(const char *const *arguments, uint32 command_idx);
void ship_tasks_assign(GAME_OBJECT *object, uint32 list_idx);
void ship_begin_allegiance_change(GAME_OBJECT *object);
void ship_tasks_dispatch(GAME_OBJECT *object);

#endif
