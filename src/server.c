#include "init.h"
#include "launcher.h"
#include "server.h"

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
int threadFinished = 0;
int gamesDownloaded = 0;

// Initialise la requête avec le code, les autres champs restant vierges
void initRequest(int code, OpRequest* request) {
	request->code = code;
	request->name[0] = '\0';
	request->url[0] = '\0';
	if (code == 5 || code == 6) {
		request->flag = 0;
	} else {
		request->flag = 1;
	}
}

// Renvoie l'indice du jeu dans le tableau
int getGameIndex(char* name) {
		for (int i = 0; i < gamesOnServer; i++) {
			if (strcmp(globMem->games[i].name, name) == 0) {
					return i;
			}
		}
		return -1; // si le jeu n'a pas été trouvé
}

// Affiche les lignes du menu
void viewMenu() {
	printf("\n1 - Rechercher un jeu\n");
    printf("2 - Afficher tous les jeux disponibles\n");
    printf("3 - Télécharger un nouveau jeu\n");
    printf("4 - Effacer un jeu téléchargé\n");
    printf("5 - Lancer un jeu en solo\n");
    printf("6 - Lancer un jeu en mode combat\n");
    printf("7 - Quitter\n\t");
}

// Menu des opérations
void menu() {
    int code;
    char codeStr[2]; // pour un chiffre de 1 à 7 + '\0'
    prompt:
    viewMenu();
    
	while(1) {
    // Lecture du code comme une chaîne, assurer de ne pas dépasser la taille de codeStr
		scanf("%1s", codeStr); // déconseillé mais...
		//if (fgets(codeStr, sizeof(codeStr), stdin) == NULL) {
			//continue;
		//}
		code = atoi(codeStr);

		// Si on décide de quitter
		if (code == 7) {
			 end();
			 return;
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
		} else if (code == 3) {
				fetch_url:
				printf("\n\tVeuillez saisir le lien de téléchargement :\n=> ");
				char url [256];
				scanf("%s", url);
				// Vérifier l'URL (a minima dans cette version)
				if (strncmp(url, "http://", 7) != 0 && strncmp(url, "https://", 8) != 0 &&strncmp(url, "www.", 4) != 0 && strncmp(url, "ftp://", 6) != 0) {
						char c;
						printf("\tURL incorrect. Pour saisir un nouveau URL, tapez 'u' ; si vous renoncez, taper 'm' pour retourner dans le menu :\n=> ");
						while (getchar() != '\n'); // consomme jusqu'à la fin de la ligne
						scanf("%c", &c);
						if(c == 'm' || c == 'M') {
								goto prompt;
						} else {
								goto fetch_url;
						}
				} else {
						strncpy(request.url, url, sizeof(request.url) - 1);
						request.url[sizeof(request.url) - 1] = '\0';
				}
    } else if (code == 1 || code == 4 || code == 5 || code == 6) { // Pour la plupart des actions, on a besoin du nom du jeu
        printf("\n\tVeuillez saisir le nom du jeu :\n=> ");
        scanf("%s", name);
        strncpy(request.name, name, sizeof(request.name) - 1);
        request.name[sizeof(request.name) - 1] = '\0';
        if (code == 5 || code == 6) { // S'il faut lancer le jeu, s'assurer qu'il a été téléchargé
			int index = getGameIndex(name);
            if (globMem->games[index].code == NULL) {
               printf("\tLe jeu %s n'a pas encore été téléchargé et ne peut pas être lancé.\n", name);
               printf("\tVoulez-vous le télécharger ? o/n\n=> ");
			   char resp;
			   scanf(" %c", &resp);
			   if(resp == 'o' || resp == 'O') {
					if (downloadingGame(index, name) != 0) {
						return;
					} else {	   
						goto execution;
					}
			   } else {
					printf("\tDans ce cas, choisissez autre chose.\n");
			   }
               free(name);
               free(url);
               goto prompt;
            }
	
         }
		}
		// Exécution
		execution:
		free(name);
		free(url);
		code = 0;
		if(executeRequest(request) == 0) {
			goto prompt;
		}
	}
}

// Fonction de thread
void* runGame(void* args) {
    OpRequest* request = (OpRequest*)args; // Convertit l'argument en OpRequest*
    
    if (request->code != 0) {
        printf("\n\t[Lancement du jeu en parallèle, dans un thread.]\n");
        if (request->code == 5) {
            playSolo(request->name);
        } else {
            playCombat(request->name);
        }
    }
    
    free(request); // Libération de l'espace mémoire alloué pour OpRequest
    return NULL;
}

// Journalisation des temps d'exécution (en format CSV)
void logExecutionTime(int operationCode, const char *gameName, double timeTaken) {
    FILE *logFile = fopen("execution_times.csv", "a");
    if (logFile == NULL) {
        perror("Erreur lors de l'ouverture du fichier de log");
        return;
    }

    // Écrire l'en-tête si c'est le premier enregistrement
    if (ftell(logFile) == 0) { // Vérifie si le fichier est vide
        fprintf(logFile, "Date,Operation Code,Game Name,Execution Time (seconds)\n");
    }

    // Obtenir le temps actuel
    time_t now = time(NULL);
    char *time_str = ctime(&now); // Convertir en chaîne de caractères
    time_str[strlen(time_str) - 1] = '\0'; // Retirer le retour à la ligne

    // Écrire dans le fichier au format CSV
    fprintf(logFile, "%s,%d,%s,%.6f\n", time_str, operationCode, gameName, timeTaken);

    fclose(logFile);
}

// Exécute la demande d'opération passée en paramètre
int executeRequest(OpRequest op) {
    int index = getGameIndex(op.name);
    globMem->gameStatuses[index] = OP_PENDING;
    int result = -1;
    
    // Variables pour le chronométrage
    clock_t start_time, end_time;
    double time_taken;

    if (op.flag == 0) { // Opération réalisée en parallèle
        pthread_t thread;

        // Allocation de la mémoire pour OpRequest et copie des données
        OpRequest* request = malloc(sizeof(OpRequest));
        if (request == NULL) {
            perror("Erreur d'allocation de mémoire");
            globMem->gameStatuses[index] = OP_FAILED; 
            return -1;
        }
        *request = op; // Copie des données de op dans request

		// Démarrer le chronométrage avant de créer le thread
        start_time = clock();

        // Création du thread
        result = pthread_create(&thread, NULL, runGame, request);
        if (result != 0) {
            perror("Erreur lors de la création du thread");
            globMem->gameStatuses[index] = OP_FAILED; // Mettre l'état à OP_FAILED
            free(request);
            return -1;
        }
        // Attendre que le jeu soit terminé
		pthread_mutex_lock(&mutex);
		while (!threadFinished) {
			pthread_cond_wait(&cond, &mutex);
		}
		printf("\n\t[Fin de thread.]\n");
		pthread_mutex_unlock(&mutex);
		
		// Fin du chronométrage après la fin du thread
        end_time = clock();
        time_taken = ((double)(end_time - start_time)) / CLOCKS_PER_SEC; // convertir en secondes
        logExecutionTime(op.code, op.name, time_taken);
		
		threadFinished = 0;
    } else { // Toute autre opération
		start_time = clock();
        switch (op.code) {
            case 1:
                result = searchGame(op.name);
                break;
            case 2:
                result = listGames();
                break;
            case 3:
                result = loadGame(op.url);
                break;
            case 4:
                result = delGame(op.name);
                break;
            default:
                return -1;
        }
        end_time = clock();
			
		// Mesurer le temps d'exécution et loguer
		time_taken = ((double)(end_time - start_time)) / CLOCKS_PER_SEC; // convertir en secondes
		logExecutionTime(op.code, op.name, time_taken);

    }
    
    if (result == -1) { // Seules les erreurs sont gérées ici
        globMem->gameStatuses[index] = OP_FAILED;
    } else {
        globMem->gameStatuses[index] = OP_COMPLETE;
    }
    
    return 0;
}

// Termine le jeu
void end() {
	viewHistory();
	printf("\n\t[Je suis le serveur, qui vous dis au revoir...\n");
	if (session_count == 1) {
		printf("\t Mon thread m'a bien aidé !]\n");
	} else if (session_count > 1){
		printf("\t Mes %d threads m'ont bien aidé !]\n", session_count);
	} else {
		printf("\t Personne n'a joué cette fois-ci, dommage.]\n");
	}
	printf("\tÀ BIENTÔT !\n\n");
	quit();
	clean();
}

// Simule la barre de chargement
void printDownloadProgress() {
		int durationTotal = 10; // durée en secondes : 10, comme exigé par le cahier des charges
		int steps = 50; // pas à afficher pour la barre
		int durationStep = durationTotal * 1000000 / steps; // durée d'un pas en microsecondes
		printf("\t[");
		fflush(stdout); // S'assurer que le buffer est vidé pour un affichage immédiat
		for (int i = 0; i <= steps; i++) {
			printf("#");
			fflush(stdout);
			usleep(durationStep); // usleep() permet une temporisation plus précise
		}
		printf("]\n");
}

// Simule le téléchargement d'un jeu et son enregistrement en tant que téléchargé, à partir de
// son index
// Renvoie -1 si erreur, 0 si tout s'est bien passé
int downloadingGame(int index, char* newGame) {
	free(globMem->games[index].code); // par précaution
    int sizeInInt = (int)globMem->games[index].size; // récupérer la taille du jeu
    globMem->games[index].code = malloc(sizeInInt + 1);
    if (globMem->games[index].code != NULL) { //Si l'allocation a réussi...
				// ..modifier le statut du jeu téléchargé
				globMem->gameStatuses[index] = OP_READY;
        // ..remplir code avec '*' selon la taille en Mo
        for (int j = 0; j < sizeInInt; j++) {
            globMem->games[index].code[j] = '*';
        }
        globMem->games[index].code[sizeInInt] = '\0';
				// ..afficher la barre de téléchargement
				printDownloadProgress();
				printf("\t%s (%.2f MiO) téléchargé avec succès.\n", newGame, globMem->games[index].size);
				return 0;
		} else {
				printf("Erreur : problème d'allocation");
				return -1;
		}
}

// Recherche un jeu par son nom passé en paramètre dans la base des données
// Retour : -1 sur un échec, 0 en cas de succès
int searchGame(char* name) {
		int index = getGameIndex(name);
    if (index == -1) {
				printf("\tDésolé, ce jeu n'est pas dans notre base de données.\n");
				return -1;
		} else if (index >= 0 && index < gamesOnServer) {
        printf("\t%s : ce jeu est bien disponible pour le téléchargement.\n", name);
        printf("\tTélécharger ? o/n\n=> ");
				char resp;
				scanf(" %c", &resp);

				if(resp == 'o' || resp == 'O') {
						downloadingGame(index, name);
				} else {
					  printf("\t%s ne sera pas téléchargé.\n", name);
				}
				return 0;
		} else { // Si une autre valeur est retournée, ce n'est pas normal
				printf("Erreur d'indexation : %d\n", index);
				return -1;
		}
}

// Affiche la liste des jeux disponibles, téléchargés ou pas
// Retour : -1 sur un échec, nombre de jeux téléchargés en cas de succès
int listGames() {
	  // Vérifier le nombre de jeux disponibles
    printf("\n\tLecture de la base de données...\n");
    sleep(1); // Temporisation demandée
    if (gamesOnServer == 0) {
        printf("\tAucun jeu disponible.\n");
        return -1;
    }

    // Afficher l'en-tête
    printf("\tJeux disponibles sur le serveur :\n");
    printf("| N° | Nom du jeu                | Statut                    | Taille     |\n");
    printf(" -------------------------------------------------------------------------\n");

    // Afficher le tableau
    for (int i = 0; i < gamesOnServer; i++) {
        // Compter les jeux téléchargés
        if (globMem->games[i].code != NULL) {
            gamesDownloaded++;
        }

        // Afficher les détails du jeu avec un formatage convenable
        printf("| %-2d | %-25s | %-25s | %-6.2f MiO |\n",
            i + 1,
            globMem->games[i].name,
            statusToString(globMem->gameStatuses[i]),
            globMem->games[i].size);
    }
    return gamesDownloaded;
}

// Ajoute le jeu dans la base de données, en le téléchargeant depuis l'adresse en paramètre
// Retour : -1 sur un échec, taille du jeu en Mio en cas de succès
// À corriger : mettre la contrainte unique sur le nom du jeu.
int loadGame(char* url) {
		if (url != NULL) {
				char newGame[25]; // tampon pour le nom du nouveau jeu
				char* start = strstr(url, "://"); // trouver "://"
				char* end = strchr(url, '.'); // trouver le premier point

				if (start != NULL) {
					start += 3; // Passer "://"
					
					size_t length;
					if (end != NULL) {
						// Si le point existe
						length = end - start;
					} else {
						// S'il n'y a pas de point, aller jusqu'à la fin de la chaîne
						length = strlen(start);
					}
					
					// Pour éviter l'overflow
					if (length >= sizeof(newGame)) {
						length = sizeof(newGame) - 1;
					}
					
					strncpy(newGame, start, length);
					newGame[length] = '\0';
					newGame[0] = toupper(newGame[0]); // mettre la première lettre en majuscule
				} else {
					fprintf(stderr, "URL invalide.\n");
					return -1;
				}

				printf("\n\tUn nouveau jeu, %s sera téléchargé depuis %s.\n", newGame, url);
                
                addGame(newGame, globMem);
                int i = getGameIndex(newGame);
                downloadingGame(i, newGame);
                
				return gamesOnServer;
		}
		return -1;
}

// Supprime le jeu donné par son nom de la base de données
// Retour : -1 sur un échec, taille du jeu en Mio en cas de succès
float delGame(char* name) {
		printf("\tTentative de suppression du code...\n");
		sleep(2); // temporisation demandée

		int i = getGameIndex(name);
		if (globMem->games[i].code == NULL) {
				printf("\t%s n'a pas encore été téléchargé, rien à supprimer.\n", name);
				return -1;
		}

		// Si le jeu a été téléchargé, libérer le code
    free(globMem->games[i].code);
    globMem->games[i].code = NULL;
    globMem->gameStatuses[i] = OP_UNAVAILABLE;

    // Mettre à jour le compteur des téléchargements
    gamesDownloaded--;

    printf("\tLe code de %s a été supprimé avec succès.\n", name);
    return globMem->games[i].size;
}
