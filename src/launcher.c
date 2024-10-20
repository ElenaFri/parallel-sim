#include "launcher.h"

Player* myself = NULL;

// Initialise un joueur lambda
void initPlayer(char* newName) {
	if (myself == NULL) {
        fprintf(stderr, "Erreur : 'myself' n'est pas alloué.\n");
        return;
    }

    strncpy(myself->name, newName, sizeof(myself->name) - 1);
    myself->name[sizeof(myself->name) - 1] = '\0';

    myself->games = malloc(sizeof(Game) * GAMES_NB);
    myself->scores = malloc(sizeof(bool) * GAMES_NB);

    if (myself->games == NULL || myself->scores == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour games ou scores.\n");
        freePlayer(myself);
        exit(-1);
    }
}

// S'initialiser soit-même, en utilisant la fonction précédente -> variable globale 'me'
void enterServer() {
	myself = malloc(sizeof(Player));
    if (myself == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour 'myself'.\n");
        exit(-1);
    }
	initPlayer("despicableMe");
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
}

// Simule un jeu sans adversaire
void playSolo(char* name) {

}

// Charge le jeu en mémoire et le lance en interaction avec un autre joueur
void playCombat(char* name) {

}
