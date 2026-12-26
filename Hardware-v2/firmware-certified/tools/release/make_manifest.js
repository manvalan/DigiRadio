// uses-cert: stamp-file GOLD E4F8-A74B-3619-9957
// Writes manifest.json, next to the .bin, for a release of the firmware:
//   node tools/release/make_manifest.js <image.bin> <version> <notes> <url>
//        [--released <who said yes, and when>]
//        [--recovery <recovery.bin> <its version>] [--previous <manifest>]
// <url> is the folder of the site the .bin is served from, ending with "/".
// --released lists the image as one Michele already tried: the radio then
// confirms it after its checks, five minutes of listening and ten of
// uptime, without the hour. Only a plain version ("v" and three numbers)
// may be released, and the reference to his yes is written in the manifest
// as "released_by".
// --recovery lists the recovery image, served from the same folder, under
// "recovery". Once published that entry is never dropped, only replaced:
// without --recovery, --previous (the manifest now on the site) gives the
// entry that is copied.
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
  " [--released <riferimento al sì>]" +
  " [--recovery <recupero.bin> <versione>] [--previous <manifest.json>]";
// Each flag, with the names of the values that follow it.
const flags = Object.freeze({
  "--released": ["releasedBy"],
  "--recovery": ["recoveryBinary", "recoveryVersion"],
  "--previous": ["previous"],
});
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

// A recovery entry the radio takes: served from the firmware folder of the
// site, and no larger than an image.
// uses-cert: stamp GOLD 1AB7-5CA3-9A57-4D3E
function checkedRecovery(recovery) {
  const folder = DR.config.siteBase + DR.config.firmwarePath;
  if (typeof recovery.url !== "string" || !recovery.url.startsWith(folder)) {
    fail(`Il recupero va servito da ${folder}.`);
  }
  if (!(recovery.size > 0 && recovery.size <= DR.limits.imageBytes)) {
    fail("Il recupero è troppo grande.");
  }
  return recovery;
}

// The entry of a recovery image served from the folder.
// uses-cert: stamp GOLD 04F4-B7BD-B0CC-9FEE
function recoveryOf(binary, version, folder) {
  const image = new Uint8Array(fs.readFileSync(binary));
  if (!DR.image.isApp(image)) {
    fail("Il recupero non è un firmware.");
  }
  if (DR.image.version(image) !== version) {
    fail(`La versione nel recupero è ${DR.image.version(image)}.`);
  }
  return checkedRecovery({
    version,
    url: folder + path.basename(binary),
    size: image.length,
    sha256: DR.sha256Hex(image),
    approved: [DR.image.appendedDigest(image)],
  });
}

// The recovery member: the new image, or the entry already published.
// uses-cert: stamp GOLD B2AD-A5DC-477F-1F6D
function recoveryMember(options, folder) {
  if (options.recoveryBinary !== undefined) {
    return { recovery: recoveryOf(options.recoveryBinary,
      options.recoveryVersion, folder) };
  }
  if (options.previous === undefined) {
    return {};
  }
  const published = JSON.parse(fs.readFileSync(options.previous, "utf8"));
  return published.recovery === undefined ? {}
    : { recovery: checkedRecovery(published.recovery) };
}

// The members of the manifest of the image, in the order they are written.
// uses-cert: stamp GOLD 536D-F5CE-0865-7B1A
function membersOf(image, { version, notes, url, releasedBy, recovery }) {
  const approved = [approvalOf(image, version)];
  return {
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
    ...recovery,
  };
}

// The text of the manifest, as the radio and the page will read it.
// uses-cert: stamp GOLD 9EC3-A915-03A8-322E
function checkedText(members) {
  const text = `${JSON.stringify(members, null, 2)}\n`;
  const bytes = new TextEncoder().encode(text);
  if (bytes.length > DR.limits.manifestBytes) {
    fail(`Il manifest supera ${DR.limits.manifestBytes} byte.`);
  }
  DR.parseManifest(bytes);
  return text;
}

// The values of the flags after the four arguments: each flag at most once,
// with all its values; `given` holds the flags seen.
// uses-cert: stamp GOLD C3DD-0CFA-DC9F-21D4
function optionsOf(extra) {
  const options = { given: new Set() };
  for (let at = 0; at < extra.length;) {
    const names = flags[extra[at]];
    if (names === undefined || options.given.has(extra[at]) ||
        at + names.length >= extra.length) {
      fail(usage);
    }
    options.given.add(extra[at]);
    // uses-cert: stamp GOLD 9928-2686-0C96-AF6A
    names.forEach((name, index) => {
      options[name] = extra[at + 1 + index];
    });
    at += 1 + names.length;
  }
  return options;
}

// uses-cert: stamp GOLD 71E8-5232-4F5A-9600
function write(args) {
  const [binary, version, notes, folder, ...extra] = args;
  if (folder === undefined) {
    fail(usage);
  }
  const options = optionsOf(extra);
  if (!folder.endsWith("/")) {
    fail("L'indirizzo deve finire con \"/\".");
  }
  const image = new Uint8Array(fs.readFileSync(binary));
  const url = folder + path.basename(binary);
  const text = checkedText(membersOf(image, { version, notes, url,
    releasedBy: options.releasedBy,
    recovery: recoveryMember(options, folder) }));
  fs.writeFileSync(path.join(path.dirname(binary), DR.config.manifestName),
    text);
}

try {
  write(process.argv.slice(2));
} catch (error) {
  console.error(error.message);
  process.exitCode = 1;
}
