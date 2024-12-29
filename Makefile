CC = gcc
CFLAGS = -Wall -pedantic -Wextra -Wsign-compare -O3 -Wno-implicit-function-declaration -pthread

SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj

SRC = $(wildcard $(SRC_DIR)/*.c)
OBJ = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC))
EXEC = games_sim

all: create_directories $(EXEC)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(EXEC): $(OBJ) $(OBJ_DIR)/main.o
	$(CC) $^ -o $@ -I$(INC_DIR)

create_directories:
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(EXEC)
	rm -f *.o

