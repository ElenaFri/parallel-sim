// game.c
#include "game.h"

int gamesOnServer = 0;

// Crée un jeu
void initGame(char* name, Game* game) {
    strncpy(game->name, name, sizeof(game->name) - 1); // Tronquer le nom si besoin
    game->name[sizeof(game->name) - 1] = '\0'; // S'assurer d'ajouter le caractère de fin
    game->code = NULL; // Le jeu n'est pas chargé, à l'initialisation
    game->size = (float) (rand() % 1000 + 1) + ((float)rand() / (float)RAND_MAX); // Nombre flottant aléatoire entre 1.0 et 1000.999...
}

// Enregistre un jeu
void addGame(char* name, Memory* mem) {
    int i = 0;
    while (i < GAMES_NB) {
        if (strlen(mem->games[i].name) == 0) {
            initGame(name, &mem->games[i]);
            mem->gameStatuses[i] = OP_UNAVAILABLE;
            mem->operationCount = 0;
            gamesOnServer++;
            //printf("'%s' chargé.\n", name);
            return;
        }
        i++;
    }
    printf("Limite de 20 jeux dépassée.\n");
}

// Remplit une base de données de 10 jeux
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

// Libère la mémoire occupée par un jeu
void freeGame(Game* game) {
    if (game->code != NULL) {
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
}

// Convertit un statut en chaîne de caractères
const char* statusToString(Status status) {
    switch (status) {
        case OP_UNAVAILABLE: return "Indisponible";
        case OP_READY:       return "Prêt";
        case OP_PENDING:     return "En attente";
        case OP_RUNNING:     return "En cours de traitement";
        case OP_COMPLETE:    return "Terminé";
        case OP_FAILED:      return "Erreur";
        default:             return "N/A";
    }
}
