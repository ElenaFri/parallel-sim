/* Génère js/welcome-art.js à partir de js/ascii-art.txt.
 * Usage : node generate-welcome-art.js */
"use strict";

const fs = require("fs");
const path = require("path");

const source = path.join(__dirname, "js", "ascii-art.txt");
const target = path.join(__dirname, "js", "welcome-art.js");

const raw = fs.readFileSync(source, "utf8");
const lines = raw.split(/\r?\n/).map((line) => line.replace(/[ \t]+$/, ""));
while (lines.length > 0 && lines[lines.length - 1] === "") {
    lines.pop();
}
if (lines.length === 0) {
    console.error("Aucune ligne trouvée dans " + source);
    process.exit(1);
}

const js =
    "/* Tête de Tintin : image ASCII (js/ascii-art.txt), mise en forme par\n" +
    " * generate-welcome-art.js. Exposée sur SAE pour l'écran d'accueil. */\n" +
    '"use strict";\n\n' +
    "SAE.WELCOME_ART = [\n" +
    lines.map((line) => "    " + JSON.stringify(line) + ",").join("\n") +
    "\n];\n";

fs.writeFileSync(target, js);
console.log("js/welcome-art.js généré : " + lines.length + " lignes, " +
    "largeur max " + Math.max(...lines.map((line) => line.length)) + " caractères.");
