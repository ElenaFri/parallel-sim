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
OBJ_SERVERS_DIR = $(OBJ_DIR)/servers

# Sources
SRC_GAMES_SIM = $(wildcard $(SRC_DIR)/*.c)
SRC_SERVERS = $(wildcard $(SRC_DIR)/servers/*.c)

# Objets
OBJ_GAMES_SIM = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC_GAMES_SIM))
OBJ_SERVERS = $(patsubst $(SRC_DIR)/servers/%.c, $(OBJ_SERVERS_DIR)/%.o, $(SRC_SERVERS))
COMMON_OBJ = $(OBJ_DIR)/init.o $(OBJ_DIR)/game.o $(OBJ_DIR)/server.o $(OBJ_DIR)/launcher.o

# Exécutables
EXEC_GAMES_SIM = games_sim
SERVER_EXEC_NAMES = search_server list_server load_server del_server play_solo_server play_combat_server
SERVER_EXEC = $(patsubst %, %, $(SERVER_EXEC_NAMES))

all: create_directories $(EXEC_GAMES_SIM) $(SERVER_EXEC)

# Règle générale pour compiler les fichiers objets
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

# Règle pour compiler le serveur principal
$(EXEC_GAMES_SIM): $(OBJ_GAMES_SIM)
	$(CC) $^ -o $@ -I$(INC_DIR)

# Pattern de règle pour compiler les serveurs dédiés
$(SERVER_EXEC_NAMES): %: $(OBJ_SERVERS_DIR)/%.o $(COMMON_OBJ)
	$(CC) $^ -o $@ -I$(INC_DIR)

create_directories:
	mkdir -p $(OBJ_DIR) $(OBJ_SERVERS_DIR)

clean:
	rm -rf $(OBJ_DIR) $(EXEC_GAMES_SIM) $(SERVER_EXEC)
	rm -f $(OBJ_DIR)/*.o $(OBJ_SERVERS_DIR)/*.o
