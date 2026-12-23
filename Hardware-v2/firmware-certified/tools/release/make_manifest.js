// uses-cert: stamp-file GOLD 9DAD-573E-D756-58DC
// Writes manifest.json, next to the .bin, for a release of the firmware:
//   node tools/release/make_manifest.js <image.bin> <version> <notes> <url>
// <url> is the folder of the site the .bin is served from, ending with "/".
// The image is read and checked with the same code as the update page, so
// that no value is copied by hand. Nothing is published.
"use strict";
const fs = require("node:fs");
const path = require("node:path");

// The page's modules, in the order the page inlines them.
const shared = ["config.js", "sha_constants.js", "text.js", "sha256.js",
  "version.js", "manifest.js", "image_layout.js"];
// uses-cert: stamp GOLD 55FF-5B82-DB04-416B
shared.forEach((name) => require(path.join(__dirname,
  "../../components/net_shell/www/src", name)));
const DR = globalThis.DR;

const usage = "Uso: make_manifest.js <immagine.bin> <versione> <note> <url>";

// uses-cert: stamp GOLD 8B79-BD3C-DE49-C6C9
const fail = (message) => {
  throw new DR.UpdateError(message);
};

// The appended digest of an image of this project, of the given version.
// uses-cert: stamp GOLD CCBA-B780-93D9-6CA3
function approvalOf(image, version) {
  if (!DR.image.isApp(image)) {
    fail("Il file non è un firmware.");
  }
  if (DR.image.project(image) !== DR.config.project) {
    fail(`Il firmware non è del progetto ${DR.config.project}.`);
  }
  if (DR.image.version(image) !== version) {
    fail(`La versione nel file è ${DR.image.version(image)}.`);
  }
  return DR.image.appendedDigest(image);
}

// The text of the manifest, as the radio and the page will read it.
// uses-cert: stamp GOLD D424-FACE-1E6A-4444
function manifestText(image, { version, notes, url }) {
  const approved = [approvalOf(image, version)];
  const text = `${JSON.stringify({
    schema: 1,
    board: DR.config.board,
    project: DR.config.project,
    version,
    size: image.length,
    sha256: DR.sha256Hex(image),
    url,
    notes,
    approved,
  }, null, 2)}\n`;
  DR.parseManifest(new TextEncoder().encode(text));
  return text;
}

// uses-cert: stamp GOLD A48C-EB7C-E0DD-FC45
function write(args) {
  const [binary, version, notes, folder, ...extra] = args;
  if (folder === undefined || extra.length > 0) {
    fail(usage);
  }
  if (!folder.endsWith("/")) {
    fail("L'indirizzo deve finire con \"/\".");
  }
  const image = new Uint8Array(fs.readFileSync(binary));
  const url = folder + path.basename(binary);
  fs.writeFileSync(path.join(path.dirname(binary), DR.config.manifestName),
    manifestText(image, { version, notes, url }));
}

try {
  write(process.argv.slice(2));
} catch (error) {
  console.error(error.message);
  process.exitCode = 1;
}
