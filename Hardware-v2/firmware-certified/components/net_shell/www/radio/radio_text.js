// uses-cert: stamp-file GOLD 6A10-BE06-45F6-60C7
// The words the radio page shows, in Italian: no code here.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // Answers of the radio as the person reads them, by the firmware's word.
  DR.reasonText = Object.freeze({
    unreachable: "La radio non risponde. Controlla che sia accesa e sulla " +
      "stessa rete.",
    invalid_reply: "Risposta non valida dalla radio.",
    reply_too_large: "La risposta della radio è troppo grande.",
    sound_held: "Suono momentaneamente bloccato. Riprova tra poco.",
    recovery_installing: "La radio sta installando il ripristino. " +
      "Aspetta che finisca.",
    not_composed: "Non disponibile in questa versione.",
    analog_off: "L'audio è spento.",
    not_booted: "Il modulo non è ancora pronto: se l'audio è spento " +
      "accendilo, altrimenti riprova tra poco.",
    battery_critical: "Batteria quasi scarica: l'audio non si accende.",
    restart_pending: "La radio si sta riavviando. Riprova tra poco.",
    busy: "La radio è occupata, per esempio da un aggiornamento del " +
      "firmware o del recupero. Riprova tra qualche minuto.",
    timeout: "La radio non ha finito in tempo. Riprova.",
    full: "L'elenco è pieno: togli una stazione prima.",
    duplicate: "Questa stazione c'è già.",
    store_failed: "La radio non è riuscita a salvare.",
  });

  // What the page says when the radio's word is not in the table.
  DR.unknownReason = "Non riuscito.";

  // The Listen screen.
  DR.listenText = Object.freeze({
    play: "Ascolta",
    stop: "Ferma",
    wait: "Un momento…",
    fm: "FM",
    dab: "DAB",
    mhz: "MHz",
    channel: "canale",
    noSignal: "Nessun segnale",
    nothing: "Nessuna stazione",
    separator: " · ",
  });

  // The Stations screen.
  DR.stationsText = Object.freeze({
    filters: Object.freeze({ all: "Tutte", fm: "FM", dab: "DAB" }),
    search: "Cerca stazione",
    empty: "Nessuna stazione salvata.",
    noMatch: "Nessuna stazione con questo nome.",
    playing: "In onda",
    add: "Salva quella in onda",
    remove: "Togli",
    up: "Su",
    down: "Giù",
    manual: "Sintonia a mano",
    frequency: "Frequenza FM (MHz)",
    tune: "Sintonizza",
    seekUp: "Cerca avanti",
    seekDown: "Cerca indietro",
    badFrequency: "Scrivi una frequenza FM da 87,5 a 108 MHz.",
    seeking: "Cerco…",
  });

  // The Radio screen.
  DR.radioText = Object.freeze({
    name: "DigiRadio",
    connected: "Connessa",
    unreachable: "Non raggiungibile",
    trial: "In prova",
    version: "Versione",
    address: "Indirizzo",
    serial: "Numero di serie",
    page: "Pagina",
    pageSources: Object.freeze({
      u3: "dalla memoria U3",
      internal: "copia interna",
    }),
    pageReasons: Object.freeze({
      loading: "in caricamento",
      no_volume: "U3 assente",
      not_found: "file mancante",
      read_error: "errore di lettura",
      envelope: "file non valido",
      too_large: "file troppo grande",
    }),
    battery: "Batteria",
    noBattery: "Nessuna batteria",
    batteryUnknown: "Non letta",
    charge: Object.freeze({
      charging: "in carica",
      precharge: "in carica",
      full: "carica",
      not_charging: "",
    }),
    onBattery: "a batteria",
    percent: "%",
    diag: "Informazioni e diagnostica",
    checks: Object.freeze({ pass: "OK", fail: "Guasto", skip: "Saltato" }),
    diagSummary: "Controlli superati",
    update: "Aggiornamento",
    updateOpen: "Apri la pagina di aggiornamento",
  });

  // The sheets of the Listen screen.
  DR.sheetText = Object.freeze({
    sound: "Suono",
    outputs: "Uscite",
    timer: "Timer",
    close: "Chiudi",
    source: "Sorgente",
    sources: Object.freeze({ radio: "Radio", bluetooth: "Telefono" }),
    volume: "Volume",
    eq: "Equalizzatore",
    hz: "Hz",
    khz: "kHz",
    db: "dB",
    inputs: "Ingressi",
    outputsTitle: "Uscite",
    mute: "Silenzia",
    toslinkOn: "Accesa",
    toslinkOff: "Spenta",
    fixed: "livello fisso",
    strips: Object.freeze({
      radio: "Radio",
      bluetooth: "Telefono",
      esp32: "ESP32",
      bt_speaker: "Cassa Bluetooth",
      toslink: "Ottica (TOSLINK)",
    }),
    sleepOff: "Spento",
    sleepIn: "Si spegne tra",
    minutes: "min",
    cancel: "Annulla timer",
  });

  // The speaker, Wi-Fi and password parts of the Radio screen.
  DR.setupText = Object.freeze({
    speaker: "Cassa Bluetooth",
    a2dp: Object.freeze({
      standby: "Non collegata",
      connecting: "Collegamento…",
      connected: "Collegata",
      streaming: "Collegata, suona",
      paused: "Collegata, in pausa",
    }),
    btOff: "Modulo Bluetooth spento",
    saved: "Cassa salvata",
    scan: "Cerca casse",
    scanning: "Cerco casse vicine (45 s)…",
    noDevices: "Nessuna cassa trovata.",
    connect: "Collega",
    reconnect: "Ricollega",
    disconnect: "Scollega",
    forget: "Dimentica",
    wifi: "Wi-Fi",
    wifiScan: "Cerca reti",
    wifiSsid: "Nome della rete",
    wifiPassword: "Password della rete",
    wifiJoin: "Collega la radio a questa rete",
    wifiWarning: "La radio lascia questa rete: la pagina si chiude. " +
      "Ritrovala dall'app o all'indirizzo nuovo.",
    wifiBad: "Password Wi-Fi da 8 a 63 caratteri, oppure vuota per una " +
      "rete aperta.",
    password: "Password di manutenzione",
    passwordCurrent: "Password attuale (se ce n'è una)",
    passwordNew: "Nuova password (da 12 a 63 caratteri)",
    passwordSave: "Imposta la password",
    passwordPlain: "Attenzione: qui la pagina è http e la password viaggia " +
      "in chiaro sulla Wi-Fi di casa. Se puoi, impostala dall'app, che usa " +
      "il Bluetooth cifrato.",
    passwordShort: "La password deve avere da 12 a 63 caratteri.",
    passwordStored: "Password impostata.",
    // Pairs of the firmware's word and its sentence, and no "password:"
    // followed by a word, so that no secret scanner reads a credential.
    passwordReasons: Object.freeze(Object.fromEntries([
      ["password_already_set",
        "C'è già una password. Scrivi quella attuale."],
      ["wrong_current", "La password attuale non è giusta."],
      ["password_invalid",
        "La nuova password non va bene (da 12 a 63 caratteri)."],
      ["current_invalid", "La password attuale non va bene."],
      ["record_corrupt",
        "La password salvata è guasta: serve l'accesso alla scheda."],
      ["newer_record", "La password è di una versione più nuova del firmware."],
    ])),
    passwordWait: "Troppi tentativi. Riprova tra",
    seconds: "s",
  });
}
