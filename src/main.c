// main.c
#include <time.h>
#include <unistd.h>
#include <stdio.h>
#include "init.h"
#include "server.h"
#include "launcher.h"
#include "communication.h"

extern int shmid; // Déclaration de shmid depuis init.c

int main() {
    // Initialiser le générateur de nombres aléatoires
    srand(time(NULL));

    // Initialiser la base de données des jeux
    initGlobalMemory();

    // Définir shmid dans la variable d'environnement pour les serveurs dédiés
    char shmid_str[20];
    snprintf(shmid_str, sizeof(shmid_str), "%d", shmid);
    setenv("SHM_ID", shmid_str, 1);

    // Créer les pipes nommés pour la communication inter-processus
    create_fifos();

    // Lancer les serveurs dédiés
    launch_dedicated_servers();

    // Afficher le prompt initial
    showPrompt();

    // Démarrer la boucle principale du menu
    menu();

    // Nettoyer les sessions et la mémoire partagée
    freeAllSessions();
    clean();

    // Supprimer les pipes nommés
    unlink(COMBAT_SERV_INPUT);
    unlink(COMBAT_SERV_OUTPUT);

    unlink(JEUSERV_INPUT);
    unlink(JEUSERV_OUTPUT);

    unlink(SEARCH_SERV_INPUT);
    unlink(SEARCH_SERV_OUTPUT);

    unlink(LIST_SERV_INPUT);
    unlink(LIST_SERV_OUTPUT);

    unlink(LOAD_SERV_INPUT);
    unlink(LOAD_SERV_OUTPUT);

    unlink(DEL_SERV_INPUT);
    unlink(DEL_SERV_OUTPUT);

    unlink(PLAY_SOLO_SERV_INPUT);
    unlink(PLAY_SOLO_SERV_OUTPUT);

    unlink(PLAY_COMBAT_SERV_INPUT);
    unlink(PLAY_COMBAT_SERV_OUTPUT);

    // Ajouter d'autres unlink si nécessaire

    return 0;
}
