// uses-cert: stamp-file GOLD 10E8-B2E6-9BF7-C25C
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
// --previous also keeps the approved images of the manifest on the site
// after the new one, at most 16, and with --released the released ones
// still approved. It is copied as ritiro/manifest.json, ready to put back.
// --trial writes prova/manifest.json instead: the manifest on the site with
// only the digest of the image added first to "approved", so that Michele's
// board can try the image while no radio is offered it. It needs
// --previous; <notes> and <url> are then not used.
// --notes-file names the whole notes, a UTF-8 file next to the .bin served
// from the same folder, as "notes_url" with its "notes_sha256": <notes> is
// then the summary that radios and pages before v0.14.2 show.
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
  " [--recovery <recupero.bin> <versione>] [--previous <manifest.json>]" +
  " [--trial] [--notes-file <note.txt>]";
// Each flag, with the names of the values that follow it.
const flags = Object.freeze({
  "--released": ["releasedBy"],
  "--recovery": ["recoveryBinary", "recoveryVersion"],
  "--previous": ["previous"],
  "--trial": [],
  "--notes-file": ["notesFile"],
});
const { notesMember } = require("./notes_file.js");
const { approvedList, releasedList } = require("./manifest_lists.js");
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

// The released members: none without a reference to Michele's yes. The
// image first, then the released ones of the site still approved.
// uses-cert: stamp GOLD 756C-9FAA-7E40-1D21
function releaseOf({ digest, approved, previous }, version, releasedBy) {
  if (releasedBy === undefined) {
    return {};
  }
  if (!plainVersion.test(version)) {
    fail(`La versione ${version} è di prova: non si rilascia.`);
  }
  if (releasedBy.trim() === "") {
    fail("Manca il riferimento al sì di Michele.");
  }
  return { released: releasedList([digest], previous?.released ?? [],
    approved), released_by: releasedBy };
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
// uses-cert: stamp GOLD C057-4C76-F732-438D
function recoveryMember(options, folder, previous) {
  if (options.recoveryBinary !== undefined) {
    return { recovery: recoveryOf(options.recoveryBinary,
      options.recoveryVersion, folder) };
  }
  const published = previous?.raw.recovery;
  return published === undefined ? {}
    : { recovery: checkedRecovery(published) };
}

// The manifest on the site, as given by --previous: its text, its members
// and what the page reads of it. Null without --previous.
// uses-cert: stamp GOLD DD08-E78E-50F0-61AA
function previousOf(options) {
  if (options.previous === undefined) {
    return null;
  }
  const text = fs.readFileSync(options.previous, "utf8");
  return { text, raw: JSON.parse(text),
    parsed: DR.parseManifest(new TextEncoder().encode(text)) };
}

// The approved list of the image after those of the site; the dropped ones
// are named, since a radio trying one of them waits for the hour.
// uses-cert: stamp GOLD 5058-8A5B-C38B-0071
function approvedAfter(digest, previous) {
  const { approved, dropped } = approvedList(digest,
    previous?.parsed.approved ?? []);
  // uses-cert: stamp GOLD FF3A-E664-846F-ED71
  dropped.forEach((old) => console.log(`Tolto dagli approvati: ${old}`));
  return approved;
}

// The members of the manifest of the image, in the order they are written.
// uses-cert: stamp GOLD 31DB-E6BB-AF2C-DCA6
function membersOf(image, { version, notes, url, releasedBy, extra }) {
  const digest = approvalOf(image, version);
  const approved = approvedAfter(digest, extra.previous);
  return {
    schema: 1,
    board: DR.config.board,
    project: DR.config.project,
    version,
    size: image.length,
    sha256: DR.sha256Hex(image),
    url,
    notes,
    ...extra.notes,
    approved,
    ...releaseOf({ digest, approved, previous: extra.previous?.parsed },
      version, releasedBy),
    ...extra.recovery,
  };
}

// The manifest on the site with only the image added first to approved: a
// released image dropped from approved leaves released too.
// uses-cert: stamp GOLD E4E5-0E45-2976-89FF
function trialMembers(image, version, previous) {
  const digest = approvalOf(image, version);
  if (previous.parsed.approved.includes(digest)) {
    fail("L'immagine è già tra gli approvati del sito.");
  }
  const approved = approvedAfter(digest, previous);
  const { released, released_by: by, ...rest } = previous.raw;
  const kept = releasedList([], released ?? [], approved);
  return { ...rest, approved,
    ...(kept.length > 0 ? { released: kept, released_by: by } : {}) };
}

// The text of the manifest, as the radio and the page will read it.
// uses-cert: stamp GOLD D071-C8C2-6084-C8FD
function checkedText(members) {
  const text = `${JSON.stringify(members, null, 2)}\n`;
  const bytes = new TextEncoder().encode(text);
  if (bytes.length > DR.limits.manifestToolBytes) {
    fail(`Il manifest supera ${DR.limits.manifestToolBytes} byte.`);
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
    // uses-cert: stamp GOLD 146C-4EFE-F715-B96E
    names.forEach((name, index) => {
      options[name] = extra[at + 1 + index];
    });
    at += 1 + names.length;
  }
  return options;
}

// The flags that go together: a release and a trial are made over the
// manifest on the site, and a trial releases nothing.
// uses-cert: stamp GOLD 3C77-FC03-42A4-5C71
function checkFlags(options) {
  if (options.releasedBy !== undefined && options.previous === undefined) {
    fail("--released vuole --previous, il manifest del sito.");
  }
  if (options.given.has("--trial")) {
    checkTrialFlags(options);
  }
}

// A trial is made over the manifest on the site and adds only a digest.
// uses-cert: stamp GOLD 7485-3D67-4A22-3CF0
function checkTrialFlags(options) {
  if (options.previous === undefined) {
    fail("--trial vuole --previous, il manifest del sito.");
  }
  if (options.releasedBy !== undefined ||
      options.recoveryBinary !== undefined ||
      options.notesFile !== undefined) {
    fail("--trial non va con --released, --recovery o --notes-file.");
  }
}

// Writes the text in the folder of the image, under the given name.
// uses-cert: stamp GOLD 9B28-9A7E-DB89-1C53
function save(binary, name, text) {
  const file = path.join(path.dirname(binary), name);
  fs.mkdirSync(path.dirname(file), { recursive: true });
  fs.writeFileSync(file, text);
  return file;
}

// The manifest of the site, kept as it is to be put back; its sha is
// printed so that the site can be checked against it.
// uses-cert: stamp GOLD 45D6-22FB-BEF8-1BD4
function keepWithdrawal(binary, previous) {
  if (previous === null) {
    return;
  }
  save(binary, path.join("ritiro", DR.config.manifestName), previous.text);
  const sha = DR.sha256Hex(new TextEncoder().encode(previous.text));
  console.log(`Ritiro: ritiro/${DR.config.manifestName} sha256 ${sha}`);
}

// The members naming the whole notes; none without --notes-file.
// uses-cert: stamp GOLD F0F3-75C6-A162-8B02
function notesOf(options, folder) {
  return options.notesFile === undefined ? {} :
    notesMember(options.notesFile, options.binary, folder);
}

// The text of the manifest asked, and the name it is saved under.
// uses-cert: stamp GOLD D0EA-917C-DFF8-F2A1
function manifestOf(image, { version, notes, folder, url }, options) {
  const previous = previousOf(options);
  if (options.given.has("--trial")) {
    return { previous, name: path.join("prova", DR.config.manifestName),
      text: checkedText(trialMembers(image, version, previous)) };
  }
  return { previous, name: DR.config.manifestName,
    text: checkedText(membersOf(image, { version, notes, url,
      releasedBy: options.releasedBy, extra: { previous,
        recovery: recoveryMember(options, folder, previous),
        notes: notesOf(options, folder) } })) };
}

// uses-cert: stamp GOLD 49FA-B67E-931A-52B3
function write(args) {
  const [binary, version, notes, folder, ...extra] = args;
  if (folder === undefined) {
    fail(usage);
  }
  const options = { ...optionsOf(extra), binary };
  checkFlags(options);
  if (!folder.endsWith("/")) {
    fail("L'indirizzo deve finire con \"/\".");
  }
  const image = new Uint8Array(fs.readFileSync(binary));
  const manifest = manifestOf(image,
    { version, notes, folder, url: folder + path.basename(binary) },
    options);
  save(binary, manifest.name, manifest.text);
  keepWithdrawal(binary, manifest.previous);
}

try {
  write(process.argv.slice(2));
} catch (error) {
  console.error(error.message);
  process.exitCode = 1;
}
