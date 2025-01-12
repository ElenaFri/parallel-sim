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

    // Envoi du pseudo au serveur
    snprintf(buffer, BUFFER_SIZE, "%s", pseudo);
    if (send(socket_fd, buffer, strlen(buffer), 0) < 0) 
    {
        error("Erreur lors de l'envoi du pseudo");
    }
    else
    {
        printf("Pseudo %s envoyer au serveur", pseudo);
    }

    // Boucle principale de communication avec le serveur
    while (1) 
    {
        // Lire la réponse du serveur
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
        printf("Serveur: %s\n", buffer);
    }
}


// Client de la V3.0
int main(int argc, char* argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <server_address> <port> <pseudo>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    // Lecture des parametres d'entrées
    // Addresse serveur
    strncpy(server, argv[1], sizeof(server) - 1);
    server[sizeof(server) - 1] = '\0';
    // Port
    strncpy(port, argv[2], sizeof(port) - 1);
    port[sizeof(port) - 1] = '\0';
    // Pseudo
    strncpy(pseudo, argv[3], sizeof(pseudo) - 1); // Copie sécurisée
    pseudo[sizeof(pseudo) - 1] = '\0'; // Ajout du terminateur

    printf("Ouverture d'une connection sur le serveur %s avec le port %s et le pseudo %s\n", server, port, pseudo);

    int status;
    struct addrinfo hints;  // filtre les infos de l'adresse serveur
    struct addrinfo* servinfo;  // pointe sur les infos de l'adresse serveur

    memset(&hints, 0, sizeof hints);  // voir si la struct est vide
    hints.ai_family = AF_INET;        // IPv4
    hints.ai_socktype = SOCK_STREAM;  // TCP

    // info du serveur
    status = getaddrinfo(server, port, &hints, &servinfo);
    if (status != 0)
    {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
        return 1;
    }
    printf("client: info récupérées\n");

    // création du socket
    socket_fd = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
    if (socket_fd == -1) {
        perror("socket");
        return -1;
    }
    printf("client: socket créé\n");

    // connection au serveur
    if (connect(socket_fd, servinfo->ai_addr, servinfo->ai_addrlen) == -1)
    {
        perror("Connection failed");
        close(socket_fd);
        return -1;
    }
    freeaddrinfo(servinfo);
    printf("Connexion réussie au serveur %s:%d en tant que %s\n", server, port, pseudo);

    // Lancer la communication avec le serveur
    communicate_with_server();

    // Fermeture du socket si la communication prend fin
    close(socket_fd);
    printf("Connexion fermée.\n");

    return 0;
}
