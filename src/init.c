// init.c
#include <stdio.h>
#include <sys/shm.h>
#include <sys/ipc.h>
#include "init.h"

Memory* globMem; // Variable globale pour la mémoire partagée
int shmid; // ID de la mémoire partagée

// Initialise la base de données des jeux
void initGlobalMemory() {
    // Créer une mémoire partagée
    shmid = shmget(IPC_PRIVATE, sizeof(Memory), IPC_CREAT | 0666);
    if (shmid < 0) {
        perror("Erreur lors de shmget");
        exit(EXIT_FAILURE);
    }

    // Attacher à la mémoire partagée
    globMem = shmat(shmid, NULL, 0);
    if (globMem == (Memory*)-1) {
        perror("Erreur lors de shmat");
        exit(EXIT_FAILURE);
    }

    // Remplir la base de données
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
        shmdt(globMem); // Détacher la mémoire partagée
        shmctl(shmid, IPC_RMID, NULL); // Marquer la mémoire pour suppression
        globMem = NULL;
    }
}
