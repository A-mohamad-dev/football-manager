#define _POSIX_C_SOURCE 200809L

#include "file_io.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "club_manager.h"
#include "input_utils.h"
#include "player_manager.h"

#define FILE_LINE_SIZE 512
#define CLUB_FIELD_COUNT 4

static int read_file_line(FILE *file, char *buf, size_t size) {
    if (fgets(buf, (int)size, file) == NULL) {
        return 0;
    }
    size_t length = strlen(buf);
    if (length > 0 && buf[length - 1] == '\n') {
        buf[--length] = '\0';
    } else if (!feof(file)) {
        int ch;
        while ((ch = fgetc(file)) != '\n' && ch != EOF) {
        }
        return -1;
    }
    if (length > 0 && buf[length - 1] == '\r') {
        buf[length - 1] = '\0';
    }
    return 1;
}

static int split_fields(char *line, char separator, char *fields[], int max_fields) {
    int count = 0;
    char *cursor = line;
    for (;;) {
        if (count == max_fields) {
            return max_fields + 1;
        }
        fields[count++] = cursor;
        char *next = strchr(cursor, separator);
        if (next == NULL) {
            return count;
        }
        *next = '\0';
        cursor = next + 1;
    }
}

static void warn_skip(const char *path, int line_no, const char *reason) {
    printf("Warning: %s, line %d skipped (%s).\n", path, line_no, reason);
}

static bool parse_club_line(ClubList *clubs, char *line, const char *path, int line_no) {
    char *fields[CLUB_FIELD_COUNT];
    if (split_fields(line, ';', fields, CLUB_FIELD_COUNT) != CLUB_FIELD_COUNT) {
        warn_skip(path, line_no, "expected 4 fields separated by ';'");
        return true;
    }

    Club club;
    memset(&club, 0, sizeof club);
    char *name = trim_whitespace(fields[1]);
    char *city = trim_whitespace(fields[2]);

    if (!parse_int(trim_whitespace(fields[0]), 1, MAX_ID, &club.id) ||
        !parse_double(trim_whitespace(fields[3]), 0.0, MAX_MONEY, &club.transfer_budget) ||
        *name == '\0' || *city == '\0' || strlen(name) >= sizeof club.name ||
        strlen(city) >= sizeof club.city) {
        warn_skip(path, line_no, "invalid values");
        return true;
    }
    if (club_find_index(clubs, club.id) >= 0) {
        warn_skip(path, line_no, "duplicate club ID");
        return true;
    }

    snprintf(club.name, sizeof club.name, "%s", name);
    snprintf(club.city, sizeof club.city, "%s", city);
    return club_list_add(clubs, &club);
}

bool load_clubs(const char *path, ClubList *clubs) {
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        if (errno == ENOENT) {
            printf("Note: '%s' not found - starting with no clubs.\n", path);
            return true;
        }
        perror(path);
        return false;
    }

    char line[FILE_LINE_SIZE];
    int line_no = 0;
    int status;
    bool ok = true;

    while (ok && (status = read_file_line(file, line, sizeof line)) != 0) {
        line_no++;
        if (status < 0) {
            warn_skip(path, line_no, "line too long");
            continue;
        }
        char *text = trim_whitespace(line);
        if (*text == '\0' || *text == '#') {
            continue;
        }
        ok = parse_club_line(clubs, text, path, line_no);
    }

    if (ferror(file)) {
        fprintf(stderr, "Error reading clubs file: %s\n", path);
        ok = false;
    }

    if (fclose(file) != 0) {
        fprintf(stderr, "Error closing clubs file: %s\n", path);
        ok = false;
    }

    return ok;
}

static FILE *open_temp_file(const char *path, char **temp_path_out) {
    if (path == NULL || path[0] == '\0' || temp_path_out == NULL) {
        return NULL;
    }

    *temp_path_out = NULL;

    const char suffix[] = ".tmp.XXXXXX";
    size_t path_length = strlen(path);

    if (path_length > SIZE_MAX - sizeof suffix) {
        return NULL;
    }

    char *temp_path = malloc(path_length + sizeof suffix);
    if (temp_path == NULL) {
        return NULL;
    }

    memcpy(temp_path, path, path_length);
    memcpy(temp_path + path_length, suffix, sizeof suffix);

    int fd = mkstemp(temp_path);
    if (fd == -1) {
        perror("mkstemp");
        free(temp_path);
        return NULL;
    }

    FILE *file = fdopen(fd, "w");
    if (file == NULL) {
        perror("fdopen");
        close(fd);
        remove(temp_path);
        free(temp_path);
        return NULL;
    }

    *temp_path_out = temp_path;
    return file;
}

static bool finish_temp_file(FILE *file, char *temp_path, const char *path, bool write_ok) {
    bool success = write_ok && !ferror(file);

    if (fclose(file) != 0) {
        success = false;
    }

    if (success && rename(temp_path, path) == 0) {
        free(temp_path);
        return true;
    }

    if (success) {
        perror("rename");
    } else {
        fprintf(stderr, "Error: could not write '%s'.\n", path);
    }

    remove(temp_path);
    free(temp_path);
    return false;
}

bool save_clubs(const char *path, const ClubList *clubs) {
    char *temp_path = NULL;
    FILE *file = open_temp_file(path, &temp_path);

    if (file == NULL) {
        perror(path);
        return false;
    }

    bool write_ok = true;

    for (size_t i = 0; i < clubs->size; i++) {
        const Club *club = &clubs->items[i];

        if (fprintf(file, "%d;%s;%s;%.2f\n", club->id, club->name, club->city,
                    club->transfer_budget) < 0) {
            write_ok = false;
            break;
        }
    }

    return finish_temp_file(file, temp_path, path, write_ok);
}

enum {
    KEY_ID = 1,
    KEY_NAME = 2,
    KEY_AGE = 4,
    KEY_VALUE = 8,
    KEY_CLUB = 16,
    KEY_POSITION = 32,
    KEYS_REQUIRED = 63
};

typedef struct {
    Player player;
    int goals, assists, saves, clean_sheets;
    bool has_goals, has_assists, has_saves, has_clean_sheets;
    unsigned int seen;
    bool started;
    bool invalid;
} PlayerRecord;

static void reset_record(PlayerRecord *record) {
    memset(record, 0, sizeof *record);
}

static bool apply_key(PlayerRecord *record, const char *key, const char *value) {
    Player *player = &record->player;
    bool ok;

    if (strcmp(key, "id") == 0) {
        ok = parse_int(value, 1, MAX_ID, &player->id);
        if (ok) {
            record->seen |= KEY_ID;
        }
        return ok;
    }
    if (strcmp(key, "name") == 0) {
        if (*value == '\0' || strlen(value) >= sizeof player->name) {
            return false;
        }
        snprintf(player->name, sizeof player->name, "%s", value);
        record->seen |= KEY_NAME;
        return true;
    }
    if (strcmp(key, "age") == 0) {
        ok = parse_int(value, MIN_PLAYER_AGE, MAX_PLAYER_AGE, &player->age);
        if (ok) {
            record->seen |= KEY_AGE;
        }
        return ok;
    }
    if (strcmp(key, "market_value") == 0) {
        ok = parse_double(value, 0.0, MAX_MONEY, &player->market_value);
        if (ok) {
            record->seen |= KEY_VALUE;
        }
        return ok;
    }
    if (strcmp(key, "club_id") == 0) {
        ok = parse_int(value, 0, MAX_ID, &player->club_id);
        if (ok) {
            record->seen |= KEY_CLUB;
        }
        return ok;
    }
    if (strcmp(key, "position") == 0) {
        if (strcmp(value, "GOALKEEPER") == 0) {
            player->position = GOALKEEPER;
        } else if (strcmp(value, "FIELD_PLAYER") == 0) {
            player->position = FIELD_PLAYER;
        } else {
            return false;
        }
        record->seen |= KEY_POSITION;
        return true;
    }

    if (strcmp(key, "goals") == 0) {
        ok = parse_int(value, 0, MAX_STAT, &record->goals);
        if (ok) {
            record->has_goals = true;
        }
        return ok;
    }
    if (strcmp(key, "assists") == 0) {
        ok = parse_int(value, 0, MAX_STAT, &record->assists);
        if (ok) {
            record->has_assists = true;
        }
        return ok;
    }
    if (strcmp(key, "saves") == 0) {
        ok = parse_int(value, 0, MAX_STAT, &record->saves);
        if (ok) {
            record->has_saves = true;
        }
        return ok;
    }
    if (strcmp(key, "clean_sheets") == 0) {
        ok = parse_int(value, 0, MAX_STAT, &record->clean_sheets);
        if (ok) {
            record->has_clean_sheets = true;
        }
        return ok;
    }
    return false;
}

static bool commit_record(PlayerList *players, PlayerRecord *record, const char *path,
                          int line_no) {
    if (record->invalid || record->seen != KEYS_REQUIRED) {
        printf("Warning: %s, player block before line %d skipped (incomplete or invalid).\n", path,
               line_no);
        return true;
    }
    if (player_find_index(players, record->player.id) >= 0) {
        printf("Warning: %s, player block before line %d skipped (duplicate player ID).\n", path,
               line_no);
        return true;
    }

    if (record->player.position == GOALKEEPER) {
        if (record->has_goals || record->has_assists) {
            printf("Warning: %s, player block before line %d skipped (field-player statistics for "
                   "goalkeeper).\n",
                   path, line_no);
            return true;
        }

        record->player.stats.goalkeeper.saves = record->saves;
        record->player.stats.goalkeeper.clean_sheets = record->clean_sheets;
    } else if (record->player.position == FIELD_PLAYER) {
        if (record->has_saves || record->has_clean_sheets) {
            printf("Warning: %s, player block before line %d skipped (goalkeeper statistics for "
                   "field player).\n",
                   path, line_no);
            return true;
        }

        record->player.stats.field_player.goals = record->goals;
        record->player.stats.field_player.assists = record->assists;
    } else {
        printf("Warning: %s, player block before line %d skipped (invalid position).\n", path,
               line_no);
        return true;
    }
    return player_list_add(players, &record->player);
}

bool load_players(const char *path, PlayerList *players) {
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        if (errno == ENOENT) {
            printf("Note: '%s' not found - starting with no players.\n", path);
            return true;
        }
        perror(path);
        return false;
    }

    PlayerRecord record;
    reset_record(&record);

    char line[FILE_LINE_SIZE];
    int line_no = 0;
    int status;
    bool ok = true;

    while (ok && (status = read_file_line(file, line, sizeof line)) != 0) {
        line_no++;
        if (status < 0) {
            warn_skip(path, line_no, "line too long");
            record.started = true;
            record.invalid = true;
            continue;
        }

        char *text = trim_whitespace(line);
        if (*text == '#') {
            continue;
        }
        if (*text == '\0') {
            if (record.started) {
                ok = commit_record(players, &record, path, line_no);
                reset_record(&record);
            }
            continue;
        }

        record.started = true;
        char *equals = strchr(text, '=');
        if (equals == NULL) {
            warn_skip(path, line_no, "expected key=value");
            record.invalid = true;
            continue;
        }
        *equals = '\0';
        char *key = trim_whitespace(text);
        char *value = trim_whitespace(equals + 1);
        if (!apply_key(&record, key, value)) {
            warn_skip(path, line_no, "unknown key or invalid value");
            record.invalid = true;
        }
    }

    if (ok && record.started) {
        ok = commit_record(players, &record, path, line_no + 1);
    }
    if (ferror(file)) {
        fprintf(stderr, "Error reading players file: %s\n", path);
        ok = false;
    }

    if (fclose(file) != 0) {
        fprintf(stderr, "Error closing players file: %s\n", path);
        ok = false;
    }

    return ok;
}

bool save_players(const char *path, const PlayerList *players) {
    char *temp_path = NULL;
    FILE *file = open_temp_file(path, &temp_path);

    if (file == NULL) {
        perror(path);
        return false;
    }

    bool write_ok = true;

    for (size_t i = 0; i < players->size; i++) {
        const Player *player = &players->items[i];

        if (fprintf(file, "id=%d\n", player->id) < 0 ||
            fprintf(file, "name=%s\n", player->name) < 0 ||
            fprintf(file, "age=%d\n", player->age) < 0 ||
            fprintf(file, "market_value=%.2f\n", player->market_value) < 0 ||
            fprintf(file, "club_id=%d\n", player->club_id) < 0) {
            write_ok = false;
            break;
        }

        if (player->position == GOALKEEPER) {
            if (fprintf(file, "position=GOALKEEPER\n") < 0 ||
                fprintf(file, "saves=%d\n", player->stats.goalkeeper.saves) < 0 ||
                fprintf(file, "clean_sheets=%d\n", player->stats.goalkeeper.clean_sheets) < 0) {
                write_ok = false;
                break;
            }
        } else if (player->position == FIELD_PLAYER) {
            if (fprintf(file, "position=FIELD_PLAYER\n") < 0 ||
                fprintf(file, "goals=%d\n", player->stats.field_player.goals) < 0 ||
                fprintf(file, "assists=%d\n", player->stats.field_player.assists) < 0) {
                write_ok = false;
                break;
            }
        } else {
            fprintf(stderr, "Error: invalid position for player ID %d.\n", player->id);
            write_ok = false;
            break;
        }

        if (fprintf(file, "\n") < 0) {
            write_ok = false;
            break;
        }
    }
    return finish_temp_file(file, temp_path, path, write_ok);
}
