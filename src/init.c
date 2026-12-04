#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>

#include "init.h"
#include "launcher.h"

Memory* globMem = NULL;
int shmid = -1;

int attachGlobalMemoryFromEnv(void) {
    const char* value = getenv("SHM_ID");
    if (value == NULL || value[0] == '\0') {
        fprintf(stderr, "Identifiant de mémoire partagée absent de SHM_ID.\n");
        return -1;
    }

    errno = 0;
    char* end;
    long parsedId = strtol(value, &end, 10);
    if (errno != 0 || end == value || *end != '\0' || parsedId < 0 || parsedId > INT_MAX) {
        fprintf(stderr, "Identifiant de mémoire partagée invalide.\n");
        return -1;
    }

    shmid = (int)parsedId;
    void* address = shmat(shmid, NULL, 0);
    if (address == (void*)-1) {
        perror("Erreur de shmat");
        return -1;
    }
    globMem = address;
    return 0;
}

void detachGlobalMemory(void) {
    if (globMem != NULL && globMem != (Memory*)-1) {
        if (shmdt(globMem) == -1) {
            perror("Erreur lors du détachement de la mémoire partagée");
        }
        globMem = NULL;
    }
}

void initGlobalMemory(void) {
    shmid = shmget(IPC_PRIVATE, sizeof(Memory), IPC_CREAT | 0600);
    if (shmid < 0) {
        perror("Erreur de shmget");
        exit(EXIT_FAILURE);
    }

    void* address = shmat(shmid, NULL, 0);
    if (address == (void*)-1) {
        perror("Erreur de shmat");
        shmctl(shmid, IPC_RMID, NULL);
        shmid = -1;
        exit(EXIT_FAILURE);
    }
    globMem = address;
    memset(globMem, 0, sizeof(*globMem));
    populate(globMem);
    printf("\n\t[Je suis le serveur principal.\n\tJe peux lancer des serveurs spécialisés pour chaque opération.]\n");
}

void showPrompt(void) {
    enterServer();
    printf("\tQue souhaitez-vous faire ?\n");
}

void clean(void) {
    if (globMem != NULL && globMem != (Memory*)-1) {
        freeMemory(globMem);
        detachGlobalMemory();
    }
    if (shmid >= 0) {
        if (shmctl(shmid, IPC_RMID, NULL) == -1) {
            perror("Erreur lors de la suppression de la mémoire partagée");
        }
        shmid = -1;
    }
}
