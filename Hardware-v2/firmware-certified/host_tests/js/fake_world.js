// uses-cert: stamp-file GOLD 55A8-51E6-5D8E-B7DB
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
// uses-cert: stamp GOLD BEFA-E13C-ACD7-373C
const json = (value, status = 200) =>
  new Response(JSON.stringify(value), { status });
// uses-cert: stamp GOLD 946C-9841-5F89-E98F
const opaque = () => ({ type: "opaque", status: 0, body: null });
// uses-cert: stamp GOLD E08D-BA2E-807A-E118
const unreachable = () => new TypeError("network error");

// A localStorage that keeps its items in a Map.
class FakeStorage {
  // uses-cert: stamp GOLD 8F75-C731-2A45-97F9
  constructor() {
    this.items = new Map();
  }

  // uses-cert: stamp GOLD 95D2-FA73-6BCA-AFE1
  getItem(key) {
    return this.items.has(key) ? this.items.get(key) : null;
  }

  // uses-cert: stamp GOLD 118D-E58B-F2A0-2E01
  setItem(key, value) {
    this.items.set(key, String(value));
  }

  // uses-cert: stamp GOLD F7E7-E718-6719-537C
  removeItem(key) {
    this.items.delete(key);
  }
}

class FakeWorld {
  // uses-cert: stamp GOLD 392C-8C38-ADEA-7019
  constructor({ image = makeImage(), manifest, running = "v1.2.0" } = {}) {
    Object.assign(this, { image, version: running, mode: "production",
      phone: "home", time: 0, pending: [], log: [], safeAtHome: true,
      safeBootMs: 10000, storage: new FakeStorage() });
    this.manifest = manifest || makeManifest(image);
    // uses-cert: stamp GOLD 18A7-BACD-F192-D956
    this.safeAnswer = () => {
      this.reboot("safe", this.version, this.safeBootMs);
      return json({});
    };
    // uses-cert: stamp GOLD ECD1-E88C-EB79-1337
    this.otaAnswer = () => {
      this.reboot("production", this.manifest.version);
      return opaque();
    };
    // uses-cert: stamp GOLD 2D89-A1FB-0AD8-9B08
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

  // uses-cert: stamp GOLD 83F3-C2BE-00D7-F23F
  deps() {
    // uses-cert: stamp GOLD CFBD-45EF-BD51-6C6D
    return { fetch: this.fetch, sleep: this.sleep, now: () => this.time,
      storage: this.storage };
  }

  // The radio answers for 2 s more, is silent, then is in `mode` after
  // upMs (10 s unless said).
  // uses-cert: stamp GOLD FE8D-3A0B-A56A-9387
  reboot(mode, version = this.version, upMs = 10000) {
    this.pending = [
      { at: this.time + 2000, mode: "down", version: this.version },
      { at: this.time + upMs, mode, version }];
  }

  // uses-cert: stamp GOLD 50D6-D1A7-0CFA-03FC
  async sleep(ms) {
    this.time += ms;
    while (this.pending.length && this.pending[0].at <= this.time) {
      const { mode, version } = this.pending.shift();
      Object.assign(this, { mode, version });
    }
  }

  // uses-cert: stamp GOLD F245-7635-B832-C33B
  async fetch(url, options = {}) {
    const method = options.method || "GET";
    this.log.push({ method, url, options, phone: this.phone,
      mode: this.mode });
    if (url.startsWith(site)) {
      return url.endsWith("manifest.json")
        ? json(this.manifest) : new Response(this.image);
    }
    return url.startsWith(safeAp)
      ? this.safe(method, url.slice(safeAp.length), options)
      : this.atHome(method, url.replace(home, ""), options);
  }

  // uses-cert: stamp GOLD 13C9-0A8A-9CBC-7417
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
  // uses-cert: stamp GOLD 63F2-83E0-E63F-E022
  read(path) {
    if (path === "/api/system/version") {
      return json(this.info());
    }
    return path === "/api/health" && this.recovery ?
      json({ recovery: this.recovery }) : null;
  }

  // uses-cert: stamp GOLD 140C-15E5-3CD8-2D15
  info() {
    return { board: "digiradio-v2", project: "digiradio_certified",
      version: this.version, sha256: sha(new Uint8Array(1)),
      slot: "ota_0", ip: "192.168.1.20", safe_ap: safeName, ...this.trial,
      ...this.safeNetwork };
  }

  // uses-cert: stamp GOLD 4354-CEF6-DCA1-BFE2
  safe(method, path, options) {
    if (this.phone !== "safeAp" || this.mode !== "safe") {
      throw unreachable();
    }
    return method === "POST" && path === "/api/system/ota"
      ? this.otaAnswer(options) : opaque();
  }

  // What answers on the radio's home address, for a phone at home.
  // uses-cert: stamp GOLD 2B52-BFA8-CA4F-5A20
  atHome(method, path, options) {
    if (this.phone !== "home") {
      throw unreachable();
    }
    return this.mode === "safe" && this.safeAtHome
      ? this.safeHome(method, path, options) : this.production(method, path);
  }

  // The safe image on the home network: the OTA route and nothing else.
  // uses-cert: stamp GOLD CE5E-E992-9B20-6D82
  safeHome(method, path, options) {
    return method === "POST" && path === "/api/system/ota"
      ? this.homeOtaAnswer(options)
      : new Response("Nothing matches the given URI", { status: 404 });
  }

  // uses-cert: stamp GOLD AC95-D78A-899E-0CB3
  posts(path) {
    return this.log.filter(
      // uses-cert: stamp GOLD 3C75-DD87-8EAD-56A2
      (entry) => entry.method === "POST" && entry.url.endsWith(path));
  }
}

module.exports = { FakeWorld, FakeStorage, json, opaque, site, home,
  safeAp, safeName };
