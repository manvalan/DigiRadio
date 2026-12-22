// uses-cert: stamp-file GOLD 88B2-0C9C-7B5E-B5B1
// The way of an image into the radio: to the safe image, then into the
// other slot, then back to production.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // uses-cert: stamp GOLD 0641-F182-431F-C799
  const failed = (message, retry = true) =>
    ({ status: "failed", message, retry });

  const silentRadio = "La radio non risponde. Controlla che sia accesa e " +
    "che il telefono sia sulla stessa rete Wi-Fi.";

  // uses-cert: stamp GOLD 0C48-2361-D8BB-302A
  const updated = (info) => ({
    status: "updated",
    message: `Aggiornata alla versione ${info.version}.` +
      (info.trial ? " Resta in prova finché non è confermata." : ""),
  });

  // uses-cert: stamp GOLD 5758-3E10-F69F-0648
  const refusedByRadio = () => failed("La radio non può aggiornarsi " +
    "adesso. Non è cambiato nulla. Spegnila, riaccendila e riapri questa " +
    "pagina.", false);

  // uses-cert: stamp GOLD 2E46-330E-3EF3-3844
  const safeNeverCame = (state) => failed(state.kind === "production" ?
    "La radio è rimasta com'era. Riprova." :
    "La radio non risponde in modalità di aggiornamento. Segui le " +
    "istruzioni di emergenza qui sotto, oppure riprova.");

  // uses-cert: stamp GOLD 92EF-10F5-D770-3B69
  const stillSafe = (lost) => failed((lost ?
    "La radio non ha ricevuto il file." : "La versione nuova non è partita.") +
    " La radio aspetta ancora: premi Riprova.");

  class Delivery {
    // uses-cert: stamp GOLD 4E41-ADFC-F8BD-2E34
    constructor(radio, { sleep, now }) {
      this.radio = radio;
      this.clock = { sleep, now };
    }

    // `release` holds version and image; also the retry.
    // uses-cert: stamp GOLD 687C-9CB0-E7F2-0F0D
    async carry(release, onStep) {
      const state = await this.radio.probe();
      if (state.kind === "none") {
        return failed(silentRadio);
      }
      if (state.kind === "production") {
        const stopped = await this.leaveProduction(state.info,
          release.version, onStep);
        if (stopped) {
          return stopped;
        }
      }
      return await this.waitForSafe(onStep) || this.deliver(release, onStep);
    }

    // uses-cert: stamp GOLD 15AC-3868-87B7-C4F7
    async leaveProduction(info, version, onStep) {
      if (info.version === version) {
        return updated(info);
      }
      onStep("Preparo la radio…");
      const answer = await this.radio.enterSafe();
      if (answer === "refused") {
        return refusedByRadio();
      }
      return answer === "error" ?
        failed("La radio ha risposto con un errore. Riprova.") : null;
    }

    // Probes every pollMs until `decide` returns a value or time is up.
    // uses-cert: stamp GOLD 7AF3-93FF-97F9-6F9D
    async poll(limitMs, decide) {
      const deadline = this.clock.now() + limitMs;
      let state;
      do {
        await this.clock.sleep(DR.times.pollMs);
        state = await this.radio.probe();
        const result = decide(state);
        if (result !== undefined) {
          return { result, state };
        }
      } while (this.clock.now() < deadline);
      return { result: undefined, state };
    }

    // null when the safe image answers.
    // uses-cert: stamp GOLD CAA5-F968-C19E-2CED
    async waitForSafe(onStep) {
      onStep("Aspetto che la radio sia pronta…");
      const { result, state } = await this.poll(DR.times.safeWaitMs,
        // uses-cert: stamp GOLD ADF5-77BE-85A9-71C6
        (seen) => (seen.kind === "safe" ? null : undefined));
      return result === null ? null : safeNeverCame(state);
    }

    // uses-cert: stamp GOLD 4885-3585-F86B-5875
    async deliver(release, onStep) {
      const fresh = await this.radio.probe();
      if (fresh.kind !== "safe") {
        return failed("La radio non risponde. Riprova.");
      }
      onStep("Invio l'aggiornamento alla radio…");
      const answer = await this.radio.deliver(release.image);
      if (answer.kind === "rejected") {
        return failed(`La radio ha rifiutato il file (${answer.reason}). ` +
          "Riprova.");
      }
      onStep("Aspetto che la radio si riavvii…");
      return this.waitForProduction(release.version, answer.kind === "lost");
    }

    // A safe image that stays safeSettleMs did not take the new version.
    // uses-cert: stamp GOLD C31D-2099-6EEB-40F5
    async waitForProduction(version, lost) {
      let safeSince = null;
      const { result } = await this.poll(DR.times.productionWaitMs,
        // uses-cert: stamp GOLD 84A4-141E-757E-C0D2
        (state) => {
          if (state.kind === "production") {
            return this.verdictOn(state.info, version);
          }
          safeSince = state.kind === "safe" ?
            (safeSince ?? this.clock.now()) : null;
          return safeSince !== null && this.clock.now() - safeSince >=
            DR.times.safeSettleMs ? stillSafe(lost) : undefined;
        });
      return result || failed("La radio non è tornata. Aspetta qualche " +
        "minuto, poi premi Riprova o segui le istruzioni di emergenza.");
    }

    // uses-cert: stamp GOLD 153A-79B3-1ED7-113C
    verdictOn(info, version) {
      return info.version === version ? updated(info) :
        failed(`La radio è ripartita con la versione ${info.version}: ` +
          "l'aggiornamento non è riuscito. Puoi riprovare.");
    }
  }

  DR.Delivery = Delivery;
  DR.silentRadio = silentRadio;
}
