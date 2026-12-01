#ifndef ANALYTICS_H
#define ANALYTICS_H

#include <stddef.h>

#include "models.h"

typedef struct {
    size_t player_count;
    size_t goalkeeper_count;
    double total_value;
    double average_age;
    double average_value;
    const Player *most_valuable;
} SquadSummary;

SquadSummary analytics_squad_summary(const PlayerList *players, int club_id);

void analytics_menu_club_report(const ClubList *clubs, const PlayerList *players);
void analytics_menu_overview(const ClubList *clubs, const PlayerList *players);

#endif
