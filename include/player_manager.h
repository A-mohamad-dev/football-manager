#ifndef PLAYER_MANAGER_H
#define PLAYER_MANAGER_H

#include <stdbool.h>
#include <stddef.h>

#include "models.h"

#define ALL_CLUBS (-1)

typedef enum {
    PLAYER_SORT_ID = 1,
    PLAYER_SORT_NAME = 2,
    PLAYER_SORT_AGE = 3,
    PLAYER_SORT_VALUE = 4
} PlayerSortKey;

void player_list_init(PlayerList *list);
void player_list_free(PlayerList *list);
bool player_list_add(PlayerList *list, const Player *player);
void player_list_remove_at(PlayerList *list, size_t index);

int player_find_index(const PlayerList *list, int id);
int player_next_id(const PlayerList *list);
int player_count_in_club(const PlayerList *list, int club_id);
int player_release_club(PlayerList *list, int club_id);
int player_fix_orphans(PlayerList *list, const ClubList *clubs);

void player_print_list(const PlayerList *list, const ClubList *clubs, PlayerSortKey key,
                       int club_filter);

void player_menu_list(const PlayerList *players, const ClubList *clubs);
bool player_menu_add(PlayerList *players, const ClubList *clubs);
bool player_menu_edit(PlayerList *players, const ClubList *clubs);
bool player_menu_delete(PlayerList *players, const ClubList *clubs);

#endif
