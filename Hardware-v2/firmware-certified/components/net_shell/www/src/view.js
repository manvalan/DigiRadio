// uses-cert: stamp-file GOLD A051-FD91-6524-F591
// The elements of the page. Every text from the site or the radio goes in
// as textContent.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const consentText = "Dopo l'aggiornamento serve un'ora di ascolto " +
    "senza staccare la spina; comincia quando puoi.\nDurante " +
    "l'aggiornamento il telefono dovrà collegarsi per un minuto alla rete " +
    "Wi-Fi della radio.";

  const keepOpenText = "Non chiudere questa pagina e tieni lo schermo " +
    "acceso fino alla fine. Non togliere la corrente alla radio.\n" +
    "Su iPhone: Impostazioni, Schermo e luminosità, Blocco automatico, Mai.";

  // uses-cert: stamp GOLD 663B-D4FD-71FF-606C
  const rescueText = (network) =>
    "Se la pagina si chiude o la radio non si riprende:\n" +
    `1. Collega il telefono al${DR.messages.network(network)}.\n` +
    `2. Apri nel browser http://${DR.config.safeApAddress}/\n` +
    "3. Sotto «Firmware OTA» scegli il file salvato e premi «Upload».";

  const buttons = ["accept", "download", "install", "resume"];

  // Which buttons and boxes each result of a delivery leaves on screen.
  const shownAfter = {
    joinAp: ["resume", "warning", "rescue"],
    fallback: ["resume", "rescue"],
    failed: ["install", "rescue"],
    refused: ["rescue"],
    updated: [],
  };

  class View {
    // uses-cert: stamp GOLD EDA6-1849-D352-8C05
    constructor(document) {
      this.document = document;
    }

    // uses-cert: stamp GOLD D1A6-E44C-B500-65FF
    at(id) {
      return this.document.getElementById(id);
    }

    // uses-cert: stamp GOLD 2B87-75BF-30DF-33CE
    say(message) {
      this.at("status").textContent = message;
    }

    // uses-cert: stamp GOLD B593-1C95-D06B-51A0
    show(id, visible = true) {
      this.at(id).hidden = !visible;
    }

    // uses-cert: stamp GOLD D1EE-39F3-7849-75AC
    lock(locked) {
      // uses-cert: stamp GOLD F440-ACE8-AE9B-A3D6
      buttons.forEach((id) => {
        this.at(id).disabled = locked;
      });
    }

    // uses-cert: stamp GOLD B02B-3EB8-92CF-E4DC
    offer(result) {
      this.at("running").textContent =
        `Versione nella radio: ${result.running.version}`;
      this.at("offer").textContent =
        `Versione sul sito: ${result.manifest.version}`;
      this.at("notes").textContent = result.manifest.notes;
      const available = result.status === "available";
      this.say(available ? "C'è una versione nuova." : result.message);
      this.at("warning").textContent = consentText;
      this.show("warning", available);
      this.show("accept", available);
    }

    // uses-cert: stamp GOLD B5B2-CA08-06DB-5C70
    accepted() {
      this.show("warning", false);
      this.show("accept", false);
      this.show("download");
    }

    // uses-cert: stamp GOLD E9E7-6BBC-929A-C5CE
    downloaded(network, digest) {
      this.at("digest").textContent = `impronta dell'immagine: ${digest}`;
      this.show("digest");
      this.show("download", false);
      this.show("save");
      this.show("install");
      this.at("rescue").textContent = rescueText(network);
      this.show("rescue");
      this.say("File controllato. Premi «Salva il file» per tenerne una " +
        "copia, poi «Aggiorna».");
    }

    // uses-cert: stamp GOLD 4CF4-C60F-4487-501B
    working() {
      this.at("warning").textContent = keepOpenText;
      this.show("warning");
      this.show("install", false);
      this.show("resume", false);
    }

    // uses-cert: stamp GOLD DBB2-2604-9408-B147
    result(result) {
      this.say(result.message);
      const refused = result.status === "failed" && !result.retry;
      const shown = shownAfter[refused ? "refused" : result.status];
      ["install", "resume", "warning", "rescue"].forEach(
        // uses-cert: stamp GOLD 32D8-9FDF-7EE6-4D89
        (id) => this.show(id, shown.includes(id)));
    }
  }

  DR.View = View;
}
