#include "init.h"
#include "server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>
#include <unistd.h>  // pour close


int server_socket;
int clientConnected = 0;
client clients[NBCLIENT];
int gamesDownloaded = 0;

pid_t serverPids[NUM_SERVERS]; // pour garder la trace des PIDs des serveurs
int pipeFds[NUM_SERVERS][2]; // [0] pour lecture, [1] pour écriture, Permet d'envoyer des requêtes au serveur dédié




//Créer un socket server qui accepte les connexions des clients
int create_socket(int port) 
{
    int client_socket;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_size = sizeof(client_addr);

    // Créer un socket
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        perror("Erreur lors de la création du socket");
        exit(EXIT_FAILURE);
    }

    // Configurer l'adresse du serveur
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY; // Accepter les connexions de n'importe quelle interface
    server_addr.sin_port = htons(port); // Convertir le port en format réseau

    // Lier le socket à l'adresse et au port
    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("Erreur lors de la liaison (bind)");
        close(server_socket);
        exit(EXIT_FAILURE);
    }

    // Mettre le socket en mode écoute
    if (listen(server_socket, NBCLIENT) == -1) {
        perror("Erreur lors de la mise en écoute (listen)");
        close(server_socket);
        exit(EXIT_FAILURE);
    }

    printf("Serveur en écoute sur le port %d...\n", port);

    // Accepter des connexions de client en boucle
    while (1) 
    {
        // Accepte une connexion quand on en recoit
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_addr_size);
        if (client_socket == -1) 
        {
            perror("Erreur lors de l'acceptation de la connexion");
            continue;
        }

        // Afficher qui c'est connecté
        printf("Connexion acceptée de %s:%d\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        // Créer un thread pour gérer le client
        pthread_t client_thread;
        int sock = client_socket;
        if (pthread_create(&client_thread, NULL, handle_client, (void *)&sock) != 0) 
        {

            perror("Erreur lors de la création du thread");
            close(client_socket);
            continue;
        }
    }

    close(server_socket); // Fermer le socket du serveur
    return 0;
}



// Thread pour gérer la communication avec un client
void *handle_client(void *client_socket) 
{
    // Stockage des infos du nouveau client
    clientConnected++;
    int index = clientConnected-1;
    // On cast le numéro de socket du nouveau client
    int sock = *(int *)client_socket;
    printf("Client connecté sur le socket %d\n", sock);
    globMem->clients[index].sock = sock; 

    // Initialiser les pipes pour ce client
    initializePipesForClient(index);

    // Initialisation des codes et des statuts du client
    memset(globMem->clients[index].code, 0, sizeof(globMem->clients[index].code)); // Initialise les codes à NULL
    for (int i = 0; i < GAMES_NB; i++) {
        globMem->clients[index].gameStatuses[i] = OP_UNAVAILABLE; // Initialise les statuts à OP_UNAVAILABLE
    }




    char buffer[BUFFER_SIZE]; // Structure pour envoyer des réponses
    ssize_t bytesRead;


    // Envoyer un message de confirmation
    strncpy(buffer, "***Confirmation***", sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';
    if (send(sock, buffer, strlen(buffer), 0) < 0) 
    {
        perror("Erreur lors de l'écriture au client");
        return NULL;
    }
    printf("Message de confirmation envoyé\n");

    // Attendre le pseudo envoyé par le client
    bytesRead = recv(sock, buffer, BUFFER_SIZE - 1, 0); // BUFFER_SIZE - 1 pour laisser de la place pour '\0'
    if (bytesRead > 0) 
    {
        buffer[bytesRead] = '\0'; // Assurer une chaîne terminée
        snprintf(globMem->clients[index].pseudo, sizeof(globMem->clients[index].pseudo), "%s", buffer);
        printf("Reçu du client %d le pseudo : %s\n", sock, buffer);
    }
    else if (bytesRead == 0) 
    {
        printf("Le client %d a fermé la connexion.\n", sock);
    }
    else 
    {
        perror("Erreur lors de la réception du pseudo");
    }



    int code; // Code des requêtes
    // Communique avec le client jusqu'à ce qu'il se déconnecte
    prompt:
    while (1) 
    {
        
        // Charger le menu dans le buffer
        buffer[0] = 1; // code de la réponse
        strncpy(buffer + 1, getViewMenu(), sizeof(buffer) - 2);
        buffer[sizeof(buffer) - 1] = '\0';

        // Envoyer le menu au client
        if (send(sock, buffer, (1 + strlen(buffer + 1)), 0) < 0) 
        {
            perror("Erreur lors de l'écriture au client");
            break;
        }

        // Lire la réponse du client (qui doit être une requête entre 1 et 7)
        if ((bytesRead = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0)
        {
                buffer[bytesRead] = '\0';
                printf("Reçu du client %d la requête: %s\n", sock, buffer);
        }
        else if (bytesRead == 0)
        {
            printf("Client déconnecté sur le socket %d\n", sock);
        }   
        else if (bytesRead < 0) 
        {
            perror("Erreur de lecture depuis le client");
        }

        code = atoi(buffer);

        // Si on décide de quitter
        if (code == 7)
        {
            end();
            return NULL;
        }

        // Initialisation de la demande
        char* name = malloc(25 * sizeof(char));
        char* url = calloc(200, sizeof(char));
        OpRequest request;
        initRequest(code, &request, index); // Dans tous les cas, il faut passer le code de l'opération

        // Vérifications
        if (!(code >=0 && code <=7)) 
        {
            buffer[0] = 2; // Code du message
            snprintf(buffer + 1, sizeof(buffer) - 1, "\tVeuillez saisir un chiffre entre 1 et 7 !\n=> ");
            if (send(sock, buffer, (1 + strlen(buffer + 1)), 0) < 0) 
            {
                perror("Erreur lors de l'écriture au client");
                return NULL;
            }
            free(name);
            free(url);
            goto prompt;
        } 
        else if (code == 3)
        {
                fetch_url: ;
                char url [256];
                // Demander au client de saisir un url
                buffer[0] = 1; // Code du message
                snprintf(buffer + 1, sizeof(buffer) - 1, "\n\tVeuillez saisir le lien de téléchargement :\n=> ");
                if (send(sock, buffer, (1 + strlen(buffer + 1)), 0) < 0) 
                {
                    perror("Erreur lors de l'écriture au client");
                    return NULL;
                }

                // Recevoir l'url saisie
                if ((bytesRead = recv(sock, url, sizeof(url) - 1, 0)) > 0)
                {
                        buffer[bytesRead] = '\0';
                }
                else if (bytesRead == 0)
                {
                    printf("Client déconnecté sur le socket %d\n", sock);
                }   
                else if (bytesRead < 0) 
                {
                    perror("Erreur de lecture depuis le client");
                }

                // Vérifier l'URL (a minima dans cette version)
                if (strncmp(url, "http://", 7) != 0 && strncmp(url, "https://", 8) != 0 && strncmp(url, "www.", 4) != 0 && strncmp(url, "ftp://", 6) != 0) 
                {
                        char c = 'u';
                        // Demander au client de saisir un charactère 'u' ou 'm'
                        buffer[0] = 1; // Code du message
                        snprintf(buffer + 1, sizeof(buffer) - 1, "\tURL incorrect. Pour saisir un nouveau URL, tapez 'u' ; si vous renoncez, taper 'm' pour retourner dans le menu :\n=> ");
                        if (send(sock, buffer, (1 + strlen(buffer + 1)), 0) < 0) 
                        {
                            perror("Erreur lors de l'écriture au client");
                            return NULL;
                        }

                        // Recevoir le charactère saisie
                        if ((bytesRead = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0)
                        {
                                c = buffer[0];
                        }
                        else if (bytesRead == 0)
                        {
                            printf("Client déconnecté sur le socket %d\n", sock);
                        }   
                        else if (bytesRead < 0) 
                        {
                            perror("Erreur de lecture depuis le client");
                        }

                        if(c == 'm' || c == 'M') 
                        {
                                goto prompt;
                        } else {
                                goto fetch_url;
                        }
                } 
                else 
                {
                        strncpy(request.url, url, sizeof(request.url) - 1);
                        request.url[sizeof(request.url) - 1] = '\0';
                }
        } 
        else if (code == 1 || code == 4 || code == 5 || code == 6) 
        { 
            // Pour la plupart des actions, on a besoin du nom du jeu

            // Demander au client de saisir un nom de jeu
            buffer[0] = 1; // Code du message
            snprintf(buffer + 1, sizeof(buffer) - 1, "\n\tVeuillez saisir le nom du jeu :\n=> ");
            if (send(sock, buffer, (1 + strlen(buffer + 1)), 0) < 0) 
            {
                perror("Erreur lors de l'écriture au client");
                break;
            }

            // Lire le nom saisie par le client
            if ((bytesRead = recv(sock, name, sizeof(name) - 1, 0)) > 0)
            {
                    buffer[bytesRead] = '\0';
            }
            else if (bytesRead == 0)
            {
                printf("Client déconnecté sur le socket %d\n", sock);
            }   
            else if (bytesRead < 0) 
            {
                perror("Erreur de lecture depuis le client");
            }


            // Vérification lier au nom du jeu
            snprintf(request.name, sizeof(request.name), "%s", name);
            if (code == 5 || code == 6) 
            { 
                // S'il faut lancer le jeu, s'assurer qu'il a été téléchargé
                int index = getGameIndex(name);
                if (globMem->clients[index].code[index] == NULL) 
                {
                    // Demander au client s'il veut télécharger le jeu
                    buffer[0] = 1; // Code du message
                    snprintf(buffer + 1, sizeof(buffer) - 1, "\tLe jeu %s n'a pas encore été téléchargé et ne peut pas être lancé.\n\tVoulez-vous le télécharger ? o/n\n=> ", name);
                    if (send(sock, buffer, (1 + strlen(buffer + 1)), 0) < 0) 
                    {
                        perror("Erreur lors de l'écriture au client");
                        return NULL;
                    }

                    // Recevoir sa réponse (oui ou non)
                    char resp = 'n';
                    if ((bytesRead = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0)
                    {
                            resp = buffer[0];
                    }
                    else if (bytesRead == 0)
                    {
                        printf("Client déconnecté sur le socket %d\n", sock);
                    }   
                    else if (bytesRead < 0) 
                    {
                        perror("Erreur de lecture depuis le client");
                    }

                    if(resp == 'o' || resp == 'O') 
                    {
                            // Informer le client que le jeu vas être télécharger
                            buffer[0] = 2; // Code du message
                            snprintf(buffer + 1, sizeof(buffer) - 1, "\tTéléchargement rapide...\n");
                            if (send(sock, buffer, (1 + strlen(buffer + 1)), 0) < 0) 
                            {
                                perror("Erreur lors de l'écriture au client");
                                return NULL;
                            }
                            // Télécharger le jeu
                            if (downloadingGame(index, name, index) != 0) {
                                return NULL;
                            } else {
                                goto execution;
                            }
                    } 
                    else 
                    {
                            // Demander au client de choisir autre chose
                            buffer[0] = 2; // Code du message
                            snprintf(buffer + 1, sizeof(buffer) - 1, "\tDans ce cas, choisissez autre chose.\n");
                            if (send(sock, buffer, (1 + strlen(buffer + 1)), 0) < 0) 
                            {
                                perror("Erreur lors de l'écriture au client");
                                return NULL;
                            }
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
        if(executeRequest(request) == 0) 
        {
            goto prompt;
        }
    }

    close(sock);
    pthread_exit(NULL);
}




// Fonction pour initialiser les pipes pour un client
void initializePipesForClient(int client_index) {
    for (int i = 0; i < NUM_SERVERS; i++) 
    {
        // Créer un pipe pour ce serveur
        if (pipe(globMem->clients[client_index].pipeFds[i]) == -1) {
            perror("Erreur lors de la création du pipe");
            exit(EXIT_FAILURE); // Sortir en cas d'erreur
        }
    }
    printf("Pipe de communication créé pour le client\n");
}



// Fonction pour envoyer un message depuis un serveur dédié au serveur principale afin qu'il puisse le relayer au bon client
int sendToMainServer(client *clt, const char *message, int numServer) 
{
    // Vérifier si le descripteur de fichier est valide
    int fileDescriptor =  clt->pipeFds[numServer][1];
    if (clt->pipeFds[numServer][1] == -1) {
        perror("Le descripteur de fichier pour l'écriture est invalide");
        return -1;
    }

    // Écrire dans le pipe de l'écriture du client
    if (write(fileDescriptor, message, strlen(message) + 1) == -1) {
        perror("Erreur lors de l'écriture dans le pipe du client");
        return -1;
    }

    // Vérifier si le message est "fin", et si c'est le cas, terminer immédiatement
    if (strcmp(message, "fin") == 0) {
        return 0;
    }

    // Sinon attendre la réponse dans le pipe de lecture du client afin de s'assurer que le serveur principal a reçu le message
    char response[1];
    int bytesRead = read(clt->pipeFds[0][0], response, sizeof(response));
    if (bytesRead == -1) {
        perror("Erreur lors de la lecture dans le pipe du client");
        return -1;
    } else if (bytesRead == 0) {
        printf("Aucune réponse du client.\n");
        return -1;
    }

    return 0;
}



// Lance les serveurs au début de la session
void launchServers() {
    char shmid_str[10];
    snprintf(shmid_str, sizeof(shmid_str), "%d", shmid);
    setenv("SHM_ID", shmid_str, 1); // crée une variable d'environnement pour la mémoire partagée

    const char *serverCommands[NUM_SERVERS] = {
        "./search_server",
        "./list_server",
        "./load_server",
        "./del_server",
        "./play_solo_server",
        "./play_combat_server"
    };

    for (int i = 0; i < NUM_SERVERS; i++) 
    {
		// Un pipe sera créé pour chaque serveur spécialisé
        if (pipe(pipeFds[i]) == -1) 
        {
            perror("Échec de la création du pipe");
            exit(EXIT_FAILURE);
        }

        serverPids[i] = fork();
        if (serverPids[i] < 0) 
        {
            perror("Échec du fork");
            exit(EXIT_FAILURE);
        } 
        else if (serverPids[i] == 0) 
        {
             // Processus fils, serveur
            close(pipeFds[i][1]); // Fermer l'extrémité d'écriture
            
            if (dup2(pipeFds[i][0], STDIN_FILENO) == -1) 
            {
                perror("Erreur de redirection de l'entrée standard");
                exit(EXIT_FAILURE);
            }
            close(pipeFds[i][0]); // On peut fermer l'original de l'extrémité de lecture, maintenant qu'il a été dupliqué

            char *args[] = { (char *)serverCommands[i], NULL };
            execv(args[0], args);
            perror("Erreur de lancement du serveur");
            exit(EXIT_FAILURE);
        } 
        else 
        { 
            // Processus principal
            close(pipeFds[i][0]); // Fermer l'extrémité de lecture
            printf("\t[Serveur de code %d lancé avec PID : %d]\n", i + 1, serverPids[i]);
        }
    }
}






// Initialise la requête avec le code, les autres champs restant vierges
void initRequest(int code, OpRequest* request, int index_client) 
{
    if (code < 1 || code > 6) 
    { 
        // vérifier la validité du code
        fprintf(stderr, "Code d'opération non valide: %d\n", code);
        return;
    }
    request->index_client = index_client; 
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
void viewMenu() 
{
	printf("\n1 - Rechercher un jeu\n");
    printf("2 - Afficher tous les jeux disponibles\n");
    printf("3 - Télécharger un nouveau jeu\n");
    printf("4 - Effacer un jeu téléchargé\n");
    printf("5 - Lancer un jeu en solo\n");
    printf("6 - Lancer un jeu en mode combat\n");
    printf("7 - Quitter\n\t");
}

// Renvoie les lignes du menu sous forme de chaîne de caractères
const char* getViewMenu() 
{
    static char menu[256]; // Utilisation d'une variable statique pour conserver les données après le retour
    snprintf(menu, sizeof(menu),
        "\n1 - Rechercher un jeu\n"
        "2 - Afficher tous les jeux disponibles\n"
        "3 - Télécharger un nouveau jeu\n"
        "4 - Effacer un jeu téléchargé\n"
        "5 - Lancer un jeu en solo\n"
        "6 - Lancer un jeu en mode combat\n"
        "7 - Quitter\n\t"
    );
    return menu;
}

// Menu des opérations
/*
void menu() 
{
    int code;
    char codeStr[2]; // pour un chiffre de 1 à 7 + '\0'
    viewMenu();
    
    prompt:
	while(1) 
    {
		// Lecture du code comme une chaîne, assurer de ne pas dépasser la taille de codeStr
		scanf("%1s", codeStr); // déconseillé mais...
		//if (fgets(codeStr, sizeof(codeStr), stdin) == NULL) {
		//	continue;
		//}
		code = atoi(codeStr);

		// Si on décide de quitter
		if (code == 7)
        {
			 end();
			 return;
		}

		// Initialisation de la demande
		char* name = malloc(25 * sizeof(char));
		char* url = calloc(200, sizeof(char));
		OpRequest request;
		initRequest(code, &request); // Dans tous les cas, il faut passer le code de l'opération

		// Vérifications
		if (!(code >=0 && code <=7)) 
        {
				printf("\tVeuillez saisir un chiffre entre 1 et 7 !\n=> ");
				free(name);
				free(url);
		} 
        else if (code == 3)
        {
				fetch_url:
				printf("\n\tVeuillez saisir le lien de téléchargement :\n=> ");
				char url [256];
				scanf("%s", url);
				// Vérifier l'URL (a minima dans cette version)
				if (strncmp(url, "http://", 7) != 0 && strncmp(url, "https://", 8) != 0 && strncmp(url, "www.", 4) != 0 && strncmp(url, "ftp://", 6) != 0) 
                {
						char c;
						printf("\tURL incorrect. Pour saisir un nouveau URL, tapez 'u' ; si vous renoncez, taper 'm' pour retourner dans le menu :\n=> ");
						while (getchar() != '\n'); // consomme jusqu'à la fin de la ligne
						scanf("%c", &c);
						if(c == 'm' || c == 'M') 
                        {
								goto prompt;
						} else {
								goto fetch_url;
						}
				} 
                else 
                {
						strncpy(request.url, url, sizeof(request.url) - 1);
						request.url[sizeof(request.url) - 1] = '\0';
				}
        } 
        else if (code == 1 || code == 4 || code == 5 || code == 6) 
        { 
            // Pour la plupart des actions, on a besoin du nom du jeu
            printf("\n\tVeuillez saisir le nom du jeu :\n=> ");
            scanf("%s", name);
            snprintf(request.name, sizeof(request.name), "%s", name);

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
        if(executeRequest(request) == 0) 
        {
            goto prompt;
        }
	}
}
*/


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
    int index = op.code-1;
    int index_client = op.index_client;

    if (index < 0 || index >= NUM_SERVERS) {
        fprintf(stderr, "Code d'opération inconnu : %d\n", op.code);
        return -1;
    }
    
    // Variables pour le chronométrage
	clock_t start_time, end_time;
    double time_taken;
    
    start_time = clock();

    // Écrire la requête dans le pipe correspondant au bon client et au bon serveur dédié
    ssize_t res = write(pipeFds[index][1], &op, sizeof(OpRequest));
    if (res != sizeof(OpRequest)) {
        perror("Erreur lors de l'écriture dans le pipe");
        return -1;
    }



    // Lire les message du serveur dédié dans le pipe du client correspondant en boucle
    char buffer[BUFFER_SIZE]; 
    ssize_t bytesRead;
    int sock = globMem->clients[index_client].sock;
    while (1)
    {
        int pipeClient = globMem->clients[index_client].pipeFds[index][0];
        bytesRead = read(pipeClient, buffer, sizeof(buffer) - 1);
        if (bytesRead < 0) {
            perror("Erreur lors de la lecture dans le pipe");
            return -1;
        }

        buffer[bytesRead] = '\0';

        // Vérifier si le message est "fin"
        if (strcmp(buffer, "fin") == 0) 
        {
            break; // Si oui sortir de la boucle
        }
        // Sinon si le message est "entrer"
        else if (strcmp(buffer, "entrer") == 0) 
        {
            // On demande au client de taper entrer
            buffer[0] = 1; // Code du message (réponse attendu)
            snprintf(buffer + 1, sizeof(buffer) - 1, "Appuyez sur 'Entrée' pour connaître le résultat.");
            if (send(sock, buffer, (1 + strlen(buffer + 1)), 0) < 0) 
            {
                perror("Erreur lors de l'écriture au client");
                return -1;
            }

            // Attendre que le client réagissent et tape entrer
            if ((bytesRead = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0)
            {
                    buffer[bytesRead] = '\0';
            } 
            else if (bytesRead < 0) 
            {
                perror("Erreur de lecture depuis le client");
            }
        }
        else
        {
            // Sinon on envoie simplement le message au client
            buffer[0] = 2; // Code du message (pas de réponse attendu)
            if (send(sock, buffer, (1 + strlen(buffer + 1)), 0) < 0) 
            {
                perror("Erreur lors de l'écriture au client");
                return -1;
            }
        }

        // Ensuite répondre par "o" au serveur dédié pour lui dire de continuer l'opération
        ssize_t bytesWritten = write(pipeFds[index_client][1], "o", 1);
        if (bytesWritten != 1) {
            perror("Erreur lors de l'écriture dans le pipe du client");
            return -1;
        }
    }

    // Après que le message de fin de l'opération est été recu
    end_time = clock();
    
    // Calculer le temps d'exécution et loguer
    time_taken = ((double)(end_time - start_time)) / CLOCKS_PER_SEC; // en secondes
    logExecutionTime(op.code, op.name, time_taken); 

    return 0;
}






// Arrête les serveurs spécialisés
void stopServers() {
	for (int i = 0; i < NUM_SERVERS; i++) {
        kill(serverPids[i], SIGTERM);
    }
}

// Termine le jeu
void end() {
	//viewHistory();
	printf("\n\t[Je suis le serveur principal, qui vous dis au revoir...]\n");
	printf("\tÀ BIENTÔT !\n\n");
	quit();
	stopServers();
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
int downloadingGame(int index, char* newGame, int client_index) {
	//free(globMem->clients[client_index].code[index]); // par précaution
    int sizeInInt = (int)globMem->games[index].size; // récupérer la taille du jeu
    globMem->clients[client_index].code[index] = malloc(sizeInInt + 1);
    if (globMem->clients[client_index].code[index] != NULL) 
    { 
        //Si l'allocation a réussi...
        // ..modifier le statut du jeu téléchargé
        globMem->clients[client_index].gameStatuses[index] = OP_READY;
        // ..remplir code avec '*' selon la taille en Mo
        for (int j = 0; j < sizeInInt; j++)
        {
            globMem->clients[client_index].code[index][j] = '*';
        }
        globMem->clients[client_index].code[index][sizeInInt] = '\0';
        // ..afficher la barre de téléchargement
        printDownloadProgress();
        printf("\t%s (%.2f MiO) téléchargé avec succès.\n", newGame, globMem->games[index].size);
        return 0;
	} 
    else 
    {
        printf("Erreur : problème d'allocation");
        return -1;
    }
}
