// uses-cert: stamp-file GOLD 9171-2FAD-ABDA-E046
// The served file: built from its sources, self-contained.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const www = path.join(__dirname, "../../components/net_shell/www");
// uses-cert: stamp GOLD DBD9-9DA7-C365-2E91
const read = (name) => fs.readFileSync(path.join(www, name), "utf8");
const site = "https://digiradio.michelebigi.it";

// uses-cert: stamp GOLD 871C-0BAF-EDFB-A61F
test("update.html is what build_page.js makes from the sources", () => {
  const { build } = require(path.join(www, "build_page.js"));
  assert.strictEqual(read("update.html"), build(),
    "run: node components/net_shell/www/build_page.js");
});

// uses-cert: stamp GOLD C4BA-CE9A-3F97-7E4E
test("no external script, style, image or font", () => {
  const html = read("update.html");
  assert.doesNotMatch(html, /<script[^>]*\ssrc=/i);
  assert.doesNotMatch(html, /<(link|img|iframe|object|embed)\b/i);
  const style = html.split("<style>")[1].split("</style>")[0];
  assert.doesNotMatch(style, /@import|url\(/i);
});

// uses-cert: stamp GOLD 1815-4F61-A00F-3411
test("the only address with a host is the site constant", () => {
  const hosts = read("update.html")
    .match(/https?:\/\/[A-Za-z0-9[][^\s"'`<)]*/g);
  assert.deepStrictEqual(hosts, [site]);
});

// uses-cert: stamp GOLD D974-A365-C414-BFF9
test("no confirm, reboot or test route", () => {
  assert.doesNotMatch(read("update.html"),
    /\/api\/(system\/confirm|reboot|suite|confirm)/);
});

// uses-cert: stamp GOLD DB59-DC7B-63D7-302E
test("the inlined script compiles as one classic script", () => {
  const scripts = read("update.html").split("<script>");
  assert.strictEqual(scripts.length, 2);
  new vm.Script(scripts[1].split("</script>")[0]);
});

// A DOM of the page's ids, enough to drive page.js.
// uses-cert: stamp GOLD 6624-3D24-5AD5-1A4D
function fakePage() {
  const html = read("update.html");
  const elements = new Map();
  for (const [tag, id] of html.matchAll(/<\w+ id="([^"]+)"[^>]*>/g)) {
    elements.set(id, {
      id, hidden: /\shidden[\s>]/.test(tag), disabled: false,
      textContent: "", value: 0,
      listeners: {},
      // uses-cert: stamp GOLD FBC2-B686-EA90-3796
      addEventListener(name, listener) {
        this.listeners[name] = listener;
      },
    });
  }
  return {
    elements,
    // uses-cert: stamp GOLD DA0C-20B5-62A5-13A1
    getElementById: (id) => elements.get(id),
    // uses-cert: stamp GOLD 2115-F943-9625-3088
    // uses-cert: stamp GOLD 0709-EB0C-8315-C39E
    createElement: () => ({ click() {} }),
    // uses-cert: stamp GOLD 2DC3-B1B1-0116-1711
    addEventListener() {},
  };
}

// uses-cert: stamp GOLD 3E5C-678A-3B59-084C
async function open(world) {
  const script = read("update.html").split("<script>")[1]
    .split("</script>")[0];
  const document = fakePage();
  const context = vm.createContext({
    document, fetch: world.fetch, Response, AbortController, TextDecoder,
    TextEncoder, Uint8Array, DataView, Blob, URL, setTimeout, clearTimeout,
    // uses-cert: stamp GOLD BF9A-FB68-76C7-09C3
    Date: { now: () => world.time },
    navigator: {},
    // uses-cert: stamp GOLD AAD9-C44A-59EA-1885
    location: { hostname: "192.168.1.20", port: "", replace() {} },
    // uses-cert: stamp GOLD 3262-2F0A-A6DD-C091
    addEventListener() {},
  });
  context.window = context;
  vm.runInContext(script, context);
  // uses-cert: stamp GOLD 244F-1633-2B88-0F4E
  // uses-cert: stamp GOLD 7247-342B-47EC-CCF7
  const settle = () => new Promise((done) => setTimeout(done, 50));
  await settle();
  // uses-cert: stamp GOLD 69BC-E011-1214-5895
  const at = (id) => document.getElementById(id);
  // uses-cert: stamp GOLD A5ED-B0C1-36D4-2EAA
  const press = async (id) => {
    await at(id).listeners.click();
    await settle();
  };
  return { at, press };
}

// uses-cert: stamp GOLD 67BB-2C76-4975-06CF
test("the screen: offer, download, buttons and the way out", async () => {
  const { FakeWorld } = require("./fake_world.js");
  const page = await open(new FakeWorld());
  assert.match(page.at("running").textContent, /v1\.2\.0/);
  assert.match(page.at("offer").textContent, /v1\.3\.0/);
  assert.strictEqual(page.at("notes").textContent, "Correzioni varie.");
  assert.strictEqual(page.at("download").hidden, false);
  assert.strictEqual(page.at("install").hidden, true);
  await page.press("download");
  assert.strictEqual(page.at("save").hidden, false);
  assert.strictEqual(page.at("install").hidden, false);
  assert.match(page.at("rescue").textContent, /http:\/\/192\.168\.1\.20\//);
  assert.match(page.at("rescue").textContent, /192\.168\.4\.1/);
});

// uses-cert: stamp GOLD 9B5D-2865-4F5B-4C98
test("the screen: a refused file offers no update", async () => {
  const { FakeWorld } = require("./fake_world.js");
  const { makeImage } = require("./fixtures.js");
  const world = new FakeWorld(
    { image: makeImage({ project: "digiradio_v2" }) });
  const page = await open(world);
  await page.press("download");
  assert.match(page.at("status").textContent, /non è per questa radio/);
  assert.strictEqual(page.at("install").hidden, true);
  assert.strictEqual(page.at("save").hidden, true);
});
