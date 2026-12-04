/* Aperçu du message d'accueil composé (art + texte), avec DOM simulé. */
"use strict";

const path = require("path");
const fs = require("fs");
const vm = require("vm");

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
const context = vm.createContext({
    document: {
        getElementById(id) {
            if (!elements[id]) elements[id] = makeElement(id);
            return elements[id];
        },
        createElement() { return makeElement("span"); }
    }
});
context.document.getElementById("mode").value = "v_0_base";
context.document.getElementById("speed").value = "5";

for (const file of ["core.js", "engine.js", "versions.js", "welcome-art.js", "app.js"]) {
    vm.runInContext(fs.readFileSync(path.join(__dirname, "js", file), "utf8"), context, { filename: file });
}
const term = elements["terminal"];
console.log(term.children.map((child) => child.textContent).join(""));
