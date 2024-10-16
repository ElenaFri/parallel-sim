#include "server.h"

// Initialise la requête avec le code, les autres champs restant vierges
void initRequest(int code, OpRequest* request) {
	request->code = code;
	request->name[0] = '\0';
	request->url[0] = '\0';
	request->flag = 0;
}

// Menu des opérations
void menu() {
    int code;
    char codeStr[3]; // pour un chiffre de 1 à 7 + '\0'

	while(1) {
		prompt:
    printf("1 - Rechercher un jeu\n");
    printf("2 - Afficher tous les jeux disponibles\n");
    printf("3 - Télécharger un jeu\n");
    printf("4 - Effacer un jeu\n");
    printf("5 - Lancer un jeu en solo\n");
    printf("6 - Lancer un jeu en mode combat\n");
    printf("7 - Quitter\n=>");

    // Lecture du code comme une chaîne, assurer de ne pas dépasser la taille de codeStr
    // scanf("%1s", codeStr);
    fgets(codeStr, sizeof(codeStr), stdin);
    code = atoi(codeStr);
    //printf("%d\n", code);

    // Si on décide de quitter
    if (code == 7) {
			 printf("\tÀ bientôt !\n");
       return;
    }

    // Initialisation de la demande
    char* name = malloc(25 * sizeof(char));
    char* url = malloc(200 * sizeof(char));
    OpRequest request;
    initRequest(code, &request); // Dans tous les cas, il faut passer le code de l'opération

    // Vérification de la condition
    if (!(code >0 && code <=7)) {
				printf("\tVeuillez saisir un chiffre entre 1 et 7 !\n\n");
			  goto prompt;
    } else if (code != 2 && code != 3) { // Pour la plupart des actions, on a besoin du nom du jeu
        printf("\tVeuillez saisir le nom du jeu :\n=>");
        scanf("%s", name);
        strncpy(request.name, name, sizeof(request.name) - 1);
        request.name[sizeof(request.name) - 1] = '\0';
    } else if (code == 3) { // Si l'utilisateur veut charger un jeu
        printf("\tVeuillez saisir l'adresse de téléchargement :\n=>");
        scanf("%s", url);
        strncpy(request.url, url, sizeof(request.url) - 1);
        request.url[sizeof(request.url) - 1] = '\0';
    }

    // Exécution
    executeRequest(request);

    // Libération de la mémoire allouée
    free(name);
    free(url);
	}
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
