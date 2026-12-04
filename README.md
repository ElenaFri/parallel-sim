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

## Validation

Compiler le projet et exécuter les tests automatisés avec :

```sh
make test
make all
```

Le workflow GitHub Actions exécute ces deux étapes à chaque push et pull request.

## Contrôles

La navigation sur le serveur se fait via un menu pseudo-graphique : le joueur, qui s'appelle Tintin, est invité à saisir le nombre correspondant à son choix, de 1 à 7. Le menu est ensuite réaffiché en boucle jusqu'à ce que le joueur décide de partir.

## Code

Cette version présente les modifications suivantes par rapport à la version 2.1 :

- Dans `servers.c` :
	- La fonction _launchServers()_ a été ajoutée, permettant de la lancer les serveurs de sous-traitance en mode attente, assurée par une boucle infinie ;
		- Chaque serveur est lancé dans le processus fils d'un fork ;
		- Son PID est récupéré et stocké dans un tableau (actuellement utilisé pour enrichir l'affichage et surtout, arrêter les serveurs de manière efficace) ;
		- La duplication de descripteurs de fichiers ( `dup2()` ) est utilisée pour créer un canal de communication ; 
		- C'est également dans _launchServer()_ qu'est initialisée désormais la variable d'environnement permettant d'utiliser la mémoire partagée (i.e. la base de données de jeux) ;
	- Ce nouveau aménagement simplifie à l'extrême la fonction _executeRequest()_, qui ne fait plus qu'envoyer, en écrivant dans un pipe, la demande d'opération au serveur concerné ;
	- La localisation du menu a changé : le premier affichage est toujours assuré par la fonction _menu()_, alors que les rappels / réaffichages ont été déplacés dans les serveurs dédiés pour éviter les interférences avec les messages de ces serveurs.
- Un pipe de retour (descripteur 3, hérité par les serveurs dédiés) transmet les résultats des parties aux serveurs de lancement ; le serveur principal le draine sans bloquer dans _end()_ et affiche l'historique récapitulatif avant de quitter (une partie encore en cours au moment de quitter n'est pas collectée, les opérations étant asynchrones) ;
- Les échanges sur les pipes utilisent des lectures et écritures complètes (_read_all_/_write_all_), robustes aux écritures partielles ;
- Dans le répertoire `servers/` :
	- Les serveurs restent actifs en permanence ;
	- À la lecture d'une requête d'opération envoyée via un pipe, serveur vérifie si le code de celle-ci est le bon, exécute l'opération et réaffiche le menu.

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
