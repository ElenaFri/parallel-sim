# sae-s31

## Sujet

- Ceci est une simulation __ d'un serveur de jeux, **v2.2**, qui sait :
    - Créer une base de données (en variable globale), qui sera exploitée par la suite ;
    - Consulter cette base soit pour
		- afficher la liste intégrale des jeux disponibles, ou pour
		- télécharger un ou plusieurs jeux proposés ;
    - Effacer le jeu téléchargé - sans pour autant toucher à la base de données créée au lancement du serveur ;
    - Lancer un jeu téléchargé, pour jouer en solo ou contre un autre joueur.
- Le client impose une exécution des opérations **en parallèle** :
	- Un serveur dédié répond de chaque opération.
	- Les serveurs sont toujours actifs : le serveur principal va juste leur transférer les arguments des opérations à exécuter.

### Solution

La parallélisation pour **v2.2** se fait avec des pipes.

## Contrôles

La navigation sur le serveur se fait via un menu pseudo-graphique : le joueur, qui s'appelle Tintin, est invité à saisir le nombre correspondant à son choix, de 1 à 7. Le menu est ensuite réaffiché en boucle jusqu'à ce que le joueur décide de partir.

## Code

Cette version présente les modifications suivantes par rapport à la version de base :

_(à modifier, bien sûr)_

- Dans `servers.c` :
	- La fonction _executeRequest()_ appelle désormais non pas des fonctions de `server.c` ou `launcher.c` pour effectuer les opérations du serveur, mais les serveurs dédiées, en utilisant _execv()_ ou _system()_ ;
	- En adéquation avec ce comportement modifié, les fonctions implémentant les opérations du serveur ( _searchGame(), listGames(), loadGame(), delGame()_ ) ont été supprimées ;
	- Du code implémentant la mémoire partagée a été rajouté ;
	- Ajouté également des messages à l'attention de l'utilisateur, révélant la présence et les actions du serveur principal, opposé aux serveurs spécialisés ;
- Dans `launcher.c` :
	- Les fonctions implémentant les opérations du serveur ( _playSolo(), playCombat()_ ) ont été supprimées ;
- Dans le répertoire `servers/` nouvellement créé dans `src/` et `obj/`, respectivement :
	- Un fichier `*.c` par opération a été créée dans le répertoire des sources, encapsulant la logique de chaque opération distincte, qu'il s'agisse de celles bloquantes ou non-bloquantes ;
	- De même dans le répertoire des fichiers objets, un fichier `*.o` est créé à la compilation, pour chaque serveur spécialisé ;
	- Du code implémentant la mémoire partagée a été rajouté aux serveurs, la bibliothèque `sys/shm.h` nécessaire au fonctionnement de celle-ci, importée ;
	- Tous les serveurs sont verbeux et affichent des informations sur leurs actions ;
- Dans _Makefile_ :
	- Le fichier Makefile a été modifié de manière à inclure la compilation des nouveaux exécutables (la différence majeure étant que, justement, ils sont plusieurs à partir de cette version).

## Captures d'écran

Les PIDs des serveurs dédiés sont affichés au lancement du jeu :

![Server PIDs](screenshots/server_pids.png)

Voici deux exemples de serveurs :

![load_server](screenshots/load_server.png)

![game_server](screenshots/game_server.png)

`execution_time.txt`, fichier d'agrégation des opérations lancées par le serveur principal et des temps d'exécution correspondants :

![execution_time.txt](screenshots/execution_time.png)

## Livrables

- Afin de garantir l'autonomie et la facilité d'accès aux différentes versions, ces dernières ont chacune une branche dédiée sur le dépôt `sae-s31`. La branche introduite par ce README.md s'appelle `v_2_2_multi_pipe`.
- Toutes les branches suivent la même convention de nommage : `v_<version>_<subversion>_<description>_<approche-utilisée>`

La liste exhaustive des branches est fournie sur `main`.
