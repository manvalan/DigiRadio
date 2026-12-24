// uses-cert: stamp-file GOLD 5B10-3180-83B0-8DFD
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
// uses-cert: stamp GOLD ED47-96B6-003C-22BE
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

// uses-cert: stamp GOLD DF90-BD41-51DB-21A2
const refused = (run, pattern) => {
  assert.strictEqual(run.status, 1);
  assert.match(run.errors, pattern);
  assert.strictEqual(run.text, null);
};

// uses-cert: stamp GOLD B10C-47A7-F81A-28F0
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

// uses-cert: stamp GOLD 68FB-8EB6-A316-FAE9
test("the page takes the manifest and the image", () => {
  const image = makeImage();
  const manifest = DR.parseManifest(
    new TextEncoder().encode(release(image).text));
  assert.strictEqual(DR.checkImage(image, manifest,
    { sha256: "0".repeat(64) }), digestOf(image));
});

// uses-cert: stamp GOLD 230E-A055-9AD6-8F27
test("data after the appended digest", () => {
  const image = new Uint8Array(4112);
  image.set(makeImage());
  refused(release(image), /altri dati/);
});

// uses-cert: stamp GOLD B0ED-3699-06FC-55D4
test("an image without hash_appended", () => {
  const image = makeImage();
  image[23] = 0;
  refused(release(seal(image)), /non ha l'impronta/);
});

// uses-cert: stamp GOLD 18FA-0AE2-3FC0-B49E
test("an image of another project, or no image at all", () => {
  refused(release(makeImage({ project: "digiradio_v2" })), /progetto/);
  refused(release(new Uint8Array(4096)), /non è un firmware/);
});

// uses-cert: stamp GOLD 02E4-8ACA-FE41-1633
test("a version that is not the one in the image", () => {
  refused(release(makeImage(), { version: "v1.4.0" }), /versione/);
});

// uses-cert: stamp GOLD AADB-E2CE-8C82-B5A2
test("an address the radio would not read", () => {
  refused(release(makeImage(), { url: "https://example.org/v2/" }),
    /non sono valide/);
  refused(release(makeImage(), { url: `${base}sub` }), /finire con/);
});

// uses-cert: stamp GOLD F09F-9379-C47C-87FC
test("a missing argument", () => {
  const run = spawnSync(process.execPath, [tool], { encoding: "utf8" });
  assert.strictEqual(run.status, 1);
  assert.match(run.stderr, /Uso:/);
});
