#include "init.h"
#include "input.h"
#include "io.h"
#include "launcher.h"
#include "server.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

volatile sig_atomic_t shutdownRequested = 0;
int pipeFds[NUM_SERVERS][2];
int sessionResultFds[2] = {-1, -1};
pid_t serverPids[NUM_SERVERS];

static int serversStopped = 0;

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

void launchServers(void) {
    char shmidStr[32];
    if (snprintf(shmidStr, sizeof(shmidStr), "%d", shmid) >= (int)sizeof(shmidStr) ||
        setenv("SHM_ID", shmidStr, 1) != 0) {
        perror("Impossible de configurer l'identifiant de mémoire partagée");
        exit(EXIT_FAILURE);
    }

    const char* serverCommands[NUM_SERVERS] = {
        "./search_server",
        "./list_server",
        "./load_server",
        "./del_server",
        "./play_solo_server",
        "./play_combat_server"
    };

    if (pipe(sessionResultFds) == -1) {
        perror("Échec de la création du pipe de résultats");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < NUM_SERVERS; i++) {
        pipeFds[i][0] = -1;
        pipeFds[i][1] = -1;
        serverPids[i] = -1;
    }

    for (int i = 0; i < NUM_SERVERS; i++) {
        if (pipe(pipeFds[i]) == -1) {
            perror("Échec de la création du pipe");
            stopServers();
            exit(EXIT_FAILURE);
        }

        serverPids[i] = fork();
        if (serverPids[i] < 0) {
            perror("Échec du fork");
            stopServers();
            exit(EXIT_FAILURE);
        }

        if (serverPids[i] == 0) {
            close(pipeFds[i][1]);
            if (dup2(pipeFds[i][0], STDIN_FILENO) == -1) {
                perror("Erreur de redirection de l'entrée standard");
                _exit(EXIT_FAILURE);
            }
            close(sessionResultFds[0]);
            if (dup2(sessionResultFds[1], SESSION_RESULT_FD) == -1) {
                perror("Erreur de redirection du pipe de résultats");
                _exit(EXIT_FAILURE);
            }
            close(sessionResultFds[1]);
            for (int j = 0; j <= i; j++) {
                if (pipeFds[j][0] >= 0) {
                    close(pipeFds[j][0]);
                }
                if (pipeFds[j][1] >= 0) {
                    close(pipeFds[j][1]);
                }
            }

            char* const arguments[] = {(char*)serverCommands[i], NULL};
            execv(arguments[0], arguments);
            perror("Erreur de lancement du serveur");
            _exit(EXIT_FAILURE);
        }

        close(pipeFds[i][0]);
        pipeFds[i][0] = -1;
        printf("\t[Serveur de code %d lancé avec PID : %d]\n", i + 1, serverPids[i]);
        fflush(stdout);
    }

    close(sessionResultFds[1]); // les serveurs détiennent désormais les copies d'écriture
    sessionResultFds[1] = -1;
}

void initRequest(int code, OpRequest* request) {
    if (request == NULL) {
        return;
    }
    memset(request, 0, sizeof(*request));
    if (code < 1 || code > 6) {
        fprintf(stderr, "Code d'opération non valide : %d\n", code);
        return;
    }
    request->code = code;
    request->flag = (code == 5 || code == 6) ? 0 : 1;
}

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

void viewMenu(void) {
    printf("\n1 - Rechercher un jeu\n");
    printf("2 - Afficher tous les jeux disponibles\n");
    printf("3 - Télécharger un nouveau jeu\n");
    printf("4 - Effacer un jeu téléchargé\n");
    printf("5 - Lancer un jeu en solo\n");
    printf("6 - Lancer un jeu en mode combat\n");
    printf("7 - Quitter\n\t");
}

void menu(void) {
    char input[256];
    while (!shutdownRequested) {
        viewMenu();
        int inputResult = readInputLine(input, sizeof(input));
        if (inputResult == 0 || shutdownRequested) {
            end();
            return;
        }
        if (inputResult == -2) {
            if (errno == EINTR) {
                clearerr(stdin);
                continue;
            }
            perror("Erreur de lecture du menu");
            end();
            return;
        }

        int code;
        if (inputResult != 1 || parseMenuChoice(input, &code) != 0) {
            printf("\tVeuillez saisir un chiffre entre 1 et 7.\n");
            continue;
        }
        if (code == 7) {
            end();
            return;
        }

        OpRequest request;
        initRequest(code, &request);

        if (code == 3) {
            char gameName[sizeof(request.name)];
            for (;;) {
                printf("\n\tVeuillez saisir le lien de téléchargement :\n=> ");
                inputResult = readInputLine(input, sizeof(input));
                if (inputResult == 0 || shutdownRequested) {
                    end();
                    return;
                }
                if (inputResult == -2 && errno == EINTR) {
                    clearerr(stdin);
                    if (shutdownRequested) {
                        end();
                        return;
                    }
                    continue;
                }
                if (inputResult == 1 && strlen(input) < sizeof(request.url) &&
                    isValidDownloadUrl(input) &&
                    gameNameFromUrl(input, gameName, sizeof(gameName)) == 0) {
                    snprintf(request.url, sizeof(request.url), "%s", input);
                    break;
                }
                printf("\tURL invalide ou nom de jeu trop long. Veuillez réessayer.\n");
                if (inputResult == -1) {
                    continue;
                }
            }
        } else if (code == 1 || code == 4 || code == 5 || code == 6) {
            printf("\n\tVeuillez saisir le nom du jeu :\n=> ");
            inputResult = readInputLine(input, sizeof(input));
            if (inputResult == 0 || shutdownRequested) {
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

            if (code == 5 || code == 6) {
                int gameIndex = getGameIndex(request.name);
                if (gameIndex < 0) {
                    printf("\tLe jeu %s n'existe pas dans le catalogue.\n", request.name);
                    continue;
                }
                if (globMem->games[gameIndex].code[0] == '\0') {
                    char answer[16];
                    printf("\tLe jeu %s n'a pas encore été téléchargé. Le télécharger ? (o/n)\n=> ", request.name);
                    inputResult = readInputLine(answer, sizeof(answer));
                    if (inputResult == 0 || shutdownRequested) {
                        end();
                        return;
                    }
                    if (inputResult != 1 || (answer[0] != 'o' && answer[0] != 'O')) {
                        printf("\tTéléchargement annulé.\n");
                        continue;
                    }
                    printf("\tTéléchargement rapide...\n");
                    if (downloadingGame(gameIndex, request.name) != 0) {
                        printf("\tImpossible de télécharger %s.\n", request.name);
                        continue;
                    }
                }
            }
        }

        if (executeRequest(request) != 0) {
            fprintf(stderr, "Impossible d'envoyer la demande au serveur spécialisé.\n");
        }
    }

    end();
}

void logExecutionTime(int operationCode, const char* gameName, double timeTaken) {
    FILE* logFile = fopen("execution_times.csv", "a");
    if (logFile == NULL) {
        perror("Erreur lors de l'ouverture du fichier de log");
        return;
    }

    if (ftell(logFile) == 0) {
        fprintf(logFile, "Date,Operation Code,Game Name,Execution Time (seconds)\n");
    }

    time_t now = time(NULL);
    char* timeString = ctime(&now);
    if (timeString != NULL) {
        timeString[strcspn(timeString, "\n")] = '\0';
        fprintf(logFile, "%s,%d,%s,%.6f\n", timeString, operationCode,
                gameName == NULL ? "" : gameName, timeTaken);
    }
    fclose(logFile);
}

int executeRequest(OpRequest op) {
    int index = op.code - 1;
    if (index < 0 || index >= NUM_SERVERS || pipeFds[index][1] < 0) {
        fprintf(stderr, "Code d'opération ou pipe inconnu : %d\n", op.code);
        return -1;
    }

    clock_t startTime = clock();
    if (write_all(pipeFds[index][1], &op, sizeof(op)) != 0) {
        perror("Erreur lors de l'écriture dans le pipe");
        return -1;
    }
    clock_t endTime = clock();
    double timeTaken = (double)(endTime - startTime) / CLOCKS_PER_SEC;
    logExecutionTime(op.code, op.name, timeTaken);
    return 0;
}

void stopServers(void) {
    if (serversStopped) {
        return;
    }
    serversStopped = 1;

    for (int i = 0; i < NUM_SERVERS; i++) {
        if (serverPids[i] > 0) {
            if (kill(serverPids[i], SIGTERM) == -1 && errno != ESRCH) {
                perror("Erreur lors de l'arrêt d'un serveur");
            }
        }
    }
    for (int i = 0; i < NUM_SERVERS; i++) {
        if (serverPids[i] > 0) {
            while (waitpid(serverPids[i], NULL, 0) == -1) {
                if (errno != EINTR) {
                    break;
                }
            }
            serverPids[i] = -1;
        }
        if (pipeFds[i][1] >= 0) {
            close(pipeFds[i][1]);
            pipeFds[i][1] = -1;
        }
        if (pipeFds[i][0] >= 0) {
            close(pipeFds[i][0]);
            pipeFds[i][0] = -1;
        }
    }
    if (sessionResultFds[0] >= 0) {
        close(sessionResultFds[0]);
        sessionResultFds[0] = -1;
    }
}

// Récupère sans bloquer les résultats de parties envoyés par les serveurs
// de lancement via le pipe de retour, puis les enregistre dans l'historique.
static void drainSessionResults(void) {
    if (sessionResultFds[0] < 0) {
        return;
    }
    int flags = fcntl(sessionResultFds[0], F_GETFL, 0);
    if (flags == -1 || fcntl(sessionResultFds[0], F_SETFL, flags | O_NONBLOCK) == -1) {
        return; // sans O_NONBLOCK, on ne draine pas (risque de blocage du menu)
    }
    SessionResult result;
    while (read(sessionResultFds[0], &result, sizeof(result)) == (ssize_t)sizeof(result)) {
        recordSession(result.game, result.player2, result.winner);
    }
}

void end(void) {
    drainSessionResults();
    viewHistory();
    printf("\n\t[Je suis le serveur principal, qui vous dis au revoir...]\n");
    printf("\tÀ BIENTÔT !\n\n");
    quit();
    stopServers();
    clean();
}

void printDownloadProgress(void) {
    const int steps = 50;
    const int durationStep = 10000000 / steps;
    printf("\t[");
    fflush(stdout);
    for (int i = 0; i <= steps; i++) {
        printf("#");
        fflush(stdout);
        usleep(durationStep);
    }
    printf("]\n");
}

int downloadingGame(int index, char* newGame) {
    if (globMem == NULL || index < 0 || index >= GAMES_NB || newGame == NULL) {
        return -1;
    }
    if (setGameDownloaded(&globMem->games[index], &globMem->gameStatuses[index]) != 0) {
        return -1;
    }

    printDownloadProgress();
    printf("\t%s (%.2f MiO) téléchargé avec succès.\n",
           newGame, globMem->games[index].size);
    return 0;
}
