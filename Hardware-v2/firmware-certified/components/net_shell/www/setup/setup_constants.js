// uses-cert: stamp-file GOLD 4236-7C3D-FB42-70B0
/// @file
/// Values and words of the setup page.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  /** Paths, codes, retries and texts used by setup.js. */
  DR.setupConfig = Object.freeze({
      scanPath: "/api/wifi/scan",
      savePath: "/api/wifi",
      busyStatus: 409,
      scanRetries: 3,
      retryDelayMs: 3000,
      scanning: "Cerco le reti...",
      pick: "Scegli la tua rete, oppure scrivine il nome.",
      noNetworks: "Nessuna rete trovata. Scrivi il nome a mano.",
      scanFailed: "Ricerca non riuscita. Scrivi il nome a mano o riprova.",
      saving: "Salvo...",
      saved: "Salvato. La radio si collega senza riavvio; ricollega il " +
          "telefono alla rete di casa. Se tra un minuto la rete DigiRadio " +
          "c'è ancora, la password è sbagliata: riprova.",
      busy: "La radio è occupata. Riprova tra poco.",
      failed: "Non salvato. Riprova.",
      noAnswer: "La radio non risponde. Resta sulla rete DigiRadio e riprova.",
      reasons: Object.freeze({
          invalid_ssid: "Nome rete non valido (al massimo 32 byte).",
          invalid_password: "Password non valida (da 8 a 63 caratteri, " +
              "oppure vuota per una rete aperta).",
      }),
  });
}
