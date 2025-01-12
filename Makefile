# Compiler par défaut
CC ?= gcc

# Options de compilation
CFLAGS = -Wall -std=c17 -pthread
CFLAGS_CLI = -pthread

# Répertoires
SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj
OBJ_SERVERS_DIR = $(OBJ_DIR)/servers

# Fichiers sources
SRC_GAMES_SIM = $(filter-out $(SRC_DIR)/client.c, $(wildcard $(SRC_DIR)/*.c))
SRC_SERVERS = $(wildcard $(SRC_DIR)/servers/*.c)
SRC_CLIENT = $(SRC_DIR)/client.c

# Fichiers objets
OBJ_GAMES_SIM = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC_GAMES_SIM))
OBJ_SERVERS = $(patsubst $(SRC_DIR)/servers/*.c, $(OBJ_SERVERS_DIR)/%.o, $(SRC_SERVERS))
OBJ_CLIENT = $(OBJ_DIR)/client.o
COMMON_OBJ = $(OBJ_DIR)/init.o $(OBJ_DIR)/game.o $(OBJ_DIR)/server.o $(OBJ_DIR)/launcher.o

# Exécutables
EXEC_GAMES_SIM = games_sim
EXEC_CLIENT_SIM = client_sim
SERVER_EXEC_NAMES = search_server list_server load_server del_server play_solo_server play_combat_server
SERVER_EXEC = $(SERVER_EXEC_NAMES)

# Cible par défaut
all: create_directories $(EXEC_GAMES_SIM) $(EXEC_CLIENT_SIM) $(SERVER_EXEC)

# Créer les répertoires nécessaires
create_directories:
	mkdir -p $(OBJ_DIR) $(OBJ_SERVERS_DIR)

# Compilation des fichiers objets (avec les bons flags)
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

# Compilation du fichier client avec des flags spéciaux
$(OBJ_DIR)/client.o: $(SRC_CLIENT)
	$(CC) $(CFLAGS_CLI) -I$(INC_DIR) -c $< -o $@

# Compilation des exécutables
$(EXEC_GAMES_SIM): $(OBJ_GAMES_SIM)
	$(CC) $(CFLAGS) $^ -o $@ -I$(INC_DIR)

$(EXEC_CLIENT_SIM): $(OBJ_CLIENT)
	$(CC) $(CFLAGS_CLI) $^ -o $@ -I$(INC_DIR)

# Compilation des serveurs
$(SERVER_EXEC_NAMES): %: $(OBJ_SERVERS_DIR)/%.o $(COMMON_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ -I$(INC_DIR)

# Cible de nettoyage
clean:
	rm -rf $(OBJ_DIR) $(EXEC_GAMES_SIM) $(EXEC_CLIENT_SIM) $(SERVER_EXEC)
	rm -f $(OBJ_DIR)/*.o $(OBJ_SERVERS_DIR)/*.o
