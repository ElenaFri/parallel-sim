#pragma once

#define BUFFER_SIZE 1024

/* Structures */
typedef struct {
	int code;
    char buffer[1024];
} ServerAnswer;


/* Code
0: Client connecté
1: Réponse
2: Pose une question
*/