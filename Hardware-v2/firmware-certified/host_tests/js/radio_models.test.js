// uses-cert: stamp-file GOLD 5A63-A92E-937C-EBE1
// The pure parts of the radio page: what each screen shows and sends,
// from JSON shaped as the firmware's codecs write it.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const DR = require("./radio_load.js")();

const fmStatus = { booted: true, band: "fm", locked: true, volume: 0,
  fm: { frequency_khz: 101500, station_name: "RADIO 3",
    radiotext: "Concerto" } };
const dabStatus = { booted: true, band: "dab", locked: true, volume: 0,
  dab: { freq_index: 29, playing_service_id: 5, playing_component_id: 7,
    dynamic_label: "Ora in onda" } };
const services = [{ service_id: 5, component_id: 7, label: "Rai Radio 3" }];

// uses-cert: stamp GOLD 599D-8F8E-E13D-6A3F
test("the volume follows the app's scale both ways", () => {
  assert.deepStrictEqual([0, 12, 50, 100, -5, 200].map(DR.dbOfVolume),
    [-96, -36, 0, 12, -96, 12]);
  assert.deepStrictEqual([-96, -36, 0, 12, 6].map(DR.volumeOfDb),
    [0, 12, 50, 100, 75]);
  const profile = { active_source: "radio",
    master: { left_db: -36, right_db: -40 }, eq: [] };
  assert.strictEqual(DR.volumeOfProfile(profile), 12);
  assert.deepStrictEqual(DR.withVolume(profile, 50).master,
    { left_db: 0, right_db: 0 });
  assert.strictEqual(profile.master.left_db, -36);
  assert.strictEqual(DR.volumeOfProfile({}), 0);
});

// uses-cert: stamp GOLD 1DF4-79F3-C4BF-F898
test("now playing names the station, its band and its text", () => {
  assert.deepStrictEqual(DR.nowPlaying(fmStatus), { title: "RADIO 3",
    detail: "FM · 101,50 MHz", extra: "Concerto" });
  assert.deepStrictEqual(DR.nowPlaying(dabStatus, services), {
    title: "Rai Radio 3", detail: "DAB · canale 12B",
    extra: "Ora in onda" });
  assert.strictEqual(DR.nowPlaying({ ...fmStatus, locked: false }).extra,
    "Nessun segnale");
  assert.strictEqual(DR.nowPlaying(null).title, "Nessuna stazione");
});

// uses-cert: stamp GOLD 93C1-CEA1-59AE-1FF9
test("the big button follows health.power.listening", () => {
  // uses-cert: stamp GOLD DA35-E5CE-1F65-F216
  const of = (listening) => DR.listenAction({ power: { listening } });
  assert.deepStrictEqual(["off", "idle", "listening", "starting",
    // uses-cert: stamp GOLD 7E53-8D02-75E0-B14B
    "stopping", "x"].map((state) => of(state).action),
  ["play", "play", "stop", "wait", "wait", "play"]);
  assert.strictEqual(DR.listenAction(null).label, "Ascolta");
});

// uses-cert: stamp GOLD ABD9-77AC-2947-276D
test("play asks for what the tuner holds; stop is analog/off", () => {
  assert.deepStrictEqual(DR.listenRequest(dabStatus), {
    path: "/api/tuner/play", body: { service_id: 5, component_id: 7 } });
  assert.deepStrictEqual(DR.listenRequest(fmStatus), {
    path: "/api/tuner/tune",
    body: { band: "fm", frequency_khz: 101500 } });
  assert.deepStrictEqual(DR.listenRequest(undefined), {
    path: "/api/stations/tune", body: { index: 0 } });
  assert.deepStrictEqual(DR.stopRequest(),
    { path: "/api/analog/off", body: {} });
});

const stations = [
  { name: "Radio 3", band: "dab", dab_freq_index: 29, dab_service_id: 5,
    dab_component_id: 7 },
  { name: "RTL 102.5", band: "fm", fm_frequency_khz: 102500 },
  { name: "Radio 24", band: "dab", dab_freq_index: 28, dab_service_id: 9,
    dab_component_id: 1 },
];

// uses-cert: stamp GOLD 6986-D0AA-22FD-25C4
test("stations filter by band and name, keeping their place", () => {
  // uses-cert: stamp GOLD 747F-44BF-F987-364B
  const places = (filter, query) => DR.visibleStations(stations, filter,
    // uses-cert: stamp GOLD 994D-D7BC-61AD-4B43
    query).map(({ index }) => index);
  assert.deepStrictEqual(places("all", ""), [0, 1, 2]);
  assert.deepStrictEqual(places("dab", ""), [0, 2]);
  assert.deepStrictEqual(places("all", " radio "), [0, 2]);
  assert.deepStrictEqual(places("fm", "radio"), []);
  assert.deepStrictEqual(DR.visibleStations(null, "all", ""), []);
});

// uses-cert: stamp GOLD 259C-D710-F97E-2631
test("a station says where it is and whether it plays", () => {
  assert.strictEqual(DR.stationDetail(stations[0]), "DAB · canale 12B");
  assert.strictEqual(DR.stationDetail(stations[1]), "FM · 102,50 MHz");
  assert.strictEqual(DR.isPlaying(stations[0], dabStatus), true);
  assert.strictEqual(DR.isPlaying(stations[2], dabStatus), false);
  assert.strictEqual(DR.isPlaying(stations[1], dabStatus), false);
  assert.strictEqual(DR.isPlaying(stations[1], { ...fmStatus,
    fm: { frequency_khz: 102500 } }), true);
});

// uses-cert: stamp GOLD 8703-32E8-9C4C-B9EB
test("what plays can be stored as a station", () => {
  assert.deepStrictEqual(DR.stationOfNow(dabStatus, services), {
    name: "Rai Radio 3", band: "dab", dab_freq_index: 29,
    dab_service_id: 5, dab_component_id: 7 });
  assert.deepStrictEqual(DR.stationOfNow(fmStatus), { band: "fm",
    name: "RADIO 3", fm_frequency_khz: 101500 });
  assert.strictEqual(DR.stationOfNow(dabStatus, []), null);
  assert.strictEqual(DR.stationOfNow({}), null);
});

// uses-cert: stamp GOLD 9FB7-2E6A-4D42-9195
test("moves stay in the list; FM text becomes kHz on the grid", () => {
  assert.deepStrictEqual(DR.moveRequest(1, -1, 3), { from: 1, to: 0 });
  assert.strictEqual(DR.moveRequest(0, -1, 3), null);
  assert.strictEqual(DR.moveRequest(2, 1, 3), null);
  assert.deepStrictEqual(["101,5", "87.5", "108", "101,52", "86", "", "x"]
    .map(DR.fmKhzOf), [101500, 87500, 108000, null, null, null, null]);
  assert.deepStrictEqual(DR.fmTuneBody(101500),
    { band: "fm", frequency_khz: 101500 });
  assert.deepStrictEqual(DR.seekBody("up"), { direction: "up" });
});

// uses-cert: stamp GOLD 0A70-35ED-2228-8664
test("the radio card lists only what the radio said", () => {
  const card = DR.radioSummary({ version: "v0.13.6", ip: "192.168.1.52",
    trial: true, page_source: "internal",
    page_source_reason: "no_volume" }, { serialNumber: "1C2904" });
  assert.strictEqual(card.state, "Connessa");
  assert.strictEqual(card.trial, true);
  assert.deepStrictEqual(card.rows, [["Versione", "v0.13.6"],
    ["Indirizzo", "192.168.1.52"], ["Numero di serie", "1C2904"],
    ["Pagina", "copia interna (U3 assente)"]]);
  const lost = DR.radioSummary(null, null);
  assert.deepStrictEqual([lost.state, lost.rows], ["Non raggiungibile",
    []]);
});

// uses-cert: stamp GOLD 6963-5590-80B3-74A2
test("the battery line never invents a number", () => {
  assert.strictEqual(DR.batteryText({ fitted: false }), "Nessuna batteria");
  assert.strictEqual(DR.batteryText({ fitted: true, valid: false }),
    "Non letta");
  assert.strictEqual(DR.batteryText({ fitted: true, valid: true,
    percent: 90, percent_display: 95, charger_valid: true, usb: true,
    charge: "charging" }), "95% · in carica");
  assert.strictEqual(DR.batteryText({ fitted: true, valid: true,
    percent: 104, charger_valid: true, usb: false,
    charge: "not_charging" }), "100% · a batteria");
  assert.strictEqual(DR.batteryText({ fitted: true, valid: true,
    percent: 40, charger_valid: false }), "40%");
});

// uses-cert: stamp GOLD B0C8-784E-DE3F-8B1D
test("the checks of diag read as rows and a count", () => {
  const diag = { ok: false, passed: 2, failed: 1, skipped: 1, checks: [
    { name: "dsp", status: "pass", detail: "" },
    { name: "bt", status: "fail", detail: "no_answer" }] };
  assert.deepStrictEqual(DR.diagRows(diag)[1], { name: "bt",
    state: "Guasto", failed: true, detail: "no_answer" });
  assert.strictEqual(DR.diagSummary(diag), "Controlli superati: 2 / 4");
  assert.strictEqual(DR.diagSummary(null), "Controlli superati: 0 / 0");
});

// uses-cert: stamp GOLD 7C0A-41C1-7287-D74C
test("the sound sheet changes one band or the source", () => {
  const profile = { active_source: "radio", master: {}, eq: [
    { gain_db: 0, center_hz: 100, q: 1, locked: false },
    { gain_db: 1, center_hz: 3000, q: 1, locked: true }] };
  // uses-cert: stamp GOLD 3808-CF4B-5EB8-D804
  assert.deepStrictEqual(DR.eqBands(profile).map((band) => band.name),
    ["100 Hz", "3 kHz"]);
  assert.strictEqual(DR.eqBands(profile)[1].locked, true);
  assert.strictEqual(DR.withBandGain(profile, 0, 20).eq[0].gain_db, 12);
  assert.strictEqual(profile.eq[0].gain_db, 0);
  assert.strictEqual(DR.withSource(profile, "bluetooth").active_source,
    "bluetooth");
  assert.deepStrictEqual(DR.soundSources(), ["radio", "bluetooth"]);
});

// uses-cert: stamp GOLD E74D-BF6D-1973-E486
test("the mixer sheet draws each strip and changes only one", () => {
  const strips = DR.mixerStrips({ listening: "radio", sum: false,
    inputs: [{ id: "radio", level_db: 0, muted: false, level: "variable",
      mute: "ramped", min_db: -24, max_db: 12, meter_db: null }],
    outputs: [{ id: "toslink", level_db: 0, level: "fixed",
      mute: "unavailable" }] });
  // uses-cert: stamp GOLD 1C1F-5E9B-9D08-C7DF
  assert.deepStrictEqual(strips.map((strip) => [strip.side, strip.name,
    strip.adjustable, strip.mutable]), [["inputs", "Radio", true, true],
    ["outputs", "Ottica (TOSLINK)", false, false]]);
  assert.deepStrictEqual(DR.mixerChange(strips[0], { level_db: -3 }),
    { inputs: [{ id: "radio", level_db: -3 }] });
  assert.deepStrictEqual(DR.mixerStrips(null), []);
});

// uses-cert: stamp GOLD 3A45-8FA6-6E94-1450
test("the optical switch shows the power read and sends it alone", () => {
  const factory = { id: "toslink", power: "off", stages: 4, delay_ms: 0 };
  assert.deepStrictEqual(DR.toslinkChoices(factory), [
    { power: "on", name: "Accesa", pressed: false },
    { power: "off", name: "Spenta", pressed: true },
  ]);
  assert.deepStrictEqual(DR.toslinkChoices({ power: "on" })
    // uses-cert: stamp GOLD 37A4-2E28-9557-BEB7
    .map((choice) => choice.pressed), [true, false]);
  assert.deepStrictEqual(DR.toslinkChoices(null), []);
  assert.deepStrictEqual(DR.toslinkChoices({ power: "unknown" }), []);
  assert.deepStrictEqual(DR.toslinkPowerBody("on"), { power: "on" });
  assert.deepStrictEqual(DR.toslinkPowerBody("off"), { power: "off" });
  assert.strictEqual(DR.readPaths.toslink, "/api/audio/output/toslink");
});

// uses-cert: stamp GOLD 4D71-134B-37C5-AB13
test("the timer sheet says the minutes left and sends 0 to cancel", () => {
  assert.strictEqual(DR.sleepText({ active: true, seconds_left: 25,
    minutes: 30 }), "Si spegne tra 1 min");
  assert.strictEqual(DR.sleepText({ active: false }), "Spento");
  assert.deepStrictEqual(DR.sleepChoices(), [15, 30, 45, 60, 90]);
  assert.deepStrictEqual(DR.sleepBody(30), { minutes: 30 });
  assert.deepStrictEqual(DR.sleepCancelBody(), { minutes: 0 });
});

// uses-cert: stamp GOLD 4B4F-8D1D-F0E5-EF05
test("the speaker part reads status, saved speaker and a scan", () => {
  assert.strictEqual(DR.speakerState({ booted: true, a2dp: "streaming",
    device_name: "Bose" }), "Collegata, suona: Bose");
  assert.strictEqual(DR.speakerState({ booted: false }),
    "Modulo Bluetooth spento");
  assert.deepStrictEqual(DR.savedSpeaker({ configured: true,
    mac: "AABBCCDDEEFF", name: "Bose" }), { name: "Bose",
    mac: "AABBCCDDEEFF" });
  assert.strictEqual(DR.savedSpeaker({ configured: false }), null);
  assert.deepStrictEqual(DR.scannedSpeakers({ devices: [
    { mac: "aa:bb:cc:dd:ee:01", name: "A", rssi_dbm: -80 },
    { mac: "bad", name: "B", rssi_dbm: -10 },
    // uses-cert: stamp GOLD 2784-F2AE-EB8C-9669
    { mac: "AABBCCDDEE02", name: "", rssi_dbm: -40 }] }).map((device) =>
    [device.name, device.mac]), [["AABBCCDDEE02", "AABBCCDDEE02"],
    ["A", "AABBCCDDEE01"]]);
  assert.deepStrictEqual(DR.speakerScanBody(), { seconds: 45 });
  assert.deepStrictEqual(DR.speakerConnectBody({ mac: "AABBCCDDEE02",
    name: "X" }), { mac: "AABBCCDDEE02", name: "X", save: true });
});

test("Wi-Fi keeps the strongest of each name and checks the password",
  // uses-cert: stamp GOLD 998C-A97C-F140-89D9
  () => {
    assert.deepStrictEqual(DR.scannedNetworks({ networks: [
      { ssid: "Casa", rssi_dbm: -70 }, { ssid: "Casa", rssi_dbm: -50 },
      { ssid: "", rssi_dbm: -20 }, { ssid: "Altro", rssi_dbm: -60 }] }),
    [{ ssid: "Casa", rssi: -50 }, { ssid: "Altro", rssi: -60 }]);
    assert.deepStrictEqual(["", "1234567", "12345678", "x".repeat(64)]
      .map(DR.wifiPasswordFits), [true, false, true, false]);
    const typed = "parola-di-prova";
    assert.deepStrictEqual(DR.wifiBody("Casa", typed),
      { ssid: "Casa", password: typed });
  });
