// uses-cert: stamp-file GOLD C86C-EB78-ABC6-4F92
// A fake radio, site and phone behind one fetch, on a fake clock. The
// phone is on one network at a time: "home" or the safe image's "safeAp".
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

class FakeWorld {
  // uses-cert: stamp GOLD 8C6B-0EAF-C277-1D4E
  constructor({ image = makeImage(), manifest, running = "v1.2.0" } = {}) {
    Object.assign(this, { image, version: running, mode: "production",
      phone: "home", time: 0, pending: [], log: [] });
    this.manifest = manifest || makeManifest(image);
    // uses-cert: stamp GOLD 7E60-18FD-4717-A36A
    this.safeAnswer = () => {
      this.reboot("safe");
      return json({});
    };
    // uses-cert: stamp GOLD ECD1-E88C-EB79-1337
    this.otaAnswer = () => {
      this.reboot("production", this.manifest.version);
      return opaque();
    };
    this.safeNetwork = { safe_network: "copied",
      safe_network_reason: null };
    this.trial = { trial: true, trial_audio_s: 300,
      trial_required_s: 3600, checks_pending: ["tuner"] };
    this.fetch = this.fetch.bind(this);
    this.sleep = this.sleep.bind(this);
  }

  // uses-cert: stamp GOLD F062-9B4C-7472-329F
  deps() {
    // uses-cert: stamp GOLD 644B-55AA-8ADA-190C
    return { fetch: this.fetch, sleep: this.sleep, now: () => this.time };
  }

  // The radio answers for 2 s more, is silent for 8 s, then is in `mode`.
  // uses-cert: stamp GOLD 528D-3752-BCC0-552D
  reboot(mode, version = this.version) {
    this.pending = [
      { at: this.time + 2000, mode: "down", version: this.version },
      { at: this.time + 10000, mode, version }];
  }

  // uses-cert: stamp GOLD 50D6-D1A7-0CFA-03FC
  async sleep(ms) {
    this.time += ms;
    while (this.pending.length && this.pending[0].at <= this.time) {
      const { mode, version } = this.pending.shift();
      Object.assign(this, { mode, version });
    }
  }

  // uses-cert: stamp GOLD DA6A-CFD6-A899-26DA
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
      : this.production(method, url.replace(home, ""));
  }

  // uses-cert: stamp GOLD 7611-788A-E834-718C
  production(method, path) {
    if (this.phone !== "home" || this.mode !== "production") {
      throw unreachable();
    }
    if (method === "POST" && path === "/api/recovery/safe") {
      return this.safeAnswer();
    }
    if (method === "GET" && path === "/api/system/version") {
      return json(this.info());
    }
    return new Response("Nothing matches the given URI", { status: 404 });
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

  // uses-cert: stamp GOLD AC95-D78A-899E-0CB3
  posts(path) {
    return this.log.filter(
      // uses-cert: stamp GOLD 3C75-DD87-8EAD-56A2
      (entry) => entry.method === "POST" && entry.url.endsWith(path));
  }
}

module.exports = { FakeWorld, json, opaque, site, home, safeAp, safeName };
