# Démo GitHub Pages - SAE S3.1, serveur de jeux

Cette branche (`gh-pages`) héberge une démo statique et interactive du projet :
une interface minimaliste permet de choisir un mode - c'est-à-dire une des six
versions du serveur - puis de la « lancer » dans un terminal simulé et d'y
jouer exactement comme avec le programme C (menu 1–7, recherche, liste,
téléchargement par URL, suppression, partie solo ou combat, historique).

## Activer la démo

1. Pousser cette branche : `git push -u origin gh-pages`.
2. Sur GitHub : *Settings → Pages → Build and deployment → Source : Deploy from
   a branch*, choisir la branche `gh-pages` et le dossier `/ (root)`.
3. La démo est alors servie sur `https://<compte>.github.io/<dépôt>/`.

## Contenu

- `index.html`, `style.css` : interface (sélecteur de version, vitesse,
  terminal, ligne de saisie).
- `js/core.js` : catalogue de jeux, validation d'URL et de saisies (portage des
  fonctions C corrigées : `addGame`, `gameNameFromUrl`, `parseMenuChoice`,
  `isValidDownloadUrl`…).
- `js/engine.js` : moteur asynchrone (temporisation à vitesse réglable, saisie
  ligne à ligne, barre de téléchargement en 50 pas).
- `js/versions.js` : les six versions, avec leurs messages propres -
  v0 (séquentiel), v1.1 (fork), v1.2 (threads), v2.1 (execv), v2.2 (pipes,
  six serveurs persistants avec leurs PID), v3.0 (client TCP, confirmation,
  serveurs distants).
- `js/ascii-art.txt` + `js/welcome-art.js` : portrait de Tintin affiché à
  l'accueil ; le second est généré du premier par
  `node generate-welcome-art.js`.
- `selftest.js` : tests de non-régression exécutables avec `node selftest.js`
  (chargement des scripts façon navigateur via `vm`, DOM simulé, sessions
  scriptées par version, présence du menu).
- `preview.js` : aperçu en console d'une session scriptée, ex. `node preview.js v_2_2_multi_pipe 2 7`.
- `preview-welcome.js` : aperçu de l'écran d'accueil (portrait + intro).

## Honnêteté technique

Un navigateur ne peut pas exécuter les programmes C tels quels : `fork`, les
pipes et la mémoire partagée System V n'existent pas en WebAssembly standard,
et GitHub Pages ne permet pas les en-têtes COOP/COEP nécessaires aux threads
partagés. La démo est donc un **portage JavaScript fidèle du comportement
observable** des versions corrigées (mêmes menus, mêmes messages, mêmes
durées, mêmes règles de validation) ; les mécanismes de parallélisation sont
simulés, leurs messages et leur ordre d'affichage étant reproduits.

## Crédits

Projet SAE S3.1 - IUT Robert Schuman (Université de Strasbourg).

Version originale : 2024. Reprise : 2026.

- Concept, cahier des charges (et note du projet) : Pierre Gançarski.
- Interface et démo : Elena Frison.
- Développement : Elena Frison, Martin Frison et Yasmine Chettati.

Le code source réel de chaque version se trouve sur les branches
`v_0_base`, `v_1_1_mono_fork`, `v_1_2_mono_thread`, `v_2_1_multi_execv`,
`v_2_2_multi_pipe` et `v_3_0_network_socket`.
