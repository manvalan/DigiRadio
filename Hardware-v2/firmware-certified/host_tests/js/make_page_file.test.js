// uses-cert: stamp-file GOLD B6A0-CAC2-9031-695C
// The tool that writes the page file for U3.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const zlib = require("node:zlib");
const { spawnSync } = require("node:child_process");

const release = path.join(__dirname, "../../tools/release");
const tool = path.join(release, "make_page_file.js");
const PAGE = require(path.join(release, "page_file_constants.js"));
const { pageFileOf } = require(tool);

// Runs the tool on gzip bytes; gives its result and the file it wrote.
// uses-cert: stamp GOLD 488E-145D-F934-3166
function runTool(gzip) {
  const folder = fs.mkdtempSync(path.join(os.tmpdir(), "page-file-"));
  const input = path.join(folder, "radio.html.gz");
  const output = path.join(folder, "radio-page.pg");
  fs.writeFileSync(input, gzip);
  const result = spawnSync(process.execPath, [tool, input, output],
    { encoding: "utf8" });
  const written = fs.existsSync(output) ? fs.readFileSync(output) : null;
  fs.rmSync(folder, { recursive: true });
  return { result, written };
}

// uses-cert: stamp GOLD 1D72-E076-218C-2045
test("the envelope holds magic, format, length and CRC", () => {
  const gzip = zlib.gzipSync("<!doctype html><title>radio</title>");
  const file = pageFileOf(gzip);
  assert.strictEqual(file.subarray(0, PAGE.formatOffset).toString(),
    PAGE.magic);
  assert.strictEqual(file.readUInt32LE(PAGE.formatOffset),
    PAGE.formatVersion);
  assert.strictEqual(file.readUInt32LE(PAGE.lengthOffset), gzip.length);
  assert.strictEqual(file.readUInt32LE(PAGE.crcOffset), zlib.crc32(gzip));
  assert.deepStrictEqual(file.subarray(PAGE.headerBytes), gzip);
});

// uses-cert: stamp GOLD 08C7-D2B9-22B1-AA7E
test("the tool writes the file of its input", () => {
  const gzip = zlib.gzipSync("pagina");
  const { result, written } = runTool(gzip);
  assert.strictEqual(result.status, 0, result.stderr);
  assert.deepStrictEqual(written, pageFileOf(gzip));
});

// uses-cert: stamp GOLD 5030-904E-F646-B9ED
test("a page over the limit is refused and nothing is written", () => {
  const gzip = Buffer.alloc(PAGE.fileLimit - PAGE.headerBytes + 1);
  const { result, written } = runTool(gzip);
  assert.notStrictEqual(result.status, 0);
  assert.match(result.stderr, /limite/);
  assert.strictEqual(written, null);
});

// uses-cert: stamp GOLD AE70-5CA4-DEF7-B75A
test("without its two paths the tool says how to use it", () => {
  const result = spawnSync(process.execPath, [tool], { encoding: "utf8" });
  assert.notStrictEqual(result.status, 0);
  assert.match(result.stderr, /Uso:/);
});

// uses-cert: stamp GOLD 80F4-A7D2-78C0-CE35
test("a node without zlib.crc32 is named, not a TypeError", () => {
  const folder = fs.mkdtempSync(path.join(os.tmpdir(), "old-node-"));
  const preload = path.join(folder, "no_crc32.js");
  fs.writeFileSync(preload, "require('node:zlib').crc32 = undefined;\n");
  const result = spawnSync(process.execPath, ["--require", preload, tool,
    "a.gz", "b.pg"], { encoding: "utf8" });
  fs.rmSync(folder, { recursive: true });
  assert.notStrictEqual(result.status, 0);
  assert.match(result.stderr, /node 22\.2/);
  assert.doesNotMatch(result.stderr, /TypeError/);
});
