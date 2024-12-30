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

### Compléments apportés par PG le 25/10

- La parallélisation pour **vl.2** se fait avec des threads (penser à inclure le flag nécessaire dans le Makefile), avec le même espace d'adressage.
- On ne peut pas utiliser _wait()_ / _waitpid)_ car les processus ne s'arrêtent jamais.

## Contrôles

La navigation sur le serveur se fait via un menu pseudo-graphique : le joueur, qui s'appelle Tintin, est invité à saisir le nombre correspondant à son choix, de 1 à 7. Le menu est ensuite réaffiché en boucle jusqu'à ce que le joueur décide de partir.

#### Explication des points du menu :

_ À modifier cette partie :_
_1. Permet de vérifier si un jeu est bien dans la base. Attention, dans cette première version du programme, il est impératif de saisir le nom du jeu correctement, en entier et en respectant la casse. Si le jeu est disponible, le serveur propose de le télécharger dans la foulée - mais le joueur peut tout à fait refuser de le faire._

_2. Affiche tous les jeux enregistrées dans la base de données du serveur, y compris ceux rajoutés par le joueur pendant la session. Sont affichés pour chaque jeu son statut (converti en français : _Indisponible_, _Prêt_, _En attente_, _En cours de traitement_, _Terminé_, _Erreur_) et la taille du code en MiO._

_3. Permet d'ajouter et de télécharger un jeu qui n'est pas proposé directement sur le serveur. Le lien de téléchargement, ainsi que le nom du jeu sont fournis par le joueur. Des contraintes de syntaxes minimales sont à respecter en saisissant l'URL, sinon le joueur est obligé soit de recommencer la saisie, soit d'abandonner._

_4. Efface un jeu téléchargé. Attention, il est impossible de supprimer un jeu de la base des données depuis le menu ! Seul son code sera effacé de la mémoire._

_5. Lance un jeu (saisi au clavier quand demandé) en mode solo, _i.e._ contre l'ordinateur. On ne peut lancer, bien entendu, qu'un jeu qui a été téléchargé au préalable, mais le jouer peut le faire immédiatement s'il le souhaite. Pour afficher le résultat de la partie, il suffit d'attendre la fin du jeu. Dans notre simulation, ce dernier dure 20 secondes._

_6. Lance un jeu (saisi au clavier quand demandé) en mode combat, _i.e._ contre un adversaire pioché au sort dans la liste des personnes présentes sur le serveur - qui sont tous des personnages de la BD éponyme. Même principe que pour le jeu en solo : le jeu doit avoir été téléchargé, mais le jouer peut le faire immédiatement s'il le souhaite. Pour afficher le résultat de la partie, il faut appuyer sur la touche `Enter`._

_7. Permet de quitter le serveur. Celui-ci affiche un recapitulatif des parties jouées, les deux modes confondus (numéro de la partie, nom du jeu, adversaire, gagnant) et salue le joueur avant de couper._

## Captures d'écran

_À fournir_

## Livrables

- Afin de garantir l'autonomie et la facilité d'accès aux différentes versions, ces dernières ont chacune une branche dédiée sur le dépôt `sae-s31`. La branche introduite par ce README.md s'appelle `v_1_2_mono_thread`.
- Toutes les branches suivent la même convention de nommage : `v_<version>_<subversion>_<description>_<approche-utilisée>`

La liste exhaustive des branches est fournie sur `main`.
