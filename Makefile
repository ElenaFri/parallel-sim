# Compilateur par défaut
CC ?= gcc

# Vérifier si clang est disponible
ifneq ($(shell which clang),)
	CC := clang
	CFLAGS += -O3
else
	CFLAGS += -O3
endif

# Options de compilation supplémentaires
CFLAGS += -Wall -Wextra -pedantic -std=c17 -Wsign-compare -march=native -Wno-implicit-function-declaration
LDFLAGS = -pthread

SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj

SRC = $(wildcard $(SRC_DIR)/*.c)
OBJ = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC))
EXEC = games_sim

all: create_directories compile $(EXEC)

create_directories:
	mkdir -p $(OBJ_DIR)

# Cible pour la compilation des fichiers objets
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

# Exécutable
$(EXEC): $(OBJ)
	$(CC) $^ -o $@ -I$(INC_DIR)

# Cible pour mesurer le temps de compilation
compile: $(OBJ) 
	@{ time $(MAKE) -s compile_targets; }

# Cible pour signaler que nous avons des cibles de compilation mais sans action
compile_targets: $(OBJ)

clean:
	rm -rf $(OBJ_DIR) $(EXEC)
	rm -f *.o



