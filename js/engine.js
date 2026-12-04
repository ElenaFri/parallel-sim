/* Moteur d'exécution : horloge, saisie asynchrone, barre de progression.
 * Fonctionne avec n'importe quelle "console" (DOM ou test Node).
 * SAE est déclaré une seule fois, dans core.js : ici on s'y réfère tel quel,
 * car les <script> classiques du navigateur partagent un environnement global. */
"use strict";

/* Runtime : la session courante écrit via out() et lit via readLine().
 * speed divise les temporisations (1 = délais réels du programme C). */
SAE.createRuntime = function (console_, speed) {
    let stopped = false;

    return {
        get speed() { return speed; },
        setSpeed(value) { speed = value; },
        stop() { stopped = true; },
        get stopped() { return stopped; },

        out(text) { console_.out(text); },

        /* Temporisation, à vitesse adaptée ; interrompt proprement si arrêtée. */
        async sleep(ms) {
            if (stopped) throw new Error("stopped");
            await console_.wait(Math.max(0, ms / speed));
            if (stopped) throw new Error("stopped");
        },

        /* Attend une ligne saisie par l'utilisateur. */
        readLine() {
            if (stopped) return Promise.reject(new Error("stopped"));
            return console_.readLine();
        },

        /* Barre de téléchargement : 50 pas sur 10 s (comme le C). */
        async downloadBar() {
            console_.out("\t[");
            const steps = 50;
            for (let i = 0; i <= steps; i++) {
                console_.out("#");
                await this.sleep(200);
            }
            console_.out("]\n");
        }
    };
};

/* Console de test pour Node : entrées pré-programmées + capture de sortie.
 * Les temporisations sont écrasées pour que les tests soient rapides. */
SAE.createTestConsole = function (inputs) {
    const pending = inputs.slice();
    const lines = [];
    const console_ = {};

    console_.out = function (text) { lines.push(String(text)); };
    console_.wait = function (ms) {
        return new Promise((resolve) => setTimeout(resolve, Math.min(ms, 2)));
    };
    console_.readLine = function () {
        if (pending.length === 0) {
            throw new Error("plus d'entrée programmée");
        }
        const value = pending.shift();
        lines.push(value + "\n");
        return Promise.resolve(value);
    };
    console_.output = function () { return lines.join(""); };
    return console_;
};
