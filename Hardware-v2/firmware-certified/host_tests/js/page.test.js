// uses-cert: stamp-file GOLD A560-8699-9BEB-DD0E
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
// uses-cert: stamp GOLD BD2B-C3E3-CE3D-EC6A
const read = (name) => fs.readFileSync(path.join(www, name), "utf8");
const site = "https://digiradio.michelebigi.it";

// uses-cert: stamp GOLD B150-0B77-38F9-A381
test("update.html is what build_page.js makes from the sources", () => {
  const { build } = require(path.join(www, "build_page.js"));
  assert.strictEqual(read("update.html"), build("update"),
    "run: node components/net_shell/www/build_page.js");
});

// uses-cert: stamp GOLD D7E1-39E6-F1E8-329A
test("no external script, style, image or font", () => {
  const html = read("update.html");
  assert.doesNotMatch(html, /<script[^>]*\ssrc=/i);
  assert.doesNotMatch(html, /<(link|img|iframe|object|embed)\b/i);
  const style = html.split("<style>")[1].split("</style>")[0];
  assert.doesNotMatch(style, /@import|url\(/i);
});

// uses-cert: stamp GOLD C6E3-6C38-A8DB-8595
test("the only address with a host is the site constant", () => {
  const hosts = read("update.html")
    .match(/https?:\/\/[A-Za-z0-9[][^\s"'`<)]*/g);
  assert.deepStrictEqual(hosts, [site]);
});

// uses-cert: stamp GOLD F7D2-C298-B78D-11DD
test("no confirm, reboot or test route", () => {
  assert.doesNotMatch(read("update.html"),
    /\/api\/(system\/confirm|reboot|suite|confirm)/);
});

// uses-cert: stamp GOLD C2FE-BEFC-0879-C9DA
test("the inlined script compiles as one classic script", () => {
  const scripts = read("update.html").split("<script>");
  assert.strictEqual(scripts.length, 2);
  new vm.Script(scripts[1].split("</script>")[0]);
});

// A DOM of the page's ids, enough to drive page.js.
// uses-cert: stamp GOLD 8AC4-8701-E0A4-7060
function fakePage() {
  const html = read("update.html");
  const elements = new Map();
  for (const [tag, id] of html.matchAll(/<\w+ id="([^"]+)"[^>]*>/g)) {
    elements.set(id, {
      id, hidden: /\shidden[\s>]/.test(tag), disabled: false,
      textContent: "", value: 0,
      listeners: {},
            // uses-cert: stamp GOLD 55B2-4D8C-A890-DE1F
            addEventListener(name, listener) {
        this.listeners[name] = listener;
      },
    });
  }
  return {
    elements,
        // uses-cert: stamp GOLD 1F5F-C37F-5C1C-408F
        getElementById: (id) => elements.get(id),
            // uses-cert: stamp GOLD DEE4-B061-E90F-DB37
            // uses-cert: stamp GOLD 2A5C-622D-208C-808B
            createElement: () => ({ click() {} }),
        // uses-cert: stamp GOLD B49C-0ABE-C1ED-6801
        addEventListener() {},
  };
}

// Timers of the page on the world's clock: the time moves when one fires,
// so a request answered first never moves it.
// uses-cert: stamp GOLD 90EA-EE00-E47E-00B6
function worldTimers(world) {
  return {
    // uses-cert: stamp GOLD D2C0-3519-4C26-A1A7
    // uses-cert: stamp GOLD 62F8-18C7-E12C-9364
    setTimeout: (callback, ms = 0) => setTimeout(() => {
      world.sleep(ms);
      callback();
    }, 0),
    // uses-cert: stamp GOLD 1458-8D51-10F6-491B
    clearTimeout: (id) => clearTimeout(id),
  };
}

// What closing the page does now: true when the browser asks first.
// uses-cert: stamp GOLD 4CDE-FC63-59BA-99D4
function closingOf(windowListeners) {
  // uses-cert: stamp GOLD 2402-07F8-7D43-021A
  return () => {
    // uses-cert: stamp GOLD 46D8-CD2B-6667-BD4E
    const event = { prevented: false, preventDefault() {
      this.prevented = true;
    } };
    windowListeners.beforeunload(event);
    return event.prevented;
  };
}

// A window for the page: the world's network, clock and storage.
// uses-cert: stamp GOLD 508A-4D1C-AC39-727D
function windowOf(world, storage, document, windowListeners) {
  return {
    document, fetch: world.fetch, Response, AbortController, TextDecoder,
    TextEncoder, Uint8Array, DataView, Blob, URL, ...worldTimers(world),
    // uses-cert: stamp GOLD A1A7-7C3F-6940-592C
    Date: { now: () => world.time },
    navigator: {}, localStorage: storage,
    // uses-cert: stamp GOLD BA85-E756-7147-E8CD
    location: { hostname: "192.168.1.20", port: "", replace() {} },
    // uses-cert: stamp GOLD C40D-12FB-4F3E-A1BE
    addEventListener(name, listener) {
      windowListeners[name] = listener;
    },
  };
}

// uses-cert: stamp GOLD 6FD1-DAB7-3207-9F70
async function open(world, storage = world.storage) {
  const script = read("update.html").split("<script>")[1]
    .split("</script>")[0];
  const document = fakePage();
  const windowListeners = {};
  const context = vm.createContext(
    windowOf(world, storage, document, windowListeners));
  context.window = context;
  vm.runInContext(script, context);
  await settle(world);
  // uses-cert: stamp GOLD A722-E168-1C37-180C
  const at = (id) => document.getElementById(id);
  // uses-cert: stamp GOLD 9CDC-B0B8-7F9D-81E8
  const press = (id) => at(id).listeners.click();
  return { at, press, closing: closingOf(windowListeners) };
}

// Waits until the page has stopped asking.
// uses-cert: stamp GOLD D995-8CA7-E65E-D2B8
async function settle(world) {
  let before = -1;
  while (before !== world.log.length) {
    before = world.log.length;
    // uses-cert: stamp GOLD DCE8-7227-1818-ECB8
    await new Promise((done) => setTimeout(done, 20));
  }
}

// uses-cert: stamp GOLD A4EE-FE73-63E5-55E1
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

// uses-cert: stamp GOLD 0F09-826A-D63C-9B91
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

// uses-cert: stamp GOLD 1F9A-A92C-FCBA-0E14
test("the screen: while the radio is away, one big warning", async () => {
  const world = new FakeWorld();
  const page = await open(world);
  assert.strictEqual(page.closing(), false);
  const seen = {};
  const deliver = world.homeOtaAnswer;
  // uses-cert: stamp GOLD C219-3409-5062-0FB7
  world.homeOtaAnswer = () => {
    Object.assign(seen, { text: page.at("warning").textContent,
      className: page.at("warning").className, asks: page.closing() });
    return deliver();
  };
  await page.press("install");
  assert.deepStrictEqual(seen, { text: "Non chiudere e non ricaricare " +
    "questa pagina: manca circa un minuto.", className: "box alarm",
    asks: true });
  assert.strictEqual(page.closing(), false);
});

// uses-cert: stamp GOLD 300F-6FE9-F9C4-FDF5
test("the screen: opened again, it says how it ended", async () => {
  const world = new FakeWorld();
  await (await open(world)).press("install");
  const page = await open(world);
  assert.match(page.at("result").textContent, /versione v1\.3\.0/);
  assert.strictEqual(page.at("install").hidden, true);
});

// uses-cert: stamp GOLD 09C7-1026-5756-3B50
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

// uses-cert: stamp GOLD AC34-9226-13DE-3BC8
test("the screen: a refused file offers no update", async () => {
  const world = new FakeWorld(
    { image: makeImage({ project: "digiradio_v2" }) });
  const page = await open(world);
  await page.press("install");
  assert.match(page.at("status").textContent, /non è per questa radio/);
  // uses-cert: stamp GOLD 3400-2313-ABA9-C01B
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD 8BF5-1159-3D51-5C3D
test("the screen: a version that is not approved", async () => {
  const image = makeImage();
  const manifest = makeManifest(image, { approved: [] });
  const world = new FakeWorld({ image, manifest });
  const page = await open(world);
  await page.press("install");
  assert.match(page.at("status").textContent,
    /questa versione non è approvata/);
  // uses-cert: stamp GOLD D613-A04B-8D07-0DEA
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

test("the screen: the warning of the departure goes with the result",
  // uses-cert: stamp GOLD 5ED5-F986-2931-5A4E
  () => {
    const DR = require("./load.js")();
    const view = new DR.View(fakePage());
    view.away();
    view.result({ status: "joinAp", message: "" });
    assert.doesNotMatch(view.at("warning").textContent, /manca circa/);
    assert.strictEqual(view.at("warning").className, "box");
  });

// uses-cert: stamp GOLD 09E8-3F87-553B-2DCA
test("the screen: what stays after each result", () => {
  const DR = require("./load.js")();
  const view = new DR.View(fakePage());
  // uses-cert: stamp GOLD 264D-B6E8-D10F-4A1F
  const shown = (result) => {
    view.result({ message: "", ...result });
    return ["install", "resume", "save", "warning", "rescue"]
      // uses-cert: stamp GOLD AEAF-DFF7-60C5-E4C2
      .filter((id) => !view.at(id).hidden).join(" ");
  };
  assert.strictEqual(shown({ status: "joinAp" }),
    "resume save warning rescue");
  assert.strictEqual(shown({ status: "fallback" }), "resume save rescue");
  assert.strictEqual(shown({ status: "failed", retry: true }), "install");
  assert.strictEqual(shown({ status: "failed", retry: false }), "");
  assert.strictEqual(shown({ status: "updated" }), "");
});

const noRecovery = "recupero assente: aggiornamento non disponibile";

// The offer as the page opens it, with this "recovery" in the health card.
// uses-cert: stamp GOLD CEE1-EBE9-ED94-A7E1
async function openWithRecovery(recovery) {
  const world = new FakeWorld();
  world.recovery = recovery;
  return { world, page: await open(world) };
}

for (const recovery of [{ stage: "idle", slot: "empty" },
  { stage: "retrying", slot: "unknown" },
  { stage: "restoring", slot: "unknown" },
  { stage: "failed", slot: "empty" }]) {
  test(`the screen: no recovery, no update (${recovery.stage})`,
    // uses-cert: stamp GOLD 3D39-441C-C4AC-7F6F
    async () => {
      const { world, page } = await openWithRecovery(recovery);
      assert.strictEqual(page.at("status").textContent, noRecovery);
      for (const id of ["install", "resume", "save", "warning"]) {
        assert.strictEqual(page.at(id).hidden, true, id);
      }
      assert.match(page.at("offer").textContent, /v1\.3\.0/);
      assert.strictEqual(world.posts("/api/recovery/safe").length, 0);
    });
}

for (const recovery of [{ stage: "done", slot: "safe" },
  { stage: "idle", slot: "unknown" }, undefined]) {
  test(`the screen: the update stays offered (${recovery?.stage})`,
    // uses-cert: stamp GOLD 08CA-9D7D-5D50-DC20
    async () => {
      const { page } = await openWithRecovery(recovery);
      assert.strictEqual(page.at("install").hidden, false);
    });
}

test("the screen: a radio without a health card keeps the offer",
  // uses-cert: stamp GOLD CE7A-E79D-3181-BA20
  async () => {
    const world = new FakeWorld();
    const answer = world.production.bind(world);
    // uses-cert: stamp GOLD AEDC-01EE-2281-FAB5
    world.production = (method, path) => {
      if (path === "/api/health") {
        throw new TypeError("network error");
      }
      return answer(method, path);
    };
    const page = await open(world);
    assert.strictEqual(page.at("install").hidden, false);
  });
