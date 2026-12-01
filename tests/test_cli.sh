#!/usr/bin/env bash
#
# test_cli.sh - runs the real ./football program with scripted keyboard input
# and checks the output and the saved files.
#
# Usage:  make test      (or: bash tests/test_cli.sh after "make")

cd "$(dirname "$0")/.." || exit 1

BIN=./football
if [ ! -x "$BIN" ]; then
    echo "Please build the program first (run: make)"
    exit 1
fi

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
CLUBS="$WORK/clubs.csv"
PLAYERS="$WORK/players.txt"

passed=0
failed=0

# ---------- helpers ----------

# fresh_data: start every test with a copy of the sample data
fresh_data() {
    cp data/clubs.csv "$CLUBS"
    cp data/players.txt "$PLAYERS"
}

# run_app "<input with \n>": feeds the input to the program (10 s time limit)
run_app() {
    printf '%b' "$1" | timeout 10 "$BIN" "$CLUBS" "$PLAYERS" > "$WORK/out.txt" 2>&1
    echo $? > "$WORK/exit_code.txt"
}

exit_code_is()  { [ "$(cat "$WORK/exit_code.txt")" = "$1" ]; }
output_has()    { grep -qF -- "$1" "$WORK/out.txt"; }
output_lacks()  { ! grep -qF -- "$1" "$WORK/out.txt"; }
clubs_has()     { grep -qF -- "$1" "$CLUBS"; }
clubs_lacks()   { ! grep -qF -- "$1" "$CLUBS"; }
players_has()   { grep -qF -- "$1" "$PLAYERS"; }
players_lacks() { ! grep -qF -- "$1" "$PLAYERS"; }

# check "description" command args...
check() {
    local description=$1
    shift
    if "$@"; then
        passed=$((passed + 1))
        echo "  PASS  $description"
    else
        failed=$((failed + 1))
        echo "  FAIL  $description"
    fi
}

# first_line_of <text>: line number of the first output line containing the text
first_line_of() { grep -nF -- "$1" "$WORK/out.txt" | head -n 1 | cut -d: -f1; }

# ---------- tests ----------

echo "Start and exit"
fresh_data
run_app '0\n'
check "exits with code 0" exit_code_is 0
check "loads 4 clubs and 15 players" output_has "Loaded 4 club(s) and 15 player(s)."
check "says goodbye" output_has "Goodbye!"

echo "Closed input (Ctrl+D) never hangs or crashes"
fresh_data
run_app ''
check "EOF at the menu = clean exit" exit_code_is 0
run_app '6\nHalf Entered'
check "EOF in the middle of 'add player' = clean exit" exit_code_is 0
check "unfinished player was not saved" players_lacks "Half Entered"

echo "Sorting"
fresh_data
run_app '1\n2\n0\n'
check "clubs sorted by name: Borussia before Dynamo" \
    test "$(first_line_of 'Borussia Dortmund')" -lt "$(first_line_of 'Dynamo Dresden')"
run_app '1\n4\n0\n'
check "clubs sorted by budget: Bayern (120) before Dynamo (5)" \
    test "$(first_line_of 'FC Bayern Munich')" -lt "$(first_line_of 'Dynamo Dresden')"
run_app '5\n4\n0\n'
check "players by value: Schaefer (90) before Weber (1.2)" \
    test "$(first_line_of 'Leon Schaefer')" -lt "$(first_line_of 'Jonas Weber')"
run_app '5\n3\n0\n'
check "players by age: Kuehn (21) before Costa (33)" \
    test "$(first_line_of 'Max Kuehn')" -lt "$(first_line_of 'Dario Costa')"

echo "Input validation (letters, empty, too big, negative, decimals)"
fresh_data
run_app 'abc\n\n99999999999999999999\n-1\n1.5\n11\n1\n1\n0\n'
check "survives invalid menu input" exit_code_is 0
check "shows an error message" output_has "Invalid input"
check "still reaches the club list afterwards" output_has "Dynamo Dresden"
run_app '6\nTest Keeper\nabc\n10\n99\n25\n3,5\n3.5\n0\n7\n1\n40\n7\n0\n'
check "invalid age/value/position are re-asked, valid data accepted" exit_code_is 0
check "player was saved with goalkeeper stats" players_has "saves=40"
check "...including clean sheets" players_has "clean_sheets=7"
run_app '2\nBad;Name\nGood FC\nTown\n1\n0\n'
check "';' in a name is rejected" output_has "not allowed"
check "club with ';' was not saved, valid one was" clubs_lacks "Bad;Name"
check "valid club saved" clubs_has "Good FC;Town;1.00"
run_app '2\n0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000\n0\n'
check "very long line does not crash" exit_code_is 0
check "very long line is reported" output_has "too long"

echo "Add, edit, delete and persistence"
fresh_data
run_app '2\nTest FC\nTest City\n12.5\n0\n'
check "club is written to clubs.csv" clubs_has "5;Test FC;Test City;12.50"
run_app '1\n1\n0\n'
check "club is still there after restarting the program" output_has "Test FC"
run_app '3\n5\n3\n40\n0\n'
check "edit budget of club 5" clubs_has "5;Test FC;Test City;40.00"
run_app '7\n1\n3\n2.5\n0\n'
check "edit market value of player 1" players_has "market_value=2.50"
run_app '7\n1\n5\n2\n9\n3\n0\n'
check "changing position GK -> field player gives goals/assists" \
    test "$(grep -A3 'position=FIELD_PLAYER' "$PLAYERS" | grep -c 'goals=9')" -ge 1
run_app '8\n15\ny\n0\n'
check "player 15 deleted" players_lacks "Dario Costa"
run_app '8\n14\nn\n0\n'
check "answering 'n' keeps the player" players_has "Marco Vidal"

echo "Referential integrity: deleting a club frees its players"
fresh_data
run_app '4\n1\nn\n0\n'
check "answering 'n' keeps the club" clubs_has "1;Dynamo Dresden"
run_app '4\n1\ny\n0\n'
check "club 1 is deleted" clubs_lacks "Dynamo Dresden"
check "its players are still there" players_has "name=Felix Hartmann"
check "no player points to club 1 anymore" players_lacks "club_id=1"
run_app '5\n1\n0\n'
check "they are shown as free agents" output_has "Free agent"

echo "Players with an unknown club are repaired on start"
fresh_data
printf 'id=99\nname=Lost Player\nage=20\nmarket_value=1\nclub_id=77\nposition=FIELD_PLAYER\ngoals=0\nassists=0\n\n' >> "$PLAYERS"
run_app '0\n'
check "warning is shown" output_has "unknown club 77"
check "player became a free agent in the file" players_lacks "club_id=77"

echo "Analysis (combines clubs and players)"
fresh_data
run_app '9\n1\n0\n'
check "squad value of Dynamo Dresden = 8.50" output_has "8.50 M EUR"
check "average age = 26.2" output_has "26.2 years"
check "budget covers 58.8 %" output_has "58.8 %"
run_app '10\n0\n'
check "overview shows total market value 443.00" output_has "443.00 M EUR"
check "overview shows top scorer" output_has "Top scorer:           Leon Schaefer (22 goals)"

echo "Missing and damaged files"
rm -f "$CLUBS" "$PLAYERS"
run_app '0\n'
check "no files = start empty, exit 0" exit_code_is 0
check "empty files are created on exit" test -f "$CLUBS"
printf 'garbage line\n1;Ok Club;Town;3\n' > "$CLUBS"
: > "$PLAYERS"
run_app '0\n'
check "damaged line is skipped with a warning" output_has "skipped"
check "valid club is kept" clubs_has "1;Ok Club;Town;3.00"

echo
echo "$passed passed, $failed failed"
[ "$failed" -eq 0 ]
