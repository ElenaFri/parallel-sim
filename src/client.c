#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "serverAnswer.h"

#define BUFFER_SIZE 1024

void error(const char* msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}


// Client de la V3.0
int main(int argc, char* argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <server_address> <port> <pseudo>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    // Récupération des arguments
    const char* server_address = argv[1];
    int port = atoi(argv[2]);
    const char* pseudo = argv[3];

    // Création du socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) 
    {
        error("Erreur lors de la création du socket");
    }

    // Configuration de l'adresse du serveur
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    if (inet_pton(AF_INET, server_address, &server_addr.sin_addr) <= 0) {
        error("Adresse serveur invalide");
    }

    // Connexion au serveur
    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        error("Erreur lors de la connexion au serveur");
    }

    printf("Connexion réussie au serveur %s:%d en tant que %s\n", server_address, port, pseudo);

    char buffer[BUFFER_SIZE];

    // Envoi du pseudo au serveur
    snprintf(buffer, BUFFER_SIZE, "%s", pseudo);
    if (send(sock, buffer, strlen(buffer), 0) < 0) 
    {
        error("Erreur lors de l'envoi du pseudo");
    }

    // Boucle principale de communication avec le serveur
    while (1) {
        // Lire les requêtes clavier de l'utilisateur
        printf("> ");
        if (fgets(buffer, BUFFER_SIZE, stdin) == NULL) {
            break; 
        }

        // Supprimer le caractère de nouvelle ligne s'il y en a un
        buffer[strcspn(buffer, "\n")] = '\0';

        // Envoyer le message au serveur
        if (send(sock, buffer, strlen(buffer), 0) < 0) {
            error("Erreur lors de l'envoi du message");
        }

        // Lire la réponse du serveur
        int bytes_received = recv(sock, buffer, BUFFER_SIZE - 1, 0);
        if (bytes_received < 0) 
        {
            error("Erreur lors de la réception de la réponse");
        } 
        else if (bytes_received == 0) 
        {
            printf("Le serveur a fermé la connexion.\n");
            break;
        }

        // Afficher la réponse
        buffer[bytes_received] = '\0';  // Terminer la chaîne reçue
        printf("Serveur: %s\n", buffer);
    }

    // Fermeture du socket si la communication prend fin
    close(sock);
    printf("Connexion fermée.\n");

    return 0;
}
