#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"

int main(int argc, char *argv[]) {
    // Vérification de l'argument
    if (argc < 2) {
        fprintf(stderr, "Error. Usage : %s <game_name>\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    // Salutations
    printf("\n\t[Je suis le serveur de lancement de jeu.]\n");
    
    // Récupérer la mémoire partagée
    char* shm_id_str = getenv("SHM_ID");
    if (shm_id_str == NULL) {
        fprintf(stderr, "Shared memory ID not found in environment variable.\n");
        return EXIT_FAILURE;
    }

    int shmid = atoi(shm_id_str);
    globMem = shmat(shmid, NULL, 0); // attacher à la mémoire partagée
    if (globMem == (Memory *)-1) {
        perror("shmat failed");
        return EXIT_FAILURE;
    }

    srand(time(NULL));
    char* name = argv[1];
    
    // Jeu
    printf("\n========%s : MODE COMBAT\n", name); 
    initOpponents(); // béquille...
    int opponent = chooseOpponent();
    initSession(name, opponents[opponent]->name);
    printf("Appuyez pour connaître le résultat.");
    getchar(); // jusqu'à ce que le joueur appuie sur 'Entrée'
    obtainScore();
    viewScore();

    // Détacher de la mémoire partagée avant de quitter
    shmdt(globMem);
    
    // Salutations
    printf("\n\t[Je suis le serveur de lancement de jeu. J'ai terminé, le serveur principal réaffichera le menu pour vous.]\n");
    return EXIT_SUCCESS;
}
