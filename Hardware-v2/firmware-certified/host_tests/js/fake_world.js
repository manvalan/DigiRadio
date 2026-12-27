// uses-cert: stamp-file GOLD 92E6-3221-AAE4-08F9
// A fake radio, site and phone behind one fetch, on a fake clock. The
// phone is on one network at a time: "home" or the safe image's "safeAp".
// The safe image joins the home network on the radio's address unless
// safeAtHome is false, and answers there 404 to the version.
"use strict";
const { sha, makeImage, makeManifest } = require("./fixtures.js");

const site = "https://digiradio.michelebigi.it/firmware/v2/";
const home = "http://192.168.1.20";
const safeAp = "http://192.168.4.1";
const safeName = "DigiRadio-SAFE-A1B2";
// uses-cert: stamp GOLD BC7F-13F3-A036-6A6F
const json = (value, status = 200) =>
  new Response(JSON.stringify(value), { status });
// uses-cert: stamp GOLD 2FA9-1677-78E4-6845
const opaque = () => ({ type: "opaque", status: 0, body: null });
// uses-cert: stamp GOLD 8898-3C4B-442A-EC31
const unreachable = () => new TypeError("network error");

// A localStorage that keeps its items in a Map.
class FakeStorage {
  // uses-cert: stamp GOLD 7503-CF08-D6B6-74C7
  constructor() {
    this.items = new Map();
  }

  // uses-cert: stamp GOLD 8C15-D670-D1CE-1774
  getItem(key) {
    return this.items.has(key) ? this.items.get(key) : null;
  }

  // uses-cert: stamp GOLD 6A67-FF08-7099-632D
  setItem(key, value) {
    this.items.set(key, String(value));
  }

  // uses-cert: stamp GOLD F199-94EE-C400-83CD
  removeItem(key) {
    this.items.delete(key);
  }
}

class FakeWorld {
  // uses-cert: stamp GOLD 2EF2-C9BE-2AAF-E136
  constructor({ image = makeImage(), manifest, running = "v1.2.0" } = {}) {
    Object.assign(this, { image, version: running, mode: "production",
      phone: "home", time: 0, pending: [], log: [], safeAtHome: true,
      safeBootMs: 10000, storage: new FakeStorage(), siteFiles: {} });
    this.manifest = manifest || makeManifest(image);
    // uses-cert: stamp GOLD A1C6-840F-4A2A-ECEA
    this.safeAnswer = () => {
      this.reboot("safe", this.version, this.safeBootMs);
      return json({});
    };
    // uses-cert: stamp GOLD 089C-8E9A-14BF-6B34
    this.otaAnswer = () => {
      this.reboot("production", this.manifest.version);
      return opaque();
    };
    // uses-cert: stamp GOLD 4B3E-BD3F-0BED-6410
    this.homeOtaAnswer = () => {
      this.reboot("production", this.manifest.version);
      return new Response("OK");
    };
    Object.assign(this, { recovery: null,
      safeNetwork: { safe_network: "copied", safe_network_reason: null },
      trial: { trial: true, trial_audio_s: 300, trial_required_s: 3600,
        checks_pending: ["tuner"] } });
    this.fetch = this.fetch.bind(this);
    this.sleep = this.sleep.bind(this);
  }

  // uses-cert: stamp GOLD 9018-6EA7-0B6A-7569
  deps() {
    // uses-cert: stamp GOLD 9495-F952-4B61-DB8B
    return { fetch: this.fetch, sleep: this.sleep, now: () => this.time,
      storage: this.storage };
  }

  // The radio answers for 2 s more, is silent, then is in `mode` after
  // upMs (10 s unless said).
  // uses-cert: stamp GOLD FC38-C93E-7E88-FE7D
  reboot(mode, version = this.version, upMs = 10000) {
    this.pending = [
      { at: this.time + 2000, mode: "down", version: this.version },
      { at: this.time + upMs, mode, version }];
  }

  // uses-cert: stamp GOLD 0A6F-A58D-4687-9DBA
  async sleep(ms) {
    this.time += ms;
    while (this.pending.length && this.pending[0].at <= this.time) {
      const { mode, version } = this.pending.shift();
      Object.assign(this, { mode, version });
    }
  }

  // The manifest, a file put in siteFiles by its url, else the image.
  // uses-cert: stamp GOLD 97B4-3CA3-2F20-9461
  atSite(url) {
    if (url.endsWith("manifest.json")) {
      return json(this.manifest);
    }
    const file = this.siteFiles[url];
    return file === undefined ? new Response(this.image) :
      new Response(file);
  }

  // uses-cert: stamp GOLD E2CC-5C96-9E12-827C
  async fetch(url, options = {}) {
    const method = options.method || "GET";
    this.log.push({ method, url, options, phone: this.phone,
      mode: this.mode });
    if (url.startsWith(site)) {
      return this.atSite(url);
    }
    return url.startsWith(safeAp)
      ? this.safe(method, url.slice(safeAp.length), options)
      : this.atHome(method, url.replace(home, ""), options);
  }

  // uses-cert: stamp GOLD 1FED-70DD-E338-0185
  production(method, path) {
    if (this.mode !== "production") {
      throw unreachable();
    }
    if (method === "POST" && path === "/api/recovery/safe") {
      return this.safeAnswer();
    }
    const read = method === "GET" && this.read(path);
    return read || new Response("Nothing matches the given URI",
      { status: 404 });
  }

  // What a GET of the production image answers, or null for a 404. The
  // health card has only this.recovery, and none while it is null, as
  // before 0.13.6.
  // uses-cert: stamp GOLD A277-5969-F8E3-85B5
  read(path) {
    if (path === "/api/system/version") {
      return json(this.info());
    }
    return path === "/api/health" && this.recovery ?
      json({ recovery: this.recovery }) : null;
  }

  // uses-cert: stamp GOLD B436-7B1A-44C4-1757
  info() {
    return { board: "digiradio-v2", project: "digiradio_certified",
      version: this.version, sha256: sha(new Uint8Array(1)),
      slot: "ota_0", ip: "192.168.1.20", safe_ap: safeName, ...this.trial,
      ...this.safeNetwork };
  }

  // uses-cert: stamp GOLD 3F33-58C2-84E3-895C
  safe(method, path, options) {
    if (this.phone !== "safeAp" || this.mode !== "safe") {
      throw unreachable();
    }
    return method === "POST" && path === "/api/system/ota"
      ? this.otaAnswer(options) : opaque();
  }

  // What answers on the radio's home address, for a phone at home.
  // uses-cert: stamp GOLD AD6B-DA58-183A-86A6
  atHome(method, path, options) {
    if (this.phone !== "home") {
      throw unreachable();
    }
    return this.mode === "safe" && this.safeAtHome
      ? this.safeHome(method, path, options) : this.production(method, path);
  }

  // The safe image on the home network: the OTA route and nothing else.
  // uses-cert: stamp GOLD ECB0-103B-D731-FB71
  safeHome(method, path, options) {
    return method === "POST" && path === "/api/system/ota"
      ? this.homeOtaAnswer(options)
      : new Response("Nothing matches the given URI", { status: 404 });
  }

  // uses-cert: stamp GOLD B066-A7F1-5386-9D35
  posts(path) {
    return this.log.filter(
      // uses-cert: stamp GOLD AA9F-77F5-DDEF-F806
      (entry) => entry.method === "POST" && entry.url.endsWith(path));
  }
}

module.exports = { FakeWorld, FakeStorage, json, opaque, site, home,
  safeAp, safeName };
