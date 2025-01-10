#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"

int main() {
    // Récupérer la variable d'environnement pour la mémoire partagée
    char* shm_id_str = getenv("SHM_ID");
    if (shm_id_str == NULL) {
        fprintf(stderr, "ID de mémoire partagée introuvable dans la variable d'environnement.\n");
        return EXIT_FAILURE;
    }

    int shmid = atoi(shm_id_str);
    globMem = shmat(shmid, NULL, 0); // attacher la mémoire partagée
    if (globMem == (Memory *)-1) {
        perror("erreur de shmat");
        return EXIT_FAILURE;
    }
    
    // Boucle principale
    OpRequest request;
    memset(&request, 0, sizeof(OpRequest));
    while (1) {
        // Lire dans l'entrée standard (i.e. un pipe dupliqué)
        if (read(STDIN_FILENO, &request, sizeof(OpRequest)) <= 0) {
            perror("Erreur lors de la lecture dans le pipe");
            break;
        }

        if (request.code == 6) { // Jouer contre un autre joueur sur le serveur
            printf("\n\t[Je suis le serveur de lancement de jeux en mode combat.\n\t Vous allez jouer à %s contre un autre joueur.]\n", request.name);
            
            srand(time(NULL));
            printf("\n========%s : MODE COMBAT\n", request.name);
            initOpponents(); // Initialisation des adversaires...
            int opponent = chooseOpponent();
            initSession(request.name, opponents[opponent]->name);
            
            printf("Appuyez sur 'Entrée' pour connaître le résultat.");
            obtainScore();
            fflush(stdout);
            sleep(3); // on triche... à remplacer par un signal ?
            viewScore();
            
            printf("\n\t[Je suis le serveur de lancement de jeux, j'ai terminé mais je reste en standby.]\n");
            
            // Afficher le menu
			viewMenu();
			printf("\r\t");
			fflush(stdout);
        }
    }
    // Détacher de la mémoire partagée avant de quitter
    shmdt(globMem);

    return EXIT_SUCCESS;	
}
