// uses-cert: stamp-file GOLD 58F8-5D67-6F9F-01F8
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const crypto = require("node:crypto");
const DR = require("./load.js")();

// uses-cert: stamp GOLD 1FCC-08F0-918C-B6D0
const ascii = (text) => new TextEncoder().encode(text);
const nist = [
  ["", "e3b0c44298fc1c149afbf4c8996fb924" +
    "27ae41e4649b934ca495991b7852b855"],
  ["abc", "ba7816bf8f01cfea414140de5dae2223" +
    "b00361a396177a9cb410ff61f20015ad"],
  ["abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
    "248d6a61d20638b8e5c026930c3e6039" +
    "a33ce45964ff2167f6ecedd419db06c1"],
  ["a".repeat(1000000), "cdc76e5c9914fb9281a1c7e284d73e67" +
    "f1809a48a497200e046d39ccc7112cd0"],
];

// uses-cert: stamp GOLD AE68-F357-8D02-4FF4
test("NIST vectors", () => {
  // uses-cert: stamp GOLD 3327-52D9-3F8E-FDAD
  nist.forEach(([text, digest]) => {
    assert.strictEqual(DR.sha256Hex(ascii(text)), digest);
  });
});

// uses-cert: stamp GOLD 03F8-4DDA-8E72-B946
test("incremental updates of odd sizes give the same digest", () => {
  const data = crypto.randomBytes(1000);
  const hash = new DR.Sha256();
  // uses-cert: stamp GOLD 979D-9CAE-A30F-5D46
  [0, 1, 63, 64, 65, 127, 680].reduce((from, length) => {
    hash.update(data.subarray(from, from + length));
    return from + length;
  }, 0);
  const expected = crypto.createHash("sha256").update(data).digest("hex");
  assert.strictEqual(hash.hex(), expected);
});

// uses-cert: stamp GOLD 8923-3EAF-2B44-810A
test("4 MiB of random bytes match node crypto, on a subarray too", () => {
  const data = crypto.randomBytes(4 * 1024 * 1024 + 3).subarray(3);
  const expected = crypto.createHash("sha256").update(data).digest("hex");
  assert.strictEqual(DR.sha256Hex(data), expected);
});
