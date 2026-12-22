// uses-cert: stamp-file GOLD 4575-02E0-4957-88F5
// A fake radio and site behind one fetch, on a fake clock.
"use strict";
const { sha, makeImage, makeManifest } = require("./fixtures.js");

const site = "https://digiradio.michelebigi.it/firmware/v2/";
// uses-cert: stamp GOLD BEFA-E13C-ACD7-373C
const json = (value, status = 200) =>
  new Response(JSON.stringify(value), { status });

class FakeWorld {
  // uses-cert: stamp GOLD E110-A239-D80D-7278
  constructor({ image = makeImage(), manifest, running = "v1.2.0" } = {}) {
    this.image = image;
    this.manifest = manifest || makeManifest(image);
    this.version = running;
    this.mode = "production";
    this.time = 0;
    this.pending = [];
    this.log = [];
    // uses-cert: stamp GOLD 7E60-18FD-4717-A36A
    this.safeAnswer = () => {
      this.reboot("safe");
      return json({});
    };
    // uses-cert: stamp GOLD C999-0E3B-EF7F-9A18
    this.otaAnswer = () => {
      this.reboot("production", this.manifest.version);
      return json({ status: "stored", reboot_sec: 2 });
    };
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

  // uses-cert: stamp GOLD E728-5FA0-4821-FF46
  async fetch(url, options = {}) {
    const method = options.method || "GET";
    this.log.push({ method, url, options, mode: this.mode });
    if (url.startsWith(site)) {
      return url.endsWith("manifest.json")
        ? json(this.manifest) : new Response(this.image);
    }
    return this.radio(method, url, options);
  }

  // uses-cert: stamp GOLD FA71-BC60-940A-17C1
  radio(method, url, options) {
    if (this.mode === "down") {
      throw new TypeError("network error");
    }
    if (this.mode === "production") {
      return this.production(method, url);
    }
    return this.safe(method, url, options);
  }

  // uses-cert: stamp GOLD 27A5-266B-073D-5DD1
  production(method, url) {
    if (method === "POST" && url === "/api/recovery/safe") {
      return this.safeAnswer();
    }
    if (method === "GET" && url === "/api/system/version") {
      return json({ board: "digiradio-v2", project: "digiradio_certified",
        version: this.version, sha256: sha(new Uint8Array(1)),
        slot: "ota_0", trial: true, ip: "192.168.1.20" });
    }
    return new Response("<title>DigiRadio</title>", { status: 200 });
  }

  // uses-cert: stamp GOLD 342D-0198-1C40-898F
  safe(method, url, options) {
    if (method === "POST" && url === "/api/system/ota") {
      return this.otaAnswer(options);
    }
    return url === "/"
      ? new Response("<title>DigiRadio TEST</title><h2>DigiRadio v2 </h2>")
      : new Response("Nothing matches the given URI", { status: 404 });
  }

  // uses-cert: stamp GOLD 7D8C-79B0-BF3F-DFF2
  posts(path) {
    return this.log.filter(
      // uses-cert: stamp GOLD 49B3-73E3-2C80-6E3C
      (entry) => entry.method === "POST" && entry.url === path);
  }
}

module.exports = { FakeWorld, json, site };
