#include "launcher.h"

#define MAX_OPPONENTS 5

Player* myself = NULL;
Player** opponents = NULL;

// Initialise un joueur lambda
void initPlayer(Player* player, char* newName) {
		if (player == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour le joueur.\n");
        exit(-1);
    }

    strncpy(player->name, newName, sizeof(player->name) - 1);
    player->name[sizeof(player->name) - 1] = '\0';

    player->games = malloc(sizeof(Game) * GAMES_NB);
    player->scores = malloc(sizeof(bool) * GAMES_NB);

    if (player->games == NULL || player->scores == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour les jeux ou les scores du joueur.\n");
        freePlayer(player);
        exit(-1);
    }
}

// Initialise ses adversaires
void initOpponents() {
	char* peopleOnServer[MAX_OPPONENTS] = {
		"capitaine Haddock",
		"professeur Tournesol",
		"Milou",
		"Bianca Castafiore",
		"Dupont et Dupond"
	};

	opponents = calloc(MAX_OPPONENTS, sizeof(Player));

	for (int i = 0; i < MAX_OPPONENTS; i++) {
		opponents[i] = malloc(sizeof(Player));
		if (opponents[i] == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour l'adversaire %d.\n", i);
				for (int j = 0; j < i; j++) {
					freePlayer(opponents[j]);
        }
        free(opponents);
        exit(-1);
    }
    initPlayer(opponents[i], peopleOnServer[i]);
	}
}

// Affiche les joueurs disponibles
void listOpponents() {
    for (int i = 0; i < MAX_OPPONENTS; i++) {
        printf("\n\t- %s", opponents[i]->name);
        if (i < MAX_OPPONENTS - 1) {
            printf(", ");
        }
    }
    printf(".\n");
}

// S'initialiser soit-même, en utilisant la fonction précédente -> variable globale 'me'
void enterServer() {
	myself = malloc(sizeof(Player));
    if (myself == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour 'myself'.\n");
        exit(-1);
    }
	initPlayer(myself, "Tintin");
	printf("\n\tBIENVENU, %s !\n", myself->name);
	initOpponents();
	printf("\tSONT ÉGALEMENT SUR LE SERVEUR :");
	listOpponents();
	printf("\n");
}

// Libérer la mémoire allouée pour un joueur. Rappel : les joueurs sont rattachés à globMem
void freePlayer(Player* player) {
	if (player == NULL) {
        return;
    }

    if (player->games != NULL) {
        free(player->games);
        player->games = NULL;
    }

    if (player->scores != NULL) {
        free(player->scores);
        player->scores = NULL;
    }
}

// Sort, en utilisant la fonction précédente
void quit() {
	freePlayer(myself);
	free(myself);
	myself = NULL;
	opponentsQuit();
}

// Choisit un adversaire parmi ceux disponibles
// Renvoit le code de l'adversaire dans le tableau, de 0 à MAX_OPPONENTS-1
int chooseOpponent() {
	int opponent_no = rand() % MAX_OPPONENTS;
	printf("\tVotre adversaire sera tiré au sort...\n");
	sleep(2);
	printf("\tVous jouerez contre %s !\n", opponents[opponent_no]->name);
	return opponent_no;
}

// Libère le tableau des adversaires
void opponentsQuit() {
    if (opponents == NULL) {
        return;
    }

    for (int i = 0; i < MAX_OPPONENTS; i++) {
        freePlayer(opponents[i]);
        free(opponents[i]);
    }

    free(opponents);
    opponents = NULL;
}

// Simule un jeu sans adversaire
void playSolo(char* name) {

}

// Charge le jeu en mémoire et le lance en interaction avec un autre joueur
void playCombat(char* name) {
		chooseOpponent();

}
