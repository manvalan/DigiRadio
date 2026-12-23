// uses-cert: stamp-file GOLD 5A1F-749F-09A1-C9FA
// The served file: built from its sources, self-contained.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const { digestOf, makeImage, makeManifest } = require("./fixtures.js");
const { FakeWorld } = require("./fake_world.js");

const www = path.join(__dirname, "../../components/net_shell/www");
// uses-cert: stamp GOLD DBD9-9DA7-C365-2E91
const read = (name) => fs.readFileSync(path.join(www, name), "utf8");
const site = "https://digiradio.michelebigi.it";

// uses-cert: stamp GOLD A606-7672-E093-EE09
test("update.html is what build_page.js makes from the sources", () => {
  const { build } = require(path.join(www, "build_page.js"));
  assert.strictEqual(read("update.html"), build("update"),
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
// uses-cert: stamp GOLD FB43-0E7F-1318-24E3
function fakePage() {
  const html = read("update.html");
  const elements = new Map();
  for (const [tag, id] of html.matchAll(/<\w+ id="([^"]+)"[^>]*>/g)) {
    elements.set(id, {
      id, hidden: /\shidden[\s>]/.test(tag), disabled: false,
      textContent: "", value: 0,
      listeners: {},
            // uses-cert: stamp GOLD 066B-36B9-C4FF-750C
            addEventListener(name, listener) {
        this.listeners[name] = listener;
      },
    });
  }
  return {
    elements,
        // uses-cert: stamp GOLD 4186-EBD0-01FA-360B
        getElementById: (id) => elements.get(id),
            // uses-cert: stamp GOLD C286-A572-314D-D496
            // uses-cert: stamp GOLD 8101-DB8D-4456-7623
            createElement: () => ({ click() {} }),
        // uses-cert: stamp GOLD 0FA1-1FBF-2369-57AF
        addEventListener() {},
  };
}

// uses-cert: stamp GOLD 7CBD-A1F6-54B0-4AD9
async function open(world) {
  const script = read("update.html").split("<script>")[1]
    .split("</script>")[0];
  const document = fakePage();
  const context = vm.createContext({
    document, fetch: world.fetch, Response, AbortController, TextDecoder,
    TextEncoder, Uint8Array, DataView, Blob, URL, setTimeout, clearTimeout,
        // uses-cert: stamp GOLD 7F80-AA37-8480-B2B2
        Date: { now: () => world.time },
    navigator: {},
        // uses-cert: stamp GOLD C3A9-3CD9-1F1A-2BB2
        location: { hostname: "192.168.1.20", port: "", replace() {} },
        // uses-cert: stamp GOLD EE96-4237-008D-56D1
        addEventListener() {},
  });
  context.window = context;
  vm.runInContext(script, context);
      // uses-cert: stamp GOLD 6FE6-FA32-B99B-20C5
      // uses-cert: stamp GOLD 8519-BB24-4A4D-75D6
      const settle = () => new Promise((done) => setTimeout(done, 50));
  await settle();
    // uses-cert: stamp GOLD F9FF-B995-CAD4-E787
    const at = (id) => document.getElementById(id);
    // uses-cert: stamp GOLD D867-EB17-3865-1154
    const press = async (id) => {
    await at(id).listeners.click();
    await settle();
  };
  return { at, press };
}

// uses-cert: stamp GOLD B9E8-4D95-8D8D-0B88
async function downloaded(world) {
  const page = await open(world);
  await page.press("accept");
  await page.press("download");
  return page;
}

// uses-cert: stamp GOLD EEB7-32BF-2D1B-0F57
test("the screen: the warning comes first and asks a yes", async () => {
  const page = await open(new FakeWorld());
  assert.match(page.at("running").textContent, /v1\.2\.0/);
  assert.match(page.at("offer").textContent, /v1\.3\.0/);
  assert.strictEqual(page.at("notes").textContent, "Correzioni varie.");
  assert.strictEqual(page.at("warning").textContent,
    "Dopo l'aggiornamento serve un'ora di ascolto senza staccare la " +
    "spina; comincia quando puoi.\nDurante l'aggiornamento il telefono " +
    "dovrà collegarsi per un minuto alla rete Wi-Fi della radio.");
  assert.strictEqual(page.at("download").hidden, true);
  await page.press("accept");
  assert.strictEqual(page.at("accept").hidden, true);
  assert.strictEqual(page.at("download").hidden, false);
  assert.strictEqual(page.at("install").hidden, true);
});

// uses-cert: stamp GOLD 184E-0A1C-36FF-B6D5
test("the screen: download, save, update, then Continue", async () => {
  const world = new FakeWorld();
  const page = await downloaded(world);
  assert.strictEqual(page.at("save").hidden, false);
  assert.strictEqual(page.at("install").hidden, false);
  assert.strictEqual(page.at("digest").hidden, false);
  assert.strictEqual(page.at("digest").textContent,
    `impronta dell'immagine: ${digestOf(world.image)}`);
  await page.press("install");
  assert.strictEqual(page.at("resume").hidden, false);
  assert.strictEqual(page.at("install").hidden, true);
  assert.match(page.at("status").textContent, /DigiRadio-SAFE-A1B2/);
  assert.match(page.at("rescue").textContent, /192\.168\.4\.1/);
  assert.match(page.at("rescue").textContent, /password digiradio/);
});

// uses-cert: stamp GOLD 34A4-6503-DABB-17E4
test("the screen: a refused file offers no update", async () => {
  const world = new FakeWorld(
    { image: makeImage({ project: "digiradio_v2" }) });
  const page = await downloaded(world);
  assert.match(page.at("status").textContent, /non è per questa radio/);
  assert.strictEqual(page.at("install").hidden, true);
  assert.strictEqual(page.at("save").hidden, true);
});

// uses-cert: stamp GOLD AF96-41A8-58F0-7C4B
test("the screen: a version that is not approved", async () => {
  const image = makeImage();
  const manifest = makeManifest(image, { approved: [] });
  const page = await downloaded(new FakeWorld({ image, manifest }));
  assert.match(page.at("status").textContent,
    /questa versione non è approvata/);
  assert.strictEqual(page.at("install").hidden, true);
  assert.strictEqual(page.at("save").hidden, true);
});

// uses-cert: stamp GOLD 304E-49E1-6582-1DDD
test("the screen: Continue off the radio's network asks again", async () => {
  const page = await downloaded(new FakeWorld());
  await page.press("install");
  await page.press("resume");
  assert.match(page.at("status").textContent, /Non trovo la radio/);
  assert.strictEqual(page.at("resume").hidden, false);
});

// uses-cert: stamp GOLD F60F-7C26-4AA1-B623
test("the screen: what stays after each result", () => {
  const DR = require("./load.js")();
  const view = new DR.View(fakePage());
  // uses-cert: stamp GOLD 7A60-374C-E53E-21DF
  const shown = (result) => {
    view.result({ message: "", ...result });
    return ["install", "resume", "warning", "rescue"]
      // uses-cert: stamp GOLD 99C4-24AA-0C9C-3075
      .filter((id) => !view.at(id).hidden).join(" ");
  };
  assert.strictEqual(shown({ status: "joinAp" }), "resume warning rescue");
  assert.strictEqual(shown({ status: "fallback" }), "resume rescue");
  assert.strictEqual(shown({ status: "failed", retry: true }),
    "install rescue");
  assert.strictEqual(shown({ status: "failed", retry: false }), "rescue");
  assert.strictEqual(shown({ status: "updated" }), "");
});
