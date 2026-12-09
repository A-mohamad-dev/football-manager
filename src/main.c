#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "analytics.h"
#include "club_manager.h"
#include "file_io.h"
#include "input_utils.h"
#include "models.h"
#include "player_manager.h"

#define DEFAULT_CLUBS_FILE "data/clubs.csv"
#define DEFAULT_PLAYERS_FILE "data/players.txt"

static void print_menu(void) {
    printf("\n===== Football Manager =====\n");
    printf(" Clubs\n");
    printf("   1) List clubs\n");
    printf("   2) Add club\n");
    printf("   3) Edit club\n");
    printf("   4) Delete club\n");
    printf(" Players\n");
    printf("   5) List players\n");
    printf("   6) Add player\n");
    printf("   7) Edit player\n");
    printf("   8) Delete player\n");
    printf(" Analysis\n");
    printf("   9) Club report (squad value, average age, budget)\n");
    printf("  10) Overview of all clubs\n");
    printf("   0) Save and exit\n");
}

static bool save_all(const char *clubs_file, const char *players_file, const ClubList *clubs,
                     const PlayerList *players) {
    bool clubs_ok = save_clubs(clubs_file, clubs);
    bool players_ok = save_players(players_file, players);
    return clubs_ok && players_ok;
}

int main(int argc, char *argv[]) {
    const char *clubs_file = DEFAULT_CLUBS_FILE;
    const char *players_file = DEFAULT_PLAYERS_FILE;

    if (argc == 3) {
        clubs_file = argv[1];
        players_file = argv[2];
    } else if (argc != 1) {
        fprintf(stderr, "Usage: %s [clubs_file players_file]\n", argv[0]);
        return EXIT_FAILURE;
    }

    ClubList clubs;
    PlayerList players;
    club_list_init(&clubs);
    player_list_init(&players);

    if (!load_clubs(clubs_file, &clubs) || !load_players(players_file, &players)) {
        fprintf(stderr, "Could not load the data files - exiting without saving.\n");
        club_list_free(&clubs);
        player_list_free(&players);
        return EXIT_FAILURE;
    }
    player_fix_orphans(&players, &clubs);
    printf("Loaded %lu club(s) and %lu player(s).\n", (unsigned long)clubs.size,
           (unsigned long)players.size);

    bool running = true;
    while (running) {
        print_menu();

        int choice;
        if (!read_int("Your choice: ", 0, 10, &choice)) {
            choice = 0;
        }

        bool changed = false;
        switch (choice) {
        case 1:
            club_menu_list(&clubs);
            break;
        case 2:
            changed = club_menu_add(&clubs);
            break;
        case 3:
            changed = club_menu_edit(&clubs);
            break;
        case 4:
            changed = club_menu_delete(&clubs, &players);
            break;
        case 5:
            player_menu_list(&players, &clubs);
            break;
        case 6:
            changed = player_menu_add(&players, &clubs);
            break;
        case 7:
            changed = player_menu_edit(&players, &clubs);
            break;
        case 8:
            changed = player_menu_delete(&players, &clubs);
            break;
        case 9:
            analytics_menu_club_report(&clubs, &players);
            break;
        case 10:
            analytics_menu_overview(&clubs, &players);
            break;
        default:
            running = false;
            break;
        }

        if (changed && !save_all(clubs_file, players_file, &clubs, &players)) {
            printf("Warning: changes could not be saved!\n");
        }
    }

    int exit_code = EXIT_SUCCESS;
    if (!save_all(clubs_file, players_file, &clubs, &players)) {
        exit_code = EXIT_FAILURE;
    }

    club_list_free(&clubs);
    player_list_free(&players);
    printf("Goodbye!\n");
    return exit_code;
}
