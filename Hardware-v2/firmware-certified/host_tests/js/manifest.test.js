// uses-cert: stamp-file GOLD 3959-1347-B526-FD9B
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const DR = require("./load.js")();
const { makeImage, makeManifest } = require("./fixtures.js");

const good = makeManifest(makeImage());
// uses-cert: stamp GOLD 40E3-744C-2765-4EA3
const bytes = (value) => new TextEncoder().encode(
  typeof value === "string" ? value : JSON.stringify(value));
// uses-cert: stamp GOLD 6108-DDAC-2D18-1413
const refused = (changes) => assert.throws(
  // uses-cert: stamp GOLD 90D8-FEB5-B51B-0833
  () => DR.parseManifest(bytes({ ...good, ...changes })),
  DR.UpdateError, JSON.stringify(changes));

// uses-cert: stamp GOLD 15FF-4B6C-1347-C5B4
test("the contract manifest is accepted", () => {
  const manifest = DR.parseManifest(bytes(good));
  assert.strictEqual(manifest.version, "v1.3.0");
  assert.strictEqual(manifest.sha256, good.sha256);
});

// uses-cert: stamp GOLD 8A0D-E1FD-0FE2-DEDB
test("the approved digests are read in lowercase", () => {
  const manifest = DR.parseManifest(bytes(
    { ...good, approved: ["AB".repeat(32)] }));
  assert.deepStrictEqual(manifest.approved, ["ab".repeat(32)]);
});

// uses-cert: stamp GOLD 8465-473A-6438-D11B
test("another host, http and paths outside /firmware/v2/", () => {
  const site = "https://digiradio.michelebigi.it";
  ["https://example.org/firmware/v2/a.bin",
    "https://digiradio.michelebigi.it.example.org/firmware/v2/a.bin",
    "https://x@digiradio.michelebigi.it/firmware/v2/a.bin",
    "http://digiradio.michelebigi.it/firmware/v2/a.bin",
    `${site}/a.bin`, `${site}/firmware/v1/a.bin`,
    `${site}/firmware/v2/../a.bin`, `${site}/firmware/v2/%2e%2e/a.bin`,
    `${site}/firmware/v2/`, `${site}/firmware/v2/a.bin?x=1`,
  // uses-cert: stamp GOLD AAC9-B098-9897-C0BF
  ].forEach((url) => refused({ url }));
});

// uses-cert: stamp GOLD 431D-9761-061F-F19E
test("every field is required", () => {
  // uses-cert: stamp GOLD FF29-ABC4-4451-D24F
  Object.keys(good).forEach((key) => refused({ [key]: undefined }));
});

// uses-cert: stamp GOLD 9A27-C3D9-65AB-B414
test("wrong types and values", () => {
  [{ schema: 2 }, { schema: "1" }, { board: "digiradio-v1" },
    { project: "digiradio_v2" }, { version: "nuova" }, { size: "4096" },
    { size: 0 }, { size: 1.5 }, { size: 4 * 1024 * 1024 + 1 },
    { sha256: "ab" }, { sha256: "g".repeat(64) }, { notes: 1 },
    { approved: "x" }, { approved: ["ab"] },
    { approved: Array(17).fill("a".repeat(64)) },
  ].forEach(refused);
});

// uses-cert: stamp GOLD F137-8B45-DC67-DE3C
test("more than 4096 bytes, not JSON, not an object", () => {
  [bytes({ ...good, notes: "a".repeat(4096) }), bytes("{"), bytes("null"),
    // uses-cert: stamp GOLD C40A-2213-B903-DC12
    bytes("[]")].forEach((body) => {
    // uses-cert: stamp GOLD EAC1-C5B7-89DE-9248
    assert.throws(() => DR.parseManifest(body), DR.UpdateError);
  });
});
