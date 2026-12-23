// uses-cert: stamp-file GOLD 5F28-8453-7C21-D8CC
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

  // The countdown of the trial hour and the checks still waited for.
  // uses-cert: stamp GOLD 8450-F532-257D-1DDA
  function trialText(info) {
    const minute = DR.times.secondsPerMinute;
    const { trial_audio_s: done, trial_required_s: required } = info;
    const parts = ["Ora è in prova: ascoltala senza staccare la spina."];
    if (Number.isInteger(done) && Number.isInteger(required)) {
      const left = Math.ceil(Math.max(required - done, 0) / minute);
      parts.push(`Mancano ${left} minuti di ascolto ` +
        `(${Math.floor(done / minute)} su ${required / minute}).`);
    }
    const pending = info.checks_pending || [];
    if (pending.length > 0) {
      parts.push(`Controlli in attesa: ${pending.join(", ")}.`);
    }
    return parts.join(" ");
  }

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
    // uses-cert: stamp GOLD FDE2-65B0-6611-652F
    unheard: () => failed(silentRadio, true),
    // uses-cert: stamp GOLD B352-83CC-E324-3A10
    join: (name) => joinAp(`Collega il telefono al${network(name)}, ` +
      "poi torna qui e premi Continua."),
    // uses-cert: stamp GOLD BA7C-9695-7039-A6B1
    joinUnsure: (name) => joinAp("Non so se la radio si è preparata. " +
      `Collega il telefono al${network(name)}, poi torna qui e premi ` +
      "Continua. Se la rete non compare, ricollegati alla rete di casa e " +
      "ricarica la pagina."),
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
    interrupted: "L'invio si è interrotto: controllo se la radio l'ha " +
      "ricevuto. Ricollega il telefono alla rete di casa.",
    // uses-cert: stamp GOLD 981D-8E8C-BCE3-440D
    updated: (info) => ({ status: "updated",
      message: `Aggiornata alla versione ${info.version}.` +
        (info.trial ? ` ${trialText(info)}` : "") }),
    // uses-cert: stamp GOLD 620F-430C-2CE0-1CA5
    oldVersion: (info) => fallback("La radio è ripartita con la versione " +
      `${info.version}: l'aggiornamento non è riuscito.`),
    // uses-cert: stamp GOLD 280D-5A3B-DF42-5B4F
    gone: () => fallback("La radio non è tornata sulla rete di casa."),
  });
}
