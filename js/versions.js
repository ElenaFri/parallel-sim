/* Les six versions du serveur : portage fidèle du comportement observable
 * des branches corrigées (menus, messages, temporisations).
 * Les mécanismes POSIX (fork, threads, execv, pipes, sockets) sont simulés :
 * leurs messages et leur ordre d'affichage sont reproduits.
 * SAE est déclaré une seule fois, dans core.js : ici on s'y réfère tel quel,
 * car les <script> classiques du navigateur partagent un environnement global. */
"use strict";

SAE.VERSIONS = {};

const PSEUDO = "Tintin";

/* ---- Exécution commune des jeux ----------------------------------------- */

/* Une partie solo : renvoie le gagnant réellement tiré. */
async function soloRun(rt, name) {
    rt.out(`\n========${name} : MODE SOLO\n`);
    rt.out("\tL'ordinateur vous défie ! ");
    for (let i = 0; i < 20; i++) {
        await rt.sleep(1000);
        rt.out(".");
    }
    rt.out("\n");
    const winner = Math.random() < 0.5 ? 0 : 1;
    rt.out("========GAME OVER\n");
    rt.out(winner === 0
        ? `\t${PSEUDO}, vous avez gagné contre L'ordinateur !\n`
        : `\tL'ordinateur vous a battu, ${PSEUDO}.\n`);
    rt.out("\tN'hésitez pas à rejouer si le coeur vous en dit ;-)\n");
    return winner;
}

/* Une partie combat : renvoie l'adversaire tiré et le gagnant. */
async function combatRun(rt, name) {
    rt.out(`\n========${name} : MODE COMBAT\n`);
    rt.out("\tVotre adversaire sera tiré au sort... ");
    await rt.sleep(3000);
    const opponent = SAE.OPPONENTS[Math.floor(Math.random() * SAE.OPPONENTS.length)];
    const plural = SAE.isPluralName(opponent);
    rt.out(plural ? `Ce sont ${opponent}.\n` : `C'est ${opponent}.\n`);
    rt.out(`\t${opponent} vous ${plural ? "défient" : "défie"} ! `);
    rt.out("Appuyez sur Entrée pour connaître le résultat.\n");
    await rt.readLine();
    const winner = Math.random() < 0.5 ? 0 : 1;
    rt.out("========GAME OVER\n");
    rt.out(winner === 0
        ? `\t${PSEUDO}, vous avez gagné contre ${opponent} !\n`
        : `\t${opponent} vous ${plural ? "ont" : "a"} battu, ${PSEUDO}.\n`);
    rt.out("\tN'hésitez pas à rejouer si le coeur vous en dit ;-)\n");
    return { opponent, winner };
}

/* Barre de téléchargement + message de succès (downloadingGame). */
async function downloadRun(rt, memory, index, name) {
    memory.games[index].downloaded = true;
    await rt.downloadBar();
    rt.out(`\t${name} (${SAE.formatSize(memory.games[index].size)} MiO) téléchargé avec succès.\n`);
}

/* Tableau des jeux (listGames), sans temporisation ni message d'entête. */
function listTable(rt, memory) {
    rt.out("\tJeux disponibles sur le serveur :\n");
    rt.out("| N° | Nom du jeu                | Statut                    | Taille     |\n");
    rt.out(" -------------------------------------------------------------------------\n");
    for (let i = 0; i < memory.games.length; i++) {
        const game = memory.games[i];
        if (game.name === "") continue;
        const status = SAE.statusToString(game.downloaded ? "READY" : "UNAVAILABLE");
        rt.out(`| ${String(i + 1).padStart(2)} | ${game.name.padEnd(25)} | ${status.padEnd(25)} | ${SAE.formatSize(game.size).padStart(6)} MiO |\n`);
    }
}

/* Liste « classique » : annonce puis temporisation puis tableau. */
async function listCommon(rt, memory) {
    rt.out("\n\tLecture de la base de données...\n");
    await rt.sleep(1000);
    listTable(rt, memory);
}

function printHistory(rt, sessions) {
    if (sessions.length === 0) {
        rt.out("\nAucune partie à afficher.\n");
        return;
    }
    rt.out("\n\tHistorique des parties :\n");
    rt.out("| No. | Jeu                       | Adversaire                | Gagnant\n");
    rt.out("--------------------------------------------------------------------------------\n");
    for (let i = 0; i < sessions.length; i++) {
        const s = sessions[i];
        rt.out(`| ${String(i + 1).padStart(3)} | ${s.game.padEnd(25)} | ${s.player2.padEnd(25)} | ${s.winner === 0 ? PSEUDO : s.player2}\n`);
    }
}

function welcome(rt) {
    rt.out("\n\tBIENVENUE, " + PSEUDO + " !\n");
    rt.out("\tSONT ÉGALEMENT SUR LE SERVEUR :\n\t- " + SAE.OPPONENTS.join(",\n\t- ") + ".\n\n");
    rt.out("\tQue souhaitez-vous faire ?\n");
}

/* ---- Boucle de session générique ------------------------------------------ */

/* Chaque version fournit un "flavor" : messages et habillage des opérations.
 * La boucle ci-dessous reproduit le menu corrigé commun à toutes les branches. */
async function runFlavor(rt, flavor) {
    const memory = SAE.createMemory();
    const sessions = [];
    await flavor.greet(rt, memory);

    for (;;) {
        rt.out(SAE.MENU_TEXT);
        const choice = SAE.parseMenuChoice(await rt.readLine());
        if (choice === 7) break;
        if (choice === -1) {
            rt.out(flavor.invalid);
            continue;
        }

        if (choice === 2) {
            await flavor.list(rt, memory, sessions);
        } else if (choice === 3) {
            let url = null;
            for (;;) {
                rt.out("\n\tVeuillez saisir le lien de téléchargement :\n=> ");
                url = await rt.readLine();
                if (SAE.isValidUrl(url) && SAE.gameNameFromUrl(url) !== null) break;
                if (flavor.urlRetry) {
                    rt.out(flavor.urlRetry);
                    const answer = await rt.readLine();
                    if (answer === "m" || answer === "M") { url = null; break; }
                } else {
                    rt.out("\tURL invalide ou nom de jeu trop long. Veuillez réessayer.\n");
                }
            }
            if (url === null) continue;
            await flavor.load(rt, memory, sessions, url);
        } else if (choice === 1 || choice === 4 || choice === 5 || choice === 6) {
            rt.out("\n\tVeuillez saisir le nom du jeu :\n=> ");
            const name = await rt.readLine();
            const trimmed = name.trim();
            if (trimmed === "" || trimmed.length >= 25) {
                rt.out(flavor.nameTooLong);
                continue;
            }

            if (choice === 1) {
                await flavor.search(rt, memory, sessions, trimmed);
            } else if (choice === 4) {
                await flavor.del(rt, memory, sessions, trimmed);
            } else {
                const index = SAE.getGameIndex(memory, trimmed);
                if (index < 0) {
                    rt.out(flavor.gameUnknown(trimmed));
                    continue;
                }
                if (!memory.games[index].downloaded) {
                    rt.out(flavor.downloadPrompt(trimmed));
                    const answer = await rt.readLine();
                    if (answer !== "o" && answer !== "O") {
                        rt.out(flavor.downloadDeclined);
                        continue;
                    }
                    await flavor.menuDownload(rt, memory, index, trimmed);
                }
                await flavor.play(rt, memory, sessions, trimmed, choice);
            }
        }
    }

    await flavor.farewell(rt, sessions);
}

/* ---- Textes communs -------------------------------------------------------- */

const SEARCH_ASK = {
    notFound: (name) => `\tDésolé, ${name} n'est pas dans notre base de données.\n`,
    available: (name) => `\t${name} : ce jeu est bien disponible pour le téléchargement.\n`,
    ask: () => "\tTélécharger ? (o/n)\n=> ",
    declined: (name) => `\t${name} ne sera pas téléchargé.\n`,
    already: (name) => `\t${name} est déjà téléchargé.\n`
};

const DEL_COMMON = {
    attempt: () => "\tTentative de suppression du code...\n",
    unknown: (name) => `\t${name} n'existe pas dans le catalogue.\n`,
    nothing: (name) => `\t${name} n'a pas encore été téléchargé, rien à supprimer.\n`,
    done: (name) => `\tLe code de ${name} a été supprimé avec succès.\n`
};

const LOAD_COMMON = {
    announce: (name, url) => `\n\tUn nouveau jeu, ${name} sera téléchargé depuis ${url}.\n`,
    full: (name) => `Impossible d'ajouter ${name} : catalogue plein ou nom invalide.\n`,
    already: (name) => `\t${name} est déjà téléchargé.\n`
};

const INVALID_SIMPLE = "\tVeuillez saisir un chiffre entre 1 et 7.\n";
const NAME_TOO_LONG = "\tNom invalide ou trop long.\n";
const UNKNOWN_CATALOG = (name) => `\tLe jeu ${name} n'existe pas dans le catalogue.\n`;
const DOWNLOAD_PROMPT = (name) => `\tLe jeu ${name} n'a pas encore été téléchargé. Le télécharger ? (o/n)\n=> `;
const DOWNLOAD_DECLINED = "\tTéléchargement annulé.\n";
const FAREWELL_MAIN = "\n\t[Je suis le serveur principal, qui vous dis au revoir...]\n\tÀ BIENTÔT !\n\n";

/* Opérations "simples" (v0, 1.1, 1.2) : tout se passe dans le processus principal. */
function simpleOps() {
    return {
        async search(rt, memory, sessions, name) {
            const index = SAE.getGameIndex(memory, name);
            if (index < 0) { rt.out(SEARCH_ASK.notFound(name)); return; }
            const found = memory.games[index].name; // la réponse nomme le jeu exact
            rt.out(SEARCH_ASK.available(found));
            if (memory.games[index].downloaded) { rt.out(SEARCH_ASK.already(found)); return; }
            rt.out(SEARCH_ASK.ask());
            const answer = await rt.readLine();
            if (answer === "o" || answer === "O") await downloadRun(rt, memory, index, found);
            else rt.out(SEARCH_ASK.declined(found));
        },
        async del(rt, memory, sessions, name) {
            rt.out(DEL_COMMON.attempt());
            await rt.sleep(2000);
            const index = SAE.getGameIndex(memory, name);
            if (index < 0) { rt.out(DEL_COMMON.unknown(name)); return; }
            if (!memory.games[index].downloaded) { rt.out(DEL_COMMON.nothing(name)); return; }
            memory.games[index].downloaded = false;
            rt.out(DEL_COMMON.done(name));
        },
        async load(rt, memory, sessions, url) {
            const name = SAE.gameNameFromUrl(url);
            if (name === null) { rt.out("URL invalide.\n"); return; }
            rt.out(LOAD_COMMON.announce(name, url));
            const index = SAE.addGame(memory, name);
            if (index < 0) { rt.out(LOAD_COMMON.full(name)); return; }
            if (memory.games[index].downloaded) { rt.out(LOAD_COMMON.already(name)); return; }
            await downloadRun(rt, memory, index, name);
        }
    };
}

/* ---- Version 0 ------------------------------------------------------------ */

SAE.VERSIONS["v_0_base"] = {
    label: "v0 - base",
    description: "Serveur monolithique séquentiel : toutes les opérations dans le processus principal.",
    async run(rt) {
        await runFlavor(rt, {
            invalid: INVALID_SIMPLE,
            nameTooLong: NAME_TOO_LONG,
            urlRetry: null,
            gameUnknown: UNKNOWN_CATALOG,
            downloadPrompt: DOWNLOAD_PROMPT,
            downloadDeclined: DOWNLOAD_DECLINED,
            ...simpleOps(),
            async list(rt, memory) { await listCommon(rt, memory); },
            async menuDownload(rt, memory, index, name) {
                rt.out("\tTéléchargement rapide...\n");
                await downloadRun(rt, memory, index, name);
            },
            async greet(rt) {
                rt.out(`\tBase de données créée.\n\t${SAE.DEFAULT_GAMES.length} jeux sont à votre disposition.\n`);
                welcome(rt);
            },
            async play(rt, memory, sessions, name, code) {
                if (code === 5) {
                    const winner = await soloRun(rt, name);
                    sessions.push({ game: name, player2: "L'ordinateur", winner });
                } else {
                    const { opponent, winner } = await combatRun(rt, name);
                    sessions.push({ game: name, player2: opponent, winner });
                }
            },
            async farewell(rt, sessions) {
                printHistory(rt, sessions);
                rt.out("\n\tÀ BIENTÔT !\n\n");
            }
        });
    }
};

/* ---- Versions 1.1 et 1.2 --------------------------------------------------- */

function sequentialVersion(id, label, description, messages) {
    SAE.VERSIONS[id] = {
        label,
        description,
        async run(rt) {
            await runFlavor(rt, {
                invalid: INVALID_SIMPLE,
                nameTooLong: NAME_TOO_LONG,
                urlRetry: null,
                gameUnknown: UNKNOWN_CATALOG,
                downloadPrompt: DOWNLOAD_PROMPT,
                downloadDeclined: DOWNLOAD_DECLINED,
                ...simpleOps(),
                async list(rt, memory) { await listCommon(rt, memory); },
                async menuDownload(rt, memory, index, name) {
                    rt.out("\tTéléchargement rapide...\n");
                    await downloadRun(rt, memory, index, name);
                },
                greet(rt) {
                    rt.out(messages.greeting + "\n");
                    rt.out(`\tBase de données créée.\n\t${SAE.DEFAULT_GAMES.length} jeux sont à votre disposition.\n`);
                    welcome(rt);
                },
                async play(rt, memory, sessions, name, code) {
                    rt.out(messages.beforePlay);
                    if (code === 5) {
                        const winner = await soloRun(rt, name);
                        sessions.push({ game: name, player2: "L'ordinateur", winner });
                    } else {
                        const { opponent, winner } = await combatRun(rt, name);
                        sessions.push({ game: name, player2: opponent, winner });
                    }
                    rt.out(messages.afterPlay);
                },
                async farewell(rt, sessions) {
                    if (messages.farewellHistory) printHistory(rt, sessions);
                    rt.out(messages.farewell(sessions));
                }
            });
        }
    };
}

sequentialVersion(
    "v_1_1_mono_fork",
    "v1.1 - fork",
    "Exécutions de jeux déléguées à un processus fils (fork + waitpid).",
    {
        greeting: "\n\t[Je suis le serveur, le père aux commandes.\n\tJe déléguerai les exécutions de jeux à mes fils.]",
        beforePlay: "\n\t[Je suis le serveur. Le jeu est lancé par mon fils. Moi, je réafficherai le menu pour vous.]\n\n\t[Je suis le fils. Je lance le jeu.]",
        afterPlay: "\n\t[Je suis le fils. J'ai terminé, je quitte. Référez-vous au menu fourni par le serveur.]",
        farewellHistory: true,
        farewell: () => "\n\t[Je suis le père, qui vous dit au revoir...]\n\tÀ BIENTÔT !\n\n"
    }
);

sequentialVersion(
    "v_1_2_mono_thread",
    "v1.2 - threads",
    "Exécutions de jeux dans des threads (mutex + variable condition).",
    {
        greeting: "\n\t[Je suis le serveur, je suis aux commandes.\n\tJ'utiliserai des threads pour les exécutions de jeux.]",
        beforePlay: "\n\t[Lancement du jeu en parallèle, dans un thread.]",
        afterPlay: "\n\t[Fin de thread.]",
        farewellHistory: true,
        farewell(sessions) {
            let middle;
            if (sessions.length === 1) middle = "\t Mon thread m'a bien aidé !]";
            else if (sessions.length > 1) middle = `\t Mes ${sessions.length} threads m'ont bien aidé !]`;
            else middle = "\t Personne n'a joué cette fois-ci, dommage.]";
            return "\n\t[Je suis le serveur, qui vous dis au revoir...\n" + middle + "\n\tÀ BIENTÔT !\n\n";
        }
    }
);

/* ---- Version 2.1 (execv) --------------------------------------------------- */

SAE.VERSIONS["v_2_1_multi_execv"] = {
    label: "v2.1 - execv",
    description: "Un serveur spécialisé lancé par execv pour chaque opération.",
    async run(rt) {
        const pids = {};
        function pid(server) {
            if (!pids[server]) pids[server] = 1000 + Math.floor(Math.random() * 90000);
            return pids[server];
        }
        const detached = (server) => `\n\t[Le serveur spécialisé a été lancé (PID ${pid(server)}).]\n`;

        await runFlavor(rt, {
            invalid: INVALID_SIMPLE,
            nameTooLong: NAME_TOO_LONG,
            urlRetry: null,
            gameUnknown: UNKNOWN_CATALOG,
            downloadPrompt: DOWNLOAD_PROMPT,
            downloadDeclined: DOWNLOAD_DECLINED,

            greet(rt) {
                rt.out("\n\t[Je suis le serveur principal.\n\tJe peux lancer des serveurs spécialisés pour chaque opération.]\n");
                rt.out(`\tBase de données créée.\n\t${SAE.DEFAULT_GAMES.length} jeux sont à votre disposition.\n`);
                welcome(rt);
            },

            async list(rt, memory) {
                rt.out(detached("list_server"));
                rt.out("\n\t[Je suis le serveur d'affichage.]\n");
                await listCommon(rt, memory);
                rt.out("\n\t[Je suis le serveur d'affichage, j'ai terminé.]\n");
            },

            async search(rt, memory, sessions, name) {
                rt.out("\n\t[Je suis le serveur principal. Le jeu est lancé par le serveur dédié.]\n");
                rt.out("\n\t[Je suis le serveur de recherche.]\n\n");
                const index = SAE.getGameIndex(memory, name);
                if (index < 0) {
                    rt.out(`\tDésolé, ${name} n'est pas dans notre base de données.\n`);
                }
                const found = index >= 0 ? memory.games[index].name : name; // nom exact
                if (index >= 0 && memory.games[index].downloaded) {
                    rt.out(`\t${found} est déjà téléchargé et prêt.\n`);
                } else if (index >= 0) {
                    rt.out(`\t${found} est disponible pour le téléchargement.\n`);
                    rt.out("\tTélécharger ? (o/n)\n=> ");
                    const answer = await rt.readLine();
                    if (answer === "o" || answer === "O") {
                        rt.out("\tTéléchargement rapide...\n");
                        await downloadRun(rt, memory, index, found);
                    } else {
                        rt.out(`\t${found} ne sera pas téléchargé.\n`);
                    }
                }
                rt.out("\n\t[Je suis le serveur de recherche, j'ai terminé.]\n");
            },

            async del(rt, memory, sessions, name) {
                rt.out(detached("del_server"));
                rt.out("\n\t[Je suis le serveur de suppression.]\n\n");
                const index = SAE.getGameIndex(memory, name);
                if (index < 0) {
                    rt.out(`Le jeu ${name} n'existe pas dans le catalogue.\n`);
                } else if (!memory.games[index].downloaded) {
                    rt.out(`\t${name} n'a pas encore été téléchargé, rien à supprimer.\n`);
                } else {
                    rt.out("\tTentative de suppression du code...\n");
                    await rt.sleep(2000);
                    memory.games[index].downloaded = false;
                    rt.out(`\tLe code de '${name}' a été supprimé avec succès.\n`);
                }
                rt.out("\n\t[Je suis le serveur de suppression, j'ai terminé.]\n");
            },

            async load(rt, memory, sessions, url) {
                rt.out(detached("load_server"));
                rt.out("\n\t[Je suis le serveur de chargement.]\n");
                const name = SAE.gameNameFromUrl(url);
                if (name === null) { rt.out("URL invalide.\n"); return; }
                const index = SAE.addGame(memory, name);
                if (index < 0) {
                    rt.out(`Impossible d'ajouter ${name} : le catalogue est plein ou le nom est invalide.\n`);
                } else if (memory.games[index].downloaded) {
                    rt.out(`\t${name} est déjà téléchargé.\n`);
                } else {
                    rt.out(`\tUn nouveau jeu, ${name}, sera téléchargé depuis ${url}.\n`);
                    await downloadRun(rt, memory, index, name);
                }
                rt.out("\n\t[Je suis le serveur de chargement, j'ai terminé.]\n");
            },

            async menuDownload(rt, memory, index, name) {
                rt.out("\tTéléchargement rapide...\n");
                await downloadRun(rt, memory, index, name);
            },

            async play(rt, memory, sessions, name, code) {
                rt.out("\n\t[Je suis le serveur principal. Le jeu est lancé par le serveur dédié.]\n");
                rt.out("\n\t[Je suis le serveur de lancement de jeu.]\n");
                let result;
                if (code === 5) {
                    result = { player2: "L'ordinateur", winner: await soloRun(rt, name) };
                } else {
                    const combat = await combatRun(rt, name);
                    result = { player2: combat.opponent, winner: combat.winner };
                }
                sessions.push({ game: name, player2: result.player2, winner: result.winner });
                rt.out(code === 5
                    ? "\n\t[Je suis le serveur de lancement solo, j'ai terminé.]\n"
                    : "\n\t[Je suis le serveur de lancement en mode combat, j'ai terminé.]\n");
            },

            async farewell(rt, sessions) {
                printHistory(rt, sessions);
                rt.out(FAREWELL_MAIN);
            }
        });
    }
};

/* ---- Version 2.2 (pipes) ---------------------------------------------------- */

SAE.VERSIONS["v_2_2_multi_pipe"] = {
    label: "v2.2 - pipes",
    description: "Six serveurs dédiés persistants, alimentés par des pipes.",
    async run(rt) {
        const serverNames = ["search_server", "list_server", "load_server", "del_server", "play_solo_server", "play_combat_server"];

        await runFlavor(rt, {
            invalid: INVALID_SIMPLE,
            nameTooLong: NAME_TOO_LONG,
            urlRetry: null,
            gameUnknown: UNKNOWN_CATALOG,
            downloadPrompt: DOWNLOAD_PROMPT,
            downloadDeclined: DOWNLOAD_DECLINED,

            greet(rt) {
                rt.out("\n\t[Je suis le serveur principal.\n\tJe suis capable de lancer d'autres serveurs, qui se spécialisent chacun en une opération.]\n");
                rt.out(`\tBase de données créée.\n\t${SAE.DEFAULT_GAMES.length} jeux sont à votre disposition.\n`);
                for (let i = 0; i < serverNames.length; i++) {
                    const pid = 1000 + Math.floor(Math.random() * 90000);
                    rt.out(`\t[Serveur de code ${i + 1} lancé avec PID : ${pid}]\n`);
                }
                welcome(rt);
            },

            async list(rt, memory) {
                rt.out("\n\t[Serveur d'affichage : lecture du catalogue...]\n");
                await rt.sleep(1000);
                listTable(rt, memory);
                rt.out("\n\t[Le serveur d'affichage reste en standby.]\n");
            },

            async search(rt, memory, sessions, name) {
                rt.out(`\n\t[Serveur de recherche : demande concernant ${name}.]\n`);
                const index = SAE.getGameIndex(memory, name);
                const found = index >= 0 ? memory.games[index].name : name; // nom exact
                if (index < 0) {
                    rt.out(`\n\tDésolé, ${name} n'est pas dans notre base de données.\n`);
                } else if (memory.games[index].downloaded) {
                    rt.out(`\n\t${found} est déjà téléchargé et prêt.\n`);
                } else {
                    rt.out(`\n\t${found} est disponible pour téléchargement.\n`);
                    rt.out("\tTéléchargement rapide...\n");
                    await downloadRun(rt, memory, index, found);
                }
                rt.out("\n\t[Le serveur de recherche reste en standby.]\n");
            },

            async del(rt, memory, sessions, name) {
                rt.out(`\n\t[Serveur de suppression : demande concernant ${name}.]\n`);
                const index = SAE.getGameIndex(memory, name);
                if (index < 0) {
                    rt.out(`\t${name} n'existe pas dans le catalogue.\n`);
                } else if (!memory.games[index].downloaded) {
                    rt.out(`\t${name} n'a pas encore été téléchargé, rien à supprimer.\n`);
                } else {
                    rt.out("\tTentative de suppression du code...\n");
                    await rt.sleep(2000);
                    memory.games[index].downloaded = false;
                    rt.out(`\tLe code de ${name} a été supprimé avec succès.\n`);
                }
                rt.out("\n\t[Le serveur de suppression reste en standby.]\n");
            },

            async load(rt, memory, sessions, url) {
                rt.out(`\n\t[Serveur de téléchargement : demande depuis ${url}.]\n`);
                const name = SAE.gameNameFromUrl(url);
                if (name === null) {
                    rt.out("\tURL invalide ou nom du jeu trop long.\n");
                } else {
                    const index = SAE.addGame(memory, name);
                    if (index < 0) {
                        rt.out(`\tImpossible d'ajouter ${name} : le catalogue est plein ou le nom est invalide.\n`);
                    } else if (memory.games[index].downloaded) {
                        rt.out(`\t${name} est déjà téléchargé.\n`);
                    } else {
                        rt.out(`\tUn nouveau jeu, ${name}, sera téléchargé depuis ${url}.\n`);
                        await downloadRun(rt, memory, index, name);
                        rt.out(`\n\tTéléchargement de ${name} terminé.\n`);
                    }
                }
                rt.out("\n\t[Le serveur de téléchargement reste en standby.]\n");
            },

            async menuDownload(rt, memory, index, name) {
                rt.out("\tTéléchargement rapide...\n");
                await downloadRun(rt, memory, index, name);
            },

            async play(rt, memory, sessions, name, code) {
                let result;
                if (code === 5) {
                    rt.out(`\n\t[Serveur de lancement solo : ${name} contre l'ordinateur.]\n`);
                    result = { player2: "L'ordinateur", winner: await soloRun(rt, name) };
                } else {
                    rt.out(`\n\t[Serveur de lancement combat : ${name} contre un autre joueur.]\n`);
                    const combat = await combatRun(rt, name);
                    result = { player2: combat.opponent, winner: combat.winner };
                }
                sessions.push({ game: name, player2: result.player2, winner: result.winner });
                rt.out(code === 5
                    ? "\n\t[Le serveur de lancement solo reste en standby.]\n"
                    : "\n\t[Le serveur de lancement combat reste en standby.]\n");
            },

            async farewell(rt, sessions) {
                printHistory(rt, sessions);
                rt.out(FAREWELL_MAIN);
            }
        });
    }
};

/* ---- Version 3.0 (sockets) -------------------------------------------------- */

SAE.VERSIONS["v_3_0_network_socket"] = {
    label: "v3.0 - sockets",
    description: "Serveur distant : le client TCP dialogue avec le serveur principal, qui délègue aux serveurs dédiés.",
    async run(rt) {
        const address = "127.0.0.1";
        const port = "8080";

        await runFlavor(rt, {
            invalid: "Veuillez saisir un chiffre entre 1 et 7 !\n",
            nameTooLong: "Nom de jeu trop long (24 caractères maximum).\n",
            urlRetry: "URL incorrecte. Tapez 'u' pour réessayer ou 'm' pour revenir au menu :\n=> ",
            gameUnknown: (name) => "Ce jeu ne figure pas dans notre base de données.\n",
            downloadPrompt: (name) => `Le jeu ${name} n'a pas encore été téléchargé. Voulez-vous le télécharger ? o/n\n=> `,
            downloadDeclined: "Dans ce cas, choisissez autre chose.\n",

            greet(rt) {
                rt.out(`Ouverture d'une connexion sur le serveur ${address} avec le port ${port} et le pseudo ${PSEUDO}\n`);
                rt.out("Client: infos récupérés\n");
                rt.out("Client: socket créé\n");
                rt.out(`Connexion réussie au serveur ${address}:${port} en tant que ${PSEUDO}\n`);
                rt.out("Confirmation reçue : ***Confirmation***\n");
            },

            async list(rt, memory) {
                rt.out("\n\t[Serveur d'affichage traite la demande de liste des jeux.]\n");
                rt.out("\n\tLecture de la base de données...\n");
                await rt.sleep(1000);
                listTable(rt, memory);
                rt.out("\n\t[Serveur d'affichage a terminé l'affichage des jeux.]\n");
            },

            async menuDownload(rt, memory, index, name) {
                memory.games[index].downloaded = true;
                rt.out("Téléchargement rapide terminé.\n");
            },

            async search(rt, memory, sessions, name) {
                rt.out(`\n\t[Serveur de recherche traite la demande pour ${name}.]\n`);
                const index = SAE.getGameIndex(memory, name);
                if (index < 0) {
                    rt.out(`\n\tDésolé, ${name} n'est pas dans notre base de données.\n`);
                } else {
                    const found = memory.games[index].name; // la réponse nomme le jeu exact
                    rt.out(`\n\t${found} est disponible pour téléchargement.\n`);
                    rt.out("\tTéléchargement rapide...\n");
                    await rt.downloadBar();
                    memory.games[index].downloaded = true;
                    rt.out(`\t-${found} (${SAE.formatSize(memory.games[index].size)} MiO) téléchargé avec succès.\n`);
                }
                rt.out(`\n\t[Serveur de recherche a terminé la requête pour ${name}.]\n`);
            },

            async del(rt, memory, sessions, name) {
                rt.out(`\n\t[Je suis le serveur de suppression, je vais supprimer ${name}, comme vous l'aviez demandé.]\n`);
                await rt.sleep(2000);
                const index = SAE.getGameIndex(memory, name);
                if (index < 0) {
                    rt.out(`\n\t${name} ne figure pas dans notre base de données.\n`);
                } else if (!memory.games[index].downloaded) {
                    rt.out(`\n\t${name} n'a pas encore été téléchargé, rien à supprimer.\n`);
                } else {
                    memory.games[index].downloaded = false;
                    rt.out(`\tLe code de ${name} a été supprimé avec succès.\n`);
                }
                rt.out("\n\t[Je suis le serveur de suppression, j'ai terminé mais je reste en standby.]\n");
            },

            async load(rt, memory, sessions, url) {
                rt.out(`\n\t[Je suis le serveur de téléchargement, je vais télécharger depuis ${url}.]\n`);
                const name = SAE.gameNameFromUrl(url);
                if (name === null) {
                    rt.out("URL invalide.\n");
                } else {
                    const index = SAE.addGame(memory, name);
                    if (index < 0) {
                        rt.out("Impossible d'ajouter le jeu : catalogue plein.\n");
                    } else if (memory.games[index].downloaded) {
                        rt.out(`\t${name} est déjà téléchargé.\n`);
                    } else {
                        rt.out(`\n\tUn nouveau jeu, ${name} sera téléchargé depuis ${url}.\n`);
                        await rt.downloadBar();
                        memory.games[index].downloaded = true;
                        rt.out(`\t-${name} (${SAE.formatSize(memory.games[index].size)} MiO) téléchargé avec succès.\n`);
                    }
                }
            },

            async play(rt, memory, sessions, name, code) {
                let result;
                if (code === 5) {
                    rt.out(`\n\t[Je suis le serveur de lancement de jeux en mode solo.\n\t Vous allez jouer à ${name} contre l'ordinateur.]\n`);
                    rt.out(`\n========${name} : MODE SOLO\n`);
                    rt.out("\tL'ordinateur vous défie !\n");
                    for (let i = 0; i < 20; i++) {
                        await rt.sleep(1000);
                        rt.out(".");
                    }
                    rt.out("\n");
                    const winner = Math.random() < 0.5 ? 0 : 1;
                    rt.out("========GAME OVER\n");
                    rt.out(winner === 0
                        ? `\t${PSEUDO}, vous avez gagné contre L'ordinateur !\n`
                        : `\tL'ordinateur vous a battu, ${PSEUDO}.\n`);
                    rt.out("\tN'hésitez pas à rejouer si le coeur vous en dit ;-)\n");
                    result = { player2: "L'ordinateur", winner };
                    rt.out("\n\t[Je suis le serveur de lancement de jeux, j'ai terminé mais je reste en standby.]\n");
                } else {
                    rt.out(`\n\t[Je suis le serveur de lancement de jeux en mode combat.\n\t Vous allez jouer à ${name} contre un autre joueur.]\n`);
                    rt.out(`\n========${name} : MODE COMBAT\n`);
                    rt.out("\tVotre adversaire sera tiré au sort... ");
                    await rt.sleep(3000);
                    const opponent = SAE.OPPONENTS[Math.floor(Math.random() * SAE.OPPONENTS.length)];
                    const plural = SAE.isPluralName(opponent);
                    rt.out(plural ? `Ce sont ${opponent}.\n` : `C'est ${opponent}.\n`);
                    rt.out(`\t${opponent} vous ${plural ? "défient" : "défie"} !\n`);
                    rt.out("Appuyez sur 'Entrée' pour connaître le résultat.\n");
                    await rt.readLine();
                    await rt.sleep(2000);
                    const winner = Math.random() < 0.5 ? 0 : 1;
                    rt.out("========GAME OVER\n");
                    rt.out(winner === 0
                        ? `\t${PSEUDO}, vous avez gagné contre ${opponent} !\n`
                        : `\t${opponent} vous ${plural ? "ont" : "a"} battu, ${PSEUDO}.\n`);
                    rt.out("\tN'hésitez pas à rejouer si le coeur vous en dit ;-)\n");
                    result = { player2: opponent, winner };
                    rt.out("\n\t[Je suis le serveur de lancement de jeux, j'ai terminé mais je reste en standby.]\n");
                }
                sessions.push({ game: name, player2: result.player2, winner: result.winner });
            },

            async farewell(rt, sessions) {
                printHistory(rt, sessions);
                rt.out("Au revoir !\n");
                rt.out("Le serveur a fermé la connexion.\n");
                rt.out("Connexion fermée.\n");
            }
        });
    }
};
