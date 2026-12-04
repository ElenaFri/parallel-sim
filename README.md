# sae-s31

## Sujet

- Ceci est une simulation _multiserveur_ d'un serveur de jeux, **v2.1**, qui sait :
    - Créer une base de données (en variable globale), qui sera exploitée par la suite ;
    - Consulter cette base soit pour
		- afficher la liste intégrale des jeux disponibles, ou pour
		- télécharger un ou plusieurs jeux proposés, un par un ;
    - Effacer le jeu téléchargé - sans pour autant toucher à la base de données créée au lancement du serveur ;
    - Lancer un jeu téléchargé, pour jouer en solo ou contre un autre joueur.
- Le client impose une exécution des opérations **en parallèle** :
	- Limiter la consommation de mémoire ;
	- Réduire au maximum les temps d'exécution.
- **Chaque serveur est spécialisé** dans une opération avec des codes différents : le serveur principal, qui ne contient plus le code correspondant aux opérations, lance le serveur dédié à chaque exécution d’une opération en lui transférant les arguments de celle-ci dont le code du jeu si nécessaire.

### Solution

La parallélisation pour **v2.1** se fait avec l'appel système `execv`.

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

- Dans `servers.c` :
	- La fonction _executeRequest()_ appelle désormais non pas des fonctions de `server.c` ou `launcher.c` pour effectuer les opérations du serveur, mais les serveurs dédiés, en utilisant _execv()_ (les arguments sont transmis séparément, sans interpréteur de commandes) ;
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
- Les serveurs de lancement transmettent la partie jouée au serveur principal par leur code de sortie (`2 × index d'adversaire + vainqueur`) : celui-ci l'enregistre puis affiche l'historique récapitulatif dans _end()_ avant de quitter ;
- Dans _Makefile_ :
	- Le fichier Makefile a été modifié de manière à inclure la compilation des nouveaux exécutables (la différence majeure étant que, justement, ils sont plusieurs à partir de cette version).

## Captures d'écran

Recherche (et téléchargement) d'un jeu :

![Search Server](screenshots/search_server.png)

Partie avec adversaire humain :

![Play Server](screenshots/play_combat_server.png)

## Livrables

- Afin de garantir l'autonomie et la facilité d'accès aux différentes versions, ces dernières ont chacune une branche dédiée sur le dépôt `sae-s31`. La branche introduite par ce README.md s'appelle `v_2_1_multi_execv`.
- Toutes les branches suivent la même convention de nommage : `v_<version>_<subversion>_<description>_<approche-utilisée>`

La liste exhaustive des branches est fournie sur `main`.
