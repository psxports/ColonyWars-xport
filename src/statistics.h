#ifndef STATISTICS_H
#define STATISTICS_H

#include "xport.h"

typedef struct CAMPAIGN_STATS
{
    uint32 losses[4];
    uint32 credited_losses[4];
    uint32 ejections;
    uint32 ticks;
    uint16 failure_streak;
} CAMPAIGN_STATS;

typedef struct MISSION_STATS
{
    uint16 losses[4];
    uint16 credited_losses[4];
    uint32 ticks;
} MISSION_STATS;

extern CAMPAIGN_STATS campaign_stats;
extern MISSION_STATS mission_stats;

#endif
