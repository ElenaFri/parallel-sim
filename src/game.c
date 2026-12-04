#include "game.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int gamesOnServer = 0;

void initGame(const char* name, Game* game) {
    if (game == NULL) {
        return;
    }
    memset(game, 0, sizeof(*game));
    if (name != NULL) {
        snprintf(game->name, sizeof(game->name), "%s", name);
    }
    game->size = (float)(rand() % 1000 + 1) + (float)rand() / (float)RAND_MAX;
}

int addGame(const char* name, Memory* mem) {
    if (name == NULL || name[0] == '\0' || mem == NULL ||
        strlen(name) >= sizeof(mem->games[0].name)) {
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
            mem->gameStatuses[i] = OP_UNAVAILABLE;
            gamesOnServer++;
            return i;
        }
    }
    return -1;
}

void populate(Memory* mem) {
    if (mem == NULL) {
        return;
    }
    static const char* const defaultGames[] = {
        "Echecs", "Dames", "Go", "Scrabble", "Tetris", "Snake", "Mahjong",
        "Dominos", "Backgammon", "Bataille navale"
    };
    for (size_t i = 0; i < sizeof(defaultGames) / sizeof(defaultGames[0]); i++) {
        (void)addGame(defaultGames[i], mem);
    }
}

void freeGame(Game* game) {
    if (game != NULL) {
        memset(game->code, 0, sizeof(game->code));
    }
}

void freeMemory(Memory* mem) {
    if (mem != NULL) {
        memset(mem, 0, sizeof(*mem));
        gamesOnServer = 0;
    }
}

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

int setGameDownloaded(Game* game, Status* status) {
    if (game == NULL || status == NULL ||
        !(game->size >= 1.0f && game->size < (float)GAME_CODE_MAX_SIZE)) {
        return -1;
    }
    size_t codeSize = (size_t)game->size;
    memset(game->code, '*', codeSize);
    game->code[codeSize] = '\0';
    *status = OP_READY;
    return 0;
}

int clearGameDownload(Game* game, Status* status) {
    if (game == NULL || status == NULL) {
        return -1;
    }
    memset(game->code, 0, sizeof(game->code));
    *status = OP_UNAVAILABLE;
    return 0;
}

int gameNameFromUrl(const char* url, char* name, size_t nameCapacity) {
    if (url == NULL || name == NULL || nameCapacity == 0) {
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

    size_t hostLength = strcspn(host, "/?#:");
    if (hostLength == 0) {
        return -1;
    }
    if (hostLength >= 4 && strncmp(host, "www.", 4) == 0) {
        host += 4;
        hostLength -= 4;
    }

    size_t nameLength = strcspn(host, ".");
    if (nameLength == 0 || nameLength > hostLength || nameLength >= nameCapacity) {
        return -1;
    }
    memcpy(name, host, nameLength);
    name[0] = (char)toupper((unsigned char)name[0]);
    name[nameLength] = '\0';
    return 0;
}
