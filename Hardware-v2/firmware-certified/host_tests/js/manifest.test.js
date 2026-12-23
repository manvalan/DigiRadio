// uses-cert: stamp-file GOLD 5510-F24D-6830-60B7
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

// uses-cert: stamp GOLD 9549-14B2-69C4-DDCE
test("the approved digests are read in lowercase", () => {
  const manifest = DR.parseManifest(bytes(
    { ...good, approved: ["AB".repeat(32)] }));
  assert.deepStrictEqual(manifest.approved, ["ab".repeat(32)]);
});

// uses-cert: stamp GOLD B255-2F85-139B-1D74
test("another host, http and paths outside /firmware/v2/", () => {
  const site = "https://digiradio.michelebigi.it";
  ["https://example.org/firmware/v2/a.bin",
    "https://digiradio.michelebigi.it.example.org/firmware/v2/a.bin",
    "https://x@digiradio.michelebigi.it/firmware/v2/a.bin",
    "http://digiradio.michelebigi.it/firmware/v2/a.bin",
    `${site}/a.bin`, `${site}/firmware/v1/a.bin`,
    `${site}/firmware/v2/../a.bin`, `${site}/firmware/v2/%2e%2e/a.bin`,
    `${site}/firmware/v2/`, `${site}/firmware/v2/a.bin?x=1`,
  // uses-cert: stamp GOLD B011-B4EB-7712-98B2
  ].forEach((url) => refused({ url }));
});

// uses-cert: stamp GOLD 4ECC-ABA0-4EB8-982B
test("every field is required", () => {
  // uses-cert: stamp GOLD 483E-E5A9-4A27-F031
  Object.keys(good).forEach((key) => refused({ [key]: undefined }));
});

// uses-cert: stamp GOLD 972C-1EC6-4AEC-FF33
test("wrong types and values", () => {
  [{ schema: 2 }, { schema: "1" }, { board: "digiradio-v1" },
    { project: "digiradio_v2" }, { version: "nuova" }, { size: "4096" },
    { size: 0 }, { size: 1.5 }, { size: 4 * 1024 * 1024 + 1 },
    { sha256: "ab" }, { sha256: "g".repeat(64) }, { notes: 1 },
    { approved: "x" }, { approved: ["ab"] },
    { approved: Array(17).fill("a".repeat(64)) },
  ].forEach(refused);
});

// uses-cert: stamp GOLD D821-9B6E-2372-EB55
test("more than 4096 bytes, not JSON, not an object", () => {
  [bytes({ ...good, notes: "a".repeat(4096) }), bytes("{"), bytes("null"),
    // uses-cert: stamp GOLD F4F7-7B8B-7A3C-D965
    bytes("[]")].forEach((body) => {
    // uses-cert: stamp GOLD 463A-E1FB-CB3A-2733
    assert.throws(() => DR.parseManifest(body), DR.UpdateError);
  });
});
