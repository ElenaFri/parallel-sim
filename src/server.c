#include "server.h"

// Menu des opérations
void menu() {
	int code;

	// Prompt
	printf("=== BIENVENUE SUR LE SERVEUR ===\n");
	printf("Que souhaitez-vous faire ?\n");
	printf("1 - Rechercher un jeu\n");
	printf("2 - Afficher tous les jeux disponibles\n");
	printf("3 - Télécharger un jeu\n");
	printf("4 - Effacer un jeu\n");
	printf("5 - Lancer un jeu en solo\n");
	printf("6 - Lancer un jeu en mode combat\n");
	printf("7 - Quitter\n=>");
	scanf("%d", &code);

	// Initialisation de la demande


	// Exécution

}

// Exécute la demande d'opération passée en paramètre
int executeRequest (OpRequest op) {
	switch (op.code) {
		case 1:
			searchGame(op.name);
			break;
		case 2:
			listGames();
			break;
		case 3:
			loadGame(op.url);
			break;
		case 4:
			delGame(op.name);
			break;
		case 5:
			playSolo(op.name);
			break;
		case 6:
			playCombat(op.name);
			break;
		default:
			printf("À bientôt !\n");
			return -1;
	}
	return 0;
}

// Recherche un jeu par son nom passé en paramètre dans la base des données
// Retour : -1 sur un échec, 0 en cas de succès
int searchGame(char* name) {

	return -1;
}

// Affiche la liste des jeux disponibles et téléchargés
// Retour : -1 sur un échec, 0 en cas de succès
int listGames() {

	return -1;
}

// Ajoute le jeu dans la base de données, en le téléchargeant depuis l'adresse en paramètre
// Retour : -1 sur un échec, taille du jeu en Mio en cas de succès
int loadGame(char* url) {

	return -1;
}

// Supprime le jeu donné par son nom de la base de données
// Retour : -1 sur un échec, taille du jeu en Mio en cas de succès
int delGame(char* name) {

	return -1;
}

// Simule un jeu sans adversaire
void playSolo(char* name) {

}

// Charge le jeu en mémoire et le lance en interaction avec un autre joueur
void playCombat(char* name) {

}
