#include "audio_settings.h"

AUDIO_SETTINGS audio_settings;
AUDIO_PAUSE_OPTION pause_audio_options[3] = {
    {&audio_settings.music,   0, 32767},
    {&audio_settings.effects, 0, 255  },
    {&audio_settings.voice,   0, 32767},
};
