// uses-cert: stamp-file GOLD 60D8-06BB-DD73-FE50
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const DR = require("./load.js")();

// uses-cert: stamp GOLD ED5B-E818-719D-D819
test("newer, older, equal", () => {
  assert.strictEqual(DR.compareVersions("v1.3.0", "v1.2.9"), 1);
  assert.strictEqual(DR.compareVersions("1.2.10", "v1.2.9"), 1);
  assert.strictEqual(DR.compareVersions("2.0.0", "1.99.99"), 1);
  assert.strictEqual(DR.compareVersions("v1.2.3", "v1.3.0"), -1);
  assert.strictEqual(DR.compareVersions("v1.2.3", "1.2.3"), 0);
});

// uses-cert: stamp GOLD D86A-F32C-42A6-7A00
test("a suffix after the three numbers does not order", () => {
  assert.strictEqual(DR.compareVersions("1.2.3-x", "v1.2.3"), 0);
  const described = "v0.13.0-1475-g9709c886";
  assert.strictEqual(DR.compareVersions("v0.14.0", described), 1);
});

// uses-cert: stamp GOLD 2739-25F0-DAAA-9DBC
test("unparseable versions are refused", () => {
  const bad = ["", "1.2", "1.2.3.4", "x1.2.3", "v1.2.3 ", "1.2.3x",
    "9709c886", null, 3, `1.2.3-${"a".repeat(30)}`];
  // uses-cert: stamp GOLD 70EE-2E32-BD7B-C776
  bad.forEach((text) => {
    assert.strictEqual(DR.parseVersion(text), null, String(text));
    assert.strictEqual(DR.compareVersions(text, "1.0.0"), null);
    assert.strictEqual(DR.compareVersions("1.0.0", text), null);
  });
});
