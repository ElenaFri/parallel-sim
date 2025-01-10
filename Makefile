# Compilateur par défaut
CC ?= gcc

# Détecter si clang est disponible
ifneq ($(shell which clang),)
	CC := clang
	CFLAGS += -O3
else
	CFLAGS += -O3
endif

# Options de compilation supplémentaires
CFLAGS += -Wall -Wextra -pedantic -std=c17 -Wsign-compare -march=native -Wno-implicit-function-declaration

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

