# sae-s31

## Sujet

- Ceci est une simulation _monolithique_ d'un serveur de jeux, **v1.2**, qui sait :
    - Créer une base de données (en variable globale), qui sera exploitée par la suite ;
    - Consulter cette base soit pour
		- afficher la liste intégrale des jeux disponibles, ou pour
		- télécharger un ou plusieurs jeux proposés, un par un ;
    - Effacer le jeu téléchargé - sans pour autant toucher à la base de données créée au lancement du serveur ;
    - Lancer un jeu téléchargé, pour jouer en solo ou contre un autre joueur.
- Le client impose une exécution des opérations **en parallèle** :
	- Limiter la consommation de mémoire ;
	- Réduire au maximum les temps d'exécution.
- Pour cette version 1.2, le serveur est toujours issu d’un seul code mais intègre le partage de mémoire tout en maintenant la possibilité de parallélisation des exécutions.
- L'historique des parties à la fin du jeu peut donc être affichée sans problème.

### Solution

- La parallélisation pour **vl.2** se fait avec des threads (penser à inclure le flag nécessaire dans le Makefile), avec le même espace d'adressage.
- On ne peut pas utiliser _wait()_ / _waitpid)_ car les processus ne s'arrêtent jamais.

## Validation

Compiler le projet et exécuter les tests automatisés avec :

```sh
make test
make all
```

Le workflow GitHub Actions exécute ces étapes à chaque push et pull request.

## Contrôles

La navigation sur le serveur se fait via un menu pseudo-graphique : le joueur, qui s'appelle Tintin, est invité à saisir le nombre correspondant à son choix, de 1 à 7. Le menu est ensuite réaffiché en boucle jusqu'à ce que le joueur décide de partir.

## Code

Cette version présente les modifications suivantes par rapport à la version de base :

- Dans `server.c` :
	- À l'initialisation d'une requête d'opération (fonction `initRequest(int code, OpRequest* request)`), un flag est attribué à la requête, afin de marquer les opérations qui seront réalisées par un thread (i.e. les exécutions de jeu) ;
	- Un thread est créé au sein de la fonction `executeRequest (OpRequest op)`, appelée par chaque point du menu. Le flag 0/1 permet alors de poser la condition de `pthread_create()`. Cette fonction exploite un _mutex_ et une variable globale, `threadFinished` (voir ci-dessous), pour savoir quand le thread a terminé ; 
	- Dans la fonction `end()`, l'affichage des résultats globaux avec `viewHistory()` est actif : les sessions créées par les threads sont directement visibles du processus, puisque l'espace d'adressage est partagé. En outre, l'affichage a été amélioré pour cette fonction, suivant si un ou des threads ont été utilisé(s) ;
- Dans `launcher.c` :
	- Dans les fonctions `playSolo(char* name)` et `playCombat(char* name)`, la fin du processus est contrôlée via le flag global `threadFinished` initialisé à 0 dans `server.c` et réinitialisé à 1 ici ; 
	- Le thread est « verrouillé » par un _mutex_ (instruction `pthread_mutex_lock(&mutex);`). Le thread attend la fin du jeu lancé avec l'instruction `pthread_cond_signal(&cond);` et « se réveille » avec `pthread_mutex_unlock(&mutex);` ;
- Dans `init.c` :
	- Un affichage est ajouté au début de la session, pour indiquer que c'est le serveur qui est aux commandes et qu'il va utiliser les threads pour certaines opérations.


## Captures d'écran

Début du jeu, le serveur s'annonce :

![Server greeting](screenshots/start.png)

Déroulement du jeu, en mode combat ; affichage du thread :

![Game launching with thread](screenshots/game.png)

Récapitulatif global affiché à la fin de la session :

![Game history](screenshots/history.png)

## Livrables

- Afin de garantir l'autonomie et la facilité d'accès aux différentes versions, ces dernières ont chacune une branche dédiée sur le dépôt `sae-s31`. La branche introduite par ce README.md s'appelle `v_1_2_mono_thread`.
- Toutes les branches suivent la même convention de nommage : `v_<version>_<subversion>_<description>_<approche-utilisée>`

La liste exhaustive des branches est fournie sur `main`.
