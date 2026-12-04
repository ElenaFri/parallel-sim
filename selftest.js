/* Tests de la démo : exécuter avec `node selftest.js`.
 * Chaque version est jouée en session scriptée contre une console virtuelle,
 * et les messages clés (propres à chaque version) sont vérifiés. */
"use strict";

const path = require("path");
const fs = require("fs");
const vm = require("vm");
require(path.join(__dirname, "js", "core.js"));
require(path.join(__dirname, "js", "engine.js"));
require(path.join(__dirname, "js", "versions.js"));
require(path.join(__dirname, "js", "welcome-art.js"));

const SAE = globalThis.SAE;
let failures = 0;

function assert(condition, message) {
    if (!condition) {
        failures++;
        console.error("ÉCHEC : " + message);
    }
}

async function play(versionId, inputs) {
    const console_ = SAE.createTestConsole(inputs);
    const runtime = SAE.createRuntime(console_, 1000);
    await SAE.VERSIONS[versionId].run(runtime);
    return console_.output();
}

async function testAll() {
    /* ---- chargement façon navigateur ----------------------------------- */
    /* Les <script> classiques partagent un environnement global : on
     * évalue les fichiers dans un même contexte vm pour rattraper les
     * erreurs qui n'apparaissent pas dans les modules Node séparés
     * (redéclarations, références non définies au chargement). */
    const context = vm.createContext({});
    for (const file of ["core.js", "engine.js", "versions.js", "welcome-art.js"]) {
        const source = fs.readFileSync(path.join(__dirname, "js", file), "utf8");
        try {
            vm.runInContext(source, context, { filename: file });
        } catch (error) {
            failures++;
            console.error(`ÉCHEC : ${file} ne se charge pas comme en navigateur : ${error.message}`);
            return;
        }
    }
    const browserSae = vm.runInContext(
        "(typeof SAE === 'object' && SAE) || globalThis.SAE || null", context);
    assert(browserSae !== null && typeof browserSae === "object", "SAE défini dans le contexte navigateur");
    const versionCount = browserSae && browserSae.VERSIONS
        ? Object.keys(browserSae.VERSIONS).length : 0;
    assert(versionCount === 6, `les six versions sont enregistrées (trouvé : ${versionCount})`);

    /* ---- interface : un DOM simulé doit réagir au clic sur Lancer -------- */

    const elements = {};
    function makeElement(id) {
        return {
            id,
            children: [],
            listeners: {},
            textContent: "",
            value: "",
            disabled: false,
            scrollTop: 0,
            scrollHeight: 0,
            classList: { toggle() {} },
            appendChild(child) { this.children.push(child); },
            addEventListener(type, handler) {
                (this.listeners[type] = this.listeners[type] || []).push(handler);
            },
            focus() {}
        };
    }
    const documentStub = {
        getElementById(id) {
            if (!elements[id]) elements[id] = makeElement(id);
            return elements[id];
        },
        createElement() { return makeElement("span"); }
    };
    context.document = documentStub;
    /* Valeurs par défaut des <select>, comme dans le navigateur. */
    documentStub.getElementById("mode").value = "v_0_base";
    documentStub.getElementById("speed").value = "5";
    const appSource = fs.readFileSync(path.join(__dirname, "js", "app.js"), "utf8");
    try {
        vm.runInContext(appSource, context, { filename: "app.js" });
    } catch (error) {
        failures++;
        console.error("ÉCHEC : app.js ne se charge pas : " + error.message);
        return;
    }
    const runButton = elements["run-button"];
    const term = elements["terminal"];
    assert(runButton && runButton.listeners.click, "le bouton Lancer a un gestionnaire de clic");
    assert(term && term.children.length > 0, "le message d'accueil s'affiche au chargement");
    const welcome = term.children.map((child) => child.textContent).join("");
    assert(welcome.includes("Bienvenue sur notre vrai-faux serveur de jeux !"),
        "le message d'accueil (texte) s'affiche");
    assert(welcome.split("\n").length >= SAE.WELCOME_ART.length,
        "le portrait ASCII de Tintin s'affiche en entier");
    assert(term.children[0].className === "welcome-art",
        "le portrait est le premier affichage, marqué par sa classe");
    assert(welcome.includes("serveur de jeux !\n\nChoisissez un mode"),
        "une ligne vide sépare les phrases de l'intro");
    assert(welcome.includes("@@@@"),
        "le portrait ASCII de Tintin s'affiche (contenu)");
    assert(welcome.includes("exécutez ./games_sim."),
        "l'invite à lancer le programme C sur sa branche s'affiche");

    runButton.listeners.click.forEach((handler) => handler());
    await new Promise((resolve) => setTimeout(resolve, 50));
    const termText = term.children.map((child) => child.textContent).join("");
    assert(termText.includes("Base de données créée"),
        "le clic sur Lancer démarre la session (message de la v0 affiché)");
    assert(elements["run-button"].disabled, "le bouton Lancer est désactivé pendant l'exécution");
    assert(elements["term-input"].disabled === false, "la saisie est active pendant l'exécution");

    /* Interruption pendant que le programme attend une saisie au menu :
     * la lecture en attente doit être rejetée, pas seulement le drapeau posé. */
    const stopButton = elements["stop-button"];
    assert(stopButton && stopButton.listeners.click, "le bouton Interrompre a un gestionnaire de clic");
    stopButton.listeners.click.forEach((handler) => handler());
    await new Promise((resolve) => setTimeout(resolve, 50));
    assert(elements["status"].textContent.includes("Interrompu"),
        "l'interruption pendant l'attente de saisie termine la session");
    assert(elements["run-button"].disabled === false,
        "le bouton Lancer est réactivé après interruption");
    assert(elements["stop-button"].disabled === true,
        "le bouton Interrompre est désactivé après interruption");
    assert(elements["term-input"].disabled === true,
        "la saisie est désactivée après interruption");

    /* Après une interruption, on doit pouvoir relancer une session. */
    runButton.listeners.click.forEach((handler) => handler());
    await new Promise((resolve) => setTimeout(resolve, 50));
    const termAfterRelaunch = term.children.map((child) => child.textContent).join("");
    assert(termAfterRelaunch.includes("Base de données créée"),
        "une session peut être relancée après interruption");

    /* ---- noyau commun -------------------------------------------------- */

    assert(SAE.parseMenuChoice("3") === 3, "choix de menu valide");
    assert(SAE.parseMenuChoice("0") === -1, "choix 0 rejeté");
    assert(SAE.parseMenuChoice("8") === -1, "choix 8 rejeté");
    assert(SAE.parseMenuChoice("abc") === -1, "choix non numérique rejeté");
    assert(SAE.isValidUrl("https://example.org/game.zip"), "URL https acceptée");
    assert(!SAE.isValidUrl("file:///local"), "URL file refusée");
    assert(SAE.gameNameFromUrl("http://www.tetris.org") === "Tetris", "nom tiré de l'URL");
    assert(SAE.isPluralName("Dupont et Dupond"), "« Dupont et Dupond » est pluriel");
    const searchMemory = SAE.createMemory();
    assert(SAE.getGameIndex(searchMemory, "TETRIS") === SAE.getGameIndex(searchMemory, "Tetris"),
        "recherche : la casse est ignorée");
    assert(SAE.getGameIndex(searchMemory, "bataille") === SAE.getGameIndex(searchMemory, "Bataille navale"),
        "recherche : la correspondance partielle est acceptée");
    assert(SAE.getGameIndex(searchMemory, "zzz") === -1,
        "recherche : un nom introuvable est rejeté");
    assert(SAE.getGameIndex(searchMemory, "ÉCHECS") === SAE.getGameIndex(searchMemory, "Echecs"),
        "recherche : les accents sont assimilés");
    assert(SAE.getGameIndex(searchMemory, "eche") === SAE.getGameIndex(searchMemory, "Echecs"),
        "recherche : accents et correspondance partielle combinés");
    assert(!SAE.isPluralName("L'ordinateur") && !SAE.isPluralName("Milou"),
        "les adversaires solo sont singuliers");

    /* ---- le menu doit s'afficher pour chaque version ---------------------- */

    for (const versionId of Object.keys(SAE.VERSIONS)) {
        const menuOut = await play(versionId, ["7"]);
        assert(menuOut.includes("1 - Rechercher un jeu"),
            `${versionId} : le menu s'affiche (ligne 1)`);
        assert(menuOut.includes("7 - Quitter"),
            `${versionId} : le menu s'affiche (ligne 7)`);
        assert(!menuOut.includes("undefined"),
            `${versionId} : aucun « undefined » dans la sortie`);
    }

    /* ---- v0 : téléchargement par recherche + suppression + quit -------- */

    let out = await play("v_0_base", ["1", "Tetris", "o", "2", "4", "Tetris", "2", "7"]);
    assert(out.includes("Tetris : ce jeu est bien disponible pour le téléchargement."), "v0 : recherche");

    assert(out.includes("téléchargé avec succès."), "v0 : téléchargement");
    assert(out.includes("Pret"), "v0 : statut Pret après téléchargement");
    assert(out.includes("Le code de Tetris a été supprimé avec succès."), "v0 : suppression");
    assert(out.includes("Indisponible"), "v0 : statut Indisponible après suppression");
    assert(out.includes("À BIENTÔT !"), "v0 : au revoir");

    out = await play("v_0_base", ["1", "bataille", "n", "7"]);
    assert(out.includes("Bataille navale : ce jeu est bien disponible pour le téléchargement."),
        "v0 : recherche partielle trouvée, nom exact affiché");
    out = await play("v_0_base", ["1", "TETRIS", "n", "7"]);
    assert(out.includes("Tetris : ce jeu est bien disponible pour le téléchargement."),
        "v0 : recherche insensible à la casse, nom exact affiché");

    out = await play("v_0_base", ["1", "eche", "n", "7"]);
    assert(out.includes("Echecs : ce jeu est bien disponible pour le téléchargement."),
        "v0 : accents assimilés, nom exact affiché");
    out = await play("v_0_base", ["1", "ÉCHECS", "n", "7"]);
    assert(out.includes("Echecs : ce jeu est bien disponible pour le téléchargement."),
        "v0 : accents et casse ignorés, nom exact affiché");

    /* ---- v0 : entrée invalide ------------------------------------------- */

    out = await play("v_0_base", ["0", "abc", "7"]);
    assert(out.includes("Veuillez saisir un chiffre entre 1 et 7."), "v0 : choix invalide rejeté");

    /* ---- v1.1 : messages père / fils ------------------------------------ */

    out = await play("v_1_1_mono_fork", ["5", "Tetris", "o", "7"]);
    assert(out.includes("le père aux commandes"), "v1.1 : salutation du père");
    assert(out.includes("Le jeu est lancé par mon fils"), "v1.1 : délégation au fils");
    assert(out.includes("Je suis le fils. Je lance le jeu."), "v1.1 : le fils parle");
    assert(out.includes("Je suis le père, qui vous dit au revoir"), "v1.1 : au revoir du père");

    out = await play("v_1_1_mono_fork", ["5", "Tetris", "o", "7"]);
    assert(out.includes("Historique des parties"), "v1.1 : historique affiché à la sortie");
    assert(out.includes("| Tetris"), "v1.1 : la partie jouée figure dans l'historique");

    /* ---- v1.2 : messages threads + historique --------------------------- */

    out = await play("v_1_2_mono_thread", ["5", "Tetris", "o", "7"]);
    assert(out.includes("J'utiliserai des threads"), "v1.2 : salutation");
    assert(out.includes("[Lancement du jeu en parallèle, dans un thread.]"), "v1.2 : lancement thread");
    assert(out.includes("[Fin de thread.]"), "v1.2 : fin de thread");
    assert(out.includes("Mon thread m'a bien aidé"), "v1.2 : message de fin");
    assert(out.includes("Historique des parties"), "v1.2 : historique affiché");

    out = await play("v_1_2_mono_thread", ["7"]);
    assert(out.includes("Personne n'a joué cette fois-ci"), "v1.2 : aucune partie jouée");

    /* ---- v2.1 : serveurs dédiés execv ----------------------------------- */

    out = await play("v_2_1_multi_execv", ["2", "7"]);
    assert(out.includes("[Le serveur spécialisé a été lancé (PID"), "v2.1 : lancement détaché avec PID");
    assert(out.includes("[Je suis le serveur d'affichage, j'ai terminé.]"), "v2.1 : bannière du serveur d'affichage");

    out = await play("v_2_1_multi_execv", ["1", "Tetris", "o", "7"]);
    assert(out.includes("Le jeu est lancé par le serveur dédié."), "v2.1 : recherche bloquante");
    assert(out.includes("[Je suis le serveur de recherche, j'ai terminé.]"), "v2.1 : fin du serveur de recherche");

    out = await play("v_2_1_multi_execv", ["5", "Tetris", "o", "7"]);
    assert(out.includes("Historique des parties"), "v2.1 : historique affiché à la sortie");
    assert(out.includes("| Tetris"), "v2.1 : la partie jouée figure dans l'historique");

    /* ---- v2.2 : six serveurs persistants -------------------------------- */

    out = await play("v_2_2_multi_pipe", ["2", "7"]);
    assert(out.includes("[Serveur de code 1 lancé avec PID"), "v2.2 : PIDs affichés au lancement");
    assert((out.match(/Serveur de code \d lancé avec PID/g) || []).length === 6, "v2.2 : six serveurs lancés");
    assert(out.includes("[Le serveur d'affichage reste en standby.]"), "v2.2 : standby après liste");

    out = await play("v_2_2_multi_pipe", ["1", "Inconnu", "7"]);
    assert(out.includes("[Serveur de recherche : demande concernant Inconnu.]"), "v2.2 : bannière recherche");
    assert(out.includes("Désolé, Inconnu n'est pas dans notre base de données."), "v2.2 : jeu inconnu");

    out = await play("v_2_2_multi_pipe", ["5", "Tetris", "o", "7"]);
    assert(out.includes("Historique des parties"), "v2.2 : historique affiché à la sortie");
    assert(out.includes("| Tetris"), "v2.2 : la partie jouée figure dans l'historique");

    /* ---- v3.0 : client TCP ----------------------------------------------- */

    out = await play("v_3_0_network_socket", ["2", "7"]);
    assert(out.includes("Connexion réussie au serveur 127.0.0.1:8080"), "v3.0 : connexion du client");
    assert(out.includes("Confirmation reçue : ***Confirmation***"), "v3.0 : confirmation");
    assert(out.includes("[Serveur d'affichage traite la demande de liste des jeux.]"), "v3.0 : serveur d'affichage");
    assert(out.includes("Au revoir !"), "v3.0 : au revoir du serveur");
    assert(out.includes("Connexion fermée."), "v3.0 : fermeture du client");

    out = await play("v_3_0_network_socket", ["5", "Tetris", "o", "7"]);
    assert(out.includes("Historique des parties"), "v3.0 : historique affiché à la sortie");
    assert(out.includes("| Tetris"), "v3.0 : la partie jouée figure dans l'historique");

    out = await play("v_3_0_network_socket", ["3", "pasuneurl", "m", "7"]);
    assert(out.includes("URL incorrecte. Tapez 'u' pour réessayer ou 'm' pour revenir au menu"), "v3.0 : invite de relance URL");

    /* ---- v3.0 : téléchargement via URL ----------------------------------- */

    out = await play("v_3_0_network_socket", ["3", "https://sokoban.example/download", "2", "7"]);
    assert(out.includes("Un nouveau jeu, Sokoban sera téléchargé"), "v3.0 : nom tiré de l'URL");
    assert(out.includes("-Sokoban ("), "v3.0 : succès du téléchargement");
    assert(out.includes("Sokoban"), "v3.0 : Sokoban présent dans la liste");
}

testAll().then(() => {
    if (failures === 0) {
        console.log("demo selftest: ok");
        process.exit(0);
    }
    console.error(failures + " assertion(s) en échec");
    process.exit(1);
}).catch((error) => {
    console.error("Erreur inattendue : " + (error.stack || error));
    process.exit(1);
});
