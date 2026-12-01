#ifndef MODELS_H
#define MODELS_H

#include <stddef.h>

#define MAX_NAME_LEN 50
#define MAX_ID 1000000
#define MIN_PLAYER_AGE 15
#define MAX_PLAYER_AGE 50
#define MAX_MONEY 100000.0
#define MAX_STAT 5000
#define FREE_AGENT_ID 0

typedef enum { GOALKEEPER, FIELD_PLAYER } Position;

typedef union {
    struct {
        int saves;
        int clean_sheets;
    } goalkeeper;
    struct {
        int goals;
        int assists;
    } field_player;
} PlayerStats;

typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char city[MAX_NAME_LEN];
    double transfer_budget;
} Club;

typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    int age;
    double market_value;
    int club_id;
    Position position;
    PlayerStats stats;
} Player;

typedef struct {
    Club *items;
    size_t size;
    size_t capacity;
} ClubList;

typedef struct {
    Player *items;
    size_t size;
    size_t capacity;
} PlayerList;

#endif
