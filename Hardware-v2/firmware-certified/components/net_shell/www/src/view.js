// uses-cert: stamp-file GOLD DF27-1366-C500-E11E
// The elements of the page. Every text from the site or the radio goes in
// as textContent.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const consentText = "Dopo l'aggiornamento lascia la radio accesa su una " +
    "stazione per un'ora (pochi minuti se la versione è già stata " +
    "provata), senza staccare la spina.\nTieni questa pagina " +
    "aperta fino alla fine: ci vogliono alcuni minuti.";

  const keepOpenText = "Non chiudere questa pagina e tieni lo schermo " +
    "acceso fino alla fine. Non togliere la corrente alla radio.";

  // While the radio is in the safe image, which does not serve this page.
  const awayText = "Non chiudere e non ricaricare questa pagina: manca " +
    "circa un minuto.";

  // uses-cert: stamp GOLD 663B-D4FD-71FF-606C
  const rescueText = (network) =>
    "Se la pagina si chiude o la radio non si riprende:\n" +
    `1. Collega il telefono al${DR.messages.network(network)}.\n` +
    `2. Apri nel browser http://${DR.config.safeApAddress}/\n` +
    "3. Sotto «Firmware OTA» scegli il file salvato e premi «Upload».";

  const buttons = ["install", "resume", "save"];

  // Which buttons and boxes each result leaves on screen: the radio's
  // network and the file appear only when the way at home failed.
  const shownAfter = {
    joinAp: ["resume", "save", "warning", "rescue"],
    fallback: ["resume", "save", "rescue"],
    failed: ["install"],
    refused: [],
    updated: [],
  };

  class View {
    // uses-cert: stamp GOLD 3750-78E3-4A6C-FC4D
    constructor(document) {
      this.document = document;
      this.leaving = false;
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

    // The versions, the notes and, when there is one, the single button.
    // uses-cert: stamp GOLD 43AF-131E-5D2A-75FB
    offer(result) {
      this.at("running").textContent =
        `Versione nella radio: ${result.running.version}`;
      this.at("offer").textContent =
        `Versione sul sito: ${result.manifest.version}`;
      this.at("notes").textContent = result.manifest.notes;
      this.at("rescue").textContent = rescueText(
        result.running.safe_ap || DR.config.safeApPrefix);
      const available = result.status === "available";
      this.say(available ? result.note || "C'è una versione nuova." :
        result.message);
      this.at("warning").textContent = consentText;
      this.show("warning", available);
      this.show("install", available);
    }

    // One phase of the update: its sentence, and nothing to press.
    // uses-cert: stamp GOLD 61D6-8281-8371-AC68
    working(text) {
      this.say(text);
      this.at("warning").textContent = this.leaving ? awayText :
        keepOpenText;
      this.show("warning");
      // uses-cert: stamp GOLD 895A-E45E-CC51-2AB0
      buttons.forEach((id) => this.show(id, false));
    }

    // From the radio's departure to the result: one big warning.
    // uses-cert: stamp GOLD 4645-AE5E-826D-49DD
    away() {
      this.leaving = true;
      this.at("warning").textContent = awayText;
      this.at("warning").className = "box alarm";
      this.show("warning");
    }

    // uses-cert: stamp GOLD 1AF1-2686-0B4F-0097
    progressTo(fraction) {
      this.show("progress");
      this.at("progress").value = fraction;
    }

    // The one final screen, and what is left to press.
    // uses-cert: stamp GOLD 336F-9E9E-622E-44A3
    result(result) {
      this.leaving = false;
      this.at("warning").className = "box";
      this.at("warning").textContent = keepOpenText;
      this.say("");
      this.at("result").textContent = result.message;
      this.show("result");
      const refused = result.status === "failed" && !result.retry;
      const shown = shownAfter[refused ? "refused" : result.status];
      [...buttons, "warning", "rescue"].forEach(
        // uses-cert: stamp GOLD 0F35-9341-18EB-A8E0
        (id) => this.show(id, shown.includes(id)));
    }
  }

  DR.View = View;
}
