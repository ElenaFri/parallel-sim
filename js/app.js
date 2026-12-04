/* Câblage DOM : terminal, sélecteur de version, saisie, vitesse. */
"use strict";

(function () {
    const SAE = globalThis.SAE;

    const term = document.getElementById("terminal");
    const input = document.getElementById("term-input");
    const inputLine = document.getElementById("input-line");
    const runButton = document.getElementById("run-button");
    const stopButton = document.getElementById("stop-button");
    const speedSelect = document.getElementById("speed");
    const modeSelect = document.getElementById("mode");
    const statusText = document.getElementById("status");
    const modeDescription = document.getElementById("mode-description");

    /* Console DOM : sortie dans le terminal, saisie via la ligne du bas. */
    let pendingReader = null;

    function setInputEnabled(enabled) {
        input.disabled = !enabled;
        inputLine.classList.toggle("disabled", !enabled);
        if (enabled) input.focus();
    }

    const domConsole = {
        out(text, className) {
            const span = document.createElement("span");
            span.textContent = text;
            if (className) span.className = className;
            term.appendChild(span);
            term.scrollTop = term.scrollHeight;
        },
        wait(ms) {
            return new Promise((resolve) => setTimeout(resolve, ms));
        },
        readLine() {
            return new Promise((resolve, reject) => {
                pendingReader = { resolve, reject };
                setInputEnabled(true);
            });
        }
    };

    input.addEventListener("keydown", (event) => {
        if (event.key !== "Enter" || pendingReader === null) return;
        event.preventDefault();
        const value = input.value;
        input.value = "";
        domConsole.out(value + "\n");
        setInputEnabled(false);
        const reader = pendingReader;
        pendingReader = null;
        reader.resolve(value);
    });

    let runtime = null;

    function setStatus(text) {
        statusText.textContent = text;
    }

    function resetUi() {
        term.textContent = "";
        setInputEnabled(false);
    }

    async function runVersion() {
        if (runtime !== null) return;
        const version = SAE.VERSIONS[modeSelect.value];
        if (!version) return;

        resetUi();
        runtime = SAE.createRuntime(domConsole, Number(speedSelect.value));
        runButton.disabled = true;
        stopButton.disabled = false;
        setStatus(`En exécution — ${version.label}`);

        try {
            await version.run(runtime);
            setStatus(`Terminé — ${version.label}. Choisissez un mode et relancez.`);
        } catch (error) {
            if (String(error.message || error) === "stopped") {
                setStatus("Interrompu. Choisissez un mode et relancez.");
            } else {
                setStatus("Erreur : " + (error.message || error));
            }
        } finally {
            runtime = null;
            runButton.disabled = false;
            stopButton.disabled = true;
            setInputEnabled(false);
            pendingReader = null;
        }
    }

    runButton.addEventListener("click", runVersion);
    stopButton.addEventListener("click", () => {
        if (runtime === null) return;
        runtime.stop();
        /* Si le programme attend une saisie, la lecture en attente doit être
         * rejetée : sans cela, la session resterait bloquée sur l'invite. */
        if (pendingReader !== null) {
            const reader = pendingReader;
            pendingReader = null;
            setInputEnabled(false);
            reader.reject(new Error("stopped"));
        }
    });
    speedSelect.addEventListener("change", () => {
        if (runtime !== null) runtime.setSpeed(Number(speedSelect.value));
    });

    function updateModeDescription() {
        const version = SAE.VERSIONS[modeSelect.value];
        modeDescription.textContent = version ? version.description : "";
    }
    modeSelect.addEventListener("change", updateModeDescription);

    /* Présentation initiale : portrait de Tintin, ligne vide, puis les
     * phrases de l'intro séparées par des lignes vides. */
    updateModeDescription();
    const welcomeSentences = [
        ["Bienvenue sur notre vrai-faux serveur de jeux !"],
        ["Choisissez un mode de parallélisation, réglez la vitesse puis lancez."],
        [
            "Les programmes sont des portages JavaScript fidèles des versions C ;",
            "les mécanismes POSIX (fork, threads, execv, pipes, sockets) sont simulés."
        ],
        [
            "Pour lancer le vrai programme en C : placez-vous sur la branche de la",
            "version (v_0_base … v_3_0_network_socket), compilez avec make, puis",
            "exécutez ./games_sim."
        ]
    ];
    const intro = welcomeSentences
        .map((sentence) => sentence.join("\n"))
        .join("\n\n");
    domConsole.out(SAE.WELCOME_ART.join("\n"), "welcome-art");
    domConsole.out("\n\n");
    domConsole.out(intro + "\n\n");
})();
