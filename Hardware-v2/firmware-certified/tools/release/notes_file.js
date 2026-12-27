// uses-cert: stamp-file GOLD 39DB-F939-0D19-2B99
// The whole notes of a release, in a file of their own served next to the
// image: the manifest keeps a summary and names the file with its sha.
"use strict";
const fs = require("node:fs");
const path = require("node:path");

// uses the page's errors, limits and sha, loaded by the tool before.
// uses-cert: stamp GOLD 3F29-DDBD-DD81-1677
const fail = (message) => {
  throw new globalThis.DR.UpdateError(message);
};

// The members naming the notes file, which must sit in the folder of the
// image, be UTF-8 and fit DR.limits.notesFileBytes.
// uses-cert: stamp GOLD BA46-162B-2170-12E4
function notesMember(file, binary, folder) {
  const DR = globalThis.DR;
  if (path.resolve(path.dirname(file)) !==
      path.resolve(path.dirname(binary))) {
    fail("Le note vanno nella cartella dell'immagine.");
  }
  const bytes = new Uint8Array(fs.readFileSync(file));
  if (bytes.length > DR.limits.notesFileBytes) {
    fail(`Le note superano ${DR.limits.notesFileBytes} byte.`);
  }
  try {
    new TextDecoder("utf-8", { fatal: true }).decode(bytes);
  } catch {
    fail("Le note non sono UTF-8.");
  }
  return { notes_url: folder + path.basename(file),
    notes_sha256: DR.sha256Hex(bytes) };
}

module.exports = { notesMember };
