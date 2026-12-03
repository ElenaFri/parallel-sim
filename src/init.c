#include <stdio.h>
#include <sys/shm.h>
#include <sys/ipc.h>
#include <string.h>
#include "init.h"
#include "launcher.h"

Memory* globMem; // Une variable globale, pour ne pas avoir à la passer partout en paramètre
int shmid; // variable globale pour la mémoire partagée

// Initialise la base de données des jeux
void initGlobalMemory() {
    // Créer une mémoire partagée
    shmid = shmget(IPC_PRIVATE, sizeof(Memory), IPC_CREAT | 0666);
    if (shmid < 0) {
        perror("Error in shmget");
        exit(EXIT_FAILURE);
    }

    // Attacher à la mémoire partagée
    globMem = shmat(shmid, NULL, 0);
    if (globMem == (Memory *)-1) {
        perror("Error in shmat");
        exit(EXIT_FAILURE);
    }

    // shmget ne garantit pas que la mémoire retournée soit initialisée.
    memset(globMem, 0, sizeof(*globMem));

    // Remplir la BDD
    populate(globMem);
    printf("\n\t[Je suis le serveur principal.\n\tJe suis capable de lancer d'autres serveurs, qui se spécialisent chacun en une opération.]\n");
}

// Afficher l'entête du menu
void showPrompt() {
	enterServer();
	printf("\tQue souhaitez-vous faire ?\n");
}

// Nettoie la mémoire partagée
void clean() {
    if (globMem != NULL) {
        shmdt(globMem); // détacher la mémoire partagée
        shmctl(shmid, IPC_RMID, NULL); // marquer comme apte à être supprimée
        globMem = NULL;
    }
}
