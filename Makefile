CC ?= cc
CFLAGS ?= -O2
CFLAGS += -Wall -Wextra -Wpedantic -Wsign-compare -std=c17 -D_DEFAULT_SOURCE -pthread
DEPFLAGS = -MMD -MP
LDLIBS = -pthread

SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj

SRC = $(wildcard $(SRC_DIR)/*.c)
OBJ = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC))
DEP_FILES = $(OBJ:.o=.d)

EXEC = games_sim
TEST_NAMES = tests/test_game tests/test_input tests/test_launcher

all: $(EXEC)

-include $(DEP_FILES)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) $(DEPFLAGS) -I$(INC_DIR) -c $< -o $@

$(EXEC): $(OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

tests/test_game: tests/test_game.c src/game.c include/game.h
	$(CC) $(CFLAGS) -I$(INC_DIR) $< src/game.c -o $@ $(LDLIBS)

tests/test_input: tests/test_input.c src/input.c include/input.h
	$(CC) $(CFLAGS) -I$(INC_DIR) $< src/input.c -o $@ $(LDLIBS)

tests/test_launcher: tests/test_launcher.c src/launcher.c include/launcher.h
	$(CC) $(CFLAGS) -I$(INC_DIR) $< src/launcher.c -o $@ $(LDLIBS)

test: $(TEST_NAMES)
	./tests/test_game
	./tests/test_input
	./tests/test_launcher

.PHONY: all clean test

clean:
	rm -rf $(OBJ_DIR) $(EXEC)
	rm -f $(TEST_NAMES)
