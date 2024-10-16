#include "game.h"

int gamesOnServer = 0;

// Crée un jeu
void initGame(char* name, Game* game) {
		strncpy(game->name, name, sizeof(game->name) - 1); // tronquer le nom si besoin est
    game->name[sizeof(game->name) - 1] = '\0'; // s'assurer d'ajouter le caractère de fin
    game->code = NULL; // le jeu n'est pas chargé, à l'initialisation
    game->size = (float) (rand() % 1000 + 1 + (float)rand() / (float)RAND_MAX); // nombre flottant aléatoire entre 0+1 et 999+1 ; partie entière + partie décimale
}

// Enregistre un jeu
void addGame(char* name, Memory* mem) {
		int i = 0;
		while (i < GAMES_NB) {
        if (strlen(mem->games[i].name) == 0) {
            initGame(name, &mem->games[i]);
            gamesOnServer++;
            //printf("'%s' chargé.\n", name);
            return;
        }
        i++;
    }
    printf("Limite de 20 jeux dépassée.\n");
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
	  addGame("Domino", mem);
	  addGame("Backgammon", mem);
	  addGame("Bataille navale", mem);
}

// Libère la mémoire occupée par un jeu
void freeGame(Game* game) {
    free(game->code);
    game = NULL;
}

// Libère la mémoire occupée par la base de données
void freeMemory(Memory* mem) {
    int i = 0;
    while (i < GAMES_NB) {
        freeGame(&mem->games[i]);
        i++;
    }
    free(mem);
}

