// uses-cert: stamp-file GOLD 3696-D631-A183-6AD0
// The served radio page: built from its sources, self-contained, small,
// and free of the routes it must never call.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const zlib = require("node:zlib");

const www = path.join(__dirname, "../../components/net_shell/www");
// uses-cert: stamp GOLD DC25-EA5A-7B89-9AE5
const read = () => fs.readFileSync(path.join(www, "radio.html"), "utf8");
// The target of the plan (02-analisi-piano.md, D2): under 48 KB gzip; the
// file on U3 may reach 96 KB (kPageFileLimit).
const targetGzipBytes = 48 * 1024;

// uses-cert: stamp GOLD 1252-A97A-3D33-9AFF
test("radio.html is what build_page.js makes from the sources", () => {
  const { build } = require(path.join(www, "build_page.js"));
  assert.strictEqual(read(), build("radio"),
    "run: node components/net_shell/www/build_page.js");
});

// uses-cert: stamp GOLD 05B6-AD73-D8A3-17E4
test("no external script, style, image, font or address", () => {
  const html = read();
  assert.doesNotMatch(html, /<script[^>]*\ssrc=/i);
  assert.doesNotMatch(html, /<(img|iframe|object|embed)\b/i);
  const links = html.match(/<link\b[^>]*>/gi) || [];
  assert.deepStrictEqual(links, ['<link rel="icon" href="data:,">']);
  assert.doesNotMatch(html, /@import|url\(/i);
  assert.doesNotMatch(html, /https?:\/\//);
});

// uses-cert: stamp GOLD 1BBE-1BC5-264B-BDB3
test("packed with gzip -9 it stays under the target", () => {
  const packed = zlib.gzipSync(read(), { level: 9 });
  assert.ok(packed.length < targetGzipBytes, `${packed.length} bytes`);
});

// uses-cert: stamp GOLD 8B98-A4AA-1DA1-2030
test("it never calls confirm, OTA, safe, recovery or page upload", () => {
  const forbidden =
    /\/api\/(system\/(confirm|ota|safe|power)|recovery|fs\/|reboot)/;
  assert.doesNotMatch(read(), forbidden);
  assert.doesNotMatch(read(), /localStorage|sessionStorage|indexedDB/);
  assert.doesNotMatch(read(), /innerHTML|outerHTML|insertAdjacentHTML/);
  assert.doesNotMatch(read(), /console\./);
});

// uses-cert: stamp GOLD E90F-2119-18DC-7FD0
test("the inlined script compiles as one classic script", () => {
  const scripts = read().split("<script>");
  assert.strictEqual(scripts.length, 2);
  new vm.Script(scripts[1].split("</script>")[0]);
});

// uses-cert: stamp GOLD 4478-6536-5FAB-EBAD
test("every password field asks the browser not to keep it", () => {
  const fields = read().match(/<input[^>]*type="password"[^>]*>/g);
  assert.strictEqual(fields.length, 3);
  // uses-cert: stamp GOLD 22AB-08D9-B41A-9923
  fields.forEach((field) =>
    assert.match(field, /autocomplete="new-password"/));
});
