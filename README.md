# Football Club & Squad Management System

A modular, command-line football management application written in C (C11). The program allows users to manage football clubs and players, maintain squad assignments, store data in files, sort records, and generate statistical reports.

## Features

### Club Management

- Create, view, update, and delete clubs.
- Store club names, locations, budgets, and other information.
- Display club details and squad information.

### Player Management

- Create, view, update, and delete players.
- Assign players to clubs or manage them as free agents.
- Store player information, including name, age, nationality, position, and market value.
- Support position-specific statistics for goalkeepers and outfield players.

### Sorting

Records can be sorted using different criteria, including:

- Player name
- Player age
- Player market value
- Club name

### Analytics and Reports

- Calculate the total market value of club squads.
- Calculate average squad age.
- Evaluate squad value in relation to club budgets.
- Generate league-wide statistics.
- Identify top scorers and best-performing goalkeepers.

### Data Persistence

- Save and load club and player data using text files.
- Maintain data between program executions.
- Handle file errors and invalid data.

### Input Validation

- Validate numeric and text input.
- Handle invalid user input safely.
- Prevent invalid selections and indices.
- Check memory allocation failures.

## Requirements

- C compiler supporting the C11 standard
- GNU Make

## Build and Run

Clone the repository:

git clone https://github.com/A-mohamad-dev/football-manager.git
cd football-manager

Compile the program:

make

Run the application:

./football

Clean generated build files:

make clean

## Project Structure

football-manager/
├── data/
│   ├── clubs.csv
│   └── players.txt
├── include/
│   ├── analytics.h
│   ├── club_manager.h
│   ├── file_io.h
│   ├── input_utils.h
│   ├── models.h
│   └── player_manager.h
├── src/
│   ├── analytics.c
│   ├── club_manager.c
│   ├── file_io.c
│   ├── input_utils.c
│   ├── main.c
│   └── player_manager.c
├── tests/
│   ├── test_cli.sh
│   └── test_units.c
├── Makefile
├── README.md
└── .gitignore

## Architecture

The application follows a modular architecture. Each module is responsible for a specific part of the system.

Module| Responsibility
"main.c"| Main menu and application control flow
"club_manager.c"| Club creation, modification, deletion, and management
"player_manager.c"| Player creation, modification, deletion, and sorting
"file_io.c"| Loading and saving application data
"analytics.c"| Statistical calculations and reports
"input_utils.c"| Input handling and validation

The header files in "include/" contain the corresponding declarations and shared data structures.

## Data Formats

### Clubs

Club data is stored in "data/clubs.csv" using semicolon-separated values.

id;name;city;budget

### Players

Player data is stored in "data/players.txt" using key-value records.

Each player record contains general information and position-specific statistics.

## Design Decisions

- Modular architecture: Separates application responsibilities into independent modules.
- Structures ("struct"): Represent clubs, players, and related data.
- Enumerations ("enum"): Represent player positions.
- Unions ("union"): Store position-specific player statistics efficiently.
- Dynamic memory allocation: Uses "malloc", "realloc", and "free" to manage dynamically sized arrays.
- Input validation: Uses "fgets", "strtol", and "strtod" for safer input processing.
- Data integrity: Handles player assignments when clubs are deleted by converting affected players into free agents.
- Error handling: Checks file operations, memory allocations, and invalid input conditions.

## Testing

The project includes unit tests and scripted command-line tests.

Run the complete test suite:

make test

Build the application with AddressSanitizer and UndefinedBehaviorSanitizer:

make asan

These tools help identify memory-related errors and undefined behavior.
