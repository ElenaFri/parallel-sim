# sae-s31

### Sujet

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
- V1, monolithique :
	- **v1.1** : le serveur doit pouvoir lancer des opérations non bloquantes (flag == 0) en parallèle mais
aussi être capable d’attendre la fin d’une opération bloquante (flag == 1) => _forks_
	- **v1.2** : le serveur est toujours issu d’un seul code mais intègre le partage de mémoire tout en
maintenant la possibilité de parallélisation des exécutions => _threads_
- **V2**, basée sur un ensemble de serveurs => _pipes ?_
- **V3**, les opérations étant exécutées sur une ou plusieurs machines distantes=> _sockets_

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

### Livrables

- Conformément à la demande du client, l'application est compilée avec une seule commande, `make` (voir _Makefile_). À moins d'avoir fait un `make clean` préalablement, seuls les fichiers mis à jour et ceux qui dépendent de ces derniers sont (re)compilés.
- V0 : après avoir peuplé la base de données (struct 'Memory'), on accède à un menu permettant de manipuler (en simulation uniquement) les jeux qu'elle contient.

