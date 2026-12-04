#include "init.h"
#include "server.h"
#include "launcher.h"
#include "protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>
#include <unistd.h>  // pour close


int server_socket = -1;
volatile sig_atomic_t shutdown_requested = 0;
int clientConnected = 0;
client clients[NBCLIENT];
static pthread_mutex_t client_slots_mutex = PTHREAD_MUTEX_INITIALIZER;
static int client_slot_used[NBCLIENT];

typedef struct {
    int socket;
    int index;
} ClientContext;

static ssize_t receive_client_input(int sock, char* buffer, size_t capacity) {
    uint8_t type;
    size_t length;
    int result = receive_client_message(sock, &type, buffer, capacity, &length);
    if (result <= 0) {
        return result;
    }
    if (type != 0) {
        errno = EPROTO;
        return -1;
    }
    return length == 0 ? 1 : (ssize_t)length;
}


static void release_client(int sock, int index, int reusable) {
    if (sock >= 0) {
        close(sock);
    }
    if (index < 0 || index >= NBCLIENT) {
        return;
    }

    if (globMem != NULL) {
        globMem->clients[index].sock = -1;
        if (reusable) {
            globMem->clients[index].pseudo[0] = '\0';
            memset(globMem->clients[index].code, 0, sizeof(globMem->clients[index].code));
            freeAllSessions(&globMem->clients[index]);
            for (int i = 0; i < GAMES_NB; i++) {
                globMem->clients[index].gameStatuses[i] = OP_UNAVAILABLE;
            }
        }
    }

    pthread_mutex_lock(&client_slots_mutex);
    if (clientConnected > 0) {
        clientConnected--;
    }
    if (reusable) {
        client_slot_used[index] = 0;
    }
    pthread_mutex_unlock(&client_slots_mutex);
}

static int reserve_client_slot(void) {
    pthread_mutex_lock(&client_slots_mutex);
    for (int i = 0; i < NBCLIENT; i++) {
        if (!client_slot_used[i]) {
            client_slot_used[i] = 1;
            clientConnected++;
            pthread_mutex_unlock(&client_slots_mutex);
            return i;
        }
    }
    pthread_mutex_unlock(&client_slots_mutex);
    return -1;
}
pid_t serverPids[NUM_SERVERS]; // pour garder la trace des PIDs des serveurs
int pipeFds[NUM_SERVERS][2]; // [0] pour lecture, [1] pour écriture, Permet d'envoyer des requêtes au serveur dédié




//Créer un socket server qui accepte les connexions des clients
int create_socket(int port) 
{
    int client_socket;
    struct sockaddr_in server_addr = {0}, client_addr;
    socklen_t client_addr_size = sizeof(client_addr);

    // Créer un socket
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        perror("Erreur lors de la création du socket");
        return -1;
    }

    int reuse_address = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &reuse_address, sizeof(reuse_address));

    // Configurer l'adresse du serveur
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY; // Accepter les connexions de n'importe quelle interface
    server_addr.sin_port = htons(port); // Convertir le port en format réseau

    // Lier le socket à l'adresse et au port
    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("Erreur lors de la liaison (bind)");
        close(server_socket);
        server_socket = -1;
        return -1;
    }

    // Mettre le socket en mode écoute
    if (listen(server_socket, NBCLIENT) == -1) {
        perror("Erreur lors de la mise en écoute (listen)");
        close(server_socket);
        server_socket = -1;
        return -1;
    }

    printf("Serveur en écoute sur le port %d...\n", port);

    // Accepter des connexions de client en boucle
    while (1) 
    {
        // Accepte une connexion quand on en recoit
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_addr_size);
        if (client_socket == -1) {
            if (errno == EINTR && shutdown_requested) {
                break;
            }
            if (errno == EINTR) {
                continue;
            }
            perror("Erreur lors de l'acceptation de la connexion");
            continue;
        }

        // Afficher qui c'est connecté
        printf("Connexion acceptée de %s:%d\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        ClientContext *context = malloc(sizeof(*context));
        if (context == NULL) {
            perror("Erreur d'allocation pour le client");
            close(client_socket);
            continue;
        }

        int slot = reserve_client_slot();
        if (slot < 0) {
            free(context);
            close(client_socket);
            fprintf(stderr, "Limite de %d clients atteinte.\n", NBCLIENT);
            continue;
        }
        context->socket = client_socket;
        context->index = slot;

        pthread_t client_thread;
        if (pthread_create(&client_thread, NULL, handle_client, context) != 0) {
            perror("Erreur lors de la création du thread");
            release_client(client_socket, slot, 1);
            free(context);
            continue;
        }
        pthread_detach(client_thread);
    }

    if (server_socket >= 0) {
        close(server_socket);
        server_socket = -1;
    }
    return 0;
}



// Thread pour gérer la communication avec un client
static int is_valid_url(const char *url) {
    const char *host = NULL;
    if (strncmp(url, "http://", 7) == 0) {
        host = url + 7;
    } else if (strncmp(url, "https://", 8) == 0) {
        host = url + 8;
    } else if (strncmp(url, "ftp://", 6) == 0) {
        host = url + 6;
    } else if (strncmp(url, "www.", 4) == 0) {
        host = url + 4;
    }
    return host != NULL && host[0] != '\0' && host[0] != '/' && host[0] != '?' && host[0] != '#';
}

static int parse_menu_choice(const char *input, int *choice) {
    char *end;
    errno = 0;
    long value = strtol(input, &end, 10);
    while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') {
        end++;
    }
    if (input == end || errno != 0 || *end != '\0' || value < 1 || value > 7) {
        return -1;
    }
    *choice = (int)value;
    return 0;
}

// Envoie au client le tableau récapitulatif de ses parties (mémoire partagée),
// avant les salutations de fin de session
static void send_history_to_client(int sock, client* clt) {
    if (clt == NULL || clt->session_count == 0) {
        send_client_message(sock, 2, "\nAucune partie à afficher.\n");
        return;
    }

    char buffer[BUFFER_SIZE];
    send_client_message(sock, 2, "\n\tHistorique des parties :\n");
    send_client_message(sock, 2,
        "| No. | Jeu                       | Adversaire               | Gagnant   \n"
        "--------------------------------------------------------------------------\n");
    for (int i = 0; i < clt->session_count; i++) {
        Session* session = &clt->sessions[i];
        const char* winner = "En cours";
        if (session->winner == 0) {
            winner = session->me;
        } else if (session->winner == 1) {
            winner = session->player2;
        }
        snprintf(buffer, sizeof(buffer),
                 "| %3d | %-25s | %-25s | %-10s \n",
                 i + 1, session->game, session->player2, winner);
        send_client_message(sock, 2, buffer);
    }
}

void *handle_client(void *client_socket) {
    ClientContext *context = client_socket;
    int sock = context->socket;
    int index = context->index;
    int reusable = 1;
    free(context);

    printf("Client connecté sur le socket %d\n", sock);
    globMem->clients[index].sock = sock;
    memset(globMem->clients[index].code, 0, sizeof(globMem->clients[index].code));
    freeAllSessions(&globMem->clients[index]);
    for (int i = 0; i < GAMES_NB; i++) {
        globMem->clients[index].gameStatuses[i] = OP_UNAVAILABLE;
    }

    char buffer[BUFFER_SIZE];
    if (send_client_message(sock, 2, "***Confirmation***") < 0) {
        perror("Erreur lors de l'écriture au client");
        release_client(sock, index, 1);
        return NULL;
    }

    if (receive_client_input(sock, buffer, sizeof(buffer)) <= 0) {
        release_client(sock, index, 1);
        return NULL;
    }
    if (strlen(buffer) >= sizeof(globMem->clients[index].pseudo)) {
        send_client_message(sock, 2, "Pseudo trop long (25 caractères maximum).\n");
        release_client(sock, index, 1);
        return NULL;
    }
    memcpy(globMem->clients[index].pseudo, buffer, strlen(buffer) + 1);
    printf("Reçu du client %d le pseudo : %s\n", sock, buffer);

    while (1) {
        if (send_client_message(sock, 1, getViewMenu()) < 0) {
            perror("Erreur lors de l'écriture au client");
            break;
        }

        if (receive_client_input(sock, buffer, sizeof(buffer)) <= 0) {
            break;
        }

        int code;
        if (parse_menu_choice(buffer, &code) != 0) {
            send_client_message(sock, 2, "Veuillez saisir un chiffre entre 1 et 7 !\n");
            continue;
        }
        if (code == 7) {
            send_history_to_client(sock, &globMem->clients[index]);
            send_client_message(sock, 2, "Au revoir !\n");
            break;
        }

        OpRequest request = {0};
        initRequest(code, &request, index);

        if (code == 3) {
            while (1) {
                if (send_client_message(sock, 1, "\n\tVeuillez saisir le lien de téléchargement :\n=> ") < 0 ||
                    receive_client_input(sock, buffer, sizeof(buffer)) <= 0) {
                    goto client_done;
                }
                if (strlen(buffer) < sizeof(request.url) && is_valid_url(buffer)) {
                    memcpy(request.url, buffer, strlen(buffer) + 1);
                    break;
                }

                if (send_client_message(sock, 1,
                    "URL incorrecte. Tapez 'u' pour réessayer ou 'm' pour revenir au menu :\n=> ") < 0 ||
                    receive_client_input(sock, buffer, sizeof(buffer)) <= 0) {
                    goto client_done;
                }
                if (buffer[0] == 'm' || buffer[0] == 'M') {
                    goto next_prompt;
                }
            }
        } else if (code == 1 || code == 4 || code == 5 || code == 6) {
            if (send_client_message(sock, 1, "\n\tVeuillez saisir le nom du jeu :\n=> ") < 0 ||
                receive_client_input(sock, buffer, sizeof(buffer)) <= 0) {
                goto client_done;
            }
            if (strlen(buffer) >= sizeof(request.name)) {
                send_client_message(sock, 2, "Nom de jeu trop long (24 caractères maximum).\n");
                continue;
            }
            memcpy(request.name, buffer, strlen(buffer) + 1);

            if (code == 5 || code == 6) {
                int game_index = getGameIndex(request.name);
                if (game_index < 0) {
                    send_client_message(sock, 2, "Ce jeu ne figure pas dans notre base de données.\n");
                    continue;
                }
                if (globMem->clients[index].gameStatuses[game_index] != OP_READY) {
                    char prompt[BUFFER_SIZE];
                    snprintf(prompt, sizeof(prompt),
                        "Le jeu %s n'a pas encore été téléchargé. Voulez-vous le télécharger ? o/n\n=> ",
                        request.name);
                    if (send_client_message(sock, 1, prompt) < 0 ||
                        receive_client_input(sock, buffer, sizeof(buffer)) <= 0) {
                        goto client_done;
                    }
                    if (buffer[0] != 'o' && buffer[0] != 'O') {
                        send_client_message(sock, 2, "Dans ce cas, choisissez autre chose.\n");
                        continue;
                    }
                    if (markGameDownloaded(&globMem->clients[index], game_index,
                                          &globMem->games[game_index]) != 0) {
                        send_client_message(sock, 2, "Impossible de télécharger ce jeu.\n");
                        continue;
                    }
                    send_client_message(sock, 2, "Téléchargement rapide terminé.\n");
                }
            }
        }

        if (executeRequest(request) != 0) {
            reusable = 0;
            break;
        }
next_prompt:
        continue;
    }

client_done:
    release_client(sock, index, reusable);
    return NULL;
}


// Fonction pour initialiser les pipes pour un client
void initializePipesForClient(int client_index) 
{
    for (int i = 0; i < NUM_SERVERS; i++) 
    {
        // Créer un pipe pour ce serveur
        if (pipe(globMem->clients[client_index].pipeFds[i]) == -1) {
            perror("Erreur lors de la création du pipe");
            exit(EXIT_FAILURE); // Sortir en cas d'erreur
        }
    }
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

    // Initialiser les pipes spécifique à chaque client pour la communication avec les serveur dédiés
    for (int i = 0; i < NBCLIENT;i++)
    {
        // Initialiser les pipes pour le client
        initializePipesForClient(i);
    }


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
    if (request == NULL) {
        return;
    }
    memset(request, 0, sizeof(*request));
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
// Renvoie la lettre de base (minuscule) du prochain caractère : casse
// ignorée et accents français assimilés (é -> e, à -> a, ç -> c...).
// Les lettres accentées occupent deux octets en UTF-8 : *cursor avance d'autant.
static char foldNext(const char** cursor) {
    if ((unsigned char)**cursor == 0xC3 && (*cursor)[1] != '\0') {
        char folded = '\0';
        switch ((unsigned char)(*cursor)[1]) {
            case 0x80: case 0x81: case 0x82: case 0x83: case 0x84: case 0x85:
            case 0xA0: case 0xA1: case 0xA2: case 0xA3: case 0xA4: case 0xA5:
                folded = 'a'; break;
            case 0x87: case 0xA7: folded = 'c'; break;
            case 0x88: case 0x89: case 0x8A: case 0x8B:
            case 0xA8: case 0xA9: case 0xAA: case 0xAB:
                folded = 'e'; break;
            case 0x8C: case 0x8D: case 0x8E: case 0x8F:
            case 0xAC: case 0xAD: case 0xAE: case 0xAF:
                folded = 'i'; break;
            case 0x91: case 0xB1: folded = 'n'; break;
            case 0x92: case 0x93: case 0x94: case 0x95: case 0x96:
            case 0xB2: case 0xB3: case 0xB4: case 0xB5: case 0xB6:
                folded = 'o'; break;
            case 0x99: case 0x9A: case 0x9B: case 0x9C:
            case 0xB9: case 0xBA: case 0xBB: case 0xBC:
                folded = 'u'; break;
            case 0x9D: case 0xBD: case 0xBF: folded = 'y'; break;
            default: break;
        }
        if (folded != '\0') {
            *cursor += 2;
            return folded;
        }
    }
    char current = **cursor;
    (*cursor)++;
    return (char)tolower((unsigned char)current);
}

// Correspondance exacte : casse et accents ignorés
static int matchIgnoreCase(const char* a, const char* b) {
    while (*a != '\0' && *b != '\0') {
        if (foldNext(&a) != foldNext(&b)) {
            return 0;
        }
    }
    return *a == '\0' && *b == '\0';
}


// Vrai si b (le nom cherché) est un préfixe de a (casse et accents ignorés) :
// a peut continuer après b ; sert à la correspondance partielle
static int matchPrefixIgnoreCase(const char* a, const char* b) {
    while (*b != '\0') {
        if (*a == '\0' || foldNext(&a) != foldNext(&b)) {
            return 0;
        }
    }
    return 1;
}

// Renvoie l'indice du jeu correspondant au nom : correspondance exacte (casse
// ignorée) prioritaire, à défaut correspondance partielle (sous-chaîne).
int getGameIndex(char* name) {
    if (name == NULL || name[0] == '\0' || globMem == NULL) {
        return -1;
    }
    int partial = -1;
    for (int i = 0; i < GAMES_NB; i++) {
        if (globMem->games[i].name[0] == '\0') {
            continue;
        }
        if (matchIgnoreCase(globMem->games[i].name, name)) {
            return i; // correspondance exacte, casse ignorée
        }
        if (partial < 0) {
            for (const char* cursor = globMem->games[i].name; *cursor != '\0'; cursor++) {
                if (matchPrefixIgnoreCase(cursor, name)) {
                    partial = i; // première correspondance partielle retenue
                    break;
                }
            }
        }
    }
    return partial;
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



// Journalisation des temps d'exécution (en format CSV)
void logExecutionTime(int operationCode, const char *gameName, double timeTaken) {
    static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&log_mutex);

    FILE *logFile = fopen("execution_times.csv", "a+");
    if (logFile == NULL) {
        pthread_mutex_unlock(&log_mutex);
        perror("Erreur lors de l'ouverture du fichier de log");
        return;
    }

    fseek(logFile, 0, SEEK_END);
    if (ftell(logFile) == 0) {
        fprintf(logFile, "Date,Operation Code,Game Name,Execution Time (seconds)\n");
    }

    time_t now = time(NULL);
    struct tm local_time;
    char time_string[32];
    if (localtime_r(&now, &local_time) == NULL ||
        strftime(time_string, sizeof(time_string), "%Y-%m-%d %H:%M:%S", &local_time) == 0) {
        snprintf(time_string, sizeof(time_string), "unknown");
    }

    fprintf(logFile, "%s,%d,\"", time_string, operationCode);
    if (gameName != NULL) {
        for (const char *character = gameName; *character != '\0'; character++) {
            if (*character == '\"') {
                fputc('\"', logFile);
            }
            fputc(*character, logFile);
        }
    }
    fprintf(logFile, "\",%.6f\n", timeTaken);

    fclose(logFile);
    pthread_mutex_unlock(&log_mutex);
}



// Fonction pour envoyer un message depuis un serveur dédié au serveur principale afin qu'il puisse le relayer au bon client
int sendToMainServer(client *clt, const char *message, int numServer) 
{
    if (clt == NULL || message == NULL || numServer < 0 || numServer >= NUM_SERVERS) {
        errno = EINVAL;
        return -1;
    }

    int fileDescriptor = clt->pipeFds[numServer][1];
    if (fileDescriptor < 0) {
        errno = EBADF;
        return -1;
    }
    return write_frame(fileDescriptor, message, strlen(message) + 1);
}



// Exécute la demande d'opération passée en paramètre
int executeRequest(OpRequest op) {
    int index = op.code-1;
    int index_client = op.index_client;

    if (index < 0 || index >= NUM_SERVERS || index_client < 0 || index_client >= NBCLIENT || globMem == NULL) {
        fprintf(stderr, "Requête invalide (opération %d, client %d)\n", op.code, index_client);
        return -1;
    }
    
    struct timespec start_time, end_time;
    double time_taken;
    clock_gettime(CLOCK_MONOTONIC, &start_time);

    // Écrire la requête dans le pipe correspondant au bon client et au bon serveur dédié
    if (write_full(pipeFds[index][1], &op, sizeof(OpRequest)) < 0)
    {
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
        size_t messageLength;
        int frameResult = read_frame(pipeClient, buffer, sizeof(buffer), &messageLength);
        if (frameResult <= 0) {
            if (frameResult < 0) {
                perror("Erreur lors de la lecture dans le pipe");
            }
            return -1;
        }
        bytesRead = (ssize_t)messageLength;
        if (messageLength == sizeof(buffer)) {
            if (buffer[messageLength - 1] != '\0') {
                errno = EMSGSIZE;
                return -1;
            }
        } else {
            buffer[messageLength] = '\0';
        }



        // Vérifier si le message est "fin"
        /*if (buffer[0] = 'f' && buffer[1] = 'i')
        {
            printf("Fin probable");
        }*/

        if (strcmp(buffer, "fin") == 0)
        {
            printf("Message de fin de l'opération recu par le serveur principale\n");
            break; // Si oui sortir de la boucle
        }
        // Sinon si le message est "entrer"
        else if (strcmp(buffer, "entrer") == 0) 
        {
            // On demande au client de taper entrer
            if (send_client_message(sock, 1, "Appuyez sur 'Entrée' pour connaître le résultat.") < 0)
            {
                perror("Erreur lors de l'écriture au client");
                return -1;
            }

            // Attendre que le client réagissent et tape entrer
            bytesRead = receive_client_input(sock, buffer, sizeof(buffer));
            if (bytesRead <= 0) {
                return -1;
            }
        }
        else
        {
            // Sinon on envoie simplement le message au client
            const char *payload = buffer[0] == '-' ? buffer + 1 : buffer;
            if (send_client_message(sock, 2, payload) < 0)
            {
                perror("Erreur lors de l'écriture au client");
                return -1;
            }
        }

        // Ensuite répondre par "o" au serveur dédié pour lui dire de continuer l'opération
        /*pipeClient = globMem->clients[index_client].pipeFds[index][1];
        ssize_t bytesWritten = write(pipeClient, "o", 1);
        if (bytesWritten != 1) {
            perror("Erreur lors de l'écriture dans le pipe du client");
            return -1;
        }*/
        //sleep(0.1);
    }

    // Après que le message de fin de l'opération est été recu
    clock_gettime(CLOCK_MONOTONIC, &end_time);
    time_taken = (double)(end_time.tv_sec - start_time.tv_sec) +
                 (double)(end_time.tv_nsec - start_time.tv_nsec) / 1000000000.0;
    logExecutionTime(op.code, op.name, time_taken); 

    return 0;
}






// Arrête les serveurs spécialisés
void stopServers() {
    for (int i = 0; i < NUM_SERVERS; i++) {
        if (serverPids[i] > 0) {
            kill(serverPids[i], SIGTERM);
        }
    }
    for (int i = 0; i < NUM_SERVERS; i++) {
        if (serverPids[i] > 0) {
            while (waitpid(serverPids[i], NULL, 0) < 0 && errno == EINTR) {
            }
            serverPids[i] = -1;
        }
    }
}

// Termine le jeu
void end() 
{
	//viewHistory();
    printf("\n\t[Je suis le serveur principal, qui vous dis au revoir...]\n");
    printf("\tÀ BIENTÔT !\n\n");
    if (server_socket >= 0) {
        close(server_socket);
        server_socket = -1;
    }
    quit();
    stopServers();
    clean();
}


// Simule la barre de chargement
void printDownloadProgress(client *clt, int numServeur) 
{
    int durationTotal = 10; // durée en secondes : 10, comme exigé par le cahier des charges
    int steps = 50; // pas à afficher pour la barre
    int durationStep = durationTotal * 1000000 / steps; // durée d'un pas en microsecondes


    sendToMainServer(clt, "-\t[", numServeur); // Ajouter le crochet de début
    for (int i = 0; i <= steps; i++) 
    {
        sendToMainServer(clt, "-#", numServeur); // Envoyer la barre mise à jour au client
        usleep(durationStep); // Temporisation entre les étapes
    }
    sendToMainServer(clt, "-]\n", numServeur); 
}



// Simule le téléchargement d'un jeu et son enregistrement en tant que téléchargé, à partir de
// son index
// Renvoie -1 si erreur, 0 si tout s'est bien passé
int downloadingGame(int index, char* newGame, int client_index, int numServer) {
    if (globMem == NULL || newGame == NULL || index < 0 || index >= GAMES_NB ||
        client_index < 0 || client_index >= NBCLIENT || numServer < 0 || numServer >= NUM_SERVERS ||
        globMem->games[index].name[0] == '\0') {
        errno = EINVAL;
        return -1;
    }

    client *clt = &globMem->clients[client_index];
    if (markGameDownloaded(clt, index, &globMem->games[index]) != 0) {
        return -1;
    }

    printDownloadProgress(clt, numServer);
    char message[BUFFER_SIZE];
    snprintf(message, sizeof(message), "-%s (%.2f MiO) téléchargé avec succès.\n",
             newGame, globMem->games[index].size);
    sendToMainServer(clt, message, numServer);
    fflush(stdout);
    return 0;
}

