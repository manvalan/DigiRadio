// uses-cert: stamp-file GOLD 3B13-0F2B-2260-E9EC
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const DR = require("./load.js")();
const { makeImage, makeManifest } = require("./fixtures.js");

const good = makeManifest(makeImage());
// uses-cert: stamp GOLD 38ED-7195-B580-F4CC
const bytes = (value) => new TextEncoder().encode(
  typeof value === "string" ? value : JSON.stringify(value));
// uses-cert: stamp GOLD 1EEF-7CC5-2F15-E203
const refused = (changes) => assert.throws(
  // uses-cert: stamp GOLD FAF0-BB70-522F-1A92
  () => DR.parseManifest(bytes({ ...good, ...changes })),
  DR.UpdateError, JSON.stringify(changes));

// uses-cert: stamp GOLD 07A9-5058-A83B-2A13
test("the contract manifest is accepted", () => {
  const manifest = DR.parseManifest(bytes(good));
  assert.strictEqual(manifest.version, "v1.3.0");
  assert.strictEqual(manifest.sha256, good.sha256);
});

// uses-cert: stamp GOLD C6D7-70C4-32EF-C99C
test("another host, http and paths outside /firmware/v2/", () => {
  const site = "https://digiradio.michelebigi.it";
  ["https://example.org/firmware/v2/a.bin",
    "https://digiradio.michelebigi.it.example.org/firmware/v2/a.bin",
    "https://x@digiradio.michelebigi.it/firmware/v2/a.bin",
    "http://digiradio.michelebigi.it/firmware/v2/a.bin",
    `${site}/a.bin`, `${site}/firmware/v1/a.bin`,
    `${site}/firmware/v2/../a.bin`, `${site}/firmware/v2/%2e%2e/a.bin`,
    `${site}/firmware/v2/`, `${site}/firmware/v2/a.bin?x=1`,
  // uses-cert: stamp GOLD 370D-2C29-530F-3280
  ].forEach((url) => refused({ url }));
});

// uses-cert: stamp GOLD DBC7-6C07-B836-23E9
test("every field is required", () => {
  // uses-cert: stamp GOLD 8FB6-551C-B424-D328
  Object.keys(good).forEach((key) => refused({ [key]: undefined }));
});

// uses-cert: stamp GOLD A488-6444-CD20-0C0A
test("wrong types and values", () => {
  [{ schema: 2 }, { schema: "1" }, { board: "digiradio-v1" },
    { project: "digiradio_v2" }, { version: "nuova" }, { size: "4096" },
    { size: 0 }, { size: 1.5 }, { size: 4 * 1024 * 1024 + 1 },
    { sha256: "ab" }, { sha256: "g".repeat(64) }, { notes: 1 },
    { approved: "x" }, { approved: ["ab"] },
    { approved: Array(17).fill("a".repeat(64)) },
  ].forEach(refused);
});

// uses-cert: stamp GOLD DB7D-F442-AA20-9665
test("more than 4096 bytes, not JSON, not an object", () => {
  [bytes({ ...good, notes: "a".repeat(4096) }), bytes("{"), bytes("null"),
    // uses-cert: stamp GOLD 7903-F0E5-F0DB-B49A
    bytes("[]")].forEach((body) => {
    // uses-cert: stamp GOLD 2687-3AFB-4B0F-9546
    assert.throws(() => DR.parseManifest(body), DR.UpdateError);
  });
});
