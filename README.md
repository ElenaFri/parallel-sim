# sae-s31

## Sujet

- Ceci est une simulation _distante_ d'un serveur de jeux, **v3.0**, qui sait :
    - Créer une base de données, exploitée par la suite ;
    - Consulter cette base soit pour
		- afficher la liste intégrale des jeux disponibles, ou pour
		- télécharger un ou plusieurs jeux proposés ;
    - Effacer le jeu téléchargé - sans pour autant toucher à la base de données créée au lancement du serveur ;
    - Lancer un jeu téléchargé, pour jouer en solo ou contre un autre joueur.
- Le client impose une exécution des opérations **en parallèle**.
	- La parallélisation pour **v3.0** se fait en réseau : les opérations du jeu sont réalisées sur une ou plusieurs machines distante(s).

### Solution

Il est recommandé d'utiliser soit les sockets, soit RPC ( _Remote Procedure Call_).

## Contrôles

La navigation sur le serveur se fait via un menu pseudo-graphique. Le joueur se connecte avec son client et est invité à saisir le nombre correspondant à son choix, de 1 à 7. Le menu est ensuite réaffiché en boucle jusqu'à ce que le joueur décide de partir.

## Code

Cette version présente de nombreuses modifications par rapport aux précédentes, liées à son architecture client-serveur.

Ainsi a-t-on les éléments suivants du côté **serveur** :

- Une liste de clients est stockée sur la mémoire globale du serveur. Elle contient leur numéros de socket, leurs pseudos, le statut de leurs jeux, ainsi que la liste des pipes servant à communiquer avec les serveurs dédiés ;
- La boucle principale du serveur se charge d'accepter les connexions, de mettre à jour la mémoire globale et de lancer des threads à part pour communiquer avec chaque client ;
- Dans chaque thread dédié à la communication avec un client, le serveur traite les requêtes de celui-ci pour demander qu’elles soient exécutées (code de l'opération + informations complémentaires si besoin) ;
- Chaque fois qu’un serveur dédié reçoit une nouvelle requête, il crée un nouveau thread qui se charge de l'exécuter, afin de rester disponible dans le cas ou d'autres requêtes lui parviennent ;
- Pour communiquer avec le serveur, le serveur dédié envoie dans un pipe ce que le serveur doit envoyer au client ;
- Pour signaler au serveur qu'il attend une réaction, il envoie dans le pipe le message spécial "entrer", dans ce cas le serveur le communique au client pour attendre sa réponse.

- À la déconnexion (choix 7 du menu), le thread du client lui envoie le tableau récapitulatif de ses parties — stockées dans la mémoire partagée du serveur — avant les salutations de fin.

Et du côté **client** :

- Le client se connecte au serveur puis attend un message de confirmation ;
- Il envoie ensuite son pseudo au serveur ;
- Puis, dans une boucle, il attend les messages du serveur et les affiche ;
- Le premier octet du contenu d'un message serveur sert de code : `1` demande une réponse saisie au clavier, `2` affiche une notification. Les réponses du client sont de type `0`.
- Les messages TCP et les messages dans les pipes sont encadrés par une longueur de 32 bits en ordre réseau ; cela évite de dépendre de la fragmentation ou de la fusion des lectures/écritures. Les messages des pipes contiennent aussi leur terminateur nul.
- Le mot-clé `fin` est utilisé dans les pipes des clients pour notifier la fin d'une opération au serveur principal ; `entrer` demande au serveur principal d'attendre une réponse du client.

## Captures d'écran

_à fournir_

## Validation

Compiler le projet et exécuter les tests automatisés avec :

```sh
make test
make all
```

Le workflow GitHub Actions exécute ces étapes à chaque push et pull request.

## Livrables

- `make` compile les exécutables ; `make test` lance les tests unitaires du catalogue de jeux, du lanceur de parties et du protocole de communication.
- Afin de garantir l'autonomie et la facilité d'accès aux différentes versions, ces dernières ont chacune une branche dédiée sur le dépôt `sae-s31`. La branche introduite par ce README.md s'appelle `v_3_0_network_socket`. C'est la dernière version du serveur, fonctionnant à distance.
- Toutes les branches suivent la même convention de nommage : `v_<version>_<subversion>_<description>_<approche-utilisée>`

La liste exhaustive des branches est fournie sur `main`.
