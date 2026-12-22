// uses-cert: stamp-file GOLD 6DC9-287C-10DC-E848
// The elements of the page. Every text from the site or the radio goes in
// as textContent.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const warningText = "Non chiudere questa pagina e tieni lo schermo " +
    "acceso fino alla fine. Non togliere la corrente alla radio.\n" +
    "Su iPhone: Impostazioni, Schermo e luminosità, Blocco automatico, Mai.";

  // uses-cert: stamp GOLD E874-C589-D2F7-B5A7
  const rescueText = (address) =>
    "Se la pagina si chiude o la radio non si riprende:\n" +
    `1. Apri nel browser ${"http://" + address}/\n` +
    "2. Se non si apre, collega il telefono alla rete Wi-Fi che comincia " +
    "con DigiRadio-SAFE (password: digiradio) e apri " +
    `${"http://" + DR.config.safeApAddress}/\n` +
    "3. Sotto «Firmware OTA» scegli il file salvato e premi «Upload».";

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

    // uses-cert: stamp GOLD AE6A-5DF5-88E6-2493
    lock(locked) {
      this.at("download").disabled = locked;
      this.at("install").disabled = locked;
    }

    // uses-cert: stamp GOLD 9714-5FA4-6FA1-3F0A
    offer(result) {
      this.at("running").textContent =
        `Versione nella radio: ${result.running.version}`;
      this.at("offer").textContent =
        `Versione sul sito: ${result.manifest.version}`;
      this.at("notes").textContent = result.manifest.notes;
      const available = result.status === "available";
      this.say(available ? "C'è una versione nuova." : result.message);
      this.show("download", available);
    }

    // uses-cert: stamp GOLD 4B1B-12D5-3626-D3DB
    downloaded(address) {
      this.show("download", false);
      this.show("save");
      this.show("install");
      this.at("rescue").textContent = rescueText(address);
      this.show("rescue");
      this.say("File controllato. Premi «Salva il file» per tenerne una " +
        "copia, poi «Aggiorna».");
    }

    // uses-cert: stamp GOLD 22D7-5916-6AA1-677C
    installing() {
      this.at("warning").textContent = warningText;
      this.show("warning");
      this.show("install", false);
    }

    // uses-cert: stamp GOLD D6CA-6E84-86E2-95AA
    installed(result) {
      const done = result.status === "updated";
      this.at("install").textContent = "Riprova";
      this.show("install", !done && result.retry);
      this.show("warning", !done && result.retry);
      this.show("rescue", !done);
    }
  }

  DR.View = View;
}
