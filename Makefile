CFLAGS  = -std=c11 -Wall -Wextra -Wpedantic -g -Iinclude
SRC     = src/main.c src/club_manager.c src/player_manager.c src/file_io.c src/analytics.c src/input_utils.c
HEADERS = $(wildcard include/*.h)
OBJ     = $(SRC:src/%.c=build/%.o)
TARGET  = football

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

build/%.o: src/%.c $(HEADERS)
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

# run with the sample data in data/
run: $(TARGET)
	./$(TARGET) data/clubs.csv data/players.txt

tests/test_units: tests/test_units.c $(filter-out src/main.c,$(SRC)) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ tests/test_units.c $(filter-out src/main.c,$(SRC))

test: $(TARGET) tests/test_units
	./tests/test_units
	bash tests/test_cli.sh

# build with AddressSanitizer + UBSan (finds leaks and invalid memory access)
asan:
	$(CC) $(CFLAGS) -fsanitize=address,undefined -o football_asan $(SRC)

# ZIP for the submission: ONLY the .c and .h files (stored without folders)
zip:
	rm -f football-manager-submission.zip
	zip -j football-manager-submission.zip $(SRC) $(HEADERS)

clean:
	rm -rf build $(TARGET) football_asan tests/test_units *.tmp

.PHONY: all run test asan zip clean
