// uses-cert: stamp-file GOLD CB53-CF66-4ED9-8CC0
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

// What closing the page does now: true when the browser asks first.
// uses-cert: stamp GOLD D38A-6383-DC77-6A1C
function closingOf(windowListeners) {
  // uses-cert: stamp GOLD 64E5-F61E-A53F-6DD0
  return () => {
    // uses-cert: stamp GOLD 7449-F537-BCF5-2959
    const event = { prevented: false, preventDefault() {
      this.prevented = true;
    } };
    windowListeners.beforeunload(event);
    return event.prevented;
  };
}

// A window for the page: the world's network, clock and storage.
// uses-cert: stamp GOLD 8671-A137-B1B1-C73E
function windowOf(world, storage, document, windowListeners) {
  return {
    document, fetch: world.fetch, Response, AbortController, TextDecoder,
    TextEncoder, Uint8Array, DataView, Blob, URL, ...worldTimers(world),
    // uses-cert: stamp GOLD BF9A-FB68-76C7-09C3
    Date: { now: () => world.time },
    navigator: {}, localStorage: storage,
    // uses-cert: stamp GOLD AAD9-C44A-59EA-1885
    location: { hostname: "192.168.1.20", port: "", replace() {} },
    // uses-cert: stamp GOLD 1803-66AF-206D-9F71
    addEventListener(name, listener) {
      windowListeners[name] = listener;
    },
  };
}

// uses-cert: stamp GOLD 6600-D275-5A1C-EAD2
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
  // uses-cert: stamp GOLD 69BC-E011-1214-5895
  const at = (id) => document.getElementById(id);
  // uses-cert: stamp GOLD 265F-C072-CFE6-9401
  const press = (id) => at(id).listeners.click();
  return { at, press, closing: closingOf(windowListeners) };
}

// Waits until the page has stopped asking.
// uses-cert: stamp GOLD 63FB-C460-44C9-E732
async function settle(world) {
  let before = -1;
  while (before !== world.log.length) {
    before = world.log.length;
    // uses-cert: stamp GOLD FE49-14FA-AEFB-D59D
    await new Promise((done) => setTimeout(done, 20));
  }
}

// uses-cert: stamp GOLD E429-08D7-BDCF-9D84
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

// uses-cert: stamp GOLD AB2E-9297-2DC6-BD62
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

// uses-cert: stamp GOLD 035B-51B8-5B75-AC44
test("the screen: while the radio is away, one big warning", async () => {
  const world = new FakeWorld();
  const page = await open(world);
  assert.strictEqual(page.closing(), false);
  const seen = {};
  const deliver = world.homeOtaAnswer;
  // uses-cert: stamp GOLD 1BF7-9577-5900-330F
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

// uses-cert: stamp GOLD D141-746B-EFBE-D1E7
test("the screen: opened again, it says how it ended", async () => {
  const world = new FakeWorld();
  await (await open(world)).press("install");
  const page = await open(world);
  assert.match(page.at("result").textContent, /versione v1\.3\.0/);
  assert.strictEqual(page.at("install").hidden, true);
});

// uses-cert: stamp GOLD C470-F2EC-0999-870C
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

// uses-cert: stamp GOLD 3FAB-23F9-1D5B-4B23
test("the screen: a refused file offers no update", async () => {
  const world = new FakeWorld(
    { image: makeImage({ project: "digiradio_v2" }) });
  const page = await open(world);
  await page.press("install");
  assert.match(page.at("status").textContent, /non è per questa radio/);
  // uses-cert: stamp GOLD 2465-67BB-E7C8-9414
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD 9056-EEBE-D01C-6AD4
test("the screen: a version that is not approved", async () => {
  const image = makeImage();
  const manifest = makeManifest(image, { approved: [] });
  const world = new FakeWorld({ image, manifest });
  const page = await open(world);
  await page.press("install");
  assert.match(page.at("status").textContent,
    /questa versione non è approvata/);
  // uses-cert: stamp GOLD D907-D4A0-1FDA-0B8B
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

test("the screen: the warning of the departure goes with the result",
  // uses-cert: stamp GOLD 9301-D101-F319-F210
  () => {
    const DR = require("./load.js")();
    const view = new DR.View(fakePage());
    view.away();
    view.result({ status: "joinAp", message: "" });
    assert.doesNotMatch(view.at("warning").textContent, /manca circa/);
    assert.strictEqual(view.at("warning").className, "box");
  });

// uses-cert: stamp GOLD C107-A6FA-BE6E-3FAA
test("the screen: what stays after each result", () => {
  const DR = require("./load.js")();
  const view = new DR.View(fakePage());
  // uses-cert: stamp GOLD BB24-7719-5287-8CBD
  const shown = (result) => {
    view.result({ message: "", ...result });
    return ["install", "resume", "save", "warning", "rescue"]
      // uses-cert: stamp GOLD F5BA-5CCC-3A15-8ECF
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
// uses-cert: stamp GOLD E3BD-F690-96AF-9B50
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
    // uses-cert: stamp GOLD A474-62B9-F2CB-63C7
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
    // uses-cert: stamp GOLD F40A-E65A-101E-F68F
    async () => {
      const { page } = await openWithRecovery(recovery);
      assert.strictEqual(page.at("install").hidden, false);
    });
}

test("the screen: a radio without a health card keeps the offer",
  // uses-cert: stamp GOLD 21FF-A83E-3C52-3B2E
  async () => {
    const world = new FakeWorld();
    const answer = world.production.bind(world);
    // uses-cert: stamp GOLD A321-9817-AF8F-8FEA
    world.production = (method, path) => {
      if (path === "/api/health") {
        throw new TypeError("network error");
      }
      return answer(method, path);
    };
    const page = await open(world);
    assert.strictEqual(page.at("install").hidden, false);
  });
