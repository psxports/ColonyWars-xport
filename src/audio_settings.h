#ifndef AUDIO_SETTINGS_H
#define AUDIO_SETTINGS_H

#include "xport.h"

typedef struct AUDIO_SETTINGS
{
    uint16 music, effects, voice, output;
    uint32 effects_quarter_level;
} AUDIO_SETTINGS;

typedef struct AUDIO_PAUSE_OPTION
{
    uint16 *const level;
    uint16 saved;
    const sint16 limit;
} AUDIO_PAUSE_OPTION;

extern AUDIO_SETTINGS audio_settings;
extern AUDIO_PAUSE_OPTION pause_audio_options[3];

#endif
