#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netdb.h>
#include "protocol.h"

#define BUFFER_SIZE 1024

// Variables globales
int socket_fd;
char server[256];
char port[16];
char pseudo[25]; // Taille maximale définie pour le pseudo

// Fonction de message d'erreur avec fermeture du programme
void error(const char* msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

// Se charge de gérer la communication avec le serveur dans une boucle infinie
void communicate_with_server() {
    char buffer[BUFFER_SIZE];
    uint8_t type;
    size_t length;

    int result = receive_client_message(socket_fd, &type, buffer, sizeof(buffer), &length);
    if (result <= 0) {
        if (result < 0) {
            perror("Erreur lors de la réception de la confirmation");
        } else {
            printf("Le serveur a fermé la connexion.\n");
        }
        return;
    }
    printf("Confirmation reçue : %s\n", buffer);

    if (send_client_message(socket_fd, 0, pseudo) < 0) {
        perror("Erreur lors de l'envoi du pseudo");
        return;
    }

    while (1) {
        result = receive_client_message(socket_fd, &type, buffer, sizeof(buffer), &length);
        if (result < 0) {
            perror("Erreur lors de la réception de la réponse");
            break;
        }
        if (result == 0) {
            printf("Le serveur a fermé la connexion.\n");
            break;
        }

        fputs(buffer, stdout);
        fflush(stdout);
        if (type == 1) {
            if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
                break;
            }
            buffer[strcspn(buffer, "\n")] = '\0';
            if (send_client_message(socket_fd, 0, buffer) < 0) {
                perror("Erreur lors de l'envoi de la réponse");
                break;
            }
            putchar('\n');
        }
    }
}

// Client de la V3.0
int main(int argc, char* argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <server_address> <port> <pseudo>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    // Lecture des paramètres d'entrée
    // Adresse serveur
    strncpy(server, argv[1], sizeof(server) - 1);
    server[sizeof(server) - 1] = '\0';
    // Port
    strncpy(port, argv[2], sizeof(port) - 1);
    port[sizeof(port) - 1] = '\0';
    // Pseudo
    strncpy(pseudo, argv[3], sizeof(pseudo) - 1); // Copie sécurisée
    pseudo[sizeof(pseudo) - 1] = '\0'; // Ajout du terminateur

    printf("Ouverture d'une connexion sur le serveur %s avec le port %s et le pseudo %s\n", server, port, pseudo);

    int status;
    struct addrinfo hints;  // Filtre les infos de l'adresse serveur
    struct addrinfo* servinfo;  // Pointe sur les infos de l'adresse serveur

    memset(&hints, 0, sizeof hints);  // Vérifier si la struct est vide
    hints.ai_family = AF_INET;        // IPv4
    hints.ai_socktype = SOCK_STREAM;  // TCP

    // Info du serveur
    status = getaddrinfo(server, port, &hints, &servinfo);
    if (status != 0)
    {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
        return 1;
    }
    printf("Client: infos récupérées\n");

    // Création du socket
    socket_fd = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
    if (socket_fd == -1) {
        perror("socket");
        return -1;
    }
    printf("Client: socket créé\n");

    // Connexion au serveur
    if (connect(socket_fd, servinfo->ai_addr, servinfo->ai_addrlen) == -1)
    {
        perror("Connexion échouée");
        close(socket_fd);
        return -1;
    }
    freeaddrinfo(servinfo);
    printf("Connexion réussie au serveur %s:%s en tant que %s\n", server, port, pseudo);

    // Lancer la communication avec le serveur
    communicate_with_server();

    // Fermeture du socket si la communication prend fin
    close(socket_fd);
    printf("Connexion fermée.\n");

    return 0;
}
