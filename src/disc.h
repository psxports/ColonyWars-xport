#ifndef DISC_H
#define DISC_H

#include "psx.h"

sint32 disc_wait_stream(void);
sint32 disc_wait_valid(void);
void disc_set_cd_volume(sint16 volume);
sint32 disc_draw_notice(void);
sint32 disc_prompt(void);
sint32 disc_pos_to_sector(CdlLOC *cd_pos);

#endif
