#include "club_manager.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "input_utils.h"
#include "player_manager.h"

#define INITIAL_CAPACITY 4

void club_list_init(ClubList *list) {
    list->items = NULL;
    list->size = 0;
    list->capacity = 0;
}

void club_list_free(ClubList *list) {
    free(list->items);
    club_list_init(list);
}

static bool club_list_reserve(ClubList *list, size_t min_capacity) {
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

    Club *bigger = realloc(list->items, new_capacity * sizeof *bigger);
    if (bigger == NULL) {
        return false;
    }

    list->items = bigger;
    list->capacity = new_capacity;
    return true;
}

bool club_list_add(ClubList *list, const Club *club) {
    if (!club_list_reserve(list, list->size + 1)) {
        return false;
    }
    list->items[list->size] = *club;
    list->size++;
    return true;
}

void club_list_remove_at(ClubList *list, size_t index) {
    if (index >= list->size) {
        return;
    }

    size_t elements_behind = list->size - index - 1;
    memmove(&list->items[index], &list->items[index + 1], elements_behind * sizeof list->items[0]);
    list->size--;

    if (list->capacity > INITIAL_CAPACITY && list->size <= list->capacity / 4) {
        size_t smaller_capacity = list->capacity / 2;
        Club *smaller = realloc(list->items, smaller_capacity * sizeof *smaller);
        if (smaller != NULL) {
            list->items = smaller;
            list->capacity = smaller_capacity;
        }
    }
}

int club_find_index(const ClubList *list, int id) {
    for (size_t i = 0; i < list->size; i++) {
        if (list->items[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

int club_next_id(const ClubList *list) {
    int highest = 0;
    for (size_t i = 0; i < list->size; i++) {
        if (list->items[i].id > highest) {
            highest = list->items[i].id;
        }
    }
    return highest + 1;
}

const char *club_get_name(const ClubList *list, int club_id) {
    if (club_id == FREE_AGENT_ID) {
        return "Free agent";
    }
    int index = club_find_index(list, club_id);
    if (index < 0) {
        return "(unknown club)";
    }
    return list->items[index].name;
}

typedef int (*CompareFn)(const void *, const void *);

static int compare_int(int a, int b) {
    return (a > b) - (a < b);
}

static int compare_clubs_by_id(const void *a, const void *b) {
    const Club *x = a;
    const Club *y = b;
    return compare_int(x->id, y->id);
}

static int compare_clubs_by_name(const void *a, const void *b) {
    const Club *x = a;
    const Club *y = b;
    int result = compare_ignore_case(x->name, y->name);
    return (result != 0) ? result : compare_int(x->id, y->id);
}

static int compare_clubs_by_city(const void *a, const void *b) {
    const Club *x = a;
    const Club *y = b;
    int result = compare_ignore_case(x->city, y->city);
    return (result != 0) ? result : compare_int(x->id, y->id);
}

static int compare_clubs_by_budget(const void *a, const void *b) {
    const Club *x = a;
    const Club *y = b;
    if (x->transfer_budget > y->transfer_budget) {
        return -1;
    }
    if (x->transfer_budget < y->transfer_budget) {
        return 1;
    }
    return compare_int(x->id, y->id);
}

static CompareFn club_comparator(ClubSortKey key) {
    switch (key) {
    case CLUB_SORT_NAME:
        return compare_clubs_by_name;
    case CLUB_SORT_CITY:
        return compare_clubs_by_city;
    case CLUB_SORT_BUDGET:
        return compare_clubs_by_budget;
    default:
        return compare_clubs_by_id;
    }
}

void club_print_list(const ClubList *list, ClubSortKey key) {
    if (list->size == 0) {
        printf("(no clubs)\n");
        return;
    }

    Club *rows = malloc(list->size * sizeof *rows);
    if (rows == NULL) {
        printf("Out of memory.\n");
        return;
    }
    memcpy(rows, list->items, list->size * sizeof *rows);
    qsort(rows, list->size, sizeof *rows, club_comparator(key));

    printf("%-4s %-24s %-20s %12s\n", "ID", "Name", "City", "Budget (M)");
    for (size_t i = 0; i < list->size; i++) {
        printf("%-4d %-24s %-20s %12.2f\n", rows[i].id, rows[i].name, rows[i].city,
               rows[i].transfer_budget);
    }
    free(rows);
}

void club_menu_list(const ClubList *clubs) {
    int choice;
    printf("Sort clubs by: 1) ID  2) Name  3) City  4) Budget (highest first)\n");
    if (!read_int("Choice [1-4]: ", 1, 4, &choice)) {
        return;
    }
    club_print_list(clubs, (ClubSortKey)choice);
}

bool club_menu_add(ClubList *clubs) {
    Club club;
    memset(&club, 0, sizeof club);

    club.id = club_next_id(clubs);
    if (club.id > MAX_ID) {
        printf("No free club IDs left.\n");
        return false;
    }

    printf("\n--- Add club ---\n");
    if (!read_string("Name: ", club.name, sizeof club.name) ||
        !read_string("City: ", club.city, sizeof club.city) ||
        !read_double("Transfer budget in million EUR: ", 0.0, MAX_MONEY, &club.transfer_budget)) {
        return false;
    }

    if (!club_list_add(clubs, &club)) {
        printf("Out of memory - club was not added.\n");
        return false;
    }
    printf("Club added with ID %d.\n", club.id);
    return true;
}

bool club_menu_edit(ClubList *clubs) {
    if (clubs->size == 0) {
        printf("There are no clubs yet.\n");
        return false;
    }
    club_print_list(clubs, CLUB_SORT_ID);

    int id;
    if (!read_int("ID of the club to edit (0 = cancel): ", 0, MAX_ID, &id) || id == 0) {
        return false;
    }
    int index = club_find_index(clubs, id);
    if (index < 0) {
        printf("There is no club with ID %d.\n", id);
        return false;
    }
    Club *club = &clubs->items[index];

    int field;
    printf("1) Name  2) City  3) Transfer budget\n");
    if (!read_int("What do you want to change? [1-3]: ", 1, 3, &field)) {
        return false;
    }

    bool changed = false;
    switch (field) {
    case 1:
        changed = read_string("New name: ", club->name, sizeof club->name);
        break;
    case 2:
        changed = read_string("New city: ", club->city, sizeof club->city);
        break;
    default:
        changed = read_double("New transfer budget in million EUR: ", 0.0, MAX_MONEY,
                              &club->transfer_budget);
        break;
    }
    if (changed) {
        printf("Club updated.\n");
    }
    return changed;
}

bool club_menu_delete(ClubList *clubs, PlayerList *players) {
    if (clubs->size == 0) {
        printf("There are no clubs yet.\n");
        return false;
    }
    club_print_list(clubs, CLUB_SORT_ID);

    int id;
    if (!read_int("ID of the club to delete (0 = cancel): ", 0, MAX_ID, &id) || id == 0) {
        return false;
    }
    int index = club_find_index(clubs, id);
    if (index < 0) {
        printf("There is no club with ID %d.\n", id);
        return false;
    }

    int assigned = player_count_in_club(players, id);
    if (assigned > 0) {
        printf("%d player(s) still belong to '%s'. They would become free agents.\n", assigned,
               clubs->items[index].name);
    }

    bool confirmed;
    if (!read_yes_no("Really delete this club? (y/n): ", &confirmed) || !confirmed) {
        printf("Cancelled.\n");
        return false;
    }

    player_release_club(players, id);
    club_list_remove_at(clubs, (size_t)index);
    printf("Club deleted.\n");
    return true;
}
