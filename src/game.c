#include "game.h"

// Crée un jeu
void initGame(char* name, Game* game) {
		strncpy(game->name, name, sizeof(game->name) - 1); // tronquer le nom si besoin est
    game->name[sizeof(game->name) - 1] = '\0'; // s'assurer d'ajouter le caractère de fin
    game->code = NULL; // le jeu n'est pas chargé, à l'initialisation
    game->size = (float) (rand() % 1000 + 1); // nombre aléatoire entre 0+1 et 999+1
}

// Enregistre un jeu
void addGame(char* name, Memory* mem) {
		int i = 0;
		while (i < GAMES_NB) {
        if (strlen(mem->games[i].name) == 0) {
            initGame(name, &mem->games[i]);
            printf("Jeu '%s' chargé en mémoire.\n", name);
            return;
        }
        i++;
    }
    printf("Limite de 20 jeux dépassée.\n");
}

// Remplit une base de données de 10 jeu
// (Modifiable, bien sûr)
void populate(Memory* mem) {
	  addGame("Super Mario", mem);
	  addGame("The Legend of Zelda", mem);
	  addGame("Fortnite", mem);
	  addGame("Call of Duty", mem);
	  addGame("Celeste", mem);
	  addGame("Doom", mem);
	  addGame("FIFA", mem);
	  addGame("Half-Life", mem);
	  addGame("Assassin's Creed", mem);
	  addGame("The Sims", mem);
}

// Lance un jeu
void launchGame(char* name, GameMemory* gameMem) {
    // Implémentation ...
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

