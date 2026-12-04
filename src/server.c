#include "init.h"
#include "input.h"
#include "launcher.h"
#include "server.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

// Lecture d'une ligne bornée ; 1 si une ligne a été lue, 0 sur EOF, -1 si trop longue, -2 sur erreur
static int readInputLine(char* buffer, size_t capacity) {
    if (fgets(buffer, (int)capacity, stdin) == NULL) {
        return feof(stdin) ? 0 : -2;
    }

    size_t length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[--length] = '\0';
    } else if (!feof(stdin)) {
        int character;
        while ((character = getchar()) != '\n' && character != EOF) {
        }
        return -1;
    }
    if (length > 0 && buffer[length - 1] == '\r') {
        buffer[length - 1] = '\0';
    }
    return 1;
}

static void trimWhitespace(char* text) {
    char* start = text;
    while (*start == ' ' || *start == '\t') {
        start++;
    }
    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }
    size_t length = strlen(text);
    while (length > 0 && (text[length - 1] == ' ' || text[length - 1] == '\t')) {
        text[--length] = '\0';
    }
}

// Initialise la requête avec le code, les autres champs restant vierges
void initRequest(int code, OpRequest* request) {
    if (request == NULL) {
        return;
    }
    memset(request, 0, sizeof(*request));
    if (code < 1 || code > 6) { // vérifier la validité du code
        fprintf(stderr, "Code d'opération non valide : %d\n", code);
        return;
    }
    request->code = code;
    request->flag = (code == 5 || code == 6) ? 0 : 1; // les jeux sont bloquants
}

// Renvoie l'indice du jeu dans le tableau, ou -1 s'il n'a pas été trouvé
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
int getGameIndex(const char* name) {
    if (name == NULL || name[0] == '\0' || globMem == NULL) {
        return -1;
    }
    int partial = -1;
    for (int i = 0; i < gamesOnServer; i++) {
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
    char input[256];
    while (1) {
        viewMenu();

        int inputResult = readInputLine(input, sizeof(input));
        if (inputResult == 0 || (inputResult == -2 && errno != EINTR)) {
            // Fin de flux (EOF) ou erreur de lecture : sortir proprement
            end();
            return;
        }
        if (inputResult != 1) {
            continue;
        }

        int code;
        if (parseMenuChoice(input, &code) != 0) {
            printf("\tVeuillez saisir un chiffre entre 1 et 7.\n");
            continue;
        }
        if (code == 7) {
            end();
            return;
        }

        // Initialisation de la demande
        OpRequest request;
        initRequest(code, &request);

        if (code == 3) {
            char parsedName[sizeof(request.name)];
            for (;;) {
                printf("\n\tVeuillez saisir le lien de téléchargement :\n=> ");
                inputResult = readInputLine(input, sizeof(input));
                if (inputResult == 0 || (inputResult == -2 && errno != EINTR)) {
                    end();
                    return;
                }
                if (inputResult == 1 && strlen(input) < sizeof(request.url) &&
                    isValidDownloadUrl(input) &&
                    gameNameFromUrl(input, parsedName, sizeof(parsedName)) == 0) {
                    snprintf(request.url, sizeof(request.url), "%s", input);
                    break;
                }
                printf("\tURL invalide ou nom de jeu trop long. Veuillez réessayer.\n");
            }
        } else if (code == 1 || code == 4 || code == 5 || code == 6) {
            printf("\n\tVeuillez saisir le nom du jeu :\n=> ");
            inputResult = readInputLine(input, sizeof(input));
            if (inputResult == 0 || (inputResult == -2 && errno != EINTR)) {
                end();
                return;
            }
            if (inputResult != 1) {
                printf("\tNom invalide ou trop long.\n");
                continue;
            }
            trimWhitespace(input);
            if (input[0] == '\0' || strlen(input) >= sizeof(request.name)) {
                printf("\tNom invalide ou trop long.\n");
                continue;
            }
            snprintf(request.name, sizeof(request.name), "%s", input);

            if (code == 5 || code == 6) { // s'assurer que le jeu a été téléchargé
                int index = getGameIndex(request.name);
                if (index < 0) {
                    printf("\tLe jeu %s n'existe pas dans le catalogue.\n", request.name);
                    continue;
                }
                if (globMem->games[index].code == NULL) {
                    char answer[16];
                    printf("\tLe jeu %s n'a pas encore été téléchargé. Le télécharger ? (o/n)\n=> ", request.name);
                    inputResult = readInputLine(answer, sizeof(answer));
                    if (inputResult == 0 || (inputResult == -2 && errno != EINTR)) {
                        end();
                        return;
                    }
                    if (inputResult != 1 || (answer[0] != 'o' && answer[0] != 'O')) {
                        printf("\tTéléchargement annulé.\n");
                        continue;
                    }
                    printf("\tTéléchargement rapide...\n");
                    if (downloadingGame(index, request.name) != 0) {
                        printf("\tImpossible de télécharger %s.\n", request.name);
                        continue;
                    }
                }
            }
        }

        // Exécution
        if (executeRequest(request) != 0) {
            continue; // réafficher le menu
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

    if (ftell(logFile) == 0) { // écrire l'en-tête si le fichier est vide
        fprintf(logFile, "Date,Operation Code,Game Name,Execution Time (seconds)\n");
    }

    time_t now = time(NULL);
    char *time_str = ctime(&now);
    if (time_str != NULL) {
        time_str[strcspn(time_str, "\n")] = '\0';
        fprintf(logFile, "%s,%d,%s,%.6f\n", time_str, operationCode,
                gameName == NULL ? "" : gameName, timeTaken);
    }
    fclose(logFile);
}

// Exécute la demande d'opération passée en paramètre
int executeRequest (OpRequest op) {
    if (op.code < 1 || op.code > 6) {
        fprintf(stderr, "Code d'opération inconnu : %d\n", op.code);
        return -1;
    }

    // Les opérations 2 (liste) et 3 (téléchargement) ne portent pas sur un jeu nommé
    int index = -1;
    if (op.name[0] != '\0') {
        index = getGameIndex(op.name);
    }

    int result = -1;
    struct timespec startTime;
    struct timespec endTime;
    clock_gettime(CLOCK_MONOTONIC, &startTime);

    if (op.flag == 0) { // opération bloquante : le jeu est lancé par un fils
        if (index < 0) {
            fprintf(stderr, "Le jeu %s n'existe pas dans le catalogue.\n", op.name);
            return -1;
        }
        globMem->gameStatuses[index] = OP_PENDING;

        fflush(NULL); // vider les buffers avant le fork pour éviter la duplication de sortie
        int pid = fork();
        if (pid < 0) {
            perror("Fork failed");
            globMem->gameStatuses[index] = OP_FAILED;
            return -1;
        }
        if (pid == 0) {
            // Processus fils
            printf("\n\t[Je suis le fils. Je lance le jeu.]\n");
            srand((unsigned int)time(NULL));

            int gameResult = (op.code == 5) ? playSolo(op.name) : playCombat(op.name);

            clock_gettime(CLOCK_MONOTONIC, &endTime);
            double time_taken = (double)(endTime.tv_sec - startTime.tv_sec) +
                (double)(endTime.tv_nsec - startTime.tv_nsec) / 1000000000.0;
            logExecutionTime(op.code, op.name, time_taken);

            printf("\n\t[Je suis le fils. J'ai terminé, je quitte. Référez-vous au menu fourni par le serveur.]\n\t");
            fflush(stdout);
            /* Le code de sortie transmet la partie au père : 2 * index adversaire +
             * vainqueur (index 5 = "L'ordinateur") ; 255 si la partie n'a pas eu lieu. */
            _exit(gameResult < 0 ? 255 : gameResult); // _exit : ne pas reflusher les buffers du père
        }

        // Processus père
        printf("\n\t[Je suis le serveur. Le jeu est lancé par mon fils. Moi, je réafficherai le menu pour vous.]\n");
        globMem->gameStatuses[index] = OP_RUNNING;

        int status;
        pid_t waitResult;
        do {
            waitResult = waitpid(pid, &status, 0);
        } while (waitResult == -1 && errno == EINTR);
        if (waitResult == -1) {
            perror("waitpid");
            globMem->gameStatuses[index] = OP_FAILED;
            return -1;
        }
        if (WIFEXITED(status)) {
            int exitCode = WEXITSTATUS(status);
            if (exitCode <= 11) { // la partie a eu lieu : le fils la transmet
                recordSession(op.name, opponentName(exitCode / 2), exitCode % 2);
                result = 0;
            } else {
                result = -1; // 255 : la partie n'a pas pu être créée dans le fils
            }
        } else {
            result = -1;
        }
    } else { // opération non bloquante, réalisée par le serveur lui-même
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
                result = (int)delGame(op.name);
                break;
            default:
                return -1;
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &endTime);
    double time_taken = (double)(endTime.tv_sec - startTime.tv_sec) +
        (double)(endTime.tv_nsec - startTime.tv_nsec) / 1000000000.0;
    if (op.flag != 0) { // le fils logue déjà son propre temps de jeu
        logExecutionTime(op.code, op.name, time_taken);
    }

    if (index >= 0) { // ne toucher au statut que si un jeu valide est concerné
        if (result == -1) {
            globMem->gameStatuses[index] = OP_FAILED;
        } else if (op.flag == 0) {
            // Les opérations de jeu n'ont pas défini de statut final elles-mêmes ;
            // les autres (téléchargement, suppression...) l'ont déjà fait.
            globMem->gameStatuses[index] = OP_COMPLETE;
        }
    }
    return (result == -1) ? -1 : 0;
}

// Termine le jeu
void end() {
    viewHistory(); // les parties des fils sont enregistrées via leur code de sortie
    printf("\n\t[Je suis le père, qui vous dit au revoir...]");
    printf("\n\tÀ BIENTÔT !\n\n");
    quit();
    clean();
}

// Simule la barre de chargement
void printDownloadProgress() {
    const int durationTotal = 10; // durée en secondes : 10, comme exigé par le cahier des charges
    const int steps = 50; // pas à afficher pour la barre
    const int durationStep = durationTotal * 1000000 / steps; // durée d'un pas en microsecondes
    printf("\t[");
    fflush(stdout);
    for (int i = 0; i <= steps; i++) {
        printf("#");
        fflush(stdout);
        usleep(durationStep);
    }
    printf("]\n");
}

// Simule le téléchargement d'un jeu et son enregistrement en tant que téléchargé, à partir de
// son index
// Renvoie -1 si erreur, 0 si tout s'est bien passé
int downloadingGame(int index, const char* newGame) {
    if (globMem == NULL || index < 0 || index >= GAMES_NB || newGame == NULL) {
        return -1;
    }
    freeGame(&globMem->games[index]); // par précaution, sans perdre le nom du jeu

    int sizeInInt = (int)globMem->games[index].size; // récupérer la taille du jeu
    globMem->games[index].code = malloc((size_t)sizeInInt + 1);
    if (globMem->games[index].code == NULL) { // si l'allocation a réussi...
        printf("Erreur : problème d'allocation.\n");
        return -1;
    }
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
}

// Recherche un jeu par son nom passé en paramètre dans la base des données
// Retour : -1 sur un échec, 0 en cas de succès
int searchGame(const char* name) {
    int index = getGameIndex(name);
    if (index == -1) {
        printf("\tDésolé, %s n'est pas dans notre base de données.\n", name);
        return -1;
    }

    const char* gameName = globMem->games[index].name; // la réponse nomme le jeu exact

    printf("\t%s : ce jeu est bien disponible pour le téléchargement.\n", gameName);
    if (globMem->games[index].code != NULL) {
        printf("\t%s est déjà téléchargé.\n", gameName);
        return 0;
    }

    char answer[16];
    printf("\tTélécharger ? (o/n)\n=> ");
    if (readInputLine(answer, sizeof(answer)) != 1 || (answer[0] != 'o' && answer[0] != 'O')) {
        printf("\t%s ne sera pas téléchargé.\n", gameName);
        return 0;
    }
    return downloadingGame(index, gameName);
}

// Affiche la liste des jeux disponibles, téléchargés ou pas
// Retour : -1 sur un échec, nombre de jeux téléchargés en cas de succès
int listGames() {
    printf("\n\tLecture de la base de données...\n");
    sleep(1); // Temporisation demandée
    if (gamesOnServer == 0) {
        printf("\tAucun jeu disponible.\n");
        return -1;
    }

    int downloaded = 0;
    printf("\tJeux disponibles sur le serveur :\n");
    printf("| N° | Nom du jeu                | Statut                    | Taille     |\n");
    printf(" -------------------------------------------------------------------------\n");

    for (int i = 0; i < gamesOnServer; i++) {
        if (globMem->games[i].code != NULL) {
            downloaded++;
        }
        printf("| %-2d | %-25s | %-25s | %-6.2f MiO |\n",
            i + 1,
            globMem->games[i].name,
            statusToString(globMem->gameStatuses[i]),
            globMem->games[i].size);
    }
    return downloaded;
}

// Ajoute le jeu dans la base de données, en le téléchargeant depuis l'adresse en paramètre
// Retour : -1 sur un échec, nombre de jeux sur le serveur en cas de succès
int loadGame(const char* url) {
    if (url == NULL || url[0] == '\0') {
        return -1;
    }

    char newGame[25]; // tampon pour le nom du nouveau jeu
    if (gameNameFromUrl(url, newGame, sizeof(newGame)) != 0) {
        fprintf(stderr, "URL invalide.\n");
        return -1;
    }

    printf("\n\tUn nouveau jeu, %s sera téléchargé depuis %s.\n", newGame, url);
    int index = addGame(newGame, globMem);
    if (index < 0) {
        fprintf(stderr, "Impossible d'ajouter %s : catalogue plein ou nom invalide.\n", newGame);
        return -1;
    }
    if (downloadingGame(index, newGame) != 0) {
        return -1;
    }
    return gamesOnServer;
}

// Supprime le code du jeu donné par son nom de la base de données
// Retour : -1 sur un échec, 0 en cas de succès
float delGame(const char* name) {
    printf("\tTentative de suppression du code...\n");
    sleep(2); // temporisation demandée

    int i = getGameIndex(name);
    if (i < 0) {
        printf("\t%s n'existe pas dans le catalogue.\n", name);
        return -1;
    }
    if (globMem->games[i].code == NULL) {
        printf("\t%s n'a pas encore été téléchargé, rien à supprimer.\n", name);
        return -1;
    }

    // Si le jeu a été téléchargé, libérer le code
    freeGame(&globMem->games[i]);
    globMem->gameStatuses[i] = OP_UNAVAILABLE;

    printf("\tLe code de %s a été supprimé avec succès.\n", name);
    return globMem->games[i].size;
}
