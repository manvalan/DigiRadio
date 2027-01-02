// uses-cert: stamp-file GOLD 2476-EB7F-4E91-36C8
// Every path, time, limit and number of the radio page: no code here.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // The routes the page calls. Each one is a row of the firmware's route
  // table (components/net_api/include/api/route_table.hpp).
  DR.paths = Object.freeze({
    health: "/api/health",
    version: "/api/system/version",
    battery: "/api/system/battery",
    diag: "/api/diag",
    tunerStatus: "/api/tuner/status",
    tunerServices: "/api/tuner/services",
    tunerTune: "/api/tuner/tune",
    tunerPlay: "/api/tuner/play",
    tunerSeek: "/api/tuner/seek",
    stations: "/api/stations",
    stationsRemove: "/api/stations/remove",
    stationsReorder: "/api/stations/reorder",
    stationsTune: "/api/stations/tune",
    profile: "/api/audio/profile",
    mixer: "/api/audio/mixer",
    toslink: "/api/audio/output/toslink",
    analogOff: "/api/analog/off",
    sleep: "/api/system/sleep",
    btStatus: "/api/bluetooth/status",
    btSpeaker: "/api/bluetooth/speaker",
    btScan: "/api/bluetooth/scan",
    btConnect: "/api/bluetooth/connect",
    btReconnect: "/api/bluetooth/reconnect",
    btDisconnect: "/api/bluetooth/disconnect",
    wifi: "/api/wifi",
    wifiScan: "/api/wifi/scan",
    password: "/api/maintenance/ble-password",
    update: "/update",
  });

  // The values the page reads and keeps, by name, and the GET of each.
  DR.readPaths = Object.freeze({
    health: DR.paths.health,
    version: DR.paths.version,
    battery: DR.paths.battery,
    status: DR.paths.tunerStatus,
    profile: DR.paths.profile,
    stations: DR.paths.stations,
    mixer: DR.paths.mixer,
    toslink: DR.paths.toslink,
    sleep: DR.paths.sleep,
    speaker: DR.paths.btStatus,
    savedSpeaker: DR.paths.btSpeaker,
    diag: DR.paths.diag,
  });

  // How long each kind of request may take, from net_api/long_constants.hpp
  // plus a margin, and how often the page reads the radio.
  DR.radioTimes = Object.freeze({
    readMs: 8000,
    commandMs: 15000,
    tuneDabMs: 45000,
    seekMs: 20000,
    btScanMs: 65000,
    btConnectMs: 90000,
    wifiScanMs: 15000,
    tunerEveryMs: 3000,
    healthEveryMs: 30000,
    btScanSeconds: 45,
    msPerSecond: 1000,
  });

  // Each part of the page and the feature of GET /api/system/version that
  // shows it: a part whose feature is not declared is not drawn.
  DR.partFeatures = Object.freeze({
    listen: "tuner",
    stations: "stations",
    sound: "audio",
    outputs: "mixer",
    timer: "timer",
    speaker: "speaker",
    battery: "battery",
    wifi: "wifi",
    diag: "diag",
    update: "update",
  });

  DR.radioHttp = Object.freeze({
    accepted: 202,
    unavailable: 503,
    noAnswer: 0,
  });

  // The words of the firmware the page acts on.
  DR.radioWords = Object.freeze({
    on: "on",
    off: "off",
    notComposed: "not_composed",
    unreachable: "unreachable",
    invalidReply: "invalid_reply",
    tooLarge: "reply_too_large",
    fm: "fm",
    dab: "dab",
    up: "up",
    down: "down",
    wait: "wait",
  });

  // Volume slider 0..100 to master dB, as the app maps it: straight lines
  // between these points (rotte-app-minimo.md, point 5).
  DR.volumeScale = Object.freeze([
    Object.freeze({ slider: 0, db: -96 }),
    Object.freeze({ slider: 12, db: -36 }),
    Object.freeze({ slider: 50, db: 0 }),
    Object.freeze({ slider: 100, db: 12 }),
  ]);

  DR.radioLimits = Object.freeze({
    replyBytes: 64 * 1024,
    sliderMax: 100,
    fmMinKhz: 87500,
    fmMaxKhz: 108000,
    fmStepKhz: 50,
    khzPerMhz: 1000,
    fmDecimals: 2,
    dbDecimals: 1,
    passwordMin: 12,
    passwordMax: 63,
    wifiPasswordMin: 8,
    wifiPasswordMax: 63,
    macHexDigits: 12,
    sleepMinutes: Object.freeze([15, 30, 45, 60, 90]),
    sleepOff: 0,
    secondsPerMinute: 60,
    percentMax: 100,
    eqStepDb: 0.5,
    eqMinDb: -12,
    eqMaxDb: 12,
    mixerStepDb: 0.5,
    wideScreenPx: 768,
  });

  // Band III channels in freq_index order, as the firmware lists them
  // (radio_core/include/radio/dab_constants.hpp, kDabChannelNames).
  DR.dabChannels = Object.freeze([
    "5A", "5B", "5C", "5D", "6A", "6B", "6C", "6D", "7A", "7B", "7C", "7D",
    "8A", "8B", "8C", "8D", "9A", "9B", "9C", "9D", "10A", "10B", "10C",
    "10D", "11A", "11B", "11C", "11D", "12A", "12B", "12C", "12D", "13A",
    "13B", "13C", "13D", "13E", "13F",
  ]);
}
