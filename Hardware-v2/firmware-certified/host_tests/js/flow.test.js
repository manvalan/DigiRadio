// uses-cert: stamp-file GOLD AB75-0A05-0890-2862
// Before the radio is touched: what stops the update.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const { DR, atIp, ready } = require("./steps.js");
const { makeImage, makeManifest } = require("./fixtures.js");
const { FakeWorld, site } = require("./fake_world.js");

// uses-cert: stamp GOLD 3D42-36CD-062A-A608
test("the site is asked with cors and no redirect", async () => {
  const { world } = await ready();
  // uses-cert: stamp GOLD A7D0-AAFB-CC07-EE5D
  // uses-cert: stamp GOLD 2F87-F16A-DB39-CB44
  world.log.filter((entry) => entry.url.startsWith(site)).forEach((entry) => {
    assert.strictEqual(entry.options.mode, "cors");
    assert.strictEqual(entry.options.redirect, "error");
  });
});

// uses-cert: stamp GOLD 51C2-4728-C444-FC3F
test("a .local name moves the page to the address first", async () => {
  const world = new FakeWorld();
  const flow = new DR.UpdateFlow(world.deps());
  const result = await flow.start(
    { hostname: "igiradio-a1b2c3.local", port: "" });
  assert.deepStrictEqual(result,
    { status: "redirect", url: "http://192.168.1.20/update" });
  assert.strictEqual(world.log.length, 1);
});

// uses-cert: stamp GOLD FB04-FCC2-12D7-DF10
test("not newer, older and unrecognised versions stop", async () => {
  for (const [running, pattern] of [["v1.3.0", /già aggiornata/],
    ["v2.0.0", /più vecchia/], ["9709c886", /non riconosciuta/]]) {
    const world = new FakeWorld({ running });
    const flow = new DR.UpdateFlow(world.deps());
    const result = await flow.start(atIp);
    assert.strictEqual(result.status, "stop");
    assert.match(result.message, pattern);
    flow.accept();
    await assert.rejects(flow.download(), DR.UpdateError);
    // uses-cert: stamp GOLD 603F-1440-2F3D-A966
    assert.ok(!world.log.some((entry) => entry.url.endsWith(".bin")));
  }
});

// uses-cert: stamp GOLD 0D93-BF91-1BC0-0C25
test("already updated and still on trial: the countdown", async () => {
  const world = new FakeWorld({ running: "v1.3.0" });
  const result = await new DR.UpdateFlow(world.deps()).start(atIp);
  assert.match(result.message, /Mancano 55 minuti/);
});

// uses-cert: stamp GOLD 459C-A8D1-7474-E490
test("nothing is downloaded before the yes", async () => {
  const world = new FakeWorld();
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  await assert.rejects(flow.download(), DR.UpdateError);
  // uses-cert: stamp GOLD 1AD6-3E43-793D-E95A
  assert.ok(!world.log.some((entry) => entry.url.endsWith(".bin")));
});

// uses-cert: stamp GOLD 7946-5CB5-D260-A6E2
test("nothing is sent before the download", async () => {
  const world = new FakeWorld();
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  await assert.rejects(flow.install(), DR.UpdateError);
  await assert.rejects(flow.resume(), DR.UpdateError);
  // uses-cert: stamp GOLD CEED-2610-CB08-F5F2
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD 1F83-EA14-2BE9-BCE2
test("a foreign image is never sent", async () => {
  const image = makeImage({ project: "digiradio_v2" });
  const world = new FakeWorld({ image });
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  flow.accept();
  await assert.rejects(flow.download(), /non è per questa radio/);
  await assert.rejects(flow.install(), DR.UpdateError);
  await assert.rejects(flow.resume(), DR.UpdateError);
  // uses-cert: stamp GOLD 4986-9765-C4D8-5948
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD DCE8-4D94-6F31-67B3
test("an image that is not approved is never sent", async () => {
  const image = makeImage();
  const manifest = makeManifest(image, { approved: [] });
  const world = new FakeWorld({ image, manifest });
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  flow.accept();
  await assert.rejects(flow.download(), /non è approvata/);
  await assert.rejects(flow.install(), DR.UpdateError);
  // uses-cert: stamp GOLD 7E7D-9BD2-8DC9-96AF
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD 01FB-9B01-76B5-F52D
test("a download longer than announced is cut", async () => {
  const image = makeImage();
  const manifest = makeManifest(image, { size: 1000 });
  const world = new FakeWorld({ image, manifest });
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  flow.accept();
  await assert.rejects(flow.download(), /troppo grande/);
});

// uses-cert: stamp GOLD 5CA3-94EA-1103-335D
test("download reports progress up to the size", async () => {
  const world = new FakeWorld();
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  flow.accept();
  const seen = [];
  // uses-cert: stamp GOLD 75E9-647F-E94D-8677
  await flow.download((done, total) => seen.push([done, total]));
  assert.deepStrictEqual(seen.at(-1),
    [world.image.length, world.image.length]);
});

// uses-cert: stamp GOLD 97E2-6CC3-2F11-E93F
test("site unreachable and radio unreachable are said", async () => {
  const world = new FakeWorld();
  // uses-cert: stamp GOLD 5217-C225-4FC9-8DE7
  const offline = async (url, options) => {
    if (url.startsWith(site)) {
      throw new TypeError("offline");
    }
    return world.fetch(url, options);
  };
  const flow = new DR.UpdateFlow({ ...world.deps(), fetch: offline });
  await assert.rejects(flow.start(atIp), /sito/);
  world.mode = "down";
  const other = new DR.UpdateFlow(world.deps());
  await assert.rejects(other.start(atIp), /radio non risponde/);
});

// uses-cert: stamp GOLD F3E8-5182-B6A1-E1D7
test("a silent download is abandoned", async () => {
  const whole = DR.times;
  DR.times = { ...whole, stallTimeoutMs: 20 };
  const world = new FakeWorld();
  // uses-cert: stamp GOLD 2DC1-3763-E3D3-A645
  const silent = async (url, options) => {
    if (!url.endsWith(".bin")) {
      return world.fetch(url, options);
    }
    return new Response(new ReadableStream({
      // uses-cert: stamp GOLD 9506-8288-C797-E2D4
      start(controller) {
        options.signal.addEventListener("abort",
          // uses-cert: stamp GOLD B0AC-E3FD-4F48-F4E6
          () => controller.error(new Error("aborted")));
      },
    }));
  };
  const flow = new DR.UpdateFlow({ ...world.deps(), fetch: silent });
  await flow.start(atIp);
  flow.accept();
  await assert.rejects(flow.download(), /sito/);
  DR.times = whole;
});
