// uses-cert: stamp-file GOLD 0DEA-C4F8-33B2-17F5
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const crypto = require("node:crypto");
const DR = require("./load.js")();

// uses-cert: stamp GOLD E42F-A658-067C-2577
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

// uses-cert: stamp GOLD 77AE-B560-155A-411C
test("NIST vectors", () => {
  // uses-cert: stamp GOLD 08E7-B16A-793A-CA2E
  nist.forEach(([text, digest]) => {
    assert.strictEqual(DR.sha256Hex(ascii(text)), digest);
  });
});

// uses-cert: stamp GOLD EB7A-1B91-0362-C3A0
test("incremental updates of odd sizes give the same digest", () => {
  const data = crypto.randomBytes(1000);
  const hash = new DR.Sha256();
  // uses-cert: stamp GOLD 87EB-1BDF-0C22-B70A
  [0, 1, 63, 64, 65, 127, 680].reduce((from, length) => {
    hash.update(data.subarray(from, from + length));
    return from + length;
  }, 0);
  const expected = crypto.createHash("sha256").update(data).digest("hex");
  assert.strictEqual(hash.hex(), expected);
});

// uses-cert: stamp GOLD CEFB-6A40-DBC6-46B0
test("4 MiB of random bytes match node crypto, on a subarray too", () => {
  const data = crypto.randomBytes(4 * 1024 * 1024 + 3).subarray(3);
  const expected = crypto.createHash("sha256").update(data).digest("hex");
  assert.strictEqual(DR.sha256Hex(data), expected);
});
