CC = gcc
CFLAGS = -Wall -pedantic -Wextra -Wsign-compare -O3 -Wno-implicit-function-declaration

SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj

# Sources pour chaque exécutable
SRC_GAMES_SIM = $(SRC_DIR)/main.c $(SRC_DIR)/init.c $(SRC_DIR)/game.c $(SRC_DIR)/launcher.c $(SRC_DIR)/server.c
SRC_SEARCH_SERVER = $(SRC_DIR)/search_server.c 

# Objets pour chaque exécutable
OBJ_GAMES_SIM = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC_GAMES_SIM))
OBJ_SEARCH_SERVER = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC_SEARCH_SERVER))

# Exécutables
EXEC_GAMES_SIM = games_sim
EXEC_SEARCH_SERVER = search_server

all: create_directories $(EXEC_GAMES_SIM) $(EXEC_SEARCH_SERVER)

# Règle générale pour compiler les fichiers objets
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

# Règle pour l'exécutable principal
$(EXEC_GAMES_SIM): $(OBJ_GAMES_SIM)
	$(CC) $^ -o $@ -I$(INC_DIR)

# Règle pour le serveur de recherche
$(EXEC_SEARCH_SERVER): $(OBJ_SEARCH_SERVER)
	$(CC) $^ -o $@ -I$(INC_DIR)

create_directories:
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(EXEC_GAMES_SIM) $(EXEC_SEARCH_SERVER)
	rm -f $(OBJ_DIR)/*.o
