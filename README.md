# sae-s31

## Sujet

- Dans la version basique **v0**, une simulation de serveur de jeux qui sait :
	- Créer une base de données (en variable globale), qui sera exploitée par la suite ;
	- Consulter cette base soit pour
		- afficher la liste intégrale des jeux disponibles, ou pour
		- télécharger un ou plusieurs jeux proposés, un par un ;
	- Effacer le jeu téléchargé - sans pour autant toucher à la base de données créée au lancement du serveur ;
	- Lancer un jeu téléchargé, pour jouer en solo ou contre un autre joueur.
- Pour les versions de v1 à v3, le client impose une exécution des opération **en parallèle** :
	- Limiter la consommation de mémoire ;
	- Réduire au maximum les temps d'exécution.
- **V1**, monolithique :
	- **v1.1** : le serveur doit pouvoir lancer des opérations non bloquantes (flag == 0) en parallèle mais aussi être capable d’attendre la fin d’une opération bloquante (flag == 1) => _forks_
	- **v1.2** : le serveur est toujours issu d’un seul code mais intègre le partage de mémoire tout en maintenant la possibilité de parallélisation des exécutions => _threads_
- **V2**, basée sur un ensemble de serveurs => _exec()_, puis _pipes_
	- **v2.1** : Chaque serveur est spécialisé dans une opération (un serveur CombatServ, un serveur Jeu-Serv...) avec des codes différents du coup : le serveur principal, qui ne contient plus le code correspondant aux opérations, devra lancer le serveur dédié à chaque exécution d’une opération en lui transférant les arguments de celle-ci dont le code du jeu si nécessaire.
	- **v2.2** : Les serveurs dédiés sont toujours actifs : le serveur principal va juste leur transférer les arguments des opérations à exécuter.
- **V3**, les opérations étant exécutées sur une ou plusieurs machines distantes=> _sockets_

### Compléments apportés par PG le 25/10

- Faire les versions séparément (une branche par version).
- La configuration du fork est limitée pour **vl.1** : rien n'est changé dans la base de données par le fils, par définition. Solutions :
	- utiliser le retour du fils (avec l' _exit_).
	- pipes, éventuellement... mais c'est compliqué à synchroniser.
- Pour l'instant, on ne sait pas partager la base de données, mais on pourra par la suite du cours. Les quatre premières opérations seront donc toujours réalisées par le serveur principal. L'utilisateur ne parle qu'au serveur principal.
- Si on considère que le serveur principal ne fait que recevoir des ordres : utiliser _wait()_ (mieux encore, _waitpid)_ si l'opération est bloquante (i.e. quand on attend un résultat), sinon rien.
- Dans la **v1.2** : les threads permettent de résoudre le pb de la mémoire partagée, car ils partagent le même espace d'adressage. Mais chercher la petite bête... (s'il y a bcp de joueurs, p.ex.)
- Dans la **v2.1** : un _execv()_ avec les bons paramètres (i.e. le jeu complet en paramètre), car le code n'est plus recopié comme c'était le cas du _fork()_. Penser aussi aux pipes nommés, si on arrive à les mettre en place ici.
- Dans la **v2.2** : lancer les serveurs une fois pour toutes, en utilisant des pipes qui se parlent.
- Pour l'instant, on ne touche pas à la **v3**, qui sera à faire avec des sockets.

## Contrôles

La navigation sur le serveur se fait via un menu pseudo-graphique : le joueur, qui s'appelle Tintin, est invité à saisir le nombre correspondant à son choix, de 1 à 7. Le menu est ensuite réaffiché en boucle jusqu'à ce que le joueur décide de partir.

#### Explication des points du menu :

1. Permet de vérifier si un jeu est bien dans la base. Attention, dans cette première version du programme, il est impératif de saisir le nom du jeu correctement, en entier et en respectant la casse. Si le jeu est disponible, le serveur propose de le télécharger dans la foulée - mais le joueur peut tout à fait refuser de le faire.

2. Affiche tous les jeux enregistrées dans la base de données du serveur, y compris ceux rajoutés par le joueur pendant la session. Sont affichés pour chaque jeu son statut (converti en français : _Indisponible_, _Prêt_, _En attente_, _En cours de traitement_, _Terminé_, _Erreur_) et la taille du code en MiO.

3. Permet d'ajouter et de télécharger un jeu qui n'est pas proposé directement sur le serveur. Le lien de téléchargement, ainsi que le nom du jeu sont fournis par le joueur. Des contraintes de syntaxes minimales sont à respecter en saisissant l'URL, sinon le joueur est obligé soit de recommencer la saisie, soit d'abandonner.

4. Efface un jeu téléchargé. Attention, il est impossible de supprimer un jeu de la base des données depuis le menu ! Seul son code sera effacé de la mémoire.

5. Lance un jeu (saisi au clavier quand demandé) en mode solo, _i.e._ contre l'ordinateur. On ne peut lancer, bien entendu, qu'un jeu qui a été téléchargé au préalable, mais le jouer peut le faire immédiatement s'il le souhaite. Pour afficher le résultat de la partie, il suffit d'attendre la fin du jeu. Dans notre simulation, ce dernier dure 20 secondes.

6. Lance un jeu (saisi au clavier quand demandé) en mode combat, _i.e._ contre un adversaire pioché au sort dans la liste des personnes présentes sur le serveur - qui sont tous des personnages de la BD éponyme. Même principe que pour le jeu en solo : le jeu doit avoir été téléchargé, mais le jouer peut le faire immédiatement s'il le souhaite. Pour afficher le résultat de la partie, il faut appuyer sur la touche `Enter`.

7. Permet de quitter le serveur. Celui-ci affiche un recapitulatif des parties jouées, les deux modes confondus (numéro de la partie, nom du jeu, adversaire, gagnant) et salue le joueur avant de couper.

## Captures d'écran

Affichage de tous les jeux disponibles :
![Affichage de tous les jeux disponibles](screenshots/table-view.jpg)

Télécharger un jeu qui est dans la base de données - ou qui n'y est pas :
![Recherche d'un jeu sur le serveur et son téléchargement](screenshots/search-and-download.jpg)

Jeu en mode solo. Il dure 20 secondes, les points marquant la progression :
![Attente](screenshots/solo-mode-1.jpg)

![Résultat](screenshots/solo-mode-2.jpg)

Jeu en mode combat. Il faut appuyer sur `Enter` pour obtenir le résultat :
![Attente](screenshots/combat-mode-1.jpg)

![Résultat](screenshots/combat-mode-2.jpg)

Récapitulatif des parties. S'affiche automatiquement à la fin de la session :
![Historique](screenshots/history.jpg)

## Livrables

- Conformément à la demande du client, l'application est compilée avec une seule commande, `make` (voir _Makefile_). À moins d'avoir fait un `make clean` préalablement, seuls les fichiers mis à jour et ceux qui dépendent de ces derniers sont (re)compilés.
- **_V0_** : après avoir peuplé la base de données (struct `Memory`), on accède à un menu permettant de manipuler (en simulation uniquement) les jeux qu'elle contient (en utilisant la struct `OpRequest`, conformément à l'énoncé). Le code a été testé manuellement pour les fonctionnalités et avec Valgrind pour les fuites de mémoire et autres erreurs potentielles.

