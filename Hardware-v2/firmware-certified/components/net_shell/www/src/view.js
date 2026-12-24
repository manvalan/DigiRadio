// uses-cert: stamp-file GOLD 2646-6697-6AA3-BDF0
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

  // uses-cert: stamp GOLD 2582-5CC5-C751-0C85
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
    // uses-cert: stamp GOLD 09BD-ED6E-AFEE-04C6
    constructor(document) {
      this.document = document;
      this.leaving = false;
    }

    // uses-cert: stamp GOLD A823-FFC4-C65C-3F26
    at(id) {
      return this.document.getElementById(id);
    }

    // uses-cert: stamp GOLD 857C-D79D-48D1-39A7
    say(message) {
      this.at("status").textContent = message;
    }

    // uses-cert: stamp GOLD 2AA3-5E0B-17FA-4B49
    show(id, visible = true) {
      this.at(id).hidden = !visible;
    }

    // uses-cert: stamp GOLD 04C1-BF8E-4297-5BEA
    lock(locked) {
      // uses-cert: stamp GOLD 5214-89D1-CCE8-55F5
      buttons.forEach((id) => {
        this.at(id).disabled = locked;
      });
    }

    // The versions, the notes and, when there is one, the single button.
    // uses-cert: stamp GOLD 3C6B-5D23-5785-17A6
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
    // uses-cert: stamp GOLD 8E8D-3E90-1307-B9CF
    working(text) {
      this.say(text);
      this.at("warning").textContent = this.leaving ? awayText :
        keepOpenText;
      this.show("warning");
      // uses-cert: stamp GOLD 57E8-2BEC-8031-DDC2
      buttons.forEach((id) => this.show(id, false));
    }

    // From the radio's departure to the result: one big warning.
    // uses-cert: stamp GOLD D8EB-22E0-EDC8-FA5D
    away() {
      this.leaving = true;
      this.at("warning").textContent = awayText;
      this.at("warning").className = "box alarm";
      this.show("warning");
    }

    // uses-cert: stamp GOLD 7353-B027-CC22-9C1C
    progressTo(fraction) {
      this.show("progress");
      this.at("progress").value = fraction;
    }

    // The one final screen, and what is left to press.
    // uses-cert: stamp GOLD 2E6D-68AD-3349-ED32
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
        // uses-cert: stamp GOLD 0895-7279-1B40-7B24
        (id) => this.show(id, shown.includes(id)));
    }
  }

  DR.View = View;
}
