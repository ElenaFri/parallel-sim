// common.h
#pragma once

typedef struct {
    int code; // Code de l'opération : 1-recherche, 2-liste, 3-ajout,
              // 4-suppression, 5-simulation solo, 6-simulation combat
    char name[25];
    char url[200]; // Adresse de téléchargement (pour l'ajout)
    int flag; // 1 si opération bloquante, 0 si opération non bloquante
} OpRequest;

typedef struct {
    int result; // -1 pour échec, 0 ou autre valeur pour succès
    char message[256]; // Message de réponse
    float size; // Taille en MiO (utilisé pour certaines opérations)
} OpResponse;
