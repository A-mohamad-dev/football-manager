/*
 * test_units.c - small self-made unit tests (no external framework).
 *
 * Build and run with:  make test
 * Prints FAIL lines for every broken check; exit code 0 = everything passed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "analytics.h"
#include "club_manager.h"
#include "file_io.h"
#include "input_utils.h"
#include "models.h"
#include "player_manager.h"

#define TEST_CLUBS_FILE "test_clubs.tmp"
#define TEST_PLAYERS_FILE "test_players.tmp"

static int checks_run = 0;
static int checks_failed = 0;

#define CHECK(condition)                                                                           \
    do {                                                                                           \
        checks_run++;                                                                              \
        if (!(condition)) {                                                                        \
            checks_failed++;                                                                       \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);                            \
        }                                                                                          \
    } while (0)

static int nearly_equal(double a, double b) {
    double difference = (a > b) ? a - b : b - a;
    return difference < 0.0001;
}

/* ---------- helpers to build test data ---------- */

static Club make_club(int id, const char *name, const char *city, double budget) {
    Club club;
    memset(&club, 0, sizeof club);
    club.id = id;
    snprintf(club.name, sizeof club.name, "%s", name);
    snprintf(club.city, sizeof club.city, "%s", city);
    club.transfer_budget = budget;
    return club;
}

/* stat_a / stat_b are saves + clean sheets for a goalkeeper, goals + assists otherwise */
static Player make_player(int id, const char *name, int age, double value, int club_id,
                          Position position, int stat_a, int stat_b) {
    Player player;
    memset(&player, 0, sizeof player);
    player.id = id;
    snprintf(player.name, sizeof player.name, "%s", name);
    player.age = age;
    player.market_value = value;
    player.club_id = club_id;
    player.position = position;
    if (position == GOALKEEPER) {
        player.stats.goalkeeper.saves = stat_a;
        player.stats.goalkeeper.clean_sheets = stat_b;
    } else {
        player.stats.field_player.goals = stat_a;
        player.stats.field_player.assists = stat_b;
    }
    return player;
}

static void write_text_file(const char *path, const char *text) {
    FILE *file = fopen(path, "w");
    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

/* ---------- tests ---------- */

static void test_read_string_invalid_arguments(void) {
    char buffer[10];

    CHECK(!read_string("Test: ", NULL, sizeof buffer));
    CHECK(!read_string("Test: ", buffer, 0));
}

static void test_parse_int(void) {
    int value = 0;
    CHECK(parse_int("42", 0, 100, &value) && value == 42);
    CHECK(parse_int("-7", -10, 10, &value) && value == -7);
    CHECK(!parse_int("", 0, 100, &value));
    CHECK(!parse_int("abc", 0, 100, &value));
    CHECK(!parse_int("12abc", 0, 100, &value));
    CHECK(!parse_int("1.5", 0, 100, &value));
    CHECK(!parse_int("101", 0, 100, &value));
    CHECK(!parse_int("-1", 0, 100, &value));
    CHECK(!parse_int("99999999999999999999", 0, 100, &value));
}

static void test_parse_double(void) {
    double value = 0.0;
    CHECK(parse_double("12.5", 0.0, 100.0, &value) && nearly_equal(value, 12.5));
    CHECK(parse_double("0", 0.0, 100.0, &value));
    CHECK(!parse_double("1,5", 0.0, 100.0, &value));
    CHECK(!parse_double("abc", 0.0, 100.0, &value));
    CHECK(!parse_double("", 0.0, 100.0, &value));
    CHECK(!parse_double("-0.1", 0.0, 100.0, &value));
    CHECK(!parse_double("nan", 0.0, 100.0, &value));
    CHECK(!parse_double("inf", 0.0, 100.0, &value));
    CHECK(!parse_double("1e999", 0.0, 100.0, &value));
}

static void test_text_helpers(void) {
    char text[] = "   Hello World \t";
    CHECK(strcmp(trim_whitespace(text), "Hello World") == 0);
    char blank[] = "   ";
    CHECK(strcmp(trim_whitespace(blank), "") == 0);
    CHECK(compare_ignore_case("abc", "ABC") == 0);
    CHECK(compare_ignore_case("apple", "Banana") < 0);
    CHECK(compare_ignore_case("b", "A") > 0);
}

static void test_club_list(void) {
    ClubList clubs;
    club_list_init(&clubs);
    CHECK(club_next_id(&clubs) == 1);

    for (int i = 1; i <= 100; i++) {
        Club club = make_club(i, "Club", "City", 1.0);
        CHECK(club_list_add(&clubs, &club));
    }
    CHECK(clubs.size == 100);
    CHECK(clubs.capacity >= 100);
    CHECK(club_next_id(&clubs) == 101);
    CHECK(club_find_index(&clubs, 100) == 99);
    CHECK(club_find_index(&clubs, 101) == -1);

    club_list_remove_at(&clubs, 0); /* remove ID 1 */
    CHECK(clubs.size == 99);
    CHECK(clubs.items[0].id == 2); /* the rest moved up */
    CHECK(club_find_index(&clubs, 1) == -1);

    while (clubs.size > 0) {
        club_list_remove_at(&clubs, clubs.size - 1);
    }
    CHECK(clubs.size == 0);
    CHECK(clubs.capacity <= 8); /* array shrank again */

    CHECK(strcmp(club_get_name(&clubs, FREE_AGENT_ID), "Free agent") == 0);
    CHECK(strcmp(club_get_name(&clubs, 5), "(unknown club)") == 0);
    club_list_free(&clubs);
    CHECK(clubs.items == NULL && clubs.size == 0 && clubs.capacity == 0);
}

static void test_player_list_and_relation(void) {
    ClubList clubs;
    PlayerList players;
    club_list_init(&clubs);
    player_list_init(&players);

    Club c1 = make_club(1, "A", "X", 10.0);
    Club c2 = make_club(2, "B", "Y", 20.0);
    club_list_add(&clubs, &c1);
    club_list_add(&clubs, &c2);

    Player p1 = make_player(1, "P1", 20, 5.0, 1, FIELD_PLAYER, 1, 2);
    Player p2 = make_player(2, "P2", 21, 6.0, 1, GOALKEEPER, 3, 4);
    Player p3 = make_player(3, "P3", 22, 7.0, 2, FIELD_PLAYER, 5, 6);
    Player p4 = make_player(4, "P4", 23, 8.0, 42, FIELD_PLAYER, 0, 0); /* orphan */
    CHECK(player_list_add(&players, &p1));
    CHECK(player_list_add(&players, &p2));
    CHECK(player_list_add(&players, &p3));
    CHECK(player_list_add(&players, &p4));
    Player p5 = make_player(5, "P5", 24, 9.0, 2, FIELD_PLAYER, 0, 0);
    CHECK(player_list_add(&players, &p5));

    CHECK(players.capacity == 8);
    CHECK(player_next_id(&players) == 6);
    CHECK(player_count_in_club(&players, 1) == 2);

    /* player with a club that does not exist becomes a free agent */
    CHECK(player_fix_orphans(&players, &clubs) == 1);
    CHECK(players.items[3].club_id == FREE_AGENT_ID);
    CHECK(player_fix_orphans(&players, &clubs) == 0);

    /* deleting a club releases its players (referential integrity) */
    CHECK(player_release_club(&players, 1) == 2);
    CHECK(player_count_in_club(&players, 1) == 0);
    CHECK(player_count_in_club(&players, FREE_AGENT_ID) == 3);

    player_list_remove_at(&players, 0);
    CHECK(players.size == 4 && players.items[0].id == 2);

    club_list_free(&clubs);
    player_list_free(&players);
}

static void test_analytics(void) {
    PlayerList players;
    player_list_init(&players);
    Player p1 = make_player(1, "Young", 20, 10.0, 1, FIELD_PLAYER, 1, 1);
    Player p2 = make_player(2, "Keeper", 30, 30.0, 1, GOALKEEPER, 1, 1);
    Player p3 = make_player(3, "Other", 40, 99.0, 2, FIELD_PLAYER, 1, 1);
    player_list_add(&players, &p1);
    player_list_add(&players, &p2);
    player_list_add(&players, &p3);

    SquadSummary summary = analytics_squad_summary(&players, 1);
    CHECK(summary.player_count == 2);
    CHECK(summary.goalkeeper_count == 1);
    CHECK(nearly_equal(summary.total_value, 40.0));
    CHECK(nearly_equal(summary.average_age, 25.0));
    CHECK(nearly_equal(summary.average_value, 20.0));
    CHECK(summary.most_valuable != NULL && strcmp(summary.most_valuable->name, "Keeper") == 0);

    SquadSummary empty = analytics_squad_summary(&players, 99); /* no division by zero */
    CHECK(empty.player_count == 0);
    CHECK(nearly_equal(empty.average_age, 0.0));
    CHECK(empty.most_valuable == NULL);

    player_list_free(&players);
}

static void test_file_roundtrip(void) {
    ClubList clubs;
    PlayerList players;
    club_list_init(&clubs);
    player_list_init(&players);

    Club c1 = make_club(1, "Dynamo Dresden", "Dresden", 5.0);
    Club c2 = make_club(7, "Test FC", "Test City", 12.5);
    club_list_add(&clubs, &c1);
    club_list_add(&clubs, &c2);
    Player p1 = make_player(1, "Keeper One", 29, 1.2, 1, GOALKEEPER, 84, 7);
    Player p2 = make_player(2, "Striker Two", 24, 2.5, 7, FIELD_PLAYER, 6, 4);
    Player p3 = make_player(3, "Free Three", 33, 6.0, 0, FIELD_PLAYER, 3, 5);
    player_list_add(&players, &p1);
    player_list_add(&players, &p2);
    player_list_add(&players, &p3);

    CHECK(save_clubs(TEST_CLUBS_FILE, &clubs));
    CHECK(save_players(TEST_PLAYERS_FILE, &players));

    ClubList loaded_clubs;
    PlayerList loaded_players;
    club_list_init(&loaded_clubs);
    player_list_init(&loaded_players);
    CHECK(load_clubs(TEST_CLUBS_FILE, &loaded_clubs));
    CHECK(load_players(TEST_PLAYERS_FILE, &loaded_players));

    CHECK(loaded_clubs.size == 2);
    CHECK(loaded_clubs.items[1].id == 7);
    CHECK(strcmp(loaded_clubs.items[1].name, "Test FC") == 0);
    CHECK(strcmp(loaded_clubs.items[1].city, "Test City") == 0);
    CHECK(nearly_equal(loaded_clubs.items[1].transfer_budget, 12.5));

    CHECK(loaded_players.size == 3);
    CHECK(loaded_players.items[0].position == GOALKEEPER);
    CHECK(loaded_players.items[0].stats.goalkeeper.saves == 84);
    CHECK(loaded_players.items[0].stats.goalkeeper.clean_sheets == 7);
    CHECK(loaded_players.items[1].position == FIELD_PLAYER);
    CHECK(loaded_players.items[1].stats.field_player.goals == 6);
    CHECK(loaded_players.items[1].stats.field_player.assists == 4);
    CHECK(loaded_players.items[1].club_id == 7);
    CHECK(loaded_players.items[2].club_id == FREE_AGENT_ID);
    CHECK(strcmp(loaded_players.items[2].name, "Free Three") == 0);
    CHECK(loaded_players.items[2].age == 33);
    CHECK(nearly_equal(loaded_players.items[2].market_value, 6.0));

    club_list_free(&clubs);
    club_list_free(&loaded_clubs);
    player_list_free(&players);
    player_list_free(&loaded_players);
    remove(TEST_CLUBS_FILE);
    remove(TEST_PLAYERS_FILE);
}

static void test_missing_files(void) {
    ClubList clubs;
    PlayerList players;
    club_list_init(&clubs);
    player_list_init(&players);
    /* A missing file is not an error: first start of the program. */
    CHECK(load_clubs("does_not_exist.tmp", &clubs) && clubs.size == 0);
    CHECK(load_players("does_not_exist.tmp", &players) && players.size == 0);
    club_list_free(&clubs);
    player_list_free(&players);
}

static void test_damaged_files(void) {
    write_text_file(TEST_CLUBS_FILE, "# comment line\n"
                                     "1;Valid One;Town;5.0\n"
                                     "abc;Bad Id;Town;1\n"
                                     "2;;Town;1\n"          /* empty name        */
                                     "3;Negative;Town;-5\n" /* negative budget   */
                                     "4;Too Few Fields;Town\n"
                                     "5;Too;Many;Fields;1\n"
                                     "\n"
                                     "6;Valid Two;Town;7.5\r\n" /* Windows line end  */
                                     "1;Duplicate Id;Town;1\n"
                                     "7;No Newline At End;Town;3");

    ClubList clubs;
    club_list_init(&clubs);
    CHECK(load_clubs(TEST_CLUBS_FILE, &clubs));
    CHECK(clubs.size == 3); /* IDs 1, 6 and 7 */
    CHECK(clubs.items[0].id == 1 && clubs.items[1].id == 6 && clubs.items[2].id == 7);
    CHECK(strcmp(clubs.items[1].name, "Valid Two") == 0);
    club_list_free(&clubs);

    write_text_file(TEST_PLAYERS_FILE,
                    "id=1\nname=Good Player\nage=25\nmarket_value=1.5\nclub_id=1\n"
                    "position=FIELD_PLAYER\ngoals=3\nassists=2\n\n"
                    "id=2\nname=Missing Age\nmarket_value=1.5\nclub_id=1\n"
                    "position=FIELD_PLAYER\n\n"
                    "id=3\nname=Unknown Key\nage=25\nmarket_value=1\nclub_id=1\n"
                    "position=FIELD_PLAYER\nshoe_size=44\n\n"
                    "id=4\nname=Bad Position\nage=25\nmarket_value=1\nclub_id=1\n"
                    "position=STRIKER\n\n"
                    "id=1\nname=Duplicate\nage=25\nmarket_value=1\nclub_id=1\n"
                    "position=GOALKEEPER\n\n"
                    "this line has no equals sign\n\n"
                    "\n\n"
                    "id=5\nname=Last Keeper\nage=31\nmarket_value=2\nclub_id=0\n"
                    "clean_sheets=4\nsaves=40\nposition=GOALKEEPER\n\n"
                    "id=6\nname=Bad Keeper\nage=28\nmarket_value=1\nclub_id=0\n"
                    "position=GOALKEEPER\ngoals=5\n\n"
                    "id=7\nname=Bad Field Player\nage=22\nmarket_value=2\nclub_id=0\n"
                    "position=FIELD_PLAYER\nsaves=30"); /* wrong statistics */

    PlayerList players;
    player_list_init(&players);
    CHECK(load_players(TEST_PLAYERS_FILE, &players));
    CHECK(players.size == 2);
    CHECK(player_find_index(&players, 6) == -1);
    CHECK(player_find_index(&players, 7) == -1);
    CHECK(players.items[0].id == 1);
    CHECK(players.items[0].stats.field_player.goals == 3);
    CHECK(players.items[1].id == 5);
    CHECK(players.items[1].position == GOALKEEPER);
    CHECK(players.items[1].stats.goalkeeper.saves == 40);
    CHECK(players.items[1].stats.goalkeeper.clean_sheets == 4);
    player_list_free(&players);

    remove(TEST_CLUBS_FILE);
    remove(TEST_PLAYERS_FILE);
}

int main(void) {
    test_parse_int();
    test_read_string_invalid_arguments();
    test_parse_double();
    test_text_helpers();
    test_club_list();
    test_player_list_and_relation();
    test_analytics();
    test_file_roundtrip();
    test_missing_files();
    test_damaged_files();

    printf("\n%d checks, %d failed\n", checks_run, checks_failed);
    return (checks_failed == 0) ? 0 : 1;
}
