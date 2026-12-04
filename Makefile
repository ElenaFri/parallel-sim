CC ?= cc
CFLAGS ?= -O2
CFLAGS += -Wall -Wextra -Wpedantic -std=c17 -D_DEFAULT_SOURCE -pthread
DEPFLAGS = -MMD -MP

SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj
OBJ_SERVERS_DIR = $(OBJ_DIR)/servers

SRC_GAMES_SIM = $(wildcard $(SRC_DIR)/*.c)
SRC_SERVERS = $(wildcard $(SRC_DIR)/servers/*.c)
OBJ_GAMES_SIM = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC_GAMES_SIM))
OBJ_SERVERS = $(patsubst $(SRC_DIR)/servers/%.c, $(OBJ_SERVERS_DIR)/%.o, $(SRC_SERVERS))
COMMON_OBJ = $(OBJ_DIR)/init.o $(OBJ_DIR)/game.o $(OBJ_DIR)/server.o $(OBJ_DIR)/launcher.o $(OBJ_DIR)/io.o $(OBJ_DIR)/input.o
DEP_FILES = $(OBJ_GAMES_SIM:.o=.d) $(OBJ_SERVERS:.o=.d)

EXEC_GAMES_SIM = games_sim
SERVER_EXEC_NAMES = search_server list_server load_server del_server play_solo_server play_combat_server

all: $(EXEC_GAMES_SIM) $(SERVER_EXEC_NAMES)

-include $(DEP_FILES)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | create_directories
	$(CC) $(CFLAGS) $(DEPFLAGS) -I$(INC_DIR) -c $< -o $@

$(OBJ_SERVERS_DIR)/%.o: $(SRC_DIR)/servers/%.c | create_directories
	$(CC) $(CFLAGS) $(DEPFLAGS) -I$(INC_DIR) -c $< -o $@

$(EXEC_GAMES_SIM): $(OBJ_GAMES_SIM)
	$(CC) $(CFLAGS) $^ -o $@

$(SERVER_EXEC_NAMES): %: $(OBJ_SERVERS_DIR)/%.o $(COMMON_OBJ)
	$(CC) $(CFLAGS) $^ -o $@

create_directories:
	mkdir -p $(OBJ_DIR) $(OBJ_SERVERS_DIR)

tests/test_game: tests/test_game.c src/game.c include/game.h
	$(CC) $(CFLAGS) -I$(INC_DIR) $< src/game.c -o $@

tests/test_input: tests/test_input.c src/input.c include/input.h
	$(CC) $(CFLAGS) -I$(INC_DIR) $< src/input.c -o $@

tests/test_io: tests/test_io.c src/io.c include/io.h
	$(CC) $(CFLAGS) -I$(INC_DIR) $< src/io.c -o $@

tests/test_launcher: tests/test_launcher.c src/launcher.c include/launcher.h
	$(CC) $(CFLAGS) -I$(INC_DIR) $< src/launcher.c -o $@

test: tests/test_game tests/test_input tests/test_io tests/test_launcher
	./tests/test_game
	./tests/test_input
	./tests/test_io
	./tests/test_launcher

.PHONY: all clean test create_directories

clean:
	rm -rf $(OBJ_DIR) $(EXEC_GAMES_SIM) $(SERVER_EXEC_NAMES)
	rm -f tests/test_game tests/test_input tests/test_io tests/test_launcher
