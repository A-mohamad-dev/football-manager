#include "analytics.h"

#include <stdio.h>

#include "club_manager.h"
#include "input_utils.h"
#include "player_manager.h"

SquadSummary analytics_squad_summary(const PlayerList *players, int club_id) {
    SquadSummary summary = {0, 0, 0.0, 0.0, 0.0, NULL};
    double age_sum = 0.0;

    for (size_t i = 0; i < players->size; i++) {
        const Player *player = &players->items[i];
        if (player->club_id != club_id) {
            continue;
        }
        summary.player_count++;
        if (player->position == GOALKEEPER) {
            summary.goalkeeper_count++;
        }
        summary.total_value += player->market_value;
        age_sum += player->age;

        if (summary.most_valuable == NULL ||
            player->market_value > summary.most_valuable->market_value) {
            summary.most_valuable = player;
        }
    }

    if (summary.player_count > 0) {
        summary.average_age = age_sum / (double)summary.player_count;
        summary.average_value = summary.total_value / (double)summary.player_count;
    }
    return summary;
}

void analytics_menu_club_report(const ClubList *clubs, const PlayerList *players) {
    if (clubs->size == 0) {
        printf("There are no clubs yet.\n");
        return;
    }
    club_print_list(clubs, CLUB_SORT_ID);

    int id;
    if (!read_int("ID of the club for the report (0 = cancel): ", 0, MAX_ID, &id) || id == 0) {
        return;
    }
    int index = club_find_index(clubs, id);
    if (index < 0) {
        printf("There is no club with ID %d.\n", id);
        return;
    }

    const Club *club = &clubs->items[index];
    SquadSummary summary = analytics_squad_summary(players, id);

    printf("\n=== %s (%s) ===\n", club->name, club->city);
    printf("Players:                  %lu (%lu goalkeepers)\n", (unsigned long)summary.player_count,
           (unsigned long)summary.goalkeeper_count);
    printf("Total squad value:        %.2f M EUR\n", summary.total_value);
    printf("Average market value:     %.2f M EUR\n", summary.average_value);
    printf("Average age:              %.1f years\n", summary.average_age);
    if (summary.most_valuable != NULL) {
        printf("Most valuable player:     %s (%.2f M EUR)\n", summary.most_valuable->name,
               summary.most_valuable->market_value);
    }
    printf("Transfer budget:          %.2f M EUR\n", club->transfer_budget);

    if (summary.total_value > 0.0) {
        printf("Budget minus squad value: %+.2f M EUR\n",
               club->transfer_budget - summary.total_value);
        printf("The budget covers %.1f %% of the squad's market value.\n",
               club->transfer_budget / summary.total_value * 100.0);
    } else {
        printf("The squad is empty, so there is nothing to compare the budget with.\n");
    }

    printf("\nSquad (highest market value first):\n");
    player_print_list(players, clubs, PLAYER_SORT_VALUE, id);
}

void analytics_menu_overview(const ClubList *clubs, const PlayerList *players) {
    printf("\n%-4s %-22s %7s %12s %9s %12s\n", "ID", "Club", "Players", "Value (M)", "Avg age",
           "Budget (M)");

    for (size_t i = 0; i < clubs->size; i++) {
        const Club *club = &clubs->items[i];
        SquadSummary summary = analytics_squad_summary(players, club->id);
        printf("%-4d %-22s %7lu %12.2f %9.1f %12.2f\n", club->id, club->name,
               (unsigned long)summary.player_count, summary.total_value, summary.average_age,
               club->transfer_budget);
    }

    SquadSummary free_agents = analytics_squad_summary(players, FREE_AGENT_ID);
    printf("%-4s %-22s %7lu %12.2f %9.1f %12s\n", "-", "Free agents",
           (unsigned long)free_agents.player_count, free_agents.total_value,
           free_agents.average_age, "-");

    double total_value = 0.0;
    const Player *top_scorer = NULL;
    const Player *best_keeper = NULL;

    for (size_t i = 0; i < players->size; i++) {
        const Player *player = &players->items[i];
        total_value += player->market_value;

        if (player->position == FIELD_PLAYER) {
            if (top_scorer == NULL ||
                player->stats.field_player.goals > top_scorer->stats.field_player.goals) {
                top_scorer = player;
            }
        } else {
            if (best_keeper == NULL || player->stats.goalkeeper.clean_sheets >
                                           best_keeper->stats.goalkeeper.clean_sheets) {
                best_keeper = player;
            }
        }
    }

    printf("\nAll players: %lu, total market value %.2f M EUR\n", (unsigned long)players->size,
           total_value);
    if (top_scorer != NULL) {
        printf("Top scorer:           %s (%d goals)\n", top_scorer->name,
               top_scorer->stats.field_player.goals);
    }
    if (best_keeper != NULL) {
        printf("Most clean sheets:    %s (%d)\n", best_keeper->name,
               best_keeper->stats.goalkeeper.clean_sheets);
    }
}
