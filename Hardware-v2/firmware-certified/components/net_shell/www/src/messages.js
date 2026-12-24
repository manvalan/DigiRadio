// uses-cert: stamp-file GOLD B3B1-ADAB-7733-B7D3
// What the page says to the person about a delivery, and the results that
// carry it.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // uses-cert: stamp GOLD 4C91-C50B-BC63-86CB
  const network = (name) => `la rete Wi-Fi ${name} (password ` +
    `${DR.config.safeApPassword})`;

  // uses-cert: stamp GOLD 96F0-584C-B31C-0BE2
  const joinAp = (message) => ({ status: "joinAp", message });

  // uses-cert: stamp GOLD 3098-2CCE-EEB7-50E8
  const fallback = (message) => ({ status: "fallback",
    message: `${message} Segui le istruzioni di emergenza qui sotto. Se ` +
      "il telefono non era ancora sulla rete di casa, ricollegalo e " +
      "ricarica questa pagina." });

  // uses-cert: stamp GOLD 37FE-3BFF-5BE7-C03D
  const failed = (message, retry) =>
    ({ status: "failed", message, retry });

  // The minutes of listening still missing in the trial hour, or null
  // when the radio does not say.
  // uses-cert: stamp GOLD 7219-46AD-9AE6-CCF0
  function minutesToGo(info) {
    const { trial_audio_s: done, trial_required_s: required } = info;
    if (!Number.isInteger(done) || !Number.isInteger(required)) {
      return null;
    }
    return Math.ceil(Math.max(required - done, 0) /
      DR.times.secondsPerMinute);
  }

  // The countdown of the trial hour and the checks still waited for.
  // uses-cert: stamp GOLD BF15-B4A8-8DE9-77C6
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
  // uses-cert: stamp GOLD C02A-A9D5-143F-4704
  function minutesLeft(info) {
    const left = minutesToGo(info);
    return info.trial && left !== null ?
      ` Mancano ${left} minuti di ascolto.` : "";
  }

  // How long the trial wants, as the radio says: a version Michele already
  // tried asks minutes, the others the hour.
  // uses-cert: stamp GOLD 6970-D1DD-2E9E-7E93
  function trialSpan(info) {
    const required = info.trial_required_s;
    return Number.isInteger(required) && required > 0 &&
      required < DR.times.trialHourS ?
      `per ${Math.ceil(required / DR.times.secondsPerMinute)} minuti` :
      "per un'ora";
  }

  // The one final screen of an update that arrived, read from the radio.
  // uses-cert: stamp GOLD DBBE-3D28-8E45-CCAB
  const updated = (info) => ({ status: "updated",
    message: `Aggiornata alla versione ${info.version}. Lascia la radio ` +
      `accesa su una stazione ${trialSpan(info)}.${minutesLeft(info)}` });

  const silentRadio = "La radio non risponde. Controlla che sia accesa e " +
    "che il telefono sia sulla stessa rete Wi-Fi.";

  // The home network could not be copied for the safe image for a reason
  // that no retry changes.
  const neverCopied = ["ssid_too_long", "key_is_hex64", "value_not_copyable"];

  // uses-cert: stamp GOLD 1BF1-9130-CB13-801D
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
    // uses-cert: stamp GOLD FDE2-65B0-6611-652F
    unheard: () => failed(silentRadio, true),
    // uses-cert: stamp GOLD ED70-E5DB-D4D8-C5C3
    notFound: (name) => joinAp("Non trovo la radio. Controlla che il " +
      `telefono sia collegato al${network(name)}, poi premi Continua.`),
    // uses-cert: stamp GOLD 70F4-34BD-5B65-E945
    refused: () => failed("La radio non può aggiornarsi adesso. Non è " +
      "cambiato nulla. Spegnila, riaccendila e riapri questa pagina.",
      false),
    // uses-cert: stamp GOLD 4F27-5AFD-6102-16B5
    error: () => failed("La radio ha risposto con un errore. Riprova.",
      true),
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
    // uses-cert: stamp GOLD 5E19-CD8B-577B-0930
    stayed: () => failed("La radio non è passata alla versione di " +
      "emergenza. Non è cambiato nulla: riprova.", true),
    // uses-cert: stamp GOLD 7448-87CE-551D-92E1
    notApplied: (info) => "L'aggiornamento non è riuscito: la radio ha " +
      `ancora la versione ${info.version}. Puoi riprovare.`,
    // uses-cert: stamp GOLD 7A27-F55A-E119-F8E9
    elsewhere: (name) => joinAp("La radio non risponde sulla rete di " +
      `casa. Collega il telefono al${network(name)}, poi torna qui e ` +
      "premi Continua."),
    checking: "L'invio si è interrotto: controllo se la radio l'ha " +
      "ricevuto…",
    interrupted: "L'invio si è interrotto: controllo se la radio l'ha " +
      "ricevuto. Ricollega il telefono alla rete di casa.",
    updated,
    // uses-cert: stamp GOLD 5CF4-95A6-559A-057C
    oldVersion: (info) => failed("Aggiornamento non riuscito: la radio è " +
      `tornata alla versione ${info.version}. Non è cambiato nulla.`, true),
    // uses-cert: stamp GOLD B425-6FFA-8012-3AA3
    gone: () => fallback("La radio non risponde."),
  });
}
