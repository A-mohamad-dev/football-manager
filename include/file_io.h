#ifndef FILE_IO_H
#define FILE_IO_H

#include <stdbool.h>

#include "models.h"

bool load_clubs(const char *path, ClubList *clubs);
bool load_players(const char *path, PlayerList *players);
bool save_clubs(const char *path, const ClubList *clubs);
bool save_players(const char *path, const PlayerList *players);

#endif
