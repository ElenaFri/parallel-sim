/* Aperçu rapide d'une session : affiche la sortie d'une version donnée. */
"use strict";

const path = require("path");
require(path.join(__dirname, "js", "core.js"));
require(path.join(__dirname, "js", "engine.js"));
require(path.join(__dirname, "js", "versions.js"));

const SAE = globalThis.SAE;

const versionId = process.argv[2] || "v_0_base";
const inputs = process.argv.slice(3);
const inputsOrDefault = inputs.length > 0 ? inputs : ["7"];

(async () => {
    const console_ = SAE.createTestConsole(inputsOrDefault);
    const runtime = SAE.createRuntime(console_, 1000);
    await SAE.VERSIONS[versionId].run(runtime);
    console.log(`=== SORTIE ${versionId} ===`);
    console.log(console_.output());
})().catch((error) => {
    console.error("Erreur : " + (error.stack || error));
    process.exit(1);
});
