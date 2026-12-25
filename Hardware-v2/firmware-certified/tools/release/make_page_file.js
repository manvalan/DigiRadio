// uses-cert: stamp-file GOLD 2528-6593-8445-97BE
// Writes the page file for U3 from a page packed with gzip:
//   node tools/release/make_page_file.js <page.html.gz> <radio-page.pg>
// The file is "DRPG", the format version, the length and the CRC-32 of the
// gzip page, all little-endian, then the page. The firmware fills U3 from
// its own copy; this tool makes the same file off the radio, for the tests
// and for a check by hand. Nothing is published. Needs node 22.2 or later
// (zlib.crc32).
"use strict";
const fs = require("node:fs");
const zlib = require("node:zlib");
const PAGE = require("./page_file_constants.js");

const usage = "Uso: make_page_file.js <pagina.html.gz> <radio-page.pg>";

// The page file of the gzip bytes.
// uses-cert: stamp GOLD B7C5-CEF8-3D8A-EDAE
function pageFileOf(gzip) {
  const header = Buffer.alloc(PAGE.headerBytes);
  header.write(PAGE.magic, 0, "latin1");
  header.writeUInt32LE(PAGE.formatVersion, PAGE.formatOffset);
  header.writeUInt32LE(gzip.length, PAGE.lengthOffset);
  header.writeUInt32LE(zlib.crc32(gzip), PAGE.crcOffset);
  return Buffer.concat([header, gzip]);
}

// Says why nothing was written, and ends with a failure.
// uses-cert: stamp GOLD 5B2C-229E-FC57-1708
function refuse(message) {
  console.error(message);
  process.exitCode = 1;
}

// Writes the file, or says why not.
// uses-cert: stamp GOLD A83C-8958-31AC-2F3F
function main(args) {
  if (typeof zlib.crc32 !== "function") {
    refuse(`Serve node 22.2 o successivo (zlib.crc32): questo è ` +
      `${process.version}.`);
    return;
  }
  if (args.length !== 2) {
    refuse(usage);
    return;
  }
  const file = pageFileOf(fs.readFileSync(args[0]));
  if (file.length > PAGE.fileLimit) {
    refuse(`File di ${file.length} byte: il limite è ${PAGE.fileLimit}.`);
    return;
  }
  fs.writeFileSync(args[1], file);
}

if (require.main === module) {
  main(process.argv.slice(2));
}

module.exports = { pageFileOf };
