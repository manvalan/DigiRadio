// uses-cert: stamp-file GOLD 7117-4482-0A11-E7FC
// Synthetic images and manifests for the page tests.
"use strict";
const crypto = require("node:crypto");

// uses-cert: stamp GOLD 03A9-1E13-E957-B88D
const sha = (bytes) => crypto.createHash("sha256").update(bytes).digest("hex");

// uses-cert: stamp GOLD E988-4E4A-904B-D1AE
function writeText(image, at, text) {
  image.set(new TextEncoder().encode(text), at);
}

// Offsets as ESP-IDF lays them out: image header 24, segment header 8,
// then esp_app_desc_t (magic 0, version 16, project_name 48).
// The digest ESP-IDF appends: SHA-256 of every byte before it.
// uses-cert: stamp GOLD C849-7B42-79AF-ACF7
function seal(image) {
  const at = image.length - 32;
  image.set(crypto.createHash("sha256").update(image.subarray(0, at))
    .digest(), at);
  return image;
}

// uses-cert: stamp GOLD 4573-5A4F-591E-716C
const digestOf = (image) =>
  Buffer.from(image.subarray(image.length - 32)).toString("hex");

// Offsets as ESP-IDF lays them out: image header 24 (magic, segment count,
// hash_appended at 23), then two segments of 8 header bytes and their data;
// esp_app_desc_t (magic 0, version 16, project_name 48) opens the first.
// The data stops 11 bytes before the checksum byte, so there is padding.
// uses-cert: stamp GOLD 4682-BFF4-099E-0811
function writeSegments(image) {
  const view = new DataView(image.buffer);
  const first = 256;
  const second = 24 + 8 + first;
  view.setUint32(24 + 4, first, true);
  view.setUint32(second + 4, image.length - 43 - second - 8, true);
  for (let at = second + 8; at < image.length - 43; at += 1) {
    image[at] = at % 251;
  }
}

// uses-cert: stamp GOLD 67A4-38D3-EE1C-96D4
function makeImage({ project = "digiradio_certified", version = "v1.3.0",
  size = 4096 } = {}) {
  const image = new Uint8Array(size);
  image[0] = 0xe9;
  image[1] = 2;
  image[23] = 1;
  new DataView(image.buffer).setUint32(32, 0xabcd5432, true);
  writeText(image, 48, version);
  writeText(image, 80, project);
  writeSegments(image);
  return seal(image);
}

// uses-cert: stamp GOLD 59DC-2BBE-6B7A-4C0F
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
    approved: [digestOf(image)],
    ...changes,
  };
}

module.exports = { sha, seal, digestOf, makeImage, makeManifest };
