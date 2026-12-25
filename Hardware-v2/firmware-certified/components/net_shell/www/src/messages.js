// uses-cert: stamp-file GOLD 03D0-4CD9-286A-863D
// What the page says to the person about a delivery, and the results that
// carry it.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // uses-cert: stamp GOLD 0579-2714-4CCF-809E
  const network = (name) => `la rete Wi-Fi ${name} (password ` +
    `${DR.config.safeApPassword})`;

  // uses-cert: stamp GOLD 3925-3F21-FD25-2FA2
  const joinAp = (message) => ({ status: "joinAp", message });

  // uses-cert: stamp GOLD BBCF-F924-65A7-345F
  const fallback = (message) => ({ status: "fallback",
    message: `${message} Segui le istruzioni di emergenza qui sotto. Se ` +
      "il telefono non era ancora sulla rete di casa, ricollegalo e " +
      "ricarica questa pagina." });

  // uses-cert: stamp GOLD B997-1623-01BA-C003
  const failed = (message, retry) =>
    ({ status: "failed", message, retry });

  // The minutes of listening still missing in the trial hour, or null
  // when the radio does not say.
  // uses-cert: stamp GOLD FFCE-3E5D-0546-4FA1
  function minutesToGo(info) {
    const { trial_audio_s: done, trial_required_s: required } = info;
    if (!Number.isInteger(done) || !Number.isInteger(required)) {
      return null;
    }
    return Math.ceil(Math.max(required - done, 0) /
      DR.times.secondsPerMinute);
  }

  // The countdown of the trial hour and the checks still waited for.
  // uses-cert: stamp GOLD FC88-C69A-E744-47CC
  function trialText(info) {
    const minute = DR.times.secondsPerMinute;
    const left = minutesToGo(info);
    const parts = ["Ora è in prova: ascoltala senza staccare la spina."];
    if (left !== null) {
      parts.push(`Mancano ${left} minuti di ascolto ` +
        `(${Math.floor(info.trial_audio_s / minute)} su ` +
        `${info.trial_required_s / minute}).`);
    }
    const pending = info.checks_pending || [];
    if (pending.length > 0) {
      parts.push(`Controlli in attesa: ${pending.join(", ")}.`);
    }
    return parts.join(" ");
  }

  // The minutes of listening left in the trial hour, or "" without them.
  // uses-cert: stamp GOLD 74DF-5206-B157-70FB
  function minutesLeft(info) {
    const left = minutesToGo(info);
    return info.trial && left !== null ?
      ` Mancano ${left} minuti di ascolto.` : "";
  }

  // How long the trial wants, as the radio says: a version Michele already
  // tried asks minutes, the others the hour.
  // uses-cert: stamp GOLD 7C60-1C01-5CC5-09E0
  function trialSpan(info) {
    const required = info.trial_required_s;
    return Number.isInteger(required) && required > 0 &&
      required < DR.times.trialHourS ?
      `per ${Math.ceil(required / DR.times.secondsPerMinute)} minuti` :
      "per un'ora";
  }

  // The one final screen of an update that arrived, read from the radio.
  // uses-cert: stamp GOLD 8B76-E2DF-643F-04F3
  const updated = (info) => ({ status: "updated",
    message: `Aggiornata alla versione ${info.version}. Lascia la radio ` +
      `accesa su una stazione ${trialSpan(info)}.${minutesLeft(info)}` });

  const silentRadio = "La radio non risponde. Controlla che sia accesa e " +
    "che il telefono sia sulla stessa rete Wi-Fi.";

  // The radio is installing its recovery image: nothing is wrong, it only
  // has to finish first.
  const recoveryBusy = "Sto aggiornando il recupero: riprova tra qualche " +
    "minuto. Lascia la radio accesa.";

  // The home network could not be copied for the safe image for a reason
  // that no retry changes.
  const neverCopied = ["ssid_too_long", "key_is_hex64", "value_not_copyable"];

  // uses-cert: stamp GOLD 3EB6-31BB-DC0C-F6D4
  const notCopied = (reason) => neverCopied.includes(reason) ?
    failed("Rete non copiabile nella sicura: nome o password troppo " +
      "lunghi o con caratteri non ammessi. L'aggiornamento non può " +
      "partire.", false) :
    failed("La rete di casa non è ancora salvata nell'immagine sicura: " +
      "l'aggiornamento non può partire. Lascia la radio accesa e " +
      "riprova tra qualche minuto.", true);

  DR.messages = Object.freeze({
    network,
    trialText,
    silentRadio,
    notCopied,
    noRecovery: "Recupero assente: aggiornamento non disponibile. La " +
      "radio non ha ancora la sua immagine di recupero; riprova più tardi.",
    recoveryBusy,
    // uses-cert: stamp GOLD 1B51-7B4A-63C8-E892
    unheard: () => failed(silentRadio, true),
    // uses-cert: stamp GOLD 1322-5BAD-D55A-B6AC
    notFound: (name) => joinAp("Non trovo la radio. Controlla che il " +
      `telefono sia collegato al${network(name)}, poi premi Continua.`),
    // uses-cert: stamp GOLD 7708-F2F4-6726-891B
    refused: () => failed("La radio non può aggiornarsi adesso. Non è " +
      "cambiato nulla. Spegnila, riaccendila e riapri questa pagina.",
      false),
    // uses-cert: stamp GOLD 0777-E395-2FFF-D593
    error: () => failed("La radio ha risposto con un errore. Riprova.",
      true),
    // uses-cert: stamp GOLD 1420-1F12-83CE-C46C
    installingRecovery: () => failed(recoveryBusy, true),
    sent: "Fatto. Ricollega il telefono alla rete di casa.",
    // The phases of the one tap, one sentence each.
    downloading: "Scarico e controllo l'aggiornamento…",
    preparing: "Preparo la radio…",
    restarting: "La radio si riavvia nella versione di emergenza. Non " +
      "chiudere questa pagina.",
    sending: "Invio l'aggiornamento alla radio…",
    installing: "Installo la versione nuova…",
    resuming: "La radio è ancora nella versione di emergenza: riprendo " +
      "l'aggiornamento…",
    // uses-cert: stamp GOLD 9DFE-82D3-B94E-CBC4
    stayed: () => failed("La radio non è passata alla versione di " +
      "emergenza. Non è cambiato nulla: riprova.", true),
    // uses-cert: stamp GOLD 814C-A74E-236F-18B6
    notApplied: (info) => "L'aggiornamento non è riuscito: la radio ha " +
      `ancora la versione ${info.version}. Puoi riprovare.`,
    // uses-cert: stamp GOLD DA43-091D-2F2E-890B
    elsewhere: (name) => joinAp("La radio non risponde sulla rete di " +
      `casa. Collega il telefono al${network(name)}, poi torna qui e ` +
      "premi Continua."),
    checking: "L'invio si è interrotto: controllo se la radio l'ha " +
      "ricevuto…",
    interrupted: "L'invio si è interrotto: controllo se la radio l'ha " +
      "ricevuto. Ricollega il telefono alla rete di casa.",
    updated,
    // uses-cert: stamp GOLD F561-21BE-A041-8BFE
    oldVersion: (info) => failed("Aggiornamento non riuscito: la radio è " +
      `tornata alla versione ${info.version}. Non è cambiato nulla.`, true),
    // uses-cert: stamp GOLD A1FF-C719-525B-4B5D
    gone: () => fallback("La radio non risponde."),
  });
}
