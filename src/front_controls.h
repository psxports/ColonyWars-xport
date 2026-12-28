#ifndef FRONT_CONTROLS_H
#define FRONT_CONTROLS_H

#include "frontend.h"
#include "video.h"

void front_commit_control_axis_calibration(void);
uint32 front_retain_control_viewer(void);
void front_init_control_axis_calibration(void);
void front_init_control_preset_menu(void);
void front_create_preview_objects(void);
uint32 front_prepare_model_bundle(const char *bundle_name);
void front_init_control_viewer(void);
void front_release_control_viewer(void);
void front_select_control_viewer_device(void);
void front_apply_control_preset(void);

#endif
