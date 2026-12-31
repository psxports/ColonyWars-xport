#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

static const BRIEFING_MISSION briefing_missions[] = {
    {"Training",                               0,   0, 0 },
    {"The Judgment",                           398, 7, 0 },
    {"The Old Life Returns",                   394, 7, 0 },
    {"The Caucus For Peace",                   396, 7, 0 },
    {"A Slow Lingering Death",                 399, 8, 0 },
    {"Time To Move On",                        395, 8, 0 },
    {"A New Threat?",                          397, 9, 0 },
    {"Initial duty",                           352, 0, 0 },
    {"Defending the civilian convoy",          351, 1, 9 },
    {"The Navy threatens Gallonigher",         350, 1, 9 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"Battling for the platform",              346, 2, 9 },
    {"Regrouping for the platform assault",    344, 2, 9 },
    {"Attempting to secure Gallonigher",       345, 2, 9 },
    {"Saving the battle platform",             342, 1, 3 },
    {"Closing the warp hole",                  343, 4, 3 },
    {"",                                       0,   0, 0 },
    {"The Navy turns on Diomedes",             349, 0, 10},
    {"The threatened frigate",                 347, 1, 9 },
    {"A bomb in the system",                   348, 2, 4 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"Raiding Diomedes",                       336, 0, 9 },
    {"Diomedes under threat of darkness",      334, 3, 9 },
    {"Holding off the enemy",                  335, 1, 3 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"The League enters Draco",                341, 2, 9 },
    {"Targeting Navy supplies",                339, 3, 9 },
    {"Solitary duty",                          340, 3, 9 },
    {"The Navy retaliates",                    337, 1, 9 },
    {"Navy intelligence threatens the League", 338, 4, 9 },
    {"",                                       0,   0, 0 },
    {"A damaged cruiser attempts to dock",     328, 2, 9 },
    {"Attacking a Navy frigate",               326, 3, 3 },
    {"Medical units under attack",             327, 1, 9 },
    {"The Navy begins its counter-attack",     324, 4, 1 },
    {"Tracking down survivors",                325, 1, 9 },
    {"",                                       0,   0, 0 },
    {"The League targets enemy intelligence",  333, 2, 4 },
    {"The defense of League supply routes",    331, 3, 9 },
    {"The funeral raid",                       332, 6, 9 },
    {"Moving the strike cannons",              329, 4, 9 },
    {"Civilians in danger",                    330, 4, 9 },
    {"",                                       0,   0, 0 },
    {"Destroyer versus destroyer",             353, 2, 9 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"Entering Alpha-Centauri",                358, 2, 9 },
    {"An unknown force attacks",               356, 2, 2 },
    {"Unknown forces in the system",           357, 4, 5 },
    {"League communications under threat",     354, 0, 9 },
    {"Maintaining the League's supplies",      355, 1, 1 },
    {"",                                       0,   0, 0 },
    {"Under attack in Alpha-Centauri",         363, 1, 9 },
    {"Targeting a Faction destroyer",          361, 3, 9 },
    {"Stranded in Alpha-Centauri",             362, 0, 9 },
    {"Sabotaging the peace talks",             359, 2, 9 },
    {"Destroying an enemy starport",           360, 3, 9 },
    {"",                                       0,   0, 0 },
    {"Virus alert",                            368, 0, 9 },
    {"League VIPs under threat",               366, 4, 5 },
    {"Protecting the League's commanders",     367, 1, 8 },
    {"Talks disrupted by traitors",            364, 4, 9 },
    {"Looking forward to peace",               365, 1, 9 },
    {"",                                       0,   0, 0 },
    {"Dreadnought versus dreadnought",         369, 2, 9 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"Entering the Sol system",                374, 0, 10},
    {"Urgent assistance required",             372, 4, 9 },
    {"Assault on the Sol platform",            373, 2, 6 },
    {"Asteroid alert",                         370, 4, 9 },
    {"Civilians at risk",                      371, 4, 1 },
    {"",                                       0,   0, 0 },
    {"Securing the League's positions",        379, 0, 9 },
    {"In defense of the battle platform",      377, 2, 3 },
    {"Capturing a clone craft",                378, 4, 4 },
    {"Sabotaging the Sol system",              375, 4, 9 },
    {"Strike cannons turned on Saturn",        376, 2, 4 },
    {"",                                       0,   0, 0 },
    {"Destruction of an arms orbital",         384, 3, 9 },
    {"Enemy commander required alive",         382, 5, 7 },
    {"Raid on the Jupiter starport",           383, 5, 6 },
    {"Protecting a League command craft",      380, 4, 9 },
    {"In search of a missing transporter",     381, 1, 9 },
    {"",                                       0,   0, 0 },
    {"A Titan hits back",                      385, 2, 9 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"The League reach out",                   390, 1, 9 },
    {"Battling a cloned dreadnought",          388, 3, 9 },
    {"Attack on the Mars starport",            389, 3, 6 },
    {"A stranded dreadnought",                 386, 1, 9 },
    {"Destruction of the clone fighters",      387, 5, 4 },
    {"",                                       0,   0, 0 },
    {"Preparing for the last assault",         393, 5, 9 },
    {"Encountering fierce resistance",         391, 5, 9 },
    {"In sight of Earth...",                   392, 5, 9 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
    {"",                                       0,   0, 0 },
};

const BRIEFING_MODEL briefing_models[10] = {
    {"LVAMPIRE.BND", {"High speed capabilities are imperative, therefore the S-5", "Vampire has been assigned to this mission.", ""}                       },
    {"LANGEL.BND",   {"This mission carries a heavy flak potential. T.I.D.S. is", "commissioning the S-4 Dark Angel due to its defensive", "capabilities."}},
    {"LHYDRA.BND",   {"Ship assignment analysis indicates that an S-9 Hydra will", "be required for this mission.", ""}                                    },
    {"LCHIMERA.BND", {"The heavy payload necessary for this mission requires the", "use of the S-7 Chimera.", ""}                                          },
    {"LDEMON.BND",   {"Extensive heavy support capabilities are required; the", "S-11 Demon has been assigned.", ""}                                       },
    {"LECLIPSE.BND", {"Due to its stealth capabilities the Eclipse has been", "assigned.", ""}                                                             },
    {"NTHUNDER.BND", {"Captured T-45 Thunderchild are to be used during this mission.", "", ""}                                                            },
    {"PDRONEA.BND",  {"For this exercise you will be piloting an unarmed craft.", "", ""}                                                                  },
    {"PDRONEB.BND",  {"Training craft has been outfitted with basic primary weapon.", "", ""}                                                              },
    {"PDRONEC.BND",  {"Training craft has been upgraded with secondary weapons ", "configuration to meet exercise parameters.", ""}                        },
};

static void front_draw_logo_strip(sint16 x, uint8 u, uint32 width, sint32 page_x)
{
    SPRT *spr = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*spr));
    uint32 trim = front_render.logo.trim;
    DR_MODE *mode;
    uint16 page;
    setSprt(spr);
    spr->p[0].xy.x = x;
    spr->p[0].xy.y = (sint16)(trim + 120);
    spr->p[0].uv.u = u;
    spr->p[0].uv.v = (uint8)trim;
    spr->w = (sint16)width;
    spr->h = (sint16)(front_render.logo.height - trim * 2);
    spr->p[0].attr = GetClut(896, 506);
    SetShadeTex(spr, 1);
    front_enqueue(0, spr);
    front_render.active->list.used += (uint32)sizeof(*spr);
    page = GetTPage(0, 1, page_x, 256);
    mode = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*mode));
    SetDrawMode(mode, 0, 1, page, NULL);
    front_enqueue(0, mode);
    front_render.active->list.used += (uint32)sizeof(*mode);
}

void front_draw_menu_logo(void)
{
    FUNCTION_MARKER(0x800A5718, "FRONT.OVL");
    uint32 width = (uint32)front_render.logo.width_words << 2;
    front_draw_logo_strip(20, 64, width > 191 ? 191 : width, 912);
    if (width > 191)
    {
        uint32 remaining = width - 192;
        front_draw_logo_strip(211, 0, remaining < 256 ? remaining : 255, 960);
    }
    if ((sint16)front_flow.menu_transition == 1)
    {
        if ((sint16)front_render.logo.trim > 0)
            front_render.logo.trim -= front_render.logo.opening_step;
        if ((sint16)front_render.logo.trim < 0)
            front_render.logo.trim = 0;
    }
    else
    {
        sint32 max_trim = front_render.logo.height >> 1;
        if ((sint16)front_render.logo.trim < max_trim)
            front_render.logo.trim += front_render.logo.closing_step;
        if ((sint16)front_render.logo.trim > max_trim)
            front_render.logo.trim = (uint16)max_trim;
    }
}

void front_reset_menu_logo(void)
{
    uint32 logo_height;
    FUNCTION_MARKER(0x800A5638, "FRONT.OVL");
    if (front_flow.entering_main_menu == 0)
        front_configure_layer(1, 3, 0xA8);
    else
        front_flow.entering_main_menu = 0;
    front_configure_layer(0, 0, 0xA9);
    front_flow.skip_menu_voice = 1;
    if (((sint16)front_flow.menu_transition) == 0)
    {
        logo_height = front_render.logo.height;
        front_flow.menu_transition = (uint16)1;
        front_render.logo.trim = (uint16)(logo_height >> 1);
        front_render.logo.opening_step = (uint16)(logo_height / 40);
        front_render.logo.closing_step = (uint16)(logo_height / 15);
    }
}

void front_init_main_menu(void)
{
    uint32 voice_idx;
    FUNCTION_MARKER(0x800A5380, "FRONT.OVL");
    front_flow.transition_pending = (uint16)0;
    front_configure_layer(1, 0xFFFFFFFF, 0xA8);
    front_flow.entering_main_menu = 1;
    front_flow.menu_voice_skipped = front_flow.skip_menu_voice;
    if (front_flow.skip_menu_voice == 0)
    {
        front_flow.menu_voice_timer = video_standard != 0 ? 550 : 660;
        if ((sint16)campaign_progress.checkpoint.chapter < 2 && (sint16)campaign_progress.checkpoint.mission < 2)
            voice_idx = 18;
        else
            voice_idx = 64;
        stream_request_voice(stream_clip(&menu_missions, voice_idx), &audio_settings.voice, 1, 0, NULL);
    }
    if (campaign_stats.ticks == 0)
        front_menu.action_state[3] = (uint8)1;
    if (cheat_enabled[1] == 0)
        front_menu.action_state[4] = (uint8)2;
    front_reset_menu_logo();
}

void front_update_main_menu(void)
{
    uint32 voice_delay;
    FUNCTION_MARKER(0x800A54CC, "FRONT.OVL");
    if (front_flow.menu_voice_skipped == 0)
    {
        voice_delay = front_flow.menu_voice_timer;
        if ((sint32)voice_delay > 0)
        {
            --voice_delay;
            front_flow.menu_voice_timer = voice_delay;
            if (voice_delay == 0)
            {
                stream_request_voice(stream_clip(&menu_missions, 63), &audio_settings.voice, 1, 0, NULL);
            }
        }
    }
    front_draw_menu_logo();
}

void front_select_campaign_label(void)
{
    uint32 label_idx;
    sint32 chapter;
    FUNCTION_MARKER(0x800A5548, "FRONT.OVL");
    if ((sint16)campaign_progress.checkpoint.chapter >= 91)
        front_flow.campaign_ended = 1;
    if (front_flow.campaign_ended == 1)
    {
        label_idx = 9;
    }
    else
    {
        chapter = (sint16)campaign_progress.cur.chapter;
        if (chapter >= 2 || chapter == 1 && (sint16)campaign_progress.cur.mission >= 2)
            label_idx = 8;
        else
            label_idx = 7;
    }
    strcpy(front_menu.strings[1], front_menu.strings[label_idx]);
    front_reset_menu_logo();
    if (campaign_stats.ticks == 0)
        front_menu.action_state[1] = (uint8)1;
}

const BRIEFING_MISSION *briefing_mission(uint32 chapter, uint32 mission)
{
    // training mission six shares the next chapter's first slot
    uint64 mission_idx = (uint64)chapter * 6 + mission;
    if (mission_idx >= sizeof(briefing_missions) / sizeof(briefing_missions[0]))
        abort();
    return &briefing_missions[mission_idx];
}

const char *front_chapter_caption(uint32 slot)
{
    static const char *const chapters[] = {
        "A New Threat", "The Terrified Planets", "Wasted And Drained", "All Or Nothing", "A Baptism By Fire", "Into The Enemies Heart", "Time To Strike", "Pulling In Two Directions", "The Rage Of Civil War", "Glory Tomorrow, Treachery Today", "The League In Agony", "One Last Push", "Closing In On Sol", "A Vast And Lonely Place", "Inside The Enemy's Home", "Descent Into Hell", "A Collision Course With Evil", "Facing The Heat Of Sol", "",
    };
    // decoded passwords can also select the following ship and card labels
    static const char *const extra_labels[] = {
        "Length -", "Shields -", "Hull -", "Sensor -", "Speed -", "Grids -", "Bays -", "No Data Available", "Name -", "Allegiance -", "Role -", "Length -", "Cruise Speed -", "Shields -", "Afterburner -", "Hull -", "Acceleration -", "Sensor -", "Turn Rate -", "Weapons -", "Please Wait", "No Memory card", "Memory card Unformatted", "Memory card Empty", "Free Memory card block", "No free Memory card blocks.", "1 free Memory card block.", "", " free Memory card blocks.", "1 Memory card block.", "", " Memory card blocks.", "Do you wish to format Memory card 1 ?", "Do you wish to format Memory card 2 ?", "WARNING : This operation will overwrite the file ", "", "Memory card 1 has been removed.", "Memory card 2 has been removed.", "Formatting Memory card 1.",
    };

    if (slot >= 1 && slot <= 19)
        return chapters[slot - 1];
    if (slot >= 20 && slot <= 134)
        return briefing_missions[slot - 20].title;
    if (slot >= 147 && slot <= 185)
        return extra_labels[slot - 147];
    return NULL;
}

static uint32 front_wrap_briefing_text(const char *text, BRIEFING *page)
{
    FUNCTION_MARKER(0x800AC668, "FRONT.OVL");
    return briefing_wrap(text, page, 344, 1);
}

void front_init_briefing_view(void)
{
    char briefing_path[24];
    char *extension;
    uint32 text_bytes, chapter, mission, model_idx;
    uint32 pal, voice_duration, free_bytes, largest_block;
    uint32 voice_idx;
    sint32 progress_ticks, character_ticks, ticks_per_char_q8;
    FUNCTION_MARKER(0x800AC8D8, "FRONT.OVL");
    text_bytes = 0;
    front_configure_layer(0, 0, 0xA9);
    front_configure_layer(1, 3, 0xA8);
    front_briefing.page.y = 100;
    front_briefing.page.row = 1;
    front_briefing.page.characters = 0;
    if (front_briefing.page.retained == 0)
    {
        if (front_briefing.from_database == 0)
        {
            if ((sint16)campaign_progress.checkpoint.chapter == 0)
            {
                campaign_progress.checkpoint.chapter = (uint16)1;
                campaign_progress.checkpoint.mission = (uint16)1;
            }
            chapter = campaign_progress.checkpoint.chapter;
            mission = campaign_progress.checkpoint.mission;
            campaign_progress.cur.chapter = (uint16)chapter;
            campaign_progress.cur.mission = (uint16)mission;
            sprintf(campaign_progress.filename, "%d_%d.CW", (sint32)(sint16)chapter, (sint32)(sint16)mission);
        }
        if (front_flow.chapter_movie_done == 0 && (sint16)disp_options.chapter_movies == 1)
        {
            chapter = (sint32)(sint16)campaign_progress.cur.chapter;
            if ((sint32)chapter > 0 && (sint16)campaign_progress.cur.mission == 1)
                front_play_numbered_movie((sint32)chapter);
            front_flow.chapter_movie_done = 1;
        }
        strcpy(briefing_path, campaign_progress.filename);
        extension = strchr(briefing_path, '.');
        if (extension != NULL)
            *extension = 0;
        strcat(briefing_path, ".BRF");
        char *text = briefing_load(briefing_path, &front_briefing.page);
        if (text)
        {
            front_font.bank = 0xFD;
            text_bytes = front_wrap_briefing_text(text, &front_briefing.page);
            free(text);
            front_briefing.page.row = 1;
        }
        else
        {
            front_briefing.page.count = 0;
        }
        mission = (sint32)(sint16)campaign_progress.cur.mission;
        chapter = (sint32)(sint16)campaign_progress.cur.chapter;
        video_view.width = 320;
        front_preview.vertical_scale = 8;
        model_idx = briefing_mission(chapter, mission)->model;
        front_briefing.model_idx = model_idx;
        front_prepare_model_bundle(briefing_models[model_idx].bundle);
        mission = (sint32)(sint16)campaign_progress.cur.mission;
        mission_options.loading_model = (uint16)model_idx;
        chapter = (sint32)(sint16)campaign_progress.cur.chapter;
        mission_options.loading_variant = briefing_mission(chapter, mission)->variant;
        disc_wait_stream();
        front_create_preview_objects();
        front_preview.slots[0].scr_x = 320;
        front_preview.slots[0].scr_y = 300;
        front_proj_distance = 250;
        MODEL_GEOMETRY preview = mesh_import_prims(&model_table.recs[0]);
        chapter = (sint32)(sint16)campaign_progress.cur.chapter;
        model_discard_arrays(&front_preview.preview_mesh);
        front_preview.preview_mesh = preview;
        if ((sint32)chapter > 0 || (sint16)campaign_progress.cur.mission > 0)
        {
            front_briefing.page.started = 0;
            disc_wait_stream();
            frame_advance(1);
            chapter = (sint32)(sint16)campaign_progress.cur.chapter;
            mission = (sint32)(sint16)campaign_progress.cur.mission;
            voice_idx = briefing_mission(chapter, mission)->voice;
            stream_request_voice(database_clip(voice_idx), &audio_settings.voice, 1, 0, NULL);
            chapter = (sint32)(sint16)campaign_progress.cur.chapter;
            mission = (sint32)(sint16)campaign_progress.cur.mission;
            voice_idx = briefing_mission(chapter, mission)->voice;
            briefing_voice = database_clip(voice_idx);
        }
        if ((sint32)text_bytes > 0)
        {
            chapter = (sint32)(sint16)campaign_progress.cur.chapter;
            mission = (sint32)(sint16)campaign_progress.cur.mission;
            voice_idx = briefing_mission(chapter, mission)->voice;
            pal = video_standard;
            progress_ticks = database_clip(voice_idx).duration;
            progress_ticks /= pal != 0 ? 6 : 5;
            if (progress_ticks == 0)
                abort();
            chapter = (sint32)(sint16)campaign_progress.cur.chapter;
            front_briefing.page.progress_rate = 0x01900000 / progress_ticks;
            mission = (sint32)(sint16)campaign_progress.cur.mission;
            voice_idx = briefing_mission(chapter, mission)->voice;
            voice_duration = database_clip(voice_idx).duration;
            character_ticks = voice_duration - 600;
            character_ticks /= video_standard != 0 ? 6 : 5;
            ticks_per_char_q8 = ((sint32)((uint32)character_ticks << 8)) / (sint32)text_bytes;
            if (ticks_per_char_q8 == 0)
                abort();
            front_briefing.page.character_rate = 65536 / ticks_per_char_q8;
        }
        else
        {
            front_briefing.page.character_rate = 50;
            front_briefing.page.progress_rate = 50;
        }
        front_reset_viewer_controls();
    }
    else
    {
        front_briefing.page.retained = 0;
    }
    if ((sint16)campaign_progress.cur.chapter > 0 || (sint16)campaign_progress.cur.mission > 0)
    {
        frame_advance(1);
        chapter = (sint32)(sint16)campaign_progress.cur.chapter;
        mission = (sint32)(sint16)campaign_progress.cur.mission;
        voice_idx = briefing_mission(chapter, mission)->voice;
        stream_request_voice(database_clip(voice_idx), &audio_settings.voice, 1, 0, NULL);
    }
    front_briefing.page.progress = 0;
    front_briefing.page.character_phase = 0;
    free_bytes = heap_free_bytes();
    front_briefing.heap_bytes = free_bytes;
    largest_block = heap_coalesce_largest();
    chapter = (sint32)(sint16)campaign_progress.cur.chapter;
    front_briefing.largest_block = largest_block;
    if (chapter == 0)
    {
        mission_title = "";
    }
    else
    {
        mission = (sint32)(sint16)campaign_progress.cur.mission;
        mission_title = briefing_mission(chapter, mission)->title;
    }
}

void front_retain_briefing_view(void)
{
    FUNCTION_MARKER(0x800ADBE8, "FRONT.OVL");
    front_briefing.page.retained = 1;
    stream_stop();
}

void front_free_briefing_view(void)
{
    uint32 reservation;
    FUNCTION_MARKER(0x800ADC1C, "FRONT.OVL");
    if (front_briefing.page.retained != 0)
        return;
    stream_stop();
    reservation = front_briefing.auxiliary_reservation;
    if (reservation != 0)
        heap_free(reservation);
    reservation = front_briefing.page.reservation;
    if (reservation != 0)
        heap_free(reservation);
    front_briefing.auxiliary_reservation = 0;
    front_briefing.page.reservation = 0;
    front_briefing.from_database = 0;
    object_remove_all();
    object_init_pool();
    front_free_preview_models();
}

uint32 front_leave_briefing_view(void)
{
    uint32 reservation;
    FUNCTION_MARKER(0x800ADCB0, "FRONT.OVL");
    stream_stop();
    reservation = front_briefing.auxiliary_reservation;
    if (reservation != 0)
        heap_free(reservation);
    reservation = front_briefing.page.reservation;
    if (reservation != 0)
        heap_free(reservation);
    front_briefing.auxiliary_reservation = 0;
    front_briefing.page.reservation = 0;
    return front_leave_menu();
}

/* Use the approved full-row character budget */
void front_draw_secondary_briefing_text(void)
{
    FRONT_TEXT_LAYOUT layout;
    uint32 row, count;
    FUNCTION_MARKER(0x800ADACC, "FRONT.OVL");
    front_font.bank = 0xFD;
    front_draw_colored_text(front_briefing.page.lines[0].text, 46, 64, 0x808080);
    front_reset_text_emphasis();
    row = 1;
    front_font.bank = 0x53;
    count = front_briefing.page.count;
    layout.x = 46;
    layout.y = 90;
    layout.color = 0x505060;
    while ((sint32)row < (sint32)count)
    {
        if (layout.y - 90 < 110)
        {
            const BRIEFING_LINE *line = &front_briefing.page.lines[row];
            layout.extra_width = line->extra;
            layout.spaces = line->spaces;
            layout.char_limit = 38;
            front_draw_emphasized_text(line->text, &layout);
        }
        ++row;
        layout.y += 16;
    }
}
