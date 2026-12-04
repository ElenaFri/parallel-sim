#include "game.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int gamesOnServer = 0;

// Crée un jeu
void initGame(const char* name, Game* game) {
    if (game == NULL || name == NULL) {
        return;
    }
    snprintf(game->name, sizeof(game->name), "%s", name);
    game->code = NULL; // le jeu n'est pas chargé à l'initialisation
    game->size = (float)(rand() % 1000 + 1) + (float)rand() / (float)RAND_MAX;
}

// Enregistre un jeu ; renvoie son index, ou -1 si l'ajout est impossible
// (doublon : renvoie l'index du jeu déjà présent)
int addGame(const char* name, Memory* mem) {
    if (name == NULL || name[0] == '\0' || mem == NULL ||
        strlen(name) >= sizeof(mem->games[0].name)) {
        return -1;
    }

    for (int i = 0; i < GAMES_NB; i++) {
        if (strcmp(mem->games[i].name, name) == 0) {
            return i; // le jeu est déjà présent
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
    printf("Limite de %d jeux dépassée.\n", GAMES_NB);
    return -1;
}

// Remplit une base de données de 10 jeux
// (Modifiable, bien sûr)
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

// Libère la mémoire occupée par un jeu
void freeGame(Game* game) {
    if (game != NULL && game->code != NULL) {
        free(game->code);
        game->code = NULL;
    }
}

// Libère la mémoire occupée par la base de données
void freeMemory(Memory* mem) {
    if (mem == NULL) {
        return;
    }
    for (int i = 0; i < GAMES_NB; i++) {
        freeGame(&mem->games[i]);
    }
    gamesOnServer = 0;
}

// Convertit un status en chaîne de caractères
const char* statusToString(Status status) {
    switch (status) {
        case OP_UNAVAILABLE: return "Indisponible";
        case OP_READY:      return  "Pret";
        case OP_PENDING:    return  "En attente";
        case OP_RUNNING:    return  "En cours de traitement";
        case OP_COMPLETE:   return  "Termine";
        case OP_FAILED:     return  "Erreur";
        default:           return   "N/A";
    }
}

// Extrait le nom du jeu depuis une URL de téléchargement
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
    if (name_length == 0 || name_length > host_length || name_length >= name_capacity) {
        return -1;
    }
    memcpy(name, host, name_length);
    name[0] = (char)toupper((unsigned char)name[0]);
    name[name_length] = '\0';
    return 0;
}
