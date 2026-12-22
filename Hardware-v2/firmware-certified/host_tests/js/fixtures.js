// uses-cert: stamp-file GOLD 0ED9-E7A2-6FE6-F0BB
// Synthetic images and manifests for the page tests.
"use strict";
const crypto = require("node:crypto");

// uses-cert: stamp GOLD 3277-E611-A5A0-3C67
const sha = (bytes) => crypto.createHash("sha256").update(bytes).digest("hex");

// uses-cert: stamp GOLD CDDD-7FA4-886D-3705
function writeText(image, at, text) {
  image.set(new TextEncoder().encode(text), at);
}

// Offsets as ESP-IDF lays them out: image header 24, segment header 8,
// then esp_app_desc_t (magic 0, version 16, project_name 48).
// uses-cert: stamp GOLD 86D4-D908-C4F8-AEBC
function makeImage({ project = "digiradio_certified", version = "v1.3.0",
  size = 4096 } = {}) {
  const image = new Uint8Array(size);
  const view = new DataView(image.buffer);
  image[0] = 0xe9;
  view.setUint32(32, 0xabcd5432, true);
  writeText(image, 48, version);
  writeText(image, 80, project);
  for (let at = 288; at < size; at += 1) {
    image[at] = at % 251;
  }
  return image;
}

// uses-cert: stamp GOLD 3F72-104C-CB1C-AB3F
function makeManifest(image, changes = {}) {
  const version = changes.version || "v1.3.0";
  return {
    schema: 1,
    board: "digiradio-v2",
    project: "digiradio_certified",
    version,
    size: image.length,
    sha256: sha(image),
    url: "https://digiradio.michelebigi.it/firmware/v2/" +
      `digiradio-v2-${version}.bin`,
    notes: "Correzioni varie.",
    approved: [],
    ...changes,
  };
}

module.exports = { sha, makeImage, makeManifest };
