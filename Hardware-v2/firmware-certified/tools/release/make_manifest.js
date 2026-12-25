// uses-cert: stamp-file GOLD 117C-BD85-5BB2-6776
// Writes manifest.json, next to the .bin, for a release of the firmware:
//   node tools/release/make_manifest.js <image.bin> <version> <notes> <url>
//        [--released <who said yes, and when>]
// <url> is the folder of the site the .bin is served from, ending with "/".
// --released lists the image as one Michele already tried: the radio then
// confirms it after its checks, five minutes of listening and ten of
// uptime, without the hour. Only a plain version ("v" and three numbers)
// may be released, and the reference to his yes is written in the manifest
// as "released_by".
// The image is read and checked with the same code as the update page, so
// that no value is copied by hand. Nothing is published.
"use strict";
const fs = require("node:fs");
const path = require("node:path");

// The page's modules, in the order the page inlines them.
const shared = ["config.js", "sha_constants.js", "text.js", "sha256.js",
  "version.js", "manifest.js", "image_layout.js"];
// uses-cert: stamp GOLD E2AF-2B80-58CB-D10D
shared.forEach((name) => require(path.join(__dirname,
  "../../components/net_shell/www/src", name)));
const DR = globalThis.DR;

const usage = "Uso: make_manifest.js <immagine.bin> <versione> <note> <url>" +
  " [--released <riferimento al sì>]";
const releasedFlag = "--released";
const plainVersion = /^v\d+\.\d+\.\d+$/;

// uses-cert: stamp GOLD 59D5-06DC-145D-7F05
const fail = (message) => {
  throw new DR.UpdateError(message);
};

// The appended digest of an image of this project, of the given version.
// uses-cert: stamp GOLD 8514-98BA-2FC7-C692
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

// The released members: none without a reference to Michele's yes.
// uses-cert: stamp GOLD 786A-F3DF-BF33-0EFC
function releaseOf(approved, version, releasedBy) {
  if (releasedBy === undefined) {
    return {};
  }
  if (!plainVersion.test(version)) {
    fail(`La versione ${version} è di prova: non si rilascia.`);
  }
  if (releasedBy.trim() === "") {
    fail("Manca il riferimento al sì di Michele.");
  }
  return { released: approved, released_by: releasedBy };
}

// The text of the manifest, as the radio and the page will read it.
// uses-cert: stamp GOLD E126-945D-E621-14EE
function manifestText(image, { version, notes, url, releasedBy }) {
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
    ...releaseOf(approved, version, releasedBy),
  }, null, 2)}\n`;
  DR.parseManifest(new TextEncoder().encode(text));
  return text;
}

// The reference after --released, or undefined when the flag is absent.
// uses-cert: stamp GOLD C0BA-ED7E-4868-D578
function releasedByOf(extra) {
  if (extra.length === 0) {
    return undefined;
  }
  if (extra.length !== 2 || extra[0] !== releasedFlag) {
    fail(usage);
  }
  return extra[1];
}

// uses-cert: stamp GOLD B132-B8CA-6EBE-0864
function write(args) {
  const [binary, version, notes, folder, ...extra] = args;
  if (folder === undefined) {
    fail(usage);
  }
  const releasedBy = releasedByOf(extra);
  if (!folder.endsWith("/")) {
    fail("L'indirizzo deve finire con \"/\".");
  }
  const image = new Uint8Array(fs.readFileSync(binary));
  const url = folder + path.basename(binary);
  fs.writeFileSync(path.join(path.dirname(binary), DR.config.manifestName),
    manifestText(image, { version, notes, url, releasedBy }));
}

try {
  write(process.argv.slice(2));
} catch (error) {
  console.error(error.message);
  process.exitCode = 1;
}
