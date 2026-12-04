/* Catalogue de jeux et logique partagée entre toutes les versions.
 * Portage JavaScript fidèle du comportement des programmes C corrigés. */
"use strict";

const SAE = (globalThis.SAE = globalThis.SAE || {});

SAE.GAMES_NB = 20;

const DEFAULT_GAMES = [
    "Echecs", "Dames", "Go", "Scrabble", "Tetris", "Snake", "Mahjong",
    "Dominos", "Backgammon", "Bataille navale"
];

const OPPONENTS = [
    "Capitaine Haddock",
    "Professeur Tournesol",
    "Milou",
    "Bianca Castafiore",
    "Dupont et Dupond"
];

const STATUS_LABELS = {
    UNAVAILABLE: "Indisponible",
    READY: "Pret",
    PENDING: "En attente",
    RUNNING: "En cours de traitement",
    COMPLETE: "Termine",
    FAILED: "Erreur"
};

const MENU_TEXT =
    "\n1 - Rechercher un jeu\n" +
    "2 - Afficher tous les jeux disponibles\n" +
    "3 - Télécharger un nouveau jeu\n" +
    "4 - Effacer un jeu téléchargé\n" +
    "5 - Lancer un jeu en solo\n" +
    "6 - Lancer un jeu en mode combat\n" +
    "7 - Quitter\n\t";

/* Constantes partagées entre scripts : exposées via SAE pour être
 * accessibles aussi bien dans le navigateur (scripts classiques) que
 * dans les modules Node des tests. */
SAE.DEFAULT_GAMES = DEFAULT_GAMES;
SAE.OPPONENTS = OPPONENTS;
SAE.MENU_TEXT = MENU_TEXT;

/* Fabrique un "Memory" : catalogue initial + statuts par jeu. */
SAE.createMemory = function () {
    const games = [];
    for (const name of DEFAULT_GAMES) {
        games.push({
            name,
            size: SAE.randomSize(),
            downloaded: false
        });
    }
    while (games.length < SAE.GAMES_NB) {
        games.push({ name: "", size: 0, downloaded: false });
    }
    return { games };
};

SAE.randomSize = function () {
    return (1 + Math.floor(Math.random() * 1000)) + Math.random();
};

SAE.formatSize = function (size) {
    return size.toFixed(2);
};

/* Renvoie l'indice du jeu correspondant au nom : correspondance exacte
 * (casse ignorée) prioritaire, à défaut correspondance partielle
 * (sous-chaîne, casse ignorée). -1 si rien n'est trouvé. */
SAE.getGameIndex = function (memory, name) {
    if (!name) return -1;
    /* Casse et accents ignorés : « ÉCHECS » comme « eche » trouvent « Echecs ». */
    const fold = (text) => text.normalize("NFD").replace(/\p{Diacritic}/gu, "").toLowerCase();
    const target = fold(name);
    for (let i = 0; i < memory.games.length; i++) {
        const gameName = memory.games[i].name;
        if (gameName && fold(gameName) === target) return i;
    }
    for (let i = 0; i < memory.games.length; i++) {
        const gameName = memory.games[i].name;
        if (gameName && fold(gameName).includes(target)) return i;
    }
    return -1;
};

SAE.addGame = function (memory, name) {
    if (!name || name.length >= 25) return -1;
    const existing = SAE.getGameIndex(memory, name);
    if (existing >= 0) return existing;
    for (let i = 0; i < memory.games.length; i++) {
        if (memory.games[i].name === "") {
            memory.games[i] = { name, size: SAE.randomSize(), downloaded: false };
            return i;
        }
    }
    return -1;
};

SAE.statusToString = function (status) {
    return STATUS_LABELS[status] || "N/A";
};

/* Mêmes règles de validation d'URL que isValidDownloadUrl(). */
SAE.isValidUrl = function (url) {
    let host = null;
    if (url.startsWith("http://")) host = url.slice(7);
    else if (url.startsWith("https://")) host = url.slice(8);
    else if (url.startsWith("ftp://")) host = url.slice(6);
    else if (url.startsWith("www.")) host = url.slice(4);
    if (host === null || host === "") return false;
    return !"/?:".includes(host[0]);
};

/* Renvoie true si le nom désigne plusieurs personnes ("Dupont et Dupond"),
 * pour accorder les verbes au pluriel. */
SAE.isPluralName = function (name) {
    return typeof name === "string" && name.includes(" et ");
};

/* Même algorithme d'extraction que gameNameFromUrl(). */
SAE.gameNameFromUrl = function (url) {
    let host;
    if (url.startsWith("http://")) host = url.slice(7);
    else if (url.startsWith("https://")) host = url.slice(8);
    else if (url.startsWith("ftp://")) host = url.slice(6);
    else if (url.startsWith("www.")) host = url;
    else return null;

    let hostLength = host.search(/[/?:#]/);
    if (hostLength < 0) hostLength = host.length;
    if (hostLength === 0) return null;
    if (hostLength >= 4 && host.startsWith("www.")) {
        host = host.slice(4);
        hostLength -= 4;
    }
    let nameLength = host.indexOf(".");
    if (nameLength < 0) nameLength = host.length;
    if (nameLength === 0 || nameLength > hostLength || nameLength >= 25) return null;
    const name = host.slice(0, nameLength);
    return name.charAt(0).toUpperCase() + name.slice(1);
};

/* Validation du choix de menu : entiers de 1 à 7 uniquement. */
SAE.parseMenuChoice = function (input) {
    const value = Number.parseInt(input, 10);
    if (!Number.isInteger(value) || value < 1 || value > 7) return -1;
    if (String(input).trim() !== String(value)) return -1;
    return value;
};
