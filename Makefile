# Compilateur par défaut
CC ?= gcc

# Détecter si clang est disponible
ifneq ($(shell which clang),)
	CC := clang
	CFLAGS += -O3  # Optimisation pour Clang
else
	CFLAGS += -O3  # Optimisation par défaut pour GCC
endif

# Options de compilation supplémentaires
CFLAGS += -Wall -Wextra -pedantic -Wsign-compare -std=c17 -march=native -Wno-implicit-function-declaration -pthread

SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj
OBJ_SERVERS_DIR = $(OBJ_DIR)/servers

# Sources pour l'application principale, les serveurs et le client
SRC_GAMES_SIM = $(filter-out $(SRC_DIR)/client.c, $(wildcard $(SRC_DIR)/*.c))
SRC_SERVERS = $(wildcard $(SRC_DIR)/servers/*.c)
SRC_CLIENT = $(SRC_DIR)/client.c

# Objets correspondants
OBJ_GAMES_SIM = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC_GAMES_SIM))
OBJ_SERVERS = $(patsubst $(SRC_DIR)/servers/%.c, $(OBJ_SERVERS_DIR)/%.o, $(SRC_SERVERS))
OBJ_CLIENT = $(OBJ_DIR)/client.o
COMMON_OBJ = $(OBJ_DIR)/init.o $(OBJ_DIR)/game.o $(OBJ_DIR)/server.o $(OBJ_DIR)/launcher.o

# Exécutables
EXEC_GAMES_SIM = games_sim
EXEC_CLIENT_SIM = client_sim
SERVER_EXEC_NAMES = search_server list_server load_server del_server play_solo_server play_combat_server
SERVER_EXEC = $(SERVER_EXEC_NAMES)

all: create_directories compile $(EXEC_GAMES_SIM) $(EXEC_CLIENT_SIM) $(SERVER_EXEC)

# Cible pour créer les répertoires nécessaires
create_directories:
	mkdir -p $(OBJ_DIR) $(OBJ_SERVERS_DIR)

# Cible pour compiler les fichiers objets de l'application principale
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(INC_DIR)/serverAnswer.h
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

# Cible pour compiler le binaire principal
$(EXEC_GAMES_SIM): $(OBJ_GAMES_SIM) $(INC_DIR)/serverAnswer.h
	$(CC) $(CFLAGS) $^ -o $@ -I$(INC_DIR)

# Cible pour compiler le binaire client
$(EXEC_CLIENT_SIM): $(OBJ_CLIENT) $(INC_DIR)/serverAnswer.h
	$(CC) $(CFLAGS) $^ -o $@ -I$(INC_DIR)

# Règle pour compiler les serveurs dédiés
$(SERVER_EXEC_NAMES): %: $(OBJ_SERVERS_DIR)/%.o $(COMMON_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ -I$(INC_DIR)

# Cible pour mesurer le temps de compilation
compile:
	@{ time $(MAKE) -s compile_targets; }

# Cible pour compiler les objets
compile_targets: $(OBJ_GAMES_SIM) $(OBJ_SERVERS) $(OBJ_CLIENT)

# Cible de nettoyage
clean:
	rm -rf $(OBJ_DIR) $(EXEC_GAMES_SIM) $(EXEC_CLIENT_SIM) $(SERVER_EXEC)
	rm -f $(OBJ_DIR)/*.o $(OBJ_SERVERS_DIR)/*.o
