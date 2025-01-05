CC = gcc
CFLAGS = -Wall -pedantic -Wextra -Wsign-compare -O3 -Wno-implicit-function-declaration

SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj
OBJ_SERVERS_DIR = $(OBJ_DIR)/servers

# Sources pour l'exécutable principal
SRC_GAMES_SIM = $(wildcard $(SRC_DIR)/*.c)
SRC_SERVERS = $(wildcard $(SRC_DIR)/servers/*.c)

# Objets pour chaque exécutable
OBJ_GAMES_SIM = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC_GAMES_SIM))
OBJ_SERVERS = $(patsubst $(SRC_DIR)/servers/%.c, $(OBJ_SERVERS_DIR)/%.o, $(SRC_SERVERS))

# Exécutables
EXEC_GAMES_SIM = games_sim
EXEC_SEARCH_SERVER = search_server
EXEC_LIST_SERVER = list_server
EXEC_LOAD_SERVER = load_server
EXEC_DEL_SERVER = del_server
EXEC_PLAY_SOLO_SERVER = play_solo_server
EXEC_PLAY_COMBAT_SERVER = play_combat_server

all: create_directories $(EXEC_GAMES_SIM) $(EXEC_SEARCH_SERVER) $(EXEC_LIST_SERVER) $(EXEC_LOAD_SERVER) $(EXEC_DEL_SERVER) $(EXEC_PLAY_SOLO_SERVER) $(EXEC_PLAY_COMBAT_SERVER)

# Règle générale pour compiler les fichiers objets
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@
	
# Règle pour l'exécutable du jeu
$(EXEC_GAMES_SIM): $(OBJ_GAMES_SIM)
	$(CC) $^ -o $@ -I$(INC_DIR)

# Règle pour les serveurs
$(EXEC_SEARCH_SERVER): $(OBJ_SERVERS_DIR)/search_server.o $(OBJ_DIR)/init.o $(OBJ_DIR)/game.o $(OBJ_DIR)/server.o $(OBJ_DIR)/launcher.o
	$(CC) $^ -o $@ -I$(INC_DIR)

$(EXEC_LIST_SERVER): $(OBJ_SERVERS_DIR)/list_server.o $(OBJ_DIR)/init.o $(OBJ_DIR)/game.o $(OBJ_DIR)/server.o $(OBJ_DIR)/launcher.o
	$(CC) $^ -o $@ -I$(INC_DIR)

$(EXEC_LOAD_SERVER): $(OBJ_SERVERS_DIR)/load_server.o $(OBJ_DIR)/init.o $(OBJ_DIR)/game.o $(OBJ_DIR)/server.o $(OBJ_DIR)/launcher.o
	$(CC) $^ -o $@ -I$(INC_DIR)

$(EXEC_DEL_SERVER): $(OBJ_SERVERS_DIR)/del_server.o $(OBJ_DIR)/init.o $(OBJ_DIR)/game.o $(OBJ_DIR)/server.o $(OBJ_DIR)/launcher.o
	$(CC) $^ -o $@ -I$(INC_DIR)

$(EXEC_PLAY_SOLO_SERVER): $(OBJ_SERVERS_DIR)/play_solo_server.o $(OBJ_DIR)/init.o $(OBJ_DIR)/game.o $(OBJ_DIR)/server.o $(OBJ_DIR)/launcher.o
	$(CC) $^ -o $@ -I$(INC_DIR)

$(EXEC_PLAY_COMBAT_SERVER): $(OBJ_SERVERS_DIR)/play_combat_server.o $(OBJ_DIR)/init.o $(OBJ_DIR)/game.o $(OBJ_DIR)/server.o $(OBJ_DIR)/launcher.o
	$(CC) $^ -o $@ -I$(INC_DIR)

create_directories:
	mkdir -p $(OBJ_DIR) $(OBJ_SERVERS_DIR)  # Créer le répertoire pour les objets des serveurs

clean:
	rm -rf $(OBJ_DIR) $(EXEC_GAMES_SIM) $(EXEC_SEARCH_SERVER) $(EXEC_LIST_SERVER) $(EXEC_LOAD_SERVER) $(EXEC_DEL_SERVER) $(EXEC_PLAY_SOLO_SERVER) $(EXEC_PLAY_COMBAT_SERVER)
	rm -f $(OBJ_DIR)/*.o $(OBJ_SERVERS_DIR)/*.o
