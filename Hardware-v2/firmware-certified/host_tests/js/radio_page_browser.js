// uses-cert: stamp-file GOLD D8D7-112C-FB0E-9E99
// The radio page in a real browser (Chromium through Playwright) over a
// fake radio: run by hand, `node host_tests/js/radio_page_browser.js`.
// It checks what the node tests cannot: on loading only GETs go out,
// never two requests at once, the parts follow the features, the big
// button sends play, and the password leaves nothing behind.
"use strict";
const http = require("node:http");
const fs = require("node:fs");
const path = require("node:path");
const assert = require("node:assert");
const { chromium } = require("playwright");

const page = fs.readFileSync(path.join(__dirname,
  "../../components/net_shell/www/radio.html"));

const answers = {
  // uses-cert: stamp GOLD 3993-A66B-2E3E-653E
  "GET /api/system/version": () => ({ board: "digiradio-v2",
    version: "v0.13.6", ip: "192.168.1.52", trial: false,
    features: ["tuner", "stations", "audio", "diag", "analog", "wifi",
      "page", "update", "speaker", "battery"],
    page_source: "internal", page_source_reason: "no_volume" }),
  // uses-cert: stamp GOLD 183A-F994-7D5C-CCB6
  "GET /api/health": () => ({ status: "ok", fw: "v0.13.6",
    serialNumber: "1C2904D0412C", power: { listening: "off" } }),
  // uses-cert: stamp GOLD B65C-55C4-943D-E37F
  "GET /api/system/battery": () => ({ fitted: true, valid: true,
    percent: 82, percent_display: 86, charger_valid: true, usb: true,
    charge: "charging" }),
  // uses-cert: stamp GOLD 5608-2D06-D84D-8A20
  "GET /api/tuner/status": () => ({ booted: true, band: "dab",
    locked: true, volume: 0, dab: { freq_index: 29,
      playing_service_id: 5, playing_component_id: 7,
      dynamic_label: "Ora in onda" } }),
  // uses-cert: stamp GOLD 8E58-AD66-606B-39B7
  "GET /api/tuner/services": () => ({ services: [{ service_id: 5,
    component_id: 7, label: "Rai Radio 3" }] }),
  // uses-cert: stamp GOLD 72BD-5F0E-AA6F-57BF
  "GET /api/stations": () => ({ stations: [{ name: "Rai Radio 3",
    band: "dab", dab_freq_index: 29, dab_service_id: 5,
    dab_component_id: 7 }, { name: "RTL", band: "fm",
    fm_frequency_khz: 102500 }] }),
  // uses-cert: stamp GOLD 5C3C-286A-396F-401B
  "GET /api/audio/profile": () => ({ active_source: "radio",
    master: { left_db: -36, right_db: -36 }, eq: [
      { gain_db: 0, center_hz: 100, q: 1, locked: false }],
    enhancements: {} }),
  // uses-cert: stamp GOLD FBB0-73D9-FF7B-4F74
  "POST /api/tuner/play": () => ({ status: "starting" }),
  // uses-cert: stamp GOLD 6281-B2B3-7660-0193
  "POST /api/maintenance/ble-password": () => ({ status: "stored" }),
};

// The fake radio: the page at /, the table above, a log of requests and
// how many were open at once.
// uses-cert: stamp GOLD 4618-CC5B-B352-24C0
function fakeRadio() {
  const log = { seen: [], open: 0, mostOpen: 0 };
  // uses-cert: stamp GOLD CAD3-C00A-08F0-FAB0
  const server = http.createServer((request, response) => {
    log.open += 1;
    log.mostOpen = Math.max(log.mostOpen, log.open);
    const key = `${request.method} ${request.url}`;
    log.seen.push(key);
    request.resume();
    // uses-cert: stamp GOLD 968F-4039-2A2C-6447
    setTimeout(() => {
      log.open -= 1;
      if (request.url === "/") {
        response.writeHead(200, { "Content-Type": "text/html" });
        response.end(page);
        return;
      }
      const answer = answers[key];
      response.writeHead(answer ? 200 : 503,
        { "Content-Type": "application/json" });
      response.end(JSON.stringify(answer ? answer() :
        { status: "error", reason: "not_composed" }));
    }, 20);
  });
  return { server, log };
}

// Opens one tab and waits until its screen shows.
// uses-cert: stamp GOLD E0A9-3482-7BAA-BBBB
async function openTab(tab, name) {
  await tab.click(`a[data-tab=${name}]`);
  await tab.waitForSelector(`#${name}`, { state: "visible" });
}

// Loading: only GETs, one at a time, and the parts the features allow.
// uses-cert: stamp GOLD 7F19-647B-5AA1-3B34
async function checkLoading(tab, log) {
  await tab.waitForTimeout(1500);
  // uses-cert: stamp GOLD C0D1-2C05-1D23-F08A
  const writes = log.seen.filter((key) => !key.startsWith("GET "));
  assert.deepStrictEqual(writes, [], "only GETs on loading");
  assert.strictEqual(log.mostOpen, 1, "one request at a time");
  assert.match(await tab.textContent("#now-title"), /Rai Radio 3/);
  assert.match(await tab.textContent("#now-detail"), /12B/);
  assert.strictEqual(await tab.isVisible("[data-open=outputs]"), false,
    "no mixer feature, no Outputs chip");
  assert.strictEqual(await tab.isVisible("[data-open=timer]"), false);
  assert.strictEqual(await tab.isVisible("[data-open=sound]"), true);
  assert.strictEqual(await tab.inputValue("#volume"), "12");
}

// The tabs: one screen at a time, the search and the page's source.
// uses-cert: stamp GOLD AE59-2FAA-8FA9-6897
async function checkTabs(tab) {
  await openTab(tab, "stazioni");
  assert.strictEqual(await tab.isVisible("#ascolta"), false);
  assert.match(await tab.textContent("#station-list"), /RTL/);
  await tab.fill("#station-search", "rai");
  assert.doesNotMatch(await tab.textContent("#station-list"), /RTL/);
  await openTab(tab, "radio");
  assert.match(await tab.textContent("#radio-rows"),
    /copia interna \(U3 assente\)/);
}

// The big button sends play only when tapped.
// uses-cert: stamp GOLD DDDF-BE69-31A1-E3D7
async function checkPlay(tab, log) {
  await openTab(tab, "ascolta");
  await tab.click("#listen");
  await tab.waitForTimeout(300);
  assert.ok(log.seen.includes("POST /api/tuner/play"), "play sent on tap");
}

// The password leaves nothing in the fields, the storage or the document.
// uses-cert: stamp GOLD B7B9-A08F-40B3-F761
async function checkPassword(tab) {
  await openTab(tab, "radio");
  await tab.click("[data-open=password]");
  await tab.fill("#password-new", "una-password-lunga");
  await tab.click("#password-save");
  await tab.waitForTimeout(300);
  assert.strictEqual(await tab.inputValue("#password-new"), "");
  assert.match(await tab.textContent("#password-status"),
    /Password impostata/);
  // uses-cert: stamp GOLD 9962-054B-4930-2FE2
  const kept = await tab.evaluate(() => [localStorage.length,
    sessionStorage.length, document.body.innerHTML.includes("una-password")]);
  assert.deepStrictEqual(kept, [0, 0, false]);
}

// Runs every check on one page over the fake radio.
// uses-cert: stamp GOLD D729-05DB-AC79-B094
async function main() {
  const { server, log } = fakeRadio();
  // uses-cert: stamp GOLD DBB9-C781-4FCF-D491
  await new Promise((resolve) => server.listen(0, "127.0.0.1", resolve));
  const browser = await chromium.launch();
  const tab = await browser.newPage();
  const errors = [];
  // uses-cert: stamp GOLD 0A32-C06D-DEAB-96B2
  tab.on("pageerror", (error) => errors.push(error.message));
  await tab.goto(`http://127.0.0.1:${server.address().port}/`);
  await checkLoading(tab, log);
  await checkTabs(tab);
  await checkPlay(tab, log);
  await checkPassword(tab);
  assert.strictEqual(log.mostOpen, 1, "still one request at a time");
  assert.deepStrictEqual(errors, []);
  await browser.close();
  server.close();
  console.log(`ok: ${log.seen.length} requests, at most ${log.mostOpen} open`);
}

// uses-cert: stamp GOLD F3D0-4B78-44AF-17CB
main().catch((error) => {
  console.error(error);
  process.exit(1);
});
