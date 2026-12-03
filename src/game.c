#include "game.h"

#include <ctype.h>

int gamesOnServer = 0;

// Crée un jeu
void initGame(const char* name, Game* game) {
    if (game == NULL) {
        return;
    }

    if (name == NULL) {
        name = "";
    }
    snprintf(game->name, sizeof(game->name), "%s", name);
    game->size = (float)(rand() % 1000 + 1) + (float)rand() / (float)RAND_MAX;
}

// Enregistre un jeu
int addGame(const char* name, Memory* mem) {
    if (name == NULL || name[0] == '\0' || mem == NULL || strlen(name) >= sizeof(mem->games[0].name)) {
        return -1;
    }

    for (int i = 0; i < GAMES_NB; i++) {
        if (strcmp(mem->games[i].name, name) == 0) {
            return i;
        }
    }

    for (int i = 0; i < GAMES_NB; i++) {
        if (mem->games[i].name[0] == '\0') {
            initGame(name, &mem->games[i]);
            gamesOnServer++;
            return i;
        }
    }

    return -1;
}

// Remplit une base de données de 10 jeu
// (Modifiable, bien sûr)
void populate(Memory* mem) {
	  addGame("Echecs", mem);
	  addGame("Dames", mem);
	  addGame("Go", mem);
	  addGame("Scrabble", mem);
	  addGame("Tetris", mem);
	  addGame("Snake", mem);
	  addGame("Mahjong", mem);
	  addGame("Dominos", mem);
	  addGame("Backgammon", mem);
	  addGame("Bataille navale", mem);
}




// Convertit un status en chaîne de caractères
const char* statusToString(Status status) {
    switch (status) {
        case OP_UNAVAILABLE: return "Indisponible";
        case OP_READY: return "Pret";
        case OP_PENDING: return "En attente";
        case OP_RUNNING: return "En cours de traitement";
        case OP_COMPLETE: return "Termine";
        case OP_FAILED: return "Erreur";
        default: return "N/A";
    }
}

int markGameDownloaded(client* clt, int game_index, const Game* game) {
    if (clt == NULL || game == NULL || game_index < 0 || game_index >= GAMES_NB ||
        !(game->size >= 1.0f && game->size < (float)GAME_CODE_MAX_SIZE)) {
        return -1;
    }

    size_t code_size = (size_t)game->size;
    memset(clt->code[game_index], '*', code_size);
    clt->code[game_index][code_size] = '\0';
    clt->gameStatuses[game_index] = OP_READY;
    return 0;
}

int removeDownloadedGame(client* clt, int game_index) {
    if (clt == NULL || game_index < 0 || game_index >= GAMES_NB) {
        return -1;
    }

    memset(clt->code[game_index], 0, sizeof(clt->code[game_index]));
    clt->gameStatuses[game_index] = OP_UNAVAILABLE;
    return 0;
}

int gameNameFromUrl(const char* url, char* name, size_t name_capacity) {
    if (url == NULL || name == NULL || name_capacity == 0) {
        return -1;
    }

    const char* host;
    if (strncmp(url, "http://", 7) == 0) {
        host = url + 7;
    } else if (strncmp(url, "https://", 8) == 0) {
        host = url + 8;
    } else if (strncmp(url, "ftp://", 6) == 0) {
        host = url + 6;
    } else if (strncmp(url, "www.", 4) == 0) {
        host = url;
    } else {
        return -1;
    }

    size_t host_length = strcspn(host, "/?#:");
    if (host_length == 0) {
        return -1;
    }
    if (host_length >= 4 && strncmp(host, "www.", 4) == 0) {
        host += 4;
        host_length -= 4;
    }

    size_t name_length = strcspn(host, ".");
    if (name_length == 0 || name_length >= name_capacity || name_length > host_length) {
        return -1;
    }
    memcpy(name, host, name_length);
    name[0] = (char)toupper((unsigned char)name[0]);
    name[name_length] = '\0';
    return 0;
}

void freeGame(Game* game) {
    if (game != NULL) {
        memset(game, 0, sizeof(*game));
    }
}

void freeMemory(Memory* mem) {
    if (mem == NULL) {
        return;
    }
    memset(mem, 0, sizeof(*mem));
    gamesOnServer = 0;
}
