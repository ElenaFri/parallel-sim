#include "init.h"
#include "server.h"

int gamesDownloaded = 0;

// Initialise la requête avec le code, les autres champs restant vierges
void initRequest(int code, OpRequest* request) {
    if (code < 1 || code > 6) { // vérifier la validité du code
        fprintf(stderr, "Code d'opération non valide: %d\n", code);
        return;
    }
    request->code = code;
    request->name[0] = '\0';
    request->url[0] = '\0';
    request->flag = (code == 5 || code == 6) ? 0 : 1;
}

// Renvoie l'indice du jeu dans le tableau
int getGameIndex(char* name) {
		for (int i = 0; i < GAMES_NB; i++) {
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
				if (strncmp(url, "http://", 7) != 0 && strncmp(url, "https://", 8) != 0 && strncmp(url, "www.", 4) != 0 && strncmp(url, "ftp://", 6) != 0) {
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
			   printf("\tTéléchargement rapide...\n");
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

	if (index >= 0) {
		globMem->gameStatuses[index] = OP_PENDING;
	}
	
	// Variables pour le chronométrage
	clock_t start_time, end_time;
    double time_taken;

    // Récupérer et définir l'ID de la mémoire partagée dans la variable d'environnement
    char shmid_str[10];
    snprintf(shmid_str, sizeof(shmid_str), "%d", shmid);
    setenv("SHM_ID", shmid_str, 1); // Créer une variable d'environnement pour l'ID de mémoire partagée

    if (op.flag == 0) { // Opération non-bloquante
        int pid = fork();
        if (pid < 0) {
            perror("Fork failed");
            globMem->gameStatuses[index] = OP_FAILED;
            return -1;
        } else if (pid == 0) { // Processus fils
            globMem = (Memory*)shmat(shmid, NULL, 0); // attacher la mémoire partagée avec transtypage
            if (globMem == (Memory *)-1) {
                perror("shmat failed in child");
                return -1;
            }

            char *command = NULL;
            char *args[] = {NULL, op.name, NULL};

			start_time = clock();
            if (op.code == 5) {
                command = "./play_solo_server";
            } else if (op.code == 6) {
                command = "./play_combat_server";
            }

            if (command) {
                args[0] = command;
                execv(command, args);       
                perror("Exec failed");
                return -1;
            }
            exit(0);
        } else { // Processus père
            printf("\n\t[Je suis le serveur principal. Le jeu est lancé par le serveur dédié.]\n");
            globMem->gameStatuses[index] = OP_RUNNING;
            int status;
            waitpid(pid, &status, 0); // attendre le fils
            end_time = clock();
        
			// Calculer le temps d'exécution et loguer
			time_taken = ((double)(end_time - start_time)) / CLOCKS_PER_SEC; // en secondes
			logExecutionTime(op.code, op.name, time_taken);
			
            if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
                globMem->gameStatuses[index] = OP_COMPLETE;
            } else {
                globMem->gameStatuses[index] = OP_FAILED;
            }
        }
    } else { // Opération bloquante       
        const char *command = NULL;
        char commandStr[256];

		start_time = clock();
        switch (op.code) {
            case 1:
                command = "./search_server";
                snprintf(commandStr, sizeof(commandStr), "%s %s", command, op.name);
                break;
            case 2:
                command = "./list_server";
                strcpy(commandStr, command);
                break;
            case 3:
                command = "./load_server";
                snprintf(commandStr, sizeof(commandStr), "%s %s", command, op.url);
                break;
            case 4:
                command = "./del_server";
                snprintf(commandStr, sizeof(commandStr), "%s %s", command, op.name);
                break;
            default:
                fprintf(stderr, "Unknown operation code.\n");
                globMem->gameStatuses[index] = OP_FAILED;
                return -1;
        }
        end_time = clock();
        
        // Calculer le temps d'exécution et loguer
        time_taken = ((double)(end_time - start_time)) / CLOCKS_PER_SEC; // en secondes
        logExecutionTime(op.code, op.name, time_taken); 

        if (system(commandStr) == -1) {
            fprintf(stderr, "Execution error: %s\n", commandStr);
            if (op.code != 2) { // l'affichage des jeux disponibles n'ayant pas de paramètre ''game_name'
				globMem->gameStatuses[index] = OP_FAILED;
			} 
		}
    }

    return 0;
}

// Termine le jeu
void end() {
	//viewHistory();
	printf("\n\t[Je suis le serveur principal, qui vous dis au revoir...]\n");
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
