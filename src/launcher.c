#include "launcher.h"

#define MAX_OPPONENTS 5
#define MAX_SESSION_LENGTH 10

Player* myself = NULL;
Player** opponents = NULL;
Session* sessions = NULL;
int session_count = 0;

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
		"Capitaine Haddock",
		"Professeur Tournesol",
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
	printf("\n\tBIENVENUE, %s !\n", myself->name);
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
	printf("\tVotre adversaire sera tiré au sort... ");
	fflush(stdout); // pour que les messages soient effectivement affichés l'un après l'autre
	sleep(3);
	printf("C'est %s.\n", opponents[opponent_no]->name);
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

// Crée une nouvelle session
void initSession(char* game, char* player2) {
    // Vérification des pointeurs
    if (game == NULL || myself == NULL) {
        fprintf(stderr, "Erreur : des arguments NULL détectés.\n");
        return; // ou exit(-1) selon la logique de votre programme
    }

    if (session_count >= MAX_SESSION_LENGTH) {
        printf("\tDésolé, vous avez épuisé votre limite de jeux.\n");
        freeAllSessions();
        exit(-1);
    }

    // Assurez-vous de n'allouer de la mémoire qu'une seule fois
    if (sessions == NULL) {
        sessions = calloc(MAX_SESSION_LENGTH, sizeof(Session));
        if (sessions == NULL) {
            fprintf(stderr, "Erreur d'allocation de mémoire pour les sessions.\n");
            exit(-1);
        }
    }

    // Copie sécurisée pour éviter les problèmes de truncation
    strncpy(sessions[session_count].game, game, sizeof(sessions[session_count].game) - 1);
    sessions[session_count].game[sizeof(sessions[session_count].game) - 1] = '\0'; // S'assurer que la chaîne est terminée

    strncpy(sessions[session_count].me, myself->name, sizeof(sessions[session_count].me) - 1);
    sessions[session_count].me[sizeof(sessions[session_count].me) - 1] = '\0'; // S'assurer que la chaîne est terminée

    if (player2 == NULL) {
        strncpy(sessions[session_count].player2, "L'ordinateur", sizeof(sessions[session_count].player2) - 1);
    } else {
        strncpy(sessions[session_count].player2, player2, sizeof(sessions[session_count].player2) - 1);
    }
    sessions[session_count].player2[sizeof(sessions[session_count].player2) - 1] = '\0'; // S'assurer que la chaîne est terminée

    sessions[session_count].winner = -1;

    printf("\t%s vous défie ! ", sessions[session_count].player2);
    session_count++;
}

// Libère toutes les parties
void freeAllSessions() {
		if (sessions == NULL) {
					return;
		}

		free(sessions);
		sessions = NULL;
}

// Obtient et enregistre le résultat d'une partie
void obtainScore() {
		int winner = rand() %2; // Si 0, c'est le joueur qui gagne, si 1, son adversaire
		sessions[session_count-1].winner = winner;
		// modifier les paramètres des joueurs
}

// Affiche le résultat d'une partie
void viewScore() {
		int winner = sessions[session_count-1].winner;
		if(winner != -1) {
			printf("========GAME OVER\n");
			if(winner == 0) {
				printf("\t%s, vous avez gagné contre %s !\n", sessions[session_count-1].me, sessions[session_count-1].player2);
			} else {
				printf("\t%s vous a battu, %s.\n", sessions[session_count-1].player2, sessions[session_count-1].me);
			}
		} else {
			printf("Erreur : pas de résultat pour ce jeu.\n");
		}
		printf("\tN'hésitez pas à rejouer si le coeur vous en dit ;-)\n");
}

// Affiche le résultat de toutes les parties enregistrées
void viewHistory() {
    if (session_count == 0) {
        printf("\nAucune partie à afficher.\n");
        return;
    }

    printf("\n\tHistorique des parties :\n");
    printf("| %3s | %-25s | %-25s | %-10s \n", "No.", "Jeu", "Adversaire", "Gagnant");
    printf("--------------------------------------------------------------------------------\n");

    for (int i = 0; i < session_count; i++) {
        printf("| %3d | %-25s | %-25s | ", i + 1, sessions[i].game, sessions[i].player2);

        if (sessions[i].winner == 0) {
            printf("%-10s \n", sessions[i].me);
        } else if (sessions[i].winner == 1) {
            printf("%-10s \n", sessions[i].player2);
        }
    }
}

// Simule un jeu sans adversaire
void playSolo(char* name) {
		printf("\n========%s : MODE SOLO\n", name);
		initSession(name, NULL);
		for (int i = 0; i < 20; i++) {
			fflush(stdout);
			sleep(1); // 20 secondes au total, comme demandé par le CdC
			printf(".");
		}
		printf("\n");
		obtainScore();
		viewScore();
		
		// Signaler que le thread a terminé
		pthread_mutex_lock(&mutex);
		threadFinished = 1;
		pthread_cond_signal(&cond);
		pthread_mutex_unlock(&mutex);
}

// Charge le jeu en mémoire et le lance en interaction avec un autre joueur
void playCombat(char* name) {
		printf("\n========%s : MODE COMBAT\n", name);
		int opponent = chooseOpponent();
		initSession(name, opponents[opponent]->name);
		printf("Appuyez pour connaître le résultat.");
		while (getchar() != '\n'); // pour consommer les données d'avant
		getchar(); // jusqu'à ce que le joueur appuie sur 'Entrée', comme demandé par le CdCs
		obtainScore();
		viewScore();
		
		// Signaler que le thread a terminé
		pthread_mutex_lock(&mutex);
		threadFinished = 1;
		pthread_cond_signal(&cond);
		pthread_mutex_unlock(&mutex);
}
