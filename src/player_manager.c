#include "player_manager.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "club_manager.h"
#include "input_utils.h"

#define INITIAL_CAPACITY 4

void player_list_init(PlayerList *list) {
    list->items = NULL;
    list->size = 0;
    list->capacity = 0;
}

void player_list_free(PlayerList *list) {
    free(list->items);
    player_list_init(list);
}

static bool player_list_reserve(PlayerList *list, size_t min_capacity) {
    if (min_capacity <= list->capacity) {
        return true;
    }

    if (min_capacity > SIZE_MAX / sizeof *list->items) {
        return false;
    }

    size_t new_capacity = (list->capacity == 0) ? INITIAL_CAPACITY : list->capacity;

    while (new_capacity < min_capacity) {
        if (new_capacity > SIZE_MAX / sizeof *list->items / 2) {
            new_capacity = min_capacity;
            break;
        }
        new_capacity *= 2;
    }

    Player *bigger = realloc(list->items, new_capacity * sizeof *bigger);
    if (bigger == NULL) {
        return false;
    }

    list->items = bigger;
    list->capacity = new_capacity;
    return true;
}

bool player_list_add(PlayerList *list, const Player *player) {
    if (!player_list_reserve(list, list->size + 1)) {
        return false;
    }
    list->items[list->size] = *player;
    list->size++;
    return true;
}

void player_list_remove_at(PlayerList *list, size_t index) {
    if (index >= list->size) {
        return;
    }

    size_t elements_behind = list->size - index - 1;
    memmove(&list->items[index], &list->items[index + 1], elements_behind * sizeof list->items[0]);
    list->size--;

    if (list->capacity > INITIAL_CAPACITY && list->size <= list->capacity / 4) {
        size_t smaller_capacity = list->capacity / 2;
        Player *smaller = realloc(list->items, smaller_capacity * sizeof *smaller);
        if (smaller != NULL) {
            list->items = smaller;
            list->capacity = smaller_capacity;
        }
    }
}

int player_find_index(const PlayerList *list, int id) {
    for (size_t i = 0; i < list->size; i++) {
        if (list->items[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

int player_next_id(const PlayerList *list) {
    int highest = 0;
    for (size_t i = 0; i < list->size; i++) {
        if (list->items[i].id > highest) {
            highest = list->items[i].id;
        }
    }
    return highest + 1;
}

int player_count_in_club(const PlayerList *list, int club_id) {
    int count = 0;
    for (size_t i = 0; i < list->size; i++) {
        if (list->items[i].club_id == club_id) {
            count++;
        }
    }
    return count;
}

int player_release_club(PlayerList *list, int club_id) {
    int released = 0;
    for (size_t i = 0; i < list->size; i++) {
        if (list->items[i].club_id == club_id) {
            list->items[i].club_id = FREE_AGENT_ID;
            released++;
        }
    }
    return released;
}

int player_fix_orphans(PlayerList *list, const ClubList *clubs) {
    int fixed = 0;
    for (size_t i = 0; i < list->size; i++) {
        Player *player = &list->items[i];
        if (player->club_id != FREE_AGENT_ID && club_find_index(clubs, player->club_id) < 0) {
            printf("Warning: player '%s' referred to unknown club %d - now a free agent.\n",
                   player->name, player->club_id);
            player->club_id = FREE_AGENT_ID;
            fixed++;
        }
    }
    return fixed;
}

typedef int (*CompareFn)(const void *, const void *);

static int compare_int(int a, int b) {
    return (a > b) - (a < b);
}

static int compare_players_by_id(const void *a, const void *b) {
    const Player *x = a;
    const Player *y = b;
    return compare_int(x->id, y->id);
}

static int compare_players_by_name(const void *a, const void *b) {
    const Player *x = a;
    const Player *y = b;
    int result = compare_ignore_case(x->name, y->name);
    return (result != 0) ? result : compare_int(x->id, y->id);
}

static int compare_players_by_age(const void *a, const void *b) {
    const Player *x = a;
    const Player *y = b;
    int result = compare_int(x->age, y->age);
    return (result != 0) ? result : compare_int(x->id, y->id);
}

static int compare_players_by_value(const void *a, const void *b) {
    const Player *x = a;
    const Player *y = b;
    if (x->market_value > y->market_value) {
        return -1;
    }
    if (x->market_value < y->market_value) {
        return 1;
    }
    return compare_int(x->id, y->id);
}

static CompareFn player_comparator(PlayerSortKey key) {
    switch (key) {
    case PLAYER_SORT_NAME:
        return compare_players_by_name;
    case PLAYER_SORT_AGE:
        return compare_players_by_age;
    case PLAYER_SORT_VALUE:
        return compare_players_by_value;
    default:
        return compare_players_by_id;
    }
}

static void format_stats(const Player *player, char *buffer, size_t size) {
    if (player->position == GOALKEEPER) {
        snprintf(buffer, size, "%d saves, %d clean sheets", player->stats.goalkeeper.saves,
                 player->stats.goalkeeper.clean_sheets);
    } else {
        snprintf(buffer, size, "%d goals, %d assists", player->stats.field_player.goals,
                 player->stats.field_player.assists);
    }
}

void player_print_list(const PlayerList *list, const ClubList *clubs, PlayerSortKey key,
                       int club_filter) {
    if (list->size == 0) {
        printf("(no players)\n");
        return;
    }

    Player *rows = malloc(list->size * sizeof *rows);
    if (rows == NULL) {
        printf("Out of memory.\n");
        return;
    }
    size_t count = 0;
    for (size_t i = 0; i < list->size; i++) {
        if (club_filter == ALL_CLUBS || list->items[i].club_id == club_filter) {
            rows[count++] = list->items[i];
        }
    }
    if (count == 0) {
        printf("(no players)\n");
        free(rows);
        return;
    }
    qsort(rows, count, sizeof *rows, player_comparator(key));

    printf("%-4s %-22s %3s %-4s %10s  %-22s %s\n", "ID", "Name", "Age", "Pos", "Value (M)", "Club",
           "Statistics");
    for (size_t i = 0; i < count; i++) {
        char stats[64];
        format_stats(&rows[i], stats, sizeof stats);
        printf("%-4d %-22s %3d %-4s %10.2f  %-22s %s\n", rows[i].id, rows[i].name, rows[i].age,
               rows[i].position == GOALKEEPER ? "GK" : "FP", rows[i].market_value,
               club_get_name(clubs, rows[i].club_id), stats);
    }
    printf("%lu player(s)\n", (unsigned long)count);
    free(rows);
}

static bool ask_club_id(const ClubList *clubs, int *out) {
    club_print_list(clubs, CLUB_SORT_ID);
    for (;;) {
        int id;
        if (!read_int("Club ID (0 = free agent): ", 0, MAX_ID, &id)) {
            return false;
        }
        if (id == FREE_AGENT_ID || club_find_index(clubs, id) >= 0) {
            *out = id;
            return true;
        }
        printf("  There is no club with ID %d.\n", id);
    }
}

static bool ask_stats(Player *player) {
    if (player->position == GOALKEEPER) {
        return read_int("Saves: ", 0, MAX_STAT, &player->stats.goalkeeper.saves) &&
               read_int("Clean sheets: ", 0, MAX_STAT, &player->stats.goalkeeper.clean_sheets);
    }

    if (player->position == FIELD_PLAYER) {
        return read_int("Goals: ", 0, MAX_STAT, &player->stats.field_player.goals) &&
               read_int("Assists: ", 0, MAX_STAT, &player->stats.field_player.assists);
    }

    fprintf(stderr, "Error: Invalid player position. \n");
    return false;
}

static bool ask_position(Player *player) {
    int choice;
    if (!read_int("Position (1 = Goalkeeper, 2 = Field player): ", 1, 2, &choice)) {
        return false;
    }
    player->position = (choice == 1) ? GOALKEEPER : FIELD_PLAYER;
    return true;
}

void player_menu_list(const PlayerList *players, const ClubList *clubs) {
    int choice;
    printf("Sort players by: 1) ID  2) Name  3) Age  4) Market value (highest first)\n");
    if (!read_int("Choice [1-4]: ", 1, 4, &choice)) {
        return;
    }
    player_print_list(players, clubs, (PlayerSortKey)choice, ALL_CLUBS);
}

bool player_menu_add(PlayerList *players, const ClubList *clubs) {
    Player player;
    memset(&player, 0, sizeof player);

    player.id = player_next_id(players);
    if (player.id > MAX_ID) {
        printf("No free player IDs left.\n");
        return false;
    }

    printf("\n--- Add player ---\n");
    if (!read_string("Name: ", player.name, sizeof player.name) ||
        !read_int("Age: ", MIN_PLAYER_AGE, MAX_PLAYER_AGE, &player.age) ||
        !read_double("Market value in million EUR: ", 0.0, MAX_MONEY, &player.market_value) ||
        !ask_club_id(clubs, &player.club_id) || !ask_position(&player) || !ask_stats(&player)) {
        return false;
    }

    if (!player_list_add(players, &player)) {
        printf("Out of memory - player was not added.\n");
        return false;
    }
    printf("Player added with ID %d.\n", player.id);
    return true;
}

bool player_menu_edit(PlayerList *players, const ClubList *clubs) {
    if (players->size == 0) {
        printf("There are no players yet.\n");
        return false;
    }
    player_print_list(players, clubs, PLAYER_SORT_ID, ALL_CLUBS);

    int id;
    if (!read_int("ID of the player to edit (0 = cancel): ", 0, MAX_ID, &id) || id == 0) {
        return false;
    }
    int index = player_find_index(players, id);
    if (index < 0) {
        printf("There is no player with ID %d.\n", id);
        return false;
    }
    Player *player = &players->items[index];

    int field;
    printf("1) Name  2) Age  3) Market value  4) Club  5) Position  6) Statistics\n");
    if (!read_int("What do you want to change? [1-6]: ", 1, 6, &field)) {
        return false;
    }

    bool changed = false;
    Player copy = *player;
    switch (field) {
    case 1:
        changed = read_string("New name: ", player->name, sizeof player->name);
        break;
    case 2:
        changed = read_int("New age: ", MIN_PLAYER_AGE, MAX_PLAYER_AGE, &player->age);
        break;
    case 3:
        changed =
            read_double("New market value in million EUR: ", 0.0, MAX_MONEY, &player->market_value);
        break;
    case 4:
        changed = ask_club_id(clubs, &player->club_id);
        break;
    case 5:
        memset(&copy.stats, 0, sizeof copy.stats);
        if (ask_position(&copy) && ask_stats(&copy)) {
            *player = copy;
            changed = true;
        }
        break;
    default:
        if (ask_stats(&copy)) {
            *player = copy;
            changed = true;
        }
        break;
    }
    if (changed) {
        printf("Player updated.\n");
    }
    return changed;
}

bool player_menu_delete(PlayerList *players, const ClubList *clubs) {
    if (players->size == 0) {
        printf("There are no players yet.\n");
        return false;
    }
    player_print_list(players, clubs, PLAYER_SORT_ID, ALL_CLUBS);

    int id;
    if (!read_int("ID of the player to delete (0 = cancel): ", 0, MAX_ID, &id) || id == 0) {
        return false;
    }
    int index = player_find_index(players, id);
    if (index < 0) {
        printf("There is no player with ID %d.\n", id);
        return false;
    }

    bool confirmed;
    printf("Delete player '%s'?\n", players->items[index].name);
    if (!read_yes_no("Really delete? (y/n): ", &confirmed) || !confirmed) {
        printf("Cancelled.\n");
        return false;
    }
    player_list_remove_at(players, (size_t)index);
    printf("Player deleted.\n");
    return true;
}
