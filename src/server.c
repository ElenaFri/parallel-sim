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

volatile sig_atomic_t shutdownRequested = 0;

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

static void reapChildren(int signalNumber) {
    (void)signalNumber;
    int savedErrno = errno;
    while (waitpid(-1, NULL, WNOHANG) > 0) {
    }
    errno = savedErrno;
}

void installChildReaper(void) {
    struct sigaction action = {0};
    action.sa_handler = reapChildren;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    if (sigaction(SIGCHLD, &action, NULL) == -1) {
        perror("Impossible d'installer le nettoyage des processus fils");
    }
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
    request->flag = (code == 1 || code == 5 || code == 6) ? 1 : 0;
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
            char parsedName[sizeof(request.name)];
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
                    gameNameFromUrl(input, parsedName, sizeof(parsedName)) == 0) {
                    snprintf(request.url, sizeof(request.url), "%s", input);
                    break;
                }
                printf("\tURL invalide ou nom de jeu trop long. Veuillez réessayer.\n");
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
                int index = getGameIndex(request.name);
                if (index < 0) {
                    printf("\tLe jeu %s n'existe pas dans le catalogue.\n", request.name);
                    continue;
                }
                if (globMem->games[index].code[0] == '\0') {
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
                    if (downloadingGame(index, request.name) != 0) {
                        printf("\tImpossible de télécharger %s.\n", request.name);
                        continue;
                    }
                }
            }
        }

        if (executeRequest(request) != 0) {
            fprintf(stderr, "Impossible de lancer le serveur spécialisé.\n");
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
    if (op.code < 1 || op.code > 6) {
        fprintf(stderr, "Code d'opération inconnu : %d\n", op.code);
        return -1;
    }

    const char* command;
    const char* argument = NULL;
    switch (op.code) {
        case 1: command = "./search_server"; argument = op.name; break;
        case 2: command = "./list_server"; break;
        case 3: command = "./load_server"; argument = op.url; break;
        case 4: command = "./del_server"; argument = op.name; break;
        case 5: command = "./play_solo_server"; argument = op.name; break;
        case 6: command = "./play_combat_server"; argument = op.name; break;
        default: return -1;
    }

    if (argument != NULL && argument[0] == '\0') {
        fprintf(stderr, "Argument manquant pour l'opération %d.\n", op.code);
        return -1;
    }
    if ((op.code == 5 || op.code == 6) && getGameIndex(op.name) < 0) {
        fprintf(stderr, "Le jeu demandé n'existe pas.\n");
        return -1;
    }

    char shmidString[32];
    if (snprintf(shmidString, sizeof(shmidString), "%d", shmid) >= (int)sizeof(shmidString) ||
        setenv("SHM_ID", shmidString, 1) != 0) {
        perror("Impossible de configurer SHM_ID");
        return -1;
    }

    int gameIndex = getGameIndex(op.name);
    if (gameIndex >= 0 && (op.code == 1 || op.code == 4 || op.code == 5 || op.code == 6)) {
        globMem->gameStatuses[gameIndex] = OP_PENDING;
    }

    char* arguments[3];
    arguments[0] = (char*)command;
    arguments[1] = argument == NULL ? NULL : (char*)argument;
    arguments[2] = NULL;

    struct timespec startTime;
    struct timespec endTime;
    if (clock_gettime(CLOCK_MONOTONIC, &startTime) == -1) {
        perror("clock_gettime");
        return -1;
    }

    sigset_t childSignal;
    sigset_t oldSignalMask;
    sigemptyset(&childSignal);
    sigaddset(&childSignal, SIGCHLD);
    int waitForChild = op.flag != 0;
    if (waitForChild && sigprocmask(SIG_BLOCK, &childSignal, &oldSignalMask) == -1) {
        perror("sigprocmask");
        return -1;
    }

    fflush(NULL);
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        if (waitForChild) {
            sigprocmask(SIG_SETMASK, &oldSignalMask, NULL);
        }
        if (gameIndex >= 0) {
            globMem->gameStatuses[gameIndex] = OP_FAILED;
        }
        return -1;
    }
    if (pid == 0) {
        if (waitForChild) {
            sigprocmask(SIG_SETMASK, &oldSignalMask, NULL);
        }
        execv(command, arguments);
        perror("execv");
        _exit(127);
    }

    if (!waitForChild) {
        printf("\n\t[Le serveur spécialisé a été lancé (PID %ld).]\n", (long)pid);
        if (clock_gettime(CLOCK_MONOTONIC, &endTime) == 0) {
            double elapsed = (double)(endTime.tv_sec - startTime.tv_sec) +
                (double)(endTime.tv_nsec - startTime.tv_nsec) / 1000000000.0;
            logExecutionTime(op.code, op.name, elapsed);
        }
        return 0;
    }

    if (gameIndex >= 0 && (op.code == 5 || op.code == 6)) {
        globMem->gameStatuses[gameIndex] = OP_RUNNING;
    }
    printf("\n\t[Je suis le serveur principal. Le jeu est lancé par le serveur dédié.]\n");

    int childStatus;
    pid_t waitResult;
    do {
        waitResult = waitpid(pid, &childStatus, 0);
    } while (waitResult == -1 && errno == EINTR);
    sigprocmask(SIG_SETMASK, &oldSignalMask, NULL);
    if (waitResult == -1) {
        perror("waitpid");
        if (gameIndex >= 0) {
            globMem->gameStatuses[gameIndex] = OP_FAILED;
        }
        return -1;
    }

    if (clock_gettime(CLOCK_MONOTONIC, &endTime) == 0) {
        double elapsed = (double)(endTime.tv_sec - startTime.tv_sec) +
            (double)(endTime.tv_nsec - startTime.tv_nsec) / 1000000000.0;
        logExecutionTime(op.code, op.name, elapsed);
    }

    int exitCode = WIFEXITED(childStatus) ? WEXITSTATUS(childStatus) : -1;
    int successful;
    if (op.code == 5 || op.code == 6) {
        // La partie est transmise par le code de sortie : 2 * index adversaire + vainqueur
        successful = (exitCode >= 0 && exitCode <= 11);
        if (successful) {
            recordSession(op.name, opponentName(exitCode / 2), exitCode % 2);
        }
    } else {
        successful = (exitCode == 0);
    }
    if (gameIndex >= 0) {
        if (!successful) {
            globMem->gameStatuses[gameIndex] = OP_FAILED;
        } else if (op.code == 5 || op.code == 6) {
            globMem->gameStatuses[gameIndex] = OP_COMPLETE;
        }
    }
    return successful ? 0 : -1;
}

void end(void) {
    viewHistory();
    printf("\n\t[Je suis le serveur principal, qui vous dis au revoir...]\n");
    printf("\tÀ BIENTÔT !\n\n");
    quit();
    for (;;) {
        pid_t child = waitpid(-1, NULL, 0);
        if (child > 0 || (child == -1 && errno == EINTR)) {
            continue;
        }
        break;
    }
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

int downloadingGame(int index, const char* newGame) {
    if (globMem == NULL || index < 0 || index >= GAMES_NB || newGame == NULL) {
        return -1;
    }
    if (setGameDownloaded(&globMem->games[index], &globMem->gameStatuses[index]) != 0) {
        return -1;
    }
    printDownloadProgress();
    printf("\t%s (%.2f MiO) téléchargé avec succès.\n", newGame,
           globMem->games[index].size);
    return 0;
}
