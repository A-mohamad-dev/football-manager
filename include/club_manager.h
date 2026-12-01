#ifndef CLUB_MANAGER_H
#define CLUB_MANAGER_H

#include <stdbool.h>
#include <stddef.h>

#include "models.h"

typedef enum {
    CLUB_SORT_ID = 1,
    CLUB_SORT_NAME = 2,
    CLUB_SORT_CITY = 3,
    CLUB_SORT_BUDGET = 4
} ClubSortKey;

void club_list_init(ClubList *list);
void club_list_free(ClubList *list);
bool club_list_add(ClubList *list, const Club *club);
void club_list_remove_at(ClubList *list, size_t index);

int club_find_index(const ClubList *list, int id);
int club_next_id(const ClubList *list);
const char *club_get_name(const ClubList *list, int club_id);

void club_print_list(const ClubList *list, ClubSortKey key);

void club_menu_list(const ClubList *clubs);
bool club_menu_add(ClubList *clubs);
bool club_menu_edit(ClubList *clubs);
bool club_menu_delete(ClubList *clubs, PlayerList *players);

#endif
