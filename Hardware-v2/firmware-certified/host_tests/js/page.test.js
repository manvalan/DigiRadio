// uses-cert: stamp-file GOLD A5E2-25A1-5346-24C6
// The served file: built from its sources, self-contained.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const { makeImage, makeManifest } = require("./fixtures.js");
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

// Timers of the page on the world's clock: the time moves when one fires,
// so a request answered first never moves it.
// uses-cert: stamp GOLD 6A61-6BCD-A019-20C8
function worldTimers(world) {
  return {
    // uses-cert: stamp GOLD B11A-0D1A-93F0-B551
    // uses-cert: stamp GOLD F624-1D59-032B-436C
    setTimeout: (callback, ms = 0) => setTimeout(() => {
      world.sleep(ms);
      callback();
    }, 0),
    // uses-cert: stamp GOLD 7A93-C200-C6DF-9899
    clearTimeout: (id) => clearTimeout(id),
  };
}

// uses-cert: stamp GOLD 29CD-F2C2-C0CD-AF41
async function open(world, storage = world.storage) {
  const script = read("update.html").split("<script>")[1]
    .split("</script>")[0];
  const document = fakePage();
  const context = vm.createContext({
    document, fetch: world.fetch, Response, AbortController, TextDecoder,
    TextEncoder, Uint8Array, DataView, Blob, URL, ...worldTimers(world),
    // uses-cert: stamp GOLD BF9A-FB68-76C7-09C3
    Date: { now: () => world.time },
    navigator: {}, localStorage: storage,
    // uses-cert: stamp GOLD AAD9-C44A-59EA-1885
    location: { hostname: "192.168.1.20", port: "", replace() {} },
    // uses-cert: stamp GOLD 3262-2F0A-A6DD-C091
    addEventListener() {},
  });
  context.window = context;
  vm.runInContext(script, context);
  await settle(world);
  // uses-cert: stamp GOLD 69BC-E011-1214-5895
  const at = (id) => document.getElementById(id);
  // uses-cert: stamp GOLD 265F-C072-CFE6-9401
  const press = (id) => at(id).listeners.click();
  return { at, press };
}

// Waits until the page has stopped asking.
// uses-cert: stamp GOLD 63FB-C460-44C9-E732
async function settle(world) {
  let before = -1;
  while (before !== world.log.length) {
    before = world.log.length;
    // uses-cert: stamp GOLD 4BD3-3226-EC27-6F06
    await new Promise((done) => setTimeout(done, 20));
  }
}

// uses-cert: stamp GOLD 9B88-D1F9-5AA8-8858
test("the screen: one warning and one button", async () => {
  const page = await open(new FakeWorld());
  assert.match(page.at("running").textContent, /v1\.2\.0/);
  assert.match(page.at("offer").textContent, /v1\.3\.0/);
  assert.strictEqual(page.at("notes").textContent, "Correzioni varie.");
  assert.strictEqual(page.at("warning").textContent,
    "Dopo l'aggiornamento lascia la radio accesa su una stazione per " +
    "un'ora, senza staccare la spina.\nTieni questa pagina aperta fino " +
    "alla fine: ci vogliono alcuni minuti.");
  assert.strictEqual(page.at("install").hidden, false);
  for (const id of ["resume", "save", "rescue", "result"]) {
    assert.strictEqual(page.at(id).hidden, true, id);
  }
});

// uses-cert: stamp GOLD 7A7C-E4A9-8D26-FAA4
test("the screen: one tap, then the big final screen", async () => {
  const world = new FakeWorld();
  const page = await open(world);
  await page.press("install");
  assert.strictEqual(page.at("result").hidden, false);
  assert.match(page.at("result").textContent,
    /^Aggiornata alla versione v1\.3\.0\. Lascia la radio accesa su una /);
  for (const id of ["install", "resume", "save", "warning", "rescue"]) {
    assert.strictEqual(page.at(id).hidden, true, id);
  }
  assert.strictEqual(world.posts("/api/system/ota").length, 1);
});

// uses-cert: stamp GOLD E8D6-7C1D-CD87-E5EA
test("the screen: opened again, it says how it ended", async () => {
  const world = new FakeWorld();
  await (await open(world)).press("install");
  const page = await open(world);
  assert.match(page.at("result").textContent, /versione v1\.3\.0/);
  assert.strictEqual(page.at("install").hidden, true);
});

// uses-cert: stamp GOLD 914F-3594-1F39-4696
test("the screen: a safe image never seen at home", async () => {
  const world = new FakeWorld();
  world.safeAtHome = false;
  const page = await open(world);
  await page.press("install");
  assert.match(page.at("result").textContent, /DigiRadio-SAFE-A1B2/);
  assert.strictEqual(page.at("resume").hidden, false);
  assert.strictEqual(page.at("save").hidden, false);
  assert.match(page.at("rescue").textContent, /192\.168\.4\.1/);
  assert.match(page.at("rescue").textContent, /password digiradio/);
});

// uses-cert: stamp GOLD FAED-7D73-E942-323F
test("the screen: a refused file offers no update", async () => {
  const world = new FakeWorld(
    { image: makeImage({ project: "digiradio_v2" }) });
  const page = await open(world);
  await page.press("install");
  assert.match(page.at("status").textContent, /non è per questa radio/);
  // uses-cert: stamp GOLD A204-4F34-BCCC-A75A
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD 7BE8-4466-B045-92FF
test("the screen: a version that is not approved", async () => {
  const image = makeImage();
  const manifest = makeManifest(image, { approved: [] });
  const world = new FakeWorld({ image, manifest });
  const page = await open(world);
  await page.press("install");
  assert.match(page.at("status").textContent,
    /questa versione non è approvata/);
  // uses-cert: stamp GOLD 2465-67BB-E7C8-9414
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD E193-9841-1B77-6AA3
test("the screen: what stays after each result", () => {
  const DR = require("./load.js")();
  const view = new DR.View(fakePage());
  // uses-cert: stamp GOLD BB24-7719-5287-8CBD
  const shown = (result) => {
    view.result({ message: "", ...result });
    return ["install", "resume", "save", "warning", "rescue"]
      // uses-cert: stamp GOLD 36EF-7AEC-5335-FB83
      .filter((id) => !view.at(id).hidden).join(" ");
  };
  assert.strictEqual(shown({ status: "joinAp" }),
    "resume save warning rescue");
  assert.strictEqual(shown({ status: "fallback" }), "resume save rescue");
  assert.strictEqual(shown({ status: "failed", retry: true }), "install");
  assert.strictEqual(shown({ status: "failed", retry: false }), "");
  assert.strictEqual(shown({ status: "updated" }), "");
});
