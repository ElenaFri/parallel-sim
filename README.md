# sae-s31

## Sujet

- Ceci est une simulation _monolithique_ d'un serveur de jeux, **v1.1**, qui sait :
    - Créer une base de données (en variable globale), qui sera exploitée par la suite ;
    - Consulter cette base soit pour
		- afficher la liste intégrale des jeux disponibles, ou pour
		- télécharger un ou plusieurs jeux proposés, un par un ;
    - Effacer le jeu téléchargé - sans pour autant toucher à la base de données créée au lancement du serveur ;
    - Lancer un jeu téléchargé, pour jouer en solo ou contre un autre joueur.
- Le client impose une exécution des opérations **en parallèle** :
	- Limiter la consommation de mémoire ;
	- Réduire au maximum les temps d'exécution.
- Pour cette version 1.1, le serveur doit pouvoir lancer des opérations non bloquantes (flag == 1) en parallèle mais aussi être capable d’attendre la fin d’une opération bloquante (flag == 0).

### Solution

- La configuration du fork est limitée pour **vl.1** : rien n'est changé dans la base de données par le fils, par définition. Solutions :
	- utiliser le retour du fils (avec l' _exit_).
	- pipes, éventuellement... mais c'est compliqué à synchroniser.
- Pour l'instant, on ne sait pas partager la base de données, mais on pourra par la suite du cours. Les quatre premières opérations seront donc toujours réalisées par le serveur principal. L'utilisateur ne parle qu'au serveur principal.
- Si on considère que le serveur principal ne fait que recevoir des ordres : utiliser _wait()_ (mieux encore, _waitpid)_ si l'opération est bloquante (i.e. quand on attend un résultat), sinon rien.

### Code

Cette version présente les modifications suivantes par rapport à la version de base :

- Dans `server.c` :
	- À l'initialisation d'une requête d'opération (fonction `initRequest(int code, OpRequest* request)`), un flag est attribué à la requête, afin de distinguer les opérations bloquantes (i.e. les exécutions de jeu) des opérations non bloquantes ;
	- La duplication de processus par `fork()` est réalisée au sein de la fonction `executeRequest (OpRequest op)`, appelée par chaque point du menu. Le flag 0/1 permet alors de poser la condition du fork. Le père et le fils affichent des notifications permettant de les identifier et de suivre leur déroulement. Le père attend la fin du fils avec `waitpid()` ;
	- Dans la fonction `end()`, l'affichage des résultats globaux avec `viewHistory()` est actif : chaque fils transmet sa partie au père par son code de sortie (`2 × index d'adversaire + vainqueur`), que le père décode et enregistre dans son propre historique avant l'affichage final ;
- Dans `init.c` :
	- Un affichage est ajouté au début de la session, pour indiquer que c'est le père qui est aux commandes.

## Validation

Compiler le projet et exécuter les tests automatisés avec :

```sh
make test
make all
```

Le workflow GitHub Actions exécute ces étapes à chaque push et pull request.

## Contrôles

La navigation sur le serveur se fait via un menu pseudo-graphique : le joueur, qui s'appelle Tintin, est invité à saisir le nombre correspondant à son choix, de 1 à 7. Le menu est ensuite réaffiché en boucle jusqu'à ce que le joueur décide de partir.

## Captures d'écran

Début du jeu, le serveur s'annonce :

![Server greeting](screenshots/start.png)

Déroulement du jeu (solo, dans l'exemple ci-dessous, mais l'affichage du père et du fils est identique pour le mode combat) :

![Blocking operation](screenshots/solo_game_blocking.png)

Fin de jeu, le serveur vous dit au revoir :

![Server quitting](screenshots/end.png)

## Livrables

- Afin de garantir l'autonomie et la facilité d'accès aux différentes versions, ces dernières ont chacune une branche dédiée sur le dépôt `sae-s31` .La branche introduite par ce README.md s'appelle `v_1_1_mono_fork`.
- Toutes les branches suivent la même convention de nommage : `v_<version>_<subversion>_<description>_<approche-utilisée>`

La liste exhaustive des branches est fournie sur `main`.
