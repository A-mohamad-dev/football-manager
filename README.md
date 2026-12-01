# Football Club & Squad Management System

Console program in C11 for the module *Programmierung 1*. It manages football
clubs and players, which are linked through `Player.club_id`.

## Build and run

```bash
make            # builds ./football  (compiler flags: -std=c11 -Wall -Wextra -Wpedantic)
make run        # starts the program with the sample data in data/
./football      # without arguments it uses clubs.csv and players.txt in the current folder
./football data/clubs.csv data/players.txt   # or name the two files yourself
make test       # unit tests + scripted CLI tests
make asan       # build with AddressSanitizer and UndefinedBehaviorSanitizer
make zip        # submission ZIP with ONLY the .c and .h files
```

If `cc` is not your compiler: `make CC=clang`.

## Project structure

```
football-manager/
├── README.md
├── Makefile
├── src/        main.c, club_manager.c, player_manager.c, file_io.c, analytics.c, input_utils.c
├── include/    models.h, club_manager.h, player_manager.h, file_io.h, analytics.h, input_utils.h
├── data/       clubs.csv, players.txt   (sample data)
└── tests/      test_units.c, test_cli.sh
```

## Modules

| File | Responsibility |
|------|----------------|
| `models.h` | `Club`, `Player`, `enum Position`, `union PlayerStats`, array structs, limits |
| `main.c` | load -> menu loop -> save -> free |
| `club_manager.c/.h` | dynamic club array (malloc/realloc/free), club menu actions, sorting |
| `player_manager.c/.h` | dynamic player array, player menu actions, sorting, orphan handling |
| `file_io.c/.h` | load/save: `clubs.csv` (`;` separated) and `players.txt` (`key=value` blocks) |
| `analytics.c/.h` | calculations that combine both arrays via `club_id` |
| `input_utils.c/.h` | `fgets` + `strtol`/`strtod` based input, parsing helpers |
| `tests/` | `test_units.c` (C unit tests), `test_cli.sh` (scripted program runs) |
| `data/clubs.csv`, `data/players.txt` | sample data |

## Data formats

`clubs.csv` - money is in million EUR:

```
1;Dynamo Dresden;Dresden;5.00
```

`players.txt` - one block per player, empty line between blocks. A goalkeeper
has `saves` + `clean_sheets`, a field player `goals` + `assists`:

```
id=1
name=Jonas Weber
age=29
market_value=1.20
club_id=1
position=GOALKEEPER
saves=84
clean_sheets=7
```

`club_id=0` means free agent.

## Design decisions

- **Dynamic arrays:** `{items, size, capacity}`. Capacity starts at 4 and doubles
  when full (`realloc` through a temporary pointer, so nothing is lost if it
  fails). When only a quarter is used after a delete, the capacity is halved.
- **Union:** `enum Position` says which member of `PlayerStats` is valid. The
  stats are cleared (`memset`) when the position changes, and ALWAYS read after
  checking the position.
- **Input:** no `scanf`. A whole line is read with `fgets`, then converted with
  `strtol`/`strtod`; trailing garbage, overflow, empty input and out-of-range
  values are rejected and the question is asked again. Too-long lines are
  discarded. EOF (Ctrl+D) ends the program cleanly instead of looping.
- **Referential integrity:** deleting a club asks for confirmation and makes its
  players free agents (`club_id = 0`). Players that point to a non-existing club
  in the file are repaired on start.
- **Files:** saved after every change and on exit. A missing file means "start
  empty". Damaged lines/blocks are skipped with a warning. If loading fails
  completely the program exits WITHOUT saving, so existing files are not overwritten.
- **Sorting:** done on a copy with `qsort`, so the stored order never changes.
- **Money:** All monetary values are stored in million EUR (e.g. `12.5` means €12.5 million). The squad market value is the sum of all players' market values. Budget coverage is calculated as `(transfer budget / squad market value) * 100`. This percentage compares the transfer budget with the squad's market value; it does not represent actual transfer expenditure.

## Git / GitHub (Termux)

```bash
cd ~/projects/c/football-manager
git init
git add .
git commit -m "Football manager: initial version"
# create an empty repo "football-manager" on github.com, then:
git branch -M main
git remote add origin https://github.com/<your-username>/football-manager.git
git push -u origin main
```

GitHub does not accept your password for `git push`; use `gh auth login`
(`pkg install gh`) or a personal access token.
