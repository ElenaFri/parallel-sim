#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netdb.h>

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
void communicate_with_server()
{
    char buffer[BUFFER_SIZE];

    // Attendre la confirmation du serveur
    int bytes_received = recv(socket_fd, buffer, BUFFER_SIZE - 1, 0);
    if (bytes_received > 0) 
    {
        buffer[bytes_received] = '\0';
        printf("Confirmation reçue : %s\n", buffer);

        // Envoyer le pseudo
        if (send(socket_fd, pseudo, strlen(pseudo), 0) < 0) 
        {
            perror("Erreur lors de l'envoi du pseudo");
        }
        else 
        {
            printf("Pseudo envoyé au serveur\n");
        }
    }
    else if (bytes_received == 0) 
    {
        printf("Le serveur a fermé la connexion.\n");
    }
    else 
    {
        perror("Erreur lors de la réception de la confirmation");
    }

    // Boucle principale de communication avec le serveur
    while (1) 
    {
        // Attendre un message du serveur
        int bytes_received = recv(socket_fd, buffer, BUFFER_SIZE - 1, 0);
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
        printf("Serveur: %s\n", buffer+1); // On affiche pas le 1er char puisque c'est un code 

        // Si le premier octet du message est 1, c'est qu'une réponse est attendue
        if (buffer[0] == 1)
        {
            printf("Veuillez entrer votre réponse : ");
            fgets(buffer, BUFFER_SIZE, stdin);

            // Supprimer le caractère de nouvelle ligne (\n) de fgets
            buffer[strcspn(buffer, "\n")] = '\0';

            // Envoyer la réponse au serveur
            if (send(socket_fd, buffer, strlen(buffer), 0) < 0)
            {
                perror("Erreur lors de l'envoi de la réponse");
            }
            else
            {
                printf("Réponse envoyée au serveur\n");
            }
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
