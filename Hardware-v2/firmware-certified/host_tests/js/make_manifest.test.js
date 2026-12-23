// uses-cert: stamp-file GOLD D52E-A3FA-C37C-D47B
// The release tool: the manifest it writes from a .bin.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const { spawnSync } = require("node:child_process");
const DR = require("./load.js")();
const { sha, seal, digestOf, makeImage } = require("./fixtures.js");

const tool = path.join(__dirname, "../../tools/release/make_manifest.js");
const base = "https://digiradio.michelebigi.it/firmware/v2/";

// Runs the tool on the image, in a directory of its own.
// uses-cert: stamp GOLD B23E-416E-5385-85A6
function release(image, { version = "v1.3.0", url = base } = {}) {
  const folder = fs.mkdtempSync(path.join(os.tmpdir(), "release-"));
  const bin = path.join(folder, "digiradio-v2-v1.3.0.bin");
  fs.writeFileSync(bin, image);
  const run = spawnSync(process.execPath,
    [tool, bin, version, "Più stabile.", url], { encoding: "utf8" });
  const file = path.join(folder, "manifest.json");
  const text = fs.existsSync(file) ? fs.readFileSync(file, "utf8") : null;
  fs.rmSync(folder, { recursive: true });
  return { status: run.status, errors: run.stderr, text };
}

// uses-cert: stamp GOLD 99EA-F71C-D636-1503
const refused = (run, pattern) => {
  assert.strictEqual(run.status, 1);
  assert.match(run.errors, pattern);
  assert.strictEqual(run.text, null);
};

// uses-cert: stamp GOLD 495F-7F65-CD57-D6B4
test("the manifest of an image", () => {
  const image = makeImage();
  const run = release(image);
  assert.strictEqual(run.status, 0, run.errors);
  assert.deepStrictEqual(JSON.parse(run.text), {
    schema: 1,
    board: "digiradio-v2",
    project: "digiradio_certified",
    version: "v1.3.0",
    size: image.length,
    sha256: sha(image),
    url: `${base}digiradio-v2-v1.3.0.bin`,
    notes: "Più stabile.",
    approved: [digestOf(image)],
  });
});

// uses-cert: stamp GOLD C02E-4FDB-7AEA-8577
test("the page takes the manifest and the image", () => {
  const image = makeImage();
  const manifest = DR.parseManifest(
    new TextEncoder().encode(release(image).text));
  assert.strictEqual(DR.checkImage(image, manifest,
    { sha256: "0".repeat(64) }), digestOf(image));
});

// uses-cert: stamp GOLD 41DF-08E7-6420-58F3
test("data after the appended digest", () => {
  const image = new Uint8Array(4112);
  image.set(makeImage());
  refused(release(image), /altri dati/);
});

// uses-cert: stamp GOLD C319-A845-B9B3-7048
test("an image without hash_appended", () => {
  const image = makeImage();
  image[23] = 0;
  refused(release(seal(image)), /non ha l'impronta/);
});

// uses-cert: stamp GOLD 8507-1C77-67F7-18CE
test("an image of another project, or no image at all", () => {
  refused(release(makeImage({ project: "digiradio_v2" })), /progetto/);
  refused(release(new Uint8Array(4096)), /non è un firmware/);
});

// uses-cert: stamp GOLD 9BD6-A602-C9E3-A165
test("a version that is not the one in the image", () => {
  refused(release(makeImage(), { version: "v1.4.0" }), /versione/);
});

// uses-cert: stamp GOLD F1EC-39EC-CA09-3228
test("an address the radio would not read", () => {
  refused(release(makeImage(), { url: "https://example.org/v2/" }),
    /non sono valide/);
  refused(release(makeImage(), { url: `${base}sub` }), /finire con/);
});

// uses-cert: stamp GOLD 0F37-E668-4831-F960
test("a missing argument", () => {
  const run = spawnSync(process.execPath, [tool], { encoding: "utf8" });
  assert.strictEqual(run.status, 1);
  assert.match(run.stderr, /Uso:/);
});
