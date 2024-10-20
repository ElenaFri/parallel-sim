#include "init.h"
#include "server.h"

int gamesDownloaded = 0;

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
    printf("\n1 - Rechercher un jeu\n");
    printf("2 - Afficher tous les jeux disponibles\n");
    printf("3 - Télécharger un nouveau jeu\n");
    printf("4 - Effacer un jeu téléchargé\n");
    printf("5 - Lancer un jeu en solo\n");
    printf("6 - Lancer un jeu en mode combat\n");
    printf("7 - Quitter\n\t");

	while(1) {
    // Lecture du code comme une chaîne, assurer de ne pas dépasser la taille de codeStr
    prompt:
    //scanf("%1s", codeStr); // déconseillé
		if (fgets(codeStr, sizeof(codeStr), stdin) == NULL) {
			continue;
		}
    code = atoi(codeStr);

    // Si on décide de quitter
    if (code == 7) {
			 printf("\n\tÀ BIENTÔT !\n");
			 quit();
			 clean();
			 return 0; // fin du jeu (à la fin du main, on aura un return -1, jamais atteint si tout se passe bien)
    }

    // Initialisation de la demande
    char* name = malloc(25 * sizeof(char));
    char* url = calloc(200, sizeof(char));
    OpRequest request;
    initRequest(code, &request); // Dans tous les cas, il faut passer le code de l'opération

    // Vérifications
    if (!(code >=0 && code <=7)) {
				printf("\tVeuillez saisir un chiffre entre 1 et 7 !\n=> ");
				free(name);
				free(url);
    } else if (code == 1 || code == 4 || code == 5 || code == 6) { // Pour la plupart des actions, on a besoin du nom du jeu
        printf("\n\tVeuillez saisir le nom du jeu :\n=> ");
        scanf("%s", name);
        strncpy(request.name, name, sizeof(request.name) - 1);
        request.name[sizeof(request.name) - 1] = '\0';
        if (code == 5 || code == 6) { // S'il faut lancer le jeu, s'assurer qu'il a été téléchargé
                for (int i = 0; i < gamesOnServer; i++) {
                    if (strcmp(globMem->games[i].name, name) == 0) {
                        if (globMem->gameStatuses[i] != OP_READY) {
                            printf("\tLe jeu %s n'a pas encore été téléchargé et ne peut pas être lancé.\n", name);
                            free(name);
                            free(url);
                            goto prompt;
                        }
                        break;
                    }
                }
         }
    }
    // Exécution
		if(executeRequest(request)) {
			printf("\n1 - Rechercher un jeu\n");
			printf("2 - Afficher tous les jeux disponibles\n");
			printf("3 - Télécharger un nouveau jeu\n");
			printf("4 - Effacer un jeu téléchargé\n");
			printf("5 - Lancer un jeu en solo\n");
			printf("6 - Lancer un jeu en mode combat\n");
			printf("7 - Quitter\n\t");
		}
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
	for (int i = 0; i < gamesOnServer; i++) {
        if (strcmp(globMem->games[i].name, name) != 0) {
					continue;
				}
            printf("\t%s : ce jeu est bien disponible pour le téléchargement.\n", name);
            printf("\tTélécharger ? o/n\n=> ");

						char resp;
						scanf(" %c", &resp);

						if(resp == 'o' || resp == 'O') {
							url:
							printf("\tVeuillez saisir le lien de téléchargement :\n=> ");
							char* url [256];
							scanf("%s", url);
							if (loadGame(url) == -1) {
										char c;
                    printf("\tURL incorrect. Si vous renoncez, tapez 0 pour retourner au menu, sinon passez à la ligne :\n=> ");
                    while (getchar() != '\n'); // consomme jusqu'à la fin de la ligne
                    scanf("%c", &c);
                    if(c == '0') {
											return -1;
										} else {
											freeGame(&globMem->games[i]);
											goto url;
										}
              } else {
										free(globMem->games[i].code); // par précaution
                    int sizeInInt = (int)globMem->games[i].size; // convertir
                    globMem->games[i].code = malloc(sizeInInt + 1);
                    if (globMem->games[i].code) { //Si l'allocation a réussi...
                        // ..remplir code avec '*' selon la taille en Mo
                        for (int j = 0; j < sizeInInt; j++) {
                            globMem->games[i].code[j] = '*';
                        }
                        globMem->games[i].code[sizeInInt] = '\0';
                        globMem->gameStatuses[i] = OP_READY;
												printf("\t%s (%.2f MiO) téléchargé avec succès.\n\n", name, globMem->games[i].size);
												return 0;
										}
							}
						} else {
							printf("\t%s ne sera pas téléchargé.\n", name);
							return -1;
						}
  }
	printf("\tDésolé, ce jeu n'est pas dans notre base de données.\n\n");
  return -1;
}

// Affiche la liste des jeux disponibles, téléchargés ou pas
// Retour : -1 sur un échec, nombre de jeux téléchargés en cas de succès
int listGames() {
	// Vérifier le nombre de jeux disponibles
	printf("\n\tLecture de la base de données...\n");
	sleep(1); // temporisation demandée
	if (gamesOnServer == 0) {
		printf("\tAucun jeu disponible.\n");
		return -1;
	}

	// Afficher l'en-tête
	printf("\tJeux disponibles sur le serveur :\n");
  printf("| No\t| Nom                | Téléchargé | Taille     \n");
  printf(" ------------------------------------------------------\n");

  // Afficher le tableau
  for (int i = 0; i < gamesOnServer; i++) {
		if (globMem->games[i].code != NULL) {
        gamesDownloaded++;
    }
    printf("| %-2d\t| %-18s | %-10s | %.2f MiO \n", i + 1, globMem->games[i].name,
               globMem->games[i].code ? "Oui" : "Non", globMem->games[i].size);
  }
  printf("\n");

	return gamesDownloaded;
}

// Ajoute le jeu dans la base de données, en le téléchargeant depuis l'adresse en paramètre
// Retour : -1 sur un échec, taille du jeu en Mio en cas de succès
int loadGame(char* url) {
  // Si cette fonction n'a pas été appelée lors de la recherche d'un jeu, demander le nom du jeu à l'utilisateur et l'ajouter à la base, avant de télécharger.
	if (url == NULL || url[0] == '\0') {
		char newGame[25];
		printf("\n\tComment s'appelle ce jeu?\n=> ");
		scanf("%s", &newGame);
    addGame(&newGame, globMem);
    searchGame(&newGame);
	}

	// Pour les demandes de téléchargement d'un nouveau jeu, vérifier l'URL (a minima dans cette version)
	if (strncmp(url, "http", 4) != 0 && strncmp(url, "www.", 4) != 0) {
		return -1;
	}
	// Simulation du téléchargement
	int durationTotal = 10; // durée en secondes : 10 selon le CdC
	int steps = 50; // pas à afficher pour la barre
	int durationStep = durationTotal * 1000000 / steps; // durée d'un pas en microsecondes

	printf("\tTéléchargement depuis %s...\n", url);

	// Simuler la barre de chargement
	printf("\t[");
  fflush(stdout); // S'assurer que le buffer est vidé pour un affichage immédiat
  for (int i = 0; i <= steps; i++) {
		printf("#");
		fflush(stdout);
    usleep(durationStep); // usleep() permet une temporisation plus précise
  }
  printf("]\n");

	return 0; // à corriger
}

// Supprime le jeu donné par son nom de la base de données
// Retour : -1 sur un échec, taille du jeu en Mio en cas de succès
float delGame(char* name) {
	printf("\tTentative de suppression du code...\n");
	sleep(2); // temporisation demandée
	for (int i = 0; i < GAMES_NB; i++) {
		if (strcmp(globMem->games[i].name, name) == 0) {
			if (globMem->games[i].code == NULL) {
				printf("\t%s n'a pas encore été téléchargé, rien à supprimer.\n", name);
					return -1;
				}

			// Si le jeu a été téléchargé, libérer le code
      free(globMem->games[i].code);
      globMem->games[i].code = NULL;

      // Mettre à jour le compteur des téléchargements
      gamesDownloaded--;

      printf("\tLe code de '%s' a été supprimé avec succès.\n", name);
      return globMem->games[i].size;
  }
}

  // Si on a terminé la boucle sans trouver le jeu
  printf("\t%s n'est pas sur le serveur.\n", name);
  return -1;
}
