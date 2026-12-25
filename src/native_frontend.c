#include "game_functions.h"
#include <string.h>

const char front_control_label_storage[23][52] = {
    {67, 111, 110, 116, 114, 111, 108, 108, 101, 114, 0},
    {65, 110, 97, 108, 111, 103, 32, 106, 111, 121, 115, 116, 105, 99, 107, 0},
    {65, 110, 97, 108, 111, 103, 32, 67, 111, 110, 116, 114, 111, 108, 108, 101, 114, 0},
    {78, 97, 109, 99, 111, 32, 110, 101, 71, 99, 111, 110, 40, 116, 109, 41, 0},
    {77, 111, 117, 115, 101, 32, 99, 111, 110, 116, 114, 111, 108, 108, 101, 114, 0},
    {78, 111, 32, 99, 111, 110, 116, 114, 111, 108, 108, 101, 114, 0},
    {85, 110, 107, 110, 111, 119, 110, 32, 99, 111, 110, 116, 114, 111, 108, 108, 101, 114, 0},
    {77, 101, 116, 104, 111, 100, 0},
    {67, 101, 110, 116, 101, 114, 32, 116, 104, 101, 32, 99, 111, 110, 116, 114, 111, 108, 108, 101, 114, 32, 116, 104, 101, 110, 32, 112, 114, 101, 115, 115, 32, 126, 0},
    {65, 100, 106, 117, 115, 116, 32, 116, 104, 101, 32, 99, 111, 110, 116, 114, 111, 108, 108, 101, 114, 32, 116, 104, 101, 110, 32, 112, 114, 101, 115, 115, 32, 126, 0},
    {67, 101, 110, 116, 101, 114, 0},
    {80, 108, 97, 121, 0},
    {77, 97, 120, 105, 109, 117, 109, 0},
    {67, 117, 114, 114, 101, 110, 116, 0},
    {67, 97, 108, 105, 98, 114, 97, 116, 105, 110, 103, 32, 108, 101, 102, 116, 32, 115, 116, 105, 99, 107, 46, 46, 46, 0},
    {67, 97, 108, 105, 98, 114, 97, 116, 105, 110, 103, 32, 114, 105, 103, 104, 116, 32, 115, 116, 105, 99, 107, 46, 46, 46, 0},
    {80, 117, 115, 104, 32, 116, 111, 32, 116, 111, 112, 32, 108, 101, 102, 116, 32, 97, 110, 100, 32, 112, 114, 101, 115, 115, 32, 97, 110, 121, 32, 115, 104, 111, 117, 108, 100, 101, 114, 32, 98, 117, 116, 116, 111, 110, 46, 0},
    {67, 101, 110, 116, 101, 114, 32, 97, 110, 100, 32, 112, 114, 101, 115, 115, 32, 97, 110, 121, 32, 115, 104, 111, 117, 108, 100, 101, 114, 32, 98, 117, 116, 116, 111, 110, 46, 0},
    {80, 117, 115, 104, 32, 116, 111, 32, 98, 111, 116, 116, 111, 109, 32, 114, 105, 103, 104, 116, 32, 97, 110, 100, 32, 112, 114, 101, 115, 115, 32, 97, 110, 121, 32, 115, 104, 111, 117, 108, 100, 101, 114, 32, 98, 117, 116, 116, 111, 110, 46, 0},
    {80, 117, 115, 104, 32, 116, 111, 32, 116, 111, 112, 32, 108, 101, 102, 116, 32, 97, 110, 100, 32, 112, 114, 101, 115, 115, 32, 126, 32, 98, 117, 116, 116, 111, 110, 46, 0},
    {67, 101, 110, 116, 101, 114, 32, 97, 110, 100, 32, 112, 114, 101, 115, 115, 32, 126, 32, 98, 117, 116, 116, 111, 110, 46, 46, 0},
    {80, 117, 115, 104, 32, 116, 111, 32, 98, 111, 116, 116, 111, 109, 32, 114, 105, 103, 104, 116, 32, 97, 110, 100, 32, 112, 114, 101, 115, 115, 32, 126, 32, 98, 117, 116, 116, 111, 110, 46, 46, 0},
    {65, 110, 97, 108, 111, 103, 32, 99, 97, 108, 105, 98, 114, 97, 116, 105, 111, 110, 32, 99, 111, 109, 112, 108, 101, 116, 101, 100, 46, 0},
};
const char *const front_control_label_text[26] = {
    front_control_label_storage[0],
    front_control_label_storage[1],
    front_control_label_storage[2],
    front_control_label_storage[3],
    front_control_label_storage[4],
    front_control_label_storage[5],
    front_control_label_storage[6],
    front_control_label_storage[7],
    front_control_label_storage[8],
    front_control_label_storage[9],
    front_control_label_storage[9],
    front_control_label_storage[10],
    front_control_label_storage[11],
    front_control_label_storage[12],
    front_control_label_storage[13],
    front_control_label_storage[14],
    front_control_label_storage[15],
    front_control_label_storage[14],
    front_control_label_storage[15],
    front_control_label_storage[16],
    front_control_label_storage[17],
    front_control_label_storage[18],
    front_control_label_storage[19],
    front_control_label_storage[20],
    front_control_label_storage[21],
    front_control_label_storage[22],
};
const char *const *front_control_labels;

const char front_map_label_storage[9][45] = {
    {71, 97, 108, 108, 111, 110, 105, 103, 104, 101, 114, 32, 83, 121, 115, 116, 101, 109, 0},
    {68, 105, 111, 109, 101, 100, 101, 115, 32, 83, 121, 115, 116, 101, 109, 0},
    {68, 114, 97, 99, 111, 32, 83, 121, 115, 116, 101, 109, 0},
    {65, 108, 112, 104, 97, 32, 83, 121, 115, 116, 101, 109, 0},
    {83, 111, 108, 32, 83, 121, 115, 116, 101, 109, 0},
    {84, 104, 101, 114, 101, 32, 97, 114, 101, 32, 115, 111, 32, 109, 97, 110, 121, 32, 119, 97, 121, 115, 32, 97, 32, 119, 97, 114, 32, 99, 97, 110, 32, 116, 117, 114, 110, 59, 0},
    {106, 117, 115, 116, 32, 111, 110, 101, 32, 109, 105, 115, 115, 105, 111, 110, 32, 99, 97, 110, 32, 109, 97, 107, 101, 32, 97, 32, 100, 105, 102, 102, 101, 114, 101, 110, 99, 101, 46, 0},
    {80, 108, 101, 97, 115, 101, 32, 115, 101, 108, 101, 99, 116, 32, 116, 104, 101, 32, 97, 99, 116, 32, 102, 114, 111, 109, 32, 119, 104, 105, 99, 104, 32, 121, 111, 117, 32, 119, 105, 115, 104, 32, 116, 111, 0},
    {114, 101, 115, 117, 109, 101, 32, 116, 104, 101, 32, 115, 116, 114, 117, 103, 103, 108, 101, 32, 46, 0},
};
const char *const front_map_label_text[9] = {
    front_map_label_storage[0],
    front_map_label_storage[1],
    front_map_label_storage[2],
    front_map_label_storage[3],
    front_map_label_storage[4],
    front_map_label_storage[5],
    front_map_label_storage[6],
    front_map_label_storage[7],
    front_map_label_storage[8],
};
const char *const *front_map_labels;
const uint32 front_map_banks[27] = {
    466, 465, 465, 466, 466, 467, 467, 467, 467, 468, 468, 468, 468, 469, 469, 469, 469, 469, 469, 469, 469, 470, 470, 470, 470, 470, 470
};

FRONT_DATABASE_AUDIO front_database_audio;
FRONT_PREVIEW_STATE front_preview;
FRONT_HINTS front_hints;
const char front_hint_label_storage[6][9] = {
    {83, 69, 76, 69, 67, 84, 0},
    {67, 65, 78, 67, 69, 76, 0},
    {67, 79, 78, 70, 73, 82, 77, 0},
    {66, 65, 67, 75, 0},
    {65, 67, 67, 69, 80, 84, 0},
    {67, 79, 78, 84, 73, 78, 85, 69, 0},
};
const char *const front_hint_label_text[6] = {
    front_hint_label_storage[0],
    front_hint_label_storage[1],
    front_hint_label_storage[2],
    front_hint_label_storage[3],
    front_hint_label_storage[4],
    front_hint_label_storage[5],
};

FRONT_MAP_NODE front_map_nodes[27];
FRONT_MAP_POSITION front_map_positions[27];
const FRONT_MAP_DATA front_map_data[27] = {
    {{1, 1}, 6u, 0x00000000u, 0x00000000u},
    {{2, 90}, 3u, 0x00000000u, 0xFBAAAA96u},
    {{5, 3}, 5u, 0x00000000u, 0xFFFFFFC4u},
    {{4, 91}, 3u, 0xFFFFFFC4u, 0xA9AAAABEu},
    {{9, 91}, 3u, 0xFFFFFFECu, 0xA9AAAABEu},
    {{7, 6}, 5u, 0x0000003Cu, 0x00000014u},
    {{8, 9}, 5u, 0x00000014u, 0xFFFFFFECu},
    {{13, 8}, 5u, 0x00000064u, 0x0000003Cu},
    {{13, 9}, 1u, 0x0000003Cu, 0xFFFFFFECu},
    {{11, 10}, 5u, 0xFFFFFFECu, 0xFFFFFFC4u},
    {{12, 92}, 5u, 0xFFFFFFC4u, 0xFBBAAAA6u},
    {{93, 12}, 5u, 0x00000014u, 0xFFFFFFECu},
    {{93, 92}, 1u, 0xFFFFFFECu, 0xFBBAAAA6u},
    {{15, 14}, 5u, 0x00000064u, 0x0000003Cu},
    {{16, 94}, 5u, 0x0000003Cu, 0xF3BBBBA3u},
    {{17, 16}, 5u, 0x0000008Cu, 0x00000064u},
    {{17, 94}, 1u, 0x00000064u, 0xF3BBBBA3u},
    {{18, 94}, 5u, 0x0000008Cu, 0xF3BBBBA3u},
    {{95, 94}, 3u, 0x0000008Cu, 0xF3BBBBA3u},
    {{255, 255}, 0u, 0xFFFFFFFFu, 0x81FF0000u},
    {{255, 255}, 0u, 0xFFFFFFC4u, 0x81FF0000u},
    {{255, 255}, 0u, 0xFFFFFFC4u, 0x81FF0000u},
    {{255, 255}, 0u, 0xFFFFFFC4u, 0x81FF0000u},
    {{255, 255}, 0u, 0x00000014u, 0x81FF0000u},
    {{255, 255}, 0u, 0x0000003Cu, 0x81FF0000u},
    {{96, 255}, 0u, 0x0000008Cu, 0x81FF0000u},
    {{0, 0}, 0u, 0x0000008Cu, 0x00000000u},
};

FRONT_CAMPAIGN_MAP front_campaign_map;
FRONT_CONTROL_VIEW front_control_view;
uint32 front_projection_distance;
FRONT_SOUND_OPTIONS front_sound_options;
const char front_sound_option_storage[8][14] = {
    {77, 85, 83, 73, 67, 32, 86, 79, 76, 85, 77, 69, 0},
    {83, 70, 88, 32, 86, 79, 76, 85, 77, 69, 0},
    {83, 80, 69, 69, 67, 72, 32, 86, 79, 76, 85, 77, 69, 0},
    {77, 79, 68, 69, 0},
    {88, 65, 32, 84, 82, 65, 67, 75, 32, 84, 69, 83, 84, 0},
    {77, 111, 110, 111, 0},
    {83, 116, 101, 114, 101, 111, 0},
    {83, 117, 114, 114, 111, 117, 110, 100, 0},
};
const char *const front_sound_option_text[8] = {
    front_sound_option_storage[0],
    front_sound_option_storage[1],
    front_sound_option_storage[2],
    front_sound_option_storage[3],
    front_sound_option_storage[4],
    front_sound_option_storage[5],
    front_sound_option_storage[6],
    front_sound_option_storage[7],
};

FRONT_STATISTICS front_statistics;
const char front_statistics_text_storage[24][29] = {
    {78, 97, 118, 121, 32, 70, 105, 103, 104, 116, 101, 114, 32, 76, 111, 115, 115, 101, 115, 0},
    {78, 97, 118, 121, 32, 70, 108, 101, 101, 116, 32, 76, 111, 115, 115, 101, 115, 0},
    {76, 101, 97, 103, 117, 101, 32, 70, 105, 103, 104, 116, 101, 114, 32, 76, 111, 115, 115, 101, 115, 0},
    {76, 101, 97, 103, 117, 101, 32, 70, 108, 101, 101, 116, 32, 76, 111, 115, 115, 101, 115, 0},
    {80, 105, 108, 111, 116, 32, 70, 105, 103, 104, 116, 101, 114, 32, 75, 105, 108, 108, 115, 0},
    {80, 105, 108, 111, 116, 32, 70, 108, 101, 101, 116, 32, 75, 105, 108, 108, 115, 0},
    {70, 114, 105, 101, 110, 100, 108, 121, 32, 70, 105, 114, 101, 32, 70, 105, 103, 104, 116, 101, 114, 32, 76, 111, 115, 115, 101, 115, 0},
    {70, 114, 105, 101, 110, 100, 108, 121, 32, 70, 105, 114, 101, 32, 70, 108, 101, 101, 116, 32, 76, 111, 115, 115, 101, 115, 0},
    {67, 114, 97, 102, 116, 32, 65, 98, 97, 110, 100, 111, 110, 101, 100, 32, 105, 110, 32, 84, 104, 101, 97, 116, 101, 114, 32, 58, 0},
    {70, 108, 105, 103, 104, 116, 32, 84, 105, 109, 101, 32, 76, 111, 103, 103, 101, 100, 0},
    {84, 104, 105, 115, 32, 77, 105, 115, 115, 105, 111, 110, 0},
    {84, 111, 116, 97, 108, 0},
    {82, 97, 110, 107, 32, 58, 0},
    {80, 97, 115, 115, 119, 111, 114, 100, 32, 58, 32, 37, 115, 0},
    {80, 105, 108, 111, 116, 32, 75, 105, 108, 108, 115, 0},
    {0},
    {66, 69, 76, 73, 69, 86, 69, 82, 0},
    {70, 82, 69, 69, 68, 79, 77, 32, 70, 73, 71, 72, 84, 69, 82, 0},
    {67, 82, 85, 83, 65, 68, 69, 82, 0},
    {85, 80, 72, 79, 76, 68, 69, 82, 32, 79, 70, 32, 84, 72, 69, 32, 76, 65, 87, 0},
    {80, 82, 69, 83, 69, 82, 86, 69, 82, 32, 79, 70, 32, 76, 73, 70, 69, 0},
    {80, 82, 79, 84, 69, 67, 84, 79, 82, 32, 79, 70, 32, 73, 78, 78, 79, 67, 69, 78, 67, 69, 0},
    {68, 69, 70, 69, 78, 68, 69, 82, 32, 79, 70, 32, 74, 85, 83, 84, 73, 67, 69, 0},
    {83, 79, 78, 32, 79, 70, 32, 84, 72, 69, 32, 76, 69, 65, 71, 85, 69, 0},
};
const char *const front_statistics_label_text[15] = {
    front_statistics_text_storage[0],
    front_statistics_text_storage[1],
    front_statistics_text_storage[2],
    front_statistics_text_storage[3],
    front_statistics_text_storage[4],
    front_statistics_text_storage[5],
    front_statistics_text_storage[6],
    front_statistics_text_storage[7],
    front_statistics_text_storage[8],
    front_statistics_text_storage[9],
    front_statistics_text_storage[10],
    front_statistics_text_storage[11],
    front_statistics_text_storage[12],
    front_statistics_text_storage[13],
    front_statistics_text_storage[14],
};
const char *const front_statistics_rank_text[9] = {
    front_statistics_text_storage[15],
    front_statistics_text_storage[16],
    front_statistics_text_storage[17],
    front_statistics_text_storage[18],
    front_statistics_text_storage[19],
    front_statistics_text_storage[20],
    front_statistics_text_storage[21],
    front_statistics_text_storage[22],
    front_statistics_text_storage[23],
};

const char front_control_action_storage[16][19] = {
    {98, 97, 110, 107, 32, 108, 101, 102, 116, 0},
    {98, 97, 110, 107, 32, 114, 105, 103, 104, 116, 0},
    {100, 105, 118, 101, 0},
    {99, 108, 105, 109, 98, 0},
    {114, 111, 108, 108, 32, 108, 101, 102, 116, 0},
    {114, 111, 108, 108, 32, 114, 105, 103, 104, 116, 0},
    {114, 101, 118, 101, 114, 115, 101, 32, 116, 104, 114, 117, 115, 116, 0},
    {102, 111, 114, 119, 97, 114, 100, 32, 116, 104, 114, 117, 115, 116, 0},
    {99, 104, 97, 110, 103, 101, 32, 112, 114, 105, 109, 97, 114, 121, 0},
    {102, 105, 114, 101, 32, 112, 114, 105, 109, 97, 114, 121, 0},
    {99, 104, 97, 110, 103, 101, 32, 115, 101, 99, 111, 110, 100, 97, 114, 121, 0},
    {97, 114, 109, 47, 102, 105, 114, 101, 32, 115, 101, 99, 111, 110, 100, 97, 114, 121, 0},
    {114, 101, 97, 114, 32, 118, 105, 101, 119, 0},
    {97, 102, 116, 101, 114, 98, 117, 114, 110, 101, 114, 0},
    {99, 104, 97, 110, 103, 101, 32, 118, 105, 101, 119, 0},
    {112, 97, 117, 115, 101, 0},
};
const char *const front_control_action_text[17] = {
    front_control_action_storage[0],
    front_control_action_storage[1],
    front_control_action_storage[2],
    front_control_action_storage[3],
    front_control_action_storage[4],
    front_control_action_storage[5],
    front_control_action_storage[6],
    front_control_action_storage[7],
    front_control_action_storage[8],
    front_control_action_storage[9],
    front_control_action_storage[10],
    front_control_action_storage[11],
    front_control_action_storage[12],
    front_control_action_storage[12],
    front_control_action_storage[13],
    front_control_action_storage[14],
    front_control_action_storage[15],
};
const FRONT_CONTROL_GUIDE front_control_diagram_defaults[3][32] = {
    {
        {{204, 205, 84, 205, 84, 184}, NULL, 0},
        {{436, 205, 556, 205, 556, 184}, NULL, 1},
        {{196, 218, 64, 218, 64, 168}, NULL, 0},
        {{444, 218, 576, 218, 576, 168}, NULL, 1},
        {{434, 250, 608, 250, 608, 232}, NULL, 1},
        {{459, 288, 491, 288, 491, 288}, NULL, 0},
        {{434, 326, 608, 326, 608, 344}, NULL, 1},
        {{377, 306, 376, 306, 376, 370}, NULL, 0},
        {{299, 277, 299, 277, 299, 232}, NULL, 4},
        {{0, 0, 0, 0, 0, 0}, NULL, 3},
        {{0, 0, 0, 0, 0, 0}, NULL, 3},
        {{341, 277, 341, 277, 341, 216}, NULL, 4},
        {{224, 250, 32, 250, 32, 232}, NULL, 0},
        {{249, 306, 249, 306, 249, 370}, NULL, 1},
        {{224, 326, 32, 326, 32, 344}, NULL, 0},
        {{181, 288, 149, 288, 149, 288}, NULL, 1},
        {{282, 176, 226, 176, 226, 192}, NULL, 5},
        {{358, 176, 414, 176, 414, 192}, NULL, 5},
        {{282, 176, 257, 176, 257, 218}, NULL, 5},
        {{358, 176, 379, 176, 379, 218}, NULL, 5},
        {{434, 250, 608, 250, 608, 232}, NULL, 1},
        {{459, 288, 491, 288, 491, 288}, NULL, 0},
        {{410, 296, 410, 265, 491, 265}, NULL, 0},
        {{377, 269, 377, 265, 491, 265}, NULL, 0},
        {{0, 0, 0, 0, 0, 0}, NULL, 0},
        {{0, 0, 0, 0, 0, 0}, NULL, 0},
        {{0, 0, 0, 0, 0, 0}, NULL, 0},
        {{0, 0, 0, 0, 0, 0}, NULL, 0},
        {{0, 0, 0, 0, 0, 0}, NULL, 0},
        {{0, 0, 0, 0, 0, 0}, NULL, 0},
        {{0, 0, 0, 0, 0, 0}, NULL, 0},
        {{0, 0, 0, 0, 0, 0}, NULL, 0},
    },
    {
        {{204, 205, 84, 205, 84, 184}, NULL, 0},
        {{436, 205, 556, 205, 556, 184}, NULL, 1},
        {{196, 218, 64, 218, 64, 168}, NULL, 0},
        {{444, 218, 576, 218, 576, 168}, NULL, 1},
        {{434, 250, 608, 250, 608, 232}, NULL, 1},
        {{459, 288, 491, 288, 491, 288}, NULL, 0},
        {{434, 326, 608, 326, 608, 344}, NULL, 1},
        {{377, 306, 376, 306, 376, 370}, NULL, 0},
        {{299, 277, 299, 277, 299, 232}, NULL, 4},
        {{279, 344, 279, 344, 160, 344}, NULL, 1},
        {{361, 344, 361, 344, 480, 344}, NULL, 0},
        {{341, 277, 341, 277, 341, 216}, NULL, 4},
        {{224, 250, 32, 250, 32, 232}, NULL, 0},
        {{249, 306, 249, 306, 249, 370}, NULL, 1},
        {{224, 326, 32, 326, 32, 344}, NULL, 0},
        {{181, 288, 149, 288, 149, 288}, NULL, 1},
        {{282, 176, 226, 176, 226, 192}, NULL, 5},
        {{358, 176, 414, 176, 414, 192}, NULL, 5},
        {{282, 176, 257, 176, 257, 218}, NULL, 5},
        {{358, 176, 379, 176, 379, 218}, NULL, 5},
        {{434, 250, 608, 250, 608, 232}, NULL, 1},
        {{459, 288, 491, 288, 491, 288}, NULL, 0},
        {{434, 326, 608, 326, 608, 344}, NULL, 1},
        {{377, 306, 376, 306, 376, 370}, NULL, 0},
        {{332, 338, 332, 400, 480, 400}, NULL, 0},
        {{388, 338, 388, 301, 480, 301}, NULL, 0},
        {{361, 310, 361, 272, 480, 272}, NULL, 0},
        {{361, 362, 361, 371, 480, 371}, NULL, 0},
        {{252, 338, 252, 301, 160, 301}, NULL, 1},
        {{308, 338, 308, 400, 160, 400}, NULL, 1},
        {{279, 310, 279, 272, 160, 272}, NULL, 1},
        {{279, 362, 279, 371, 160, 371}, NULL, 1},
    },
    {
        {{272, 300, 272, 300, 272, 384}, NULL, 1},
        {{368, 300, 368, 300, 368, 384}, NULL, 0},
        {{252, 268, 242, 268, 242, 368}, NULL, 1},
        {{388, 268, 398, 268, 398, 368}, NULL, 0},
        {{336, 250, 336, 250, 336, 228}, NULL, 0},
        {{336, 300, 336, 300, 336, 400}, NULL, 0},
        {{304, 300, 304, 300, 304, 400}, NULL, 1},
        {{304, 250, 304, 250, 304, 228}, NULL, 1},
        {{220, 245, 220, 245, 220, 176}, NULL, 1},
        {{0, 0, 0, 0, 0, 0}, NULL, 3},
        {{0, 0, 0, 0, 0, 0}, NULL, 0},
        {{242, 245, 242, 245, 242, 192}, NULL, 0},
        {{442, 200, 442, 178, 402, 178}, NULL, 1},
        {{453, 210, 453, 210, 494, 210}, NULL, 0},
        {{442, 220, 442, 226, 494, 226}, NULL, 0},
        {{431, 210, 402, 210, 402, 194}, NULL, 1},
        {{282, 176, 226, 176, 226, 192}, NULL, 5},
        {{358, 176, 414, 176, 414, 192}, NULL, 5},
        {{282, 176, 257, 176, 257, 218}, NULL, 5},
        {{379, 218, 336, 218, 336, 184}, NULL, 5},
        {{326, 266, 320, 266, 320, 218}, NULL, 4},
        {{326, 282, 320, 282, 320, 218}, NULL, 4},
        {{314, 282, 320, 282, 320, 218}, NULL, 4},
        {{314, 266, 320, 266, 320, 218}, NULL, 4},
        {{426, 272, 426, 304, 494, 304}, NULL, 0},
        {{470, 272, 470, 272, 494, 272}, NULL, 0},
        {{448, 256, 448, 256, 494, 256}, NULL, 0},
        {{448, 288, 448, 288, 494, 288}, NULL, 0},
        {{172, 272, 172, 272, 146, 272}, NULL, 1},
        {{217, 272, 217, 304, 146, 304}, NULL, 1},
        {{192, 256, 192, 256, 146, 256}, NULL, 1},
        {{192, 288, 192, 288, 146, 288}, NULL, 1},
    },
};
FRONT_CONTROL_GUIDE front_control_diagrams[3][32];
FRONT_CONTROL_GUIDE *front_control_diagram;

const FRONT_NAVIGATION *front_navigation_current;
static const FRONT_CALLBACK front_action_callbacks[36] = {
    { front_select_initial_campaign_file, NULL },
    { front_noop_f37c, NULL },
    { front_clear_menu_transition, NULL },
    { front_snapshot_sound_options, NULL },
    { front_commit_display_options, NULL },
    { NULL, front_retain_control_viewer },
    { NULL, front_save_campaign_selection },
    { front_select_campaign_mission, NULL },
    { front_format_selected_card, NULL },
    { NULL, front_erase_selected_card_media },
    { NULL, front_probe_selected_card_media },
    { front_apply_control_preset, NULL },
    { front_commit_control_axis_calibration, NULL },
    { front_clear_password_confirmation, NULL },
    { front_apply_confirmed_password, NULL },
    { front_commit_screen_position, NULL },
    { NULL, front_select_language },
    { NULL, front_request_intro },
    { front_request_mode_seven, NULL },
    { front_request_mode_five, NULL },
    { NULL, front_leave_menu },
    { NULL, front_retain_briefing_view },
    { NULL, front_leave_briefing_view },
    { front_copy_selected_system_name, NULL },
    { NULL, front_play_system_audio_first },
    { NULL, front_play_system_audio_second },
    { NULL, front_play_system_audio_third },
    { NULL, front_stop_system_audio },
    { NULL, front_retain_system_database },
    { NULL, front_play_body_audio_first },
    { NULL, front_play_body_audio_second },
    { NULL, front_play_body_audio_third },
    { front_select_database_mission, NULL },
    { front_request_mode_six, NULL },
    { NULL, front_request_card_setup },
    { campaign_reset, NULL },
};

static const uint8 front_navigation_direction_0[15] = { 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45 };
static const uint8 front_navigation_direction_1[5] = { 35, 31, 32, 33, 34 };
static const uint8 front_navigation_direction_2[5] = { 32, 33, 34, 35, 31 };
static const uint8 front_navigation_direction_3[2] = { 32, 31 };
static const uint8 front_navigation_direction_4[2] = { 32, 31 };
static const uint8 front_navigation_direction_5[2] = { 32, 31 };
static const uint8 front_navigation_direction_6[2] = { 32, 31 };
static const uint8 front_navigation_direction_7[4] = { 34, 31, 32, 33 };
static const uint8 front_navigation_direction_8[4] = { 32, 33, 34, 31 };
static const uint8 front_navigation_direction_9[1] = { 31 };
static const uint8 front_navigation_direction_10[1] = { 31 };
static const uint8 front_navigation_direction_11[1] = { 31 };
static const uint8 front_navigation_direction_12[1] = { 31 };
static const uint8 front_navigation_direction_13[1] = { 31 };
static const uint8 front_navigation_direction_14[1] = { 31 };
static const uint8 front_navigation_direction_15[1] = { 31 };
static const uint8 front_navigation_direction_16[1] = { 31 };
static const uint8 front_navigation_direction_17[1] = { 31 };
static const uint8 front_navigation_direction_18[1] = { 31 };
static const uint8 front_navigation_direction_19[1] = { 31 };
static const uint8 front_navigation_direction_20[1] = { 31 };
static const uint8 front_navigation_direction_21[1] = { 31 };
static const uint8 front_navigation_direction_22[1] = { 31 };
static const uint8 front_navigation_direction_23[2] = { 32, 31 };
static const uint8 front_navigation_direction_24[2] = { 32, 31 };
static const uint8 front_navigation_direction_25[1] = { 31 };
static const uint8 front_navigation_direction_26[1] = { 31 };
static const uint8 front_navigation_direction_27[1] = { 31 };
static const uint8 front_navigation_direction_28[1] = { 31 };
static const uint8 front_navigation_direction_29[4] = { 34, 31, 32, 33 };
static const uint8 front_navigation_direction_30[4] = { 32, 33, 34, 31 };
static const uint8 front_navigation_direction_31[4] = { 34, 31, 32, 33 };
static const uint8 front_navigation_direction_32[4] = { 32, 33, 34, 31 };
static const uint8 front_navigation_direction_33[2] = { 32, 31 };
static const uint8 front_navigation_direction_34[2] = { 32, 31 };
static const uint8 front_navigation_direction_35[1] = { 31 };
static const uint8 front_navigation_direction_36[1] = { 31 };
static const uint8 front_navigation_direction_37[2] = { 32, 31 };
static const uint8 front_navigation_direction_38[2] = { 32, 31 };
static const uint8 front_navigation_direction_39[2] = { 32, 31 };
static const uint8 front_navigation_direction_40[2] = { 32, 31 };
static const uint8 front_navigation_direction_41[1] = { 31 };
static const uint8 front_navigation_direction_42[1] = { 31 };
static const uint8 front_navigation_direction_43[7] = { 37, 31, 32, 33, 34, 35, 36 };
static const uint8 front_navigation_direction_44[7] = { 32, 33, 34, 35, 36, 37, 31 };
static const uint8 front_navigation_direction_45[9] = { 39, 31, 32, 33, 34, 35, 36, 37, 38 };
static const uint8 front_navigation_direction_46[9] = { 32, 33, 34, 35, 36, 37, 38, 39, 31 };
static const uint8 front_navigation_direction_47[4] = { 34, 31, 32, 33 };
static const uint8 front_navigation_direction_48[4] = { 32, 33, 34, 31 };
static const uint8 front_navigation_direction_49[9] = { 39, 31, 32, 33, 34, 35, 36, 37, 38 };
static const uint8 front_navigation_direction_50[9] = { 32, 33, 34, 35, 36, 37, 38, 39, 31 };
static const uint8 front_navigation_direction_51[4] = { 34, 31, 32, 33 };
static const uint8 front_navigation_direction_52[4] = { 32, 33, 34, 31 };
static const uint8 front_navigation_direction_53[15] = { 45, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44 };
static const uint8 front_navigation_direction_54[15] = { 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 31 };
static const uint8 front_navigation_direction_55[6] = { 36, 31, 32, 33, 34, 35 };
static const uint8 front_navigation_direction_56[6] = { 32, 33, 34, 35, 36, 31 };
static const uint8 front_navigation_direction_57[3] = { 33, 31, 32 };
static const uint8 front_navigation_direction_58[3] = { 32, 33, 31 };
static const uint8 front_navigation_direction_59[5] = { 35, 31, 32, 33, 34 };
static const uint8 front_navigation_direction_60[5] = { 32, 33, 34, 35, 31 };
static const uint8 front_navigation_direction_61[2] = { 32, 31 };
static const uint8 front_navigation_direction_62[2] = { 32, 31 };
static const uint8 front_navigation_direction_63[5] = { 35, 31, 32, 33, 34 };
static const uint8 front_navigation_direction_64[5] = { 32, 33, 34, 35, 31 };
static const uint8 front_navigation_direction_65[5] = { 35, 31, 32, 33, 34 };
static const uint8 front_navigation_direction_66[5] = { 32, 33, 34, 35, 31 };
static const uint8 front_navigation_direction_67[6] = { 36, 31, 32, 33, 34, 35 };
static const uint8 front_navigation_direction_68[6] = { 32, 33, 34, 35, 36, 31 };

static const FRONT_NAV_ACTION front_navigation_actions_0[6] = {
    { 5, &front_action_callbacks[0] },
    { 1, &front_action_callbacks[1] },
    { 23, &front_action_callbacks[1] },
    { 43, &front_action_callbacks[1] },
    { 7, &front_action_callbacks[2] },
    { 38, &front_action_callbacks[2] },
};

static const FRONT_NAV_ACTION front_navigation_actions_1[2] = {
    { 26, &front_action_callbacks[0] },
    { 42, &front_action_callbacks[34] },
};

static const FRONT_NAV_ACTION front_navigation_actions_2[2] = {
    { 0, &front_action_callbacks[1] },
    { 5, &front_action_callbacks[35] },
};

static const FRONT_NAV_ACTION front_navigation_actions_3[1] = {
    { 35, &front_action_callbacks[1] },
};

static const FRONT_NAV_ACTION front_navigation_actions_4[7] = {
    { 10, &front_action_callbacks[1] },
    { 11, &front_action_callbacks[1] },
    { 12, &front_action_callbacks[1] },
    { 13, &front_action_callbacks[1] },
    { 14, &front_action_callbacks[1] },
    { 15, &front_action_callbacks[1] },
    { 16, &front_action_callbacks[1] },
};

static const FRONT_NAV_ACTION front_navigation_actions_5[1] = {
    { 9, &front_action_callbacks[1] },
};

static const FRONT_NAV_ACTION front_navigation_actions_6[1] = {
    { 9, &front_action_callbacks[1] },
};

static const FRONT_NAV_ACTION front_navigation_actions_7[1] = {
    { 9, &front_action_callbacks[1] },
};

static const FRONT_NAV_ACTION front_navigation_actions_8[1] = {
    { 9, &front_action_callbacks[1] },
};

static const FRONT_NAV_ACTION front_navigation_actions_9[1] = {
    { 9, &front_action_callbacks[8] },
};

static const FRONT_NAV_ACTION front_navigation_actions_10[1] = {
    { 9, &front_action_callbacks[9] },
};

static const FRONT_NAV_ACTION front_navigation_actions_11[1] = {
    { 9, &front_action_callbacks[10] },
};

static const FRONT_NAV_ACTION front_navigation_actions_12[2] = {
    { 17, &front_action_callbacks[5] },
    { 18, &front_action_callbacks[5] },
};

static const FRONT_NAV_ACTION front_navigation_actions_13[1] = {
    { 4, &front_action_callbacks[11] },
};

static const FRONT_NAV_ACTION front_navigation_actions_14[1] = {
    { 4, &front_action_callbacks[12] },
};

static const FRONT_NAV_ACTION front_navigation_actions_15[5] = {
    { 1, &front_action_callbacks[3] },
    { 1, &front_action_callbacks[3] },
    { 1, &front_action_callbacks[3] },
    { 1, &front_action_callbacks[3] },
    { 1, &front_action_callbacks[3] },
};

static const FRONT_NAV_ACTION front_navigation_actions_16[4] = {
    { 1, &front_action_callbacks[4] },
    { 1, &front_action_callbacks[4] },
    { 1, &front_action_callbacks[4] },
    { 21, &front_action_callbacks[4] },
};

static const FRONT_NAV_ACTION front_navigation_actions_17[1] = {
    { 3, &front_action_callbacks[15] },
};

static const FRONT_NAV_ACTION front_navigation_actions_18[2] = {
    { 19, &front_action_callbacks[13] },
    { 1, &front_action_callbacks[14] },
};

static const FRONT_NAV_ACTION front_navigation_actions_19[2] = {
    { 1, &front_action_callbacks[16] },
    { 1, &front_action_callbacks[16] },
};

static const FRONT_NAV_ACTION front_navigation_actions_20[1] = {
    { 3, &front_action_callbacks[1] },
};

static const FRONT_NAV_ACTION front_navigation_actions_21[2] = {
    { 6, &front_action_callbacks[1] },
    { 6, &front_action_callbacks[1] },
};

static const FRONT_NAV_ACTION front_navigation_actions_22[1] = {
    { 5, &front_action_callbacks[1] },
};

static const FRONT_NAV_ACTION front_navigation_actions_23[7] = {
    { 36, &front_action_callbacks[6] },
    { 26, &front_action_callbacks[7] },
    { 26, &front_action_callbacks[7] },
    { 26, &front_action_callbacks[7] },
    { 26, &front_action_callbacks[7] },
    { 26, &front_action_callbacks[7] },
    { 26, &front_action_callbacks[7] },
};

static const FRONT_NAV_ACTION front_navigation_actions_24[1] = {
    { 5, &front_action_callbacks[1] },
};

static const FRONT_NAV_ACTION front_navigation_actions_25[10] = {
    { 29, &front_action_callbacks[23] },
    { 29, &front_action_callbacks[23] },
    { 29, &front_action_callbacks[23] },
    { 29, &front_action_callbacks[23] },
    { 29, &front_action_callbacks[23] },
    { 29, &front_action_callbacks[23] },
    { 29, &front_action_callbacks[23] },
    { 29, &front_action_callbacks[23] },
    { 29, &front_action_callbacks[23] },
    { 29, &front_action_callbacks[23] },
};

static const FRONT_NAV_ACTION front_navigation_actions_26[4] = {
    { 29, &front_action_callbacks[24] },
    { 29, &front_action_callbacks[25] },
    { 29, &front_action_callbacks[26] },
    { 30, &front_action_callbacks[27] },
};

static const FRONT_NAV_ACTION front_navigation_actions_27[10] = {
    { 31, &front_action_callbacks[28] },
    { 31, &front_action_callbacks[28] },
    { 31, &front_action_callbacks[28] },
    { 31, &front_action_callbacks[28] },
    { 31, &front_action_callbacks[28] },
    { 31, &front_action_callbacks[28] },
    { 31, &front_action_callbacks[28] },
    { 31, &front_action_callbacks[28] },
    { 31, &front_action_callbacks[28] },
    { 31, &front_action_callbacks[28] },
};

static const FRONT_NAV_ACTION front_navigation_actions_28[4] = {
    { 31, &front_action_callbacks[29] },
    { 31, &front_action_callbacks[30] },
    { 31, &front_action_callbacks[31] },
    { 32, &front_action_callbacks[27] },
};

static const FRONT_NAV_ACTION front_navigation_actions_29[15] = {
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
    { 32, &front_action_callbacks[1] },
};

static const FRONT_NAV_ACTION front_navigation_actions_30[6] = {
    { 40, &front_action_callbacks[32] },
    { 40, &front_action_callbacks[32] },
    { 40, &front_action_callbacks[32] },
    { 40, &front_action_callbacks[32] },
    { 40, &front_action_callbacks[32] },
    { 40, &front_action_callbacks[32] },
};

static const FRONT_NAV_ACTION front_navigation_actions_31[4] = {
    { 23, &front_action_callbacks[17] },
    { 37, &front_action_callbacks[1] },
    { 23, &front_action_callbacks[18] },
    { 36, &front_action_callbacks[19] },
};

static const FRONT_NAV_ACTION front_navigation_actions_32[5] = {
    { 37, &front_action_callbacks[33] },
    { 37, &front_action_callbacks[33] },
    { 37, &front_action_callbacks[33] },
    { 37, &front_action_callbacks[33] },
    { 37, &front_action_callbacks[33] },
};

static const FRONT_NAV_ACTION front_navigation_actions_33[1] = {
    { 23, &front_action_callbacks[1] },
};

static const FRONT_NAV_ACTION front_navigation_actions_34[2] = {
    { 26, &front_action_callbacks[20] },
    { 26, &front_action_callbacks[21] },
};

static const FRONT_NAV_ACTION front_navigation_actions_35[1] = {
    { 26, &front_action_callbacks[22] },
};

static const FRONT_NAV_ACTION front_navigation_actions_36[6] = {
    { 2, &front_action_callbacks[2] },
    { 3, &front_action_callbacks[2] },
    { 4, &front_action_callbacks[2] },
    { 8, &front_action_callbacks[2] },
    { 19, &front_action_callbacks[2] },
    { 22, &front_action_callbacks[2] },
};

static const FRONT_NAV_ACTION front_navigation_actions_37[6] = {
    { 26, &front_action_callbacks[2] },
    { 33, &front_action_callbacks[2] },
    { 6, &front_action_callbacks[2] },
    { 28, &front_action_callbacks[2] },
    { 35, &front_action_callbacks[1] },
    { 20, &front_action_callbacks[2] },
};

static const FRONT_NAV_ACTION front_navigation_actions_38[7] = {
    { 7, &front_action_callbacks[6] },
    { 26, &front_action_callbacks[7] },
    { 26, &front_action_callbacks[7] },
    { 26, &front_action_callbacks[7] },
    { 26, &front_action_callbacks[7] },
    { 26, &front_action_callbacks[7] },
    { 26, &front_action_callbacks[7] },
};

const FRONT_NAVIGATION front_navigation[44] = {
    { { front_navigation_direction_1, front_navigation_direction_2, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_0, 0 },
    { { front_navigation_direction_63, front_navigation_direction_64, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_36, 0 },
    { { front_navigation_direction_29, front_navigation_direction_30, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_15, 1 },
    { { front_navigation_direction_31, front_navigation_direction_32, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_16, 1 },
    { { front_navigation_direction_23, front_navigation_direction_24, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_12, 1 },
    { { front_navigation_direction_65, front_navigation_direction_66, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_37, 0 },
    { { front_navigation_direction_39, front_navigation_direction_40, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_21, 5 },
    { { front_navigation_direction_43, front_navigation_direction_44, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_38, 0 },
    { { front_navigation_direction_7, front_navigation_direction_8, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_4, 1 },
    { { front_navigation_direction_7, front_navigation_direction_8, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_4, 1 },
    { { front_navigation_direction_9, front_navigation_direction_10, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_5, 9 },
    { { front_navigation_direction_11, front_navigation_direction_12, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_6, 9 },
    { { front_navigation_direction_13, front_navigation_direction_14, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_7, 9 },
    { { front_navigation_direction_15, front_navigation_direction_16, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_8, 9 },
    { { front_navigation_direction_17, front_navigation_direction_18, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_9, 9 },
    { { front_navigation_direction_19, front_navigation_direction_20, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_10, 9 },
    { { front_navigation_direction_21, front_navigation_direction_22, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_11, 9 },
    { { front_navigation_direction_25, front_navigation_direction_26, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_13, 4 },
    { { front_navigation_direction_27, front_navigation_direction_28, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_14, 4 },
    { { front_navigation_direction_33, front_navigation_direction_34, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_18, 1 },
    { { front_navigation_direction_41, front_navigation_direction_42, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_22, 5 },
    { { front_navigation_direction_0, front_navigation_direction_0, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_17, 3 },
    { { front_navigation_direction_35, front_navigation_direction_36, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_19, 1 },
    { { front_navigation_direction_57, front_navigation_direction_58, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_31, 0 },
    { { front_navigation_direction_0, front_navigation_direction_0, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_33, 23 },
    { { front_navigation_direction_37, front_navigation_direction_38, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_20, 3 },
    { { front_navigation_direction_61, front_navigation_direction_62, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_34, 5 },
    { { front_navigation_direction_0, front_navigation_direction_0, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_35, 26 },
    { { front_navigation_direction_45, front_navigation_direction_46, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_25, 5 },
    { { front_navigation_direction_47, front_navigation_direction_48, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_26, 28 },
    { { front_navigation_direction_49, front_navigation_direction_50, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_27, 29 },
    { { front_navigation_direction_51, front_navigation_direction_52, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_28, 30 },
    { { front_navigation_direction_53, front_navigation_direction_54, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_29, 31 },
    { { front_navigation_direction_0, front_navigation_direction_0, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_24, 5 },
    { { front_navigation_direction_67, front_navigation_direction_68, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_37, 0 },
    { { front_navigation_direction_55, front_navigation_direction_56, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_30, 5 },
    { { front_navigation_direction_43, front_navigation_direction_44, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_23, 5 },
    { { front_navigation_direction_59, front_navigation_direction_60, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_32, 23 },
    { { front_navigation_direction_3, front_navigation_direction_4, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_1, 5 },
    { { front_navigation_direction_45, front_navigation_direction_46, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_25, 5 },
    { { front_navigation_direction_61, front_navigation_direction_62, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_34, 35 },
    { { front_navigation_direction_3, front_navigation_direction_4, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_3, 5 },
    { { front_navigation_direction_11, front_navigation_direction_12, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_6, 38 },
    { { front_navigation_direction_5, front_navigation_direction_6, front_navigation_direction_0, front_navigation_direction_0 }, front_navigation_actions_2, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_0[39] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 31, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 31, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 29, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 184, 35, 0, 54, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 180, 35, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_1[39] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 184, 35, 0, 54, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 180, 35, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_2[36] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_3[36] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 26, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 26, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 21, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 54, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_4[33] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0, 0, 0 },
    { 13, 0, 0, 0, 0, 0, 0, 0, 11, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 11, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_5[39] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 33, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 184, 35, 0, 54, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 180, 35, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 170, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_6[36] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 10, 4, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_7[42] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 184, 35, 0, 54, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 180, 35, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 214, 36, 0, 55, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 210, 36, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 244, 37, 0, 56, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 240, 37, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_8[37] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0 },
    { 13, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 170, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_9[37] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 13, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 9, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 9, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 170, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_10[29] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0 },
    { 13, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_11[29] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0 },
    { 13, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_12[29] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0 },
    { 13, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_13[29] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0 },
    { 13, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 13, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 13, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_14[31] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 9, 0, 0, 0, 0, 0, 0 },
    { 13, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 9, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 14, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 14, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_15[31] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0 },
    { 13, 0, 0, 0, 0, 0, 0, 0, 9, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 9, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 15, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 15, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_16[31] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 11, 0, 0, 0, 0, 0, 0 },
    { 13, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 11, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 16, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 16, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_17[29] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 13, 0, 0, 0, 0, 0, 0 },
    { 13, 0, 0, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 13, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_18[29] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 14, 0, 0, 0, 0, 0, 0 },
    { 13, 0, 0, 0, 0, 0, 0, 0, 11, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 14, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 13, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 18, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 18, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_19[32] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 16, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 15, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 14, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 19, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 19, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_20[31] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 15, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_21[28] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 16, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 15, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 21, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 21, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_22[30] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_23[35] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_24[8] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 18, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 16, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_25[28] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_26[33] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 19, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 18, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 26, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 26, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_27[30] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 19, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_28[46] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 18, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 39, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 28, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 184, 35, 0, 54, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 180, 35, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 214, 36, 0, 55, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 210, 36, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 244, 37, 0, 56, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 240, 37, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 274, 38, 0, 57, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 270, 38, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 304, 39, 0, 58, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 300, 39, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_29[36] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 21, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 21, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 26, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 29, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 29, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_30[46] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 184, 35, 0, 54, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 180, 35, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 214, 36, 0, 55, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 210, 36, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 244, 37, 0, 56, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 240, 37, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 274, 38, 0, 57, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 270, 38, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 304, 39, 0, 58, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 300, 39, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_31[36] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 26, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 31, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 31, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_32[43] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 19, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 84, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 104, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 124, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 144, 35, 0, 54, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 164, 36, 0, 55, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 184, 37, 0, 56, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 204, 38, 0, 57, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 224, 39, 0, 58, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 244, 40, 0, 59, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 264, 41, 0, 60, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 284, 42, 0, 61, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 304, 43, 0, 62, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 324, 44, 0, 63, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 22, 6, 324, 45, 0, 64, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_33[28] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 28, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 28, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 28, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 33, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 33, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_34[41] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 29, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 29, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 34, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 34, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 184, 35, 0, 54, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 180, 35, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 214, 36, 0, 55, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 210, 36, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_35[40] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 35, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 35, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 184, 35, 0, 54, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 180, 35, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 214, 36, 0, 55, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 210, 36, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_36[43] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 36, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 36, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 184, 35, 0, 54, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 180, 35, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 214, 36, 0, 55, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 210, 36, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 244, 37, 0, 56, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 240, 37, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_37[39] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 37, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 37, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 184, 35, 0, 54, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 180, 35, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_38[33] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 34, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 33, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 28, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 38, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 38, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_39[46] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 18, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 39, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 28, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 124, 33, 0, 52, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 120, 33, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 154, 34, 0, 53, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 150, 34, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 184, 35, 0, 54, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 180, 35, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 214, 36, 0, 55, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 210, 36, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 244, 37, 0, 56, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 240, 37, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 274, 38, 0, 57, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 270, 38, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 304, 39, 0, 58, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 300, 39, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_40[33] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 19, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 18, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 26, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_41[31] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 34, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 33, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 28, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_42[29] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0 },
    { 13, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 42, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 42, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const FRONT_DESCRIPTOR front_descriptors_43[33] = {
    { 12, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 14, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0, 0, 0, 43, 0, 0, 0, 0, 0, 0, 0 },
    { 18, 0, 0, 0, 0, 0, 0, 43, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 420, 40, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 253, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 23, 0, 0, 65535, 446, 0, 0, 0, 0, 204, 0, 0, 2, 0, 0 },
    { 22, 6, 64, 31, 0, 50, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 60, 31, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 22, 6, 94, 32, 0, 51, 0, 0, 0, 0, 0, 0, 3, 0, 4 },
    { 24, 0, 90, 32, 425, 0, 0, 0, 0, 204, 0, 0, 4, 0, 4 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 40, 43, 10, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0 },
    { 30, 0, 0, 0, 0, 0, 340, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 21, 6, 6, 65535, 0, 49, 0, 0, 0, 0, 0, 0, 9, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 330, 41, 0, 8, 0, 0 },
    { 19, 330, 0, 65535, 445, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 640, 84, 0, 5, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 28, 0, 412, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 25, 0, 0, 65535, 0, 0, 0, 0, 0, 265, 68, 0, 5, 0, 0 },
    { 25, 543, 0, 65535, 0, 0, 0, 0, 0, 97, 68, 0, 5, 0, 0 },
    { 25, 265, 27, 65535, 0, 0, 0, 0, 0, 278, 68, 0, 5, 0, 0 },
    { 25, 282, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 25, 408, 0, 65535, 0, 0, 0, 0, 0, 118, 20, 0, 8, 0, 0 },
    { 19, 265, 0, 65535, 443, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 19, 526, 0, 65535, 444, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 },
    { 29, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

const FRONT_DESCRIPTOR *const front_screen_descriptors[44] = {
    front_descriptors_0,
    front_descriptors_1,
    front_descriptors_2,
    front_descriptors_3,
    front_descriptors_4,
    front_descriptors_5,
    front_descriptors_6,
    front_descriptors_7,
    front_descriptors_8,
    front_descriptors_9,
    front_descriptors_10,
    front_descriptors_11,
    front_descriptors_12,
    front_descriptors_13,
    front_descriptors_14,
    front_descriptors_15,
    front_descriptors_16,
    front_descriptors_17,
    front_descriptors_18,
    front_descriptors_19,
    front_descriptors_20,
    front_descriptors_21,
    front_descriptors_22,
    front_descriptors_23,
    front_descriptors_24,
    front_descriptors_25,
    front_descriptors_26,
    front_descriptors_27,
    front_descriptors_28,
    front_descriptors_29,
    front_descriptors_30,
    front_descriptors_31,
    front_descriptors_32,
    front_descriptors_33,
    front_descriptors_34,
    front_descriptors_35,
    front_descriptors_36,
    front_descriptors_37,
    front_descriptors_38,
    front_descriptors_39,
    front_descriptors_40,
    front_descriptors_41,
    front_descriptors_42,
    front_descriptors_43,
};

FRONT_MENU_STATE front_menu;
FRONT_LINKS front_links;
const FRONT_PANE_CALLBACK front_pane_callbacks[15] = {
    { front_noop_f37c, NULL, NULL },
    { NULL, NULL, front_initialize_screen_slide },
    { NULL, NULL, front_initialize_string_fade },
    { NULL, NULL, front_allocate_screen_state },
    { front_noop_f37c, NULL, NULL },
    { front_noop_f37c, NULL, NULL },
    { NULL, front_update_screen_slide, NULL },
    { NULL, front_update_string_fade, NULL },
    { front_screen_slide_idle, NULL, NULL },
    { NULL, NULL, front_finish_mode_transition },
    { front_noop_f37c, NULL, NULL },
    { NULL, front_free_screen_slide, NULL },
    { NULL, front_free_string_fade, NULL },
    { NULL, front_free_screen_slide, NULL },
    { front_noop_f37c, NULL, NULL }
};
FRONT_TEXT_PANEL *front_text_panel;
FRONT_CALLBACKS front_callbacks;

const FRONT_CALLBACK front_screen_callbacks[114] = {
    {front_noop_f37c, NULL},
    {front_reset_mission_briefing, NULL},
    {NULL, front_initialize_ship_view},
    {NULL, front_request_complete_campaign_map},
    {NULL, front_prepare_card_monitor},
    {front_initialize_load_selection, NULL},
    {NULL, front_initialize_save_menu},
    {front_initialize_card_operation, NULL},
    {front_reset_card_action, NULL},
    {front_noop_f37c, NULL},
    {front_noop_f37c, NULL},
    {front_noop_f37c, NULL},
    {front_initialize_control_viewer, NULL},
    {front_initialize_control_preset_menu, NULL},
    {front_initialize_control_axis_calibration, NULL},
    {NULL, front_select_preview_configuration},
    {front_initialize_password_menu, NULL},
    {front_initialize_screen_position_menu, NULL},
    {front_initialize_diagnostic_overlay, NULL},
    {front_initialize_briefing_view, NULL},
    {front_initialize_system_database, NULL},
    {NULL, front_restore_system_database_title},
    {front_initialize_system_body_menu, NULL},
    {NULL, front_initialize_selected_body_view},
    {front_restore_selected_body_names, NULL},
    {front_initialize_sound_options_menu, NULL},
    {front_initialize_display_options_menu, NULL},
    {front_initialize_display_confirmation, NULL},
    {front_initialize_ranking_statistics, NULL},
    {NULL, front_initialize_database_audio},
    {front_initialize_database_mission_list, NULL},
    {front_initialize_mission_briefing, NULL},
    {NULL, front_initialize_campaign_map},
    {front_select_mission_briefing_text, NULL},
    {front_initialize_mission_results, NULL},
    {front_noop_f37c, NULL},
    {front_noop_f37c, NULL},
    {front_noop_f37c, NULL},
    {NULL, front_update_card_monitor},
    {NULL, front_update_card_monitor},
    {NULL, front_update_card_monitor},
    {NULL, front_update_card_monitor},
    {NULL, front_update_card_monitor},
    {NULL, front_update_card_monitor},
    {NULL, front_update_card_monitor},
    {NULL, front_update_card_monitor},
    {front_select_control_viewer_device, NULL},
    {front_select_control_viewer_device, NULL},
    {front_noop_68a0, NULL},
    {front_noop_f37c, NULL},
    {front_draw_mission_briefing, NULL},
    {front_update_ship_screen, NULL},
    {front_draw_campaign_map, NULL},
    {front_draw_card_menu, NULL},
    {front_update_load_confirmation, NULL},
    {front_update_save_menu, NULL},
    {front_update_card_copy_menu, NULL},
    {front_update_card_delete_menu, NULL},
    {front_update_card_selection_for_browse, NULL},
    {front_update_card_selection_for_browse, NULL},
    {front_update_card_selection_for_browse, NULL},
    {front_update_control_viewer_menu, NULL},
    {front_update_control_preset_menu, NULL},
    {front_update_control_axis_calibration, NULL},
    {front_update_password_menu, NULL},
    {front_update_screen_position_menu, NULL},
    {front_update_diagnostic_overlay, NULL},
    {front_draw_briefing_view, NULL},
    {front_draw_secondary_briefing_text, NULL},
    {front_update_system_database, NULL},
    {front_draw_system_database, NULL},
    {front_update_system_body_menu, NULL},
    {front_draw_selected_system_menu, NULL},
    {front_update_selected_system_menu, NULL},
    {front_update_sound_options_menu, NULL},
    {front_update_display_options_menu, NULL},
    {front_update_display_confirmation, NULL},
    {front_draw_ranking_statistics, NULL},
    {front_update_database_audio_timer, NULL},
    {front_draw_database_mission_list, NULL},
    {front_update_mission_briefing, NULL},
    {front_draw_campaign_map, NULL},
    {front_draw_mission_results, NULL},
    {front_noop_f37c, NULL},
    {NULL, front_close_ship_screen},
    {front_finish_campaign_map, NULL},
    {front_commit_loaded_settings, NULL},
    {front_commit_loaded_settings, NULL},
    {front_noop_f37c, NULL},
    {front_noop_f37c, NULL},
    {front_noop_f37c, NULL},
    {front_noop_f37c, NULL},
    {front_noop_f37c, NULL},
    {front_noop_f37c, NULL},
    {front_release_control_viewer, NULL},
    {front_noop_f37c, NULL},
    {front_apply_control_preset, NULL},
    {front_noop_6bb0, NULL},
    {front_apply_display_origin, NULL},
    {front_restore_diagnostic_overlay, NULL},
    {front_free_briefing_view, NULL},
    {NULL, front_free_system_database},
    {NULL, front_finish_selected_body_view},
    {front_restore_display_options, NULL},
    {NULL, front_confirm_display_options},
    {front_restore_sound_options, NULL},
    {front_free_database_audio, NULL},
    {front_database_mission_idle, NULL},
    {front_play_requested_intro, NULL},
    {NULL, front_close_system_body_menu},
    {front_play_selected_campaign_movie, NULL},
    {front_free_mission_results, NULL},
    {NULL, front_reset_action_word},
    {front_noop_5700, NULL},
};

FRONT_FLOW front_flow;
FRONT_ATTRACT front_attract;

enum { GAME_SAVE_PAYLOAD = 0x207, GAME_SAVE_HEADER = 16, GAME_SAVE_BYTES = GAME_SAVE_HEADER + GAME_SAVE_PAYLOAD };

static uint8 startup_save[GAME_SAVE_BYTES];
static uint8 saved_payload[GAME_SAVE_PAYLOAD];
static int startup_save_ready;
static int saved_payload_known;

static uint32 game_save_word(const uint8 *bytes)
{
    return (uint32)bytes[0] | ((uint32)bytes[1] << 8) | ((uint32)bytes[2] << 16) | ((uint32)bytes[3] << 24);
}

static void game_save_put_word(uint8 *bytes, uint32 value)
{
    uint32 index;
    for (index = 0; index < 4; ++index)
        bytes[index] = (uint8)(value >> (index * 8));
}

static uint32 game_save_checksum(const uint8 *bytes)
{
    uint32 value = 2166136261u;
    uint32 index;
    for (index = 0; index < GAME_SAVE_PAYLOAD; ++index)
        value = (value ^ bytes[index]) * 16777619;
    return value;
}

static void game_save_capture(uint8 *payload)
{
    SETTINGS_RECORD settings;
    uint32 chapter;
    campaign_capture_settings(&settings);
    memcpy(payload, &settings, GAME_SAVE_PAYLOAD);
    chapter = settings.current.chapter;
    if (chapter == 0 || chapter == 20 || chapter == 90) {
        /* Training and demo selections must not replace the campaign checkpoint */
        if (saved_payload_known)
            memcpy(payload, saved_payload, 12);
        else {
            memcpy(payload, payload + 8, 4);
            memcpy(payload + 4, payload + 8, 4);
        }
    }
}

static int game_save_valid(const uint8 *record, sint32 bytes)
{
    uint32 index, chapter, mission;
    const uint8 *payload = record + GAME_SAVE_HEADER;
    if (bytes != GAME_SAVE_BYTES || memcmp(record, "CWSV", 4) != 0 ||
        game_save_word(record + 4) != 1 || game_save_word(record + 8) != GAME_SAVE_PAYLOAD ||
        game_save_word(record + 12) != game_save_checksum(payload))
        return 0;
    for (index = 0; index < 12; index += 4) {
        chapter = (uint32)payload[index] | ((uint32)payload[index + 1] << 8);
        mission = (uint32)payload[index + 2] | ((uint32)payload[index + 3] << 8);
        if (chapter > 96 || mission > 7)
            return 0;
    }
    for (index = 0; index < PAD_DEVICE_COUNT; ++index)
    {
        const uint8 *preset = payload + 96 + index * sizeof(CONTROLLER_BINDINGS) + 46;
        if (preset[0] >= PAD_PRESET_COUNT || preset[1] != 0)
            return 0;
    }
    return game_save_word(payload + 0x150) <= 1 && game_save_word(payload + 0x164) == 0;
}

void game_load_startup_save(void)
{
    sint32 bytes;
    startup_save_ready = 0;
    saved_payload_known = 0;
    bytes = xport_load(startup_save, sizeof(startup_save));
    if (game_save_valid(startup_save, bytes))
        startup_save_ready = 1;
}

int game_restore_startup_save(void)
{
    if (!startup_save_ready)
        return 0;
    startup_save_ready = 0;
    memcpy(&campaign_snapshot, startup_save + GAME_SAVE_HEADER, GAME_SAVE_PAYLOAD);
    front_restore_settings(&campaign_snapshot);
    game_save_capture(saved_payload);
    saved_payload_known = 1;
    return 1;
}

static sint32 game_save_commit(const uint8 *payload)
{
    uint8 record[GAME_SAVE_BYTES];
    sint32 result;
    if (!saved_payload_known) {
        memcpy(saved_payload, payload, GAME_SAVE_PAYLOAD);
        saved_payload_known = 1;
        return 0;
    }
    if (memcmp(saved_payload, payload, GAME_SAVE_PAYLOAD) == 0)
        return 0;
    memcpy(record, "CWSV", 4);
    game_save_put_word(record + 4, 1);
    game_save_put_word(record + 8, GAME_SAVE_PAYLOAD);
    game_save_put_word(record + 12, game_save_checksum(payload));
    memcpy(record + GAME_SAVE_HEADER, payload, GAME_SAVE_PAYLOAD);
    result = xport_save(record, sizeof(record));
    if (result == 1)
        memcpy(saved_payload, payload, GAME_SAVE_PAYLOAD);
    return result;
}

sint32 game_autosave(void)
{
    uint8 payload[GAME_SAVE_PAYLOAD];
    game_save_capture(payload);
    return game_save_commit(payload);
}

sint32 game_autosave_options(void)
{
    uint8 payload[GAME_SAVE_PAYLOAD];
    if (!saved_payload_known)
        return 0;
    memcpy(payload, saved_payload, sizeof(payload));
    /* Pause options preserve the last committed campaign and mission statistics */
    memcpy(payload + 12, &player_defaults, sizeof(player_defaults));
    memcpy(payload + 32, &display_options, sizeof(display_options));
    game_save_put_word(payload + 38, audio_settings.music | ((uint32)audio_settings.effects << 16));
    game_save_put_word(payload + 42, audio_settings.voice | ((uint32)audio_settings.output << 16));
    payload[46] = (uint8)campaign_stats.failure_streak;
    payload[47] = (uint8)(campaign_stats.failure_streak >> 8);
    memcpy(payload + 96, controllers.profiles, sizeof(controllers.profiles));
    game_save_put_word(payload + 0x154, (uint32)video_saved_origin[VIDEO_PAL].x);
    game_save_put_word(payload + 0x158, (uint32)video_saved_origin[VIDEO_PAL].y);
    game_save_put_word(payload + 0x15c, (uint32)video_saved_origin[VIDEO_NTSC].x);
    game_save_put_word(payload + 0x160, (uint32)video_saved_origin[VIDEO_NTSC].y);
    game_save_put_word(payload + 0x164, language_index);
    return game_save_commit(payload);
}

sint32 game_frontend_route_screen(sint32 screen)
{
    if (screen >= 8 && screen <= 16)
        return 1;
    if (screen == 42)
        return 38;
    return screen;
}

void game_frontend_menu_ready(void)
{
    sint32 screen = (sint16)front_flow.selected_screen;
    uint32 hidden = screen == 1 ? 34 : screen == 38 ? 32 : 0;
    FRONT_LINK *pane, *node;
    uint32 action;
    if (hidden != 0) {
        front_menu.action_state[hidden - 31] = (uint8)(2);
        if (front_flow.selected_action == hidden)
            front_flow.selected_action = (uint16)(31);
    }
    if (screen == 1) {
        pane = front_links.panes;
        while (pane != 0) {
            node = pane->next;
            while (node != 0) {
                action = node->action;
                if (action == 35 || action == 36)
                    node->y = (uint16)(node->y - 30);
                node = node->next;
            }
            pane = pane->next_pane;
        }
    }
}
