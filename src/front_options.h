#ifndef FRONT_OPTIONS_H
#define FRONT_OPTIONS_H

#include "frontend.h"
#include "video.h"

void front_update_disp_confirmation(void);
void front_update_sound_options_menu(void);
void front_init_disp_confirmation(void);
void front_restore_disp_options(void);
void front_init_sound_options_menu(void);
void front_commit_scr_pos(void);
void front_init_scr_pos_menu(void);
void front_update_scr_pos_menu(void);
void front_update_diagnostic_overlay(void);
void front_init_diagnostic_overlay(void);
void front_commit_disp_options(void);
uint32 front_confirm_disp_options(void);
void front_update_disp_options_menu(void);
void front_snapshot_sound_options(void);
void front_restore_sound_options(void);
void front_init_disp_options_menu(void);
void front_restore_diagnostic_overlay(void);

#endif
