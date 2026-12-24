// uses-cert: stamp-file GOLD 5578-DCFB-4DD8-BFDB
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




// uses-cert: stamp GOLD 8985-BAF1-BA54-464D
test("a version that is not newer sends nothing", async () => {
  const world = new FakeWorld({ running: "v1.3.0" });
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  // uses-cert: stamp GOLD A889-9ADB-B9A7-1307
  // uses-cert: stamp GOLD 59AC-E60F-F249-7D21
  await assert.rejects(flow.update(() => {}, () => {}), DR.UpdateError);
  await assert.rejects(flow.resume(), DR.UpdateError);
  // uses-cert: stamp GOLD 4986-9765-C4D8-5948
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD 9094-9E7D-DCC1-9246
test("a foreign image is never sent", async () => {
  const image = makeImage({ project: "digiradio_v2" });
  const world = new FakeWorld({ image });
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  // uses-cert: stamp GOLD 93FA-DF28-06E3-C6A1
  // uses-cert: stamp GOLD F724-379E-CB7D-5489
  await assert.rejects(flow.update(() => {}, () => {}),
    /non è per questa radio/);
  await assert.rejects(flow.resume(), DR.UpdateError);
  // uses-cert: stamp GOLD 5A31-EF04-2586-CDF7
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD 818F-3947-7DDC-E5B5
test("an image that is not approved is never sent", async () => {
  const image = makeImage();
  const manifest = makeManifest(image, { approved: [] });
  const world = new FakeWorld({ image, manifest });
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  // uses-cert: stamp GOLD 60AC-025B-DECE-30F8
  // uses-cert: stamp GOLD B62C-CC2A-6184-C8D7
  await assert.rejects(flow.update(() => {}, () => {}), /non è approvata/);
  // uses-cert: stamp GOLD 0824-2199-86EF-642C
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD 3AE2-9D9E-D986-863B
test("a download longer than announced is cut", async () => {
  const image = makeImage();
  const manifest = makeManifest(image, { size: 1000 });
  const world = new FakeWorld({ image, manifest });
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  flow.accept();
  await assert.rejects(flow.download(), /troppo grande/);
});

// uses-cert: stamp GOLD B831-4F5F-18EE-5A5E
test("download reports progress up to the size", async () => {
  const world = new FakeWorld();
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  flow.accept();
  const seen = [];
  // uses-cert: stamp GOLD F8CC-13DD-F63F-EBF1
  await flow.download((done, total) => seen.push([done, total]));
  assert.deepStrictEqual(seen.at(-1),
    [world.image.length, world.image.length]);
});

// uses-cert: stamp GOLD 2271-08E8-B94C-54A1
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

// uses-cert: stamp GOLD 3D62-DCA2-9848-22D3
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
          // uses-cert: stamp GOLD 0643-3696-22B8-ACDF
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

// uses-cert: stamp GOLD B327-6FA5-87DD-A5EF
test("without its recovery image the radio is not updated", async () => {
  for (const recovery of [{ stage: "idle", slot: "empty" },
    { stage: "retrying", slot: "unknown" }]) {
    const world = new FakeWorld();
    world.recovery = recovery;
    const flow = new DR.UpdateFlow(world.deps());
    const result = await flow.start(atIp);
    assert.strictEqual(result.status, "stop");
    assert.match(result.message, /Recupero assente/);
    flow.accept();
    await assert.rejects(flow.download(), DR.UpdateError);
    // uses-cert: stamp GOLD D964-A673-0993-2D42
    assert.ok(!world.log.some((entry) => entry.url.endsWith(".bin")));
  }
});

test("a radio with its recovery image, or without the card, is offered",
  // uses-cert: stamp GOLD A893-D44C-D6E4-6AB5
  async () => {
    for (const recovery of [null, { stage: "idle", slot: "installed" }]) {
      const world = new FakeWorld();
      world.recovery = recovery;
      const flow = new DR.UpdateFlow(world.deps());
      assert.strictEqual((await flow.start(atIp)).status, "available");
    }
  });

// uses-cert: stamp GOLD 1E55-C2E9-BA3E-7850
test("a version not newer is said before a missing recovery", async () => {
  const world = new FakeWorld({ running: "v1.3.0" });
  world.recovery = { stage: "idle", slot: "empty" };
  const flow = new DR.UpdateFlow(world.deps());
  assert.match((await flow.start(atIp)).message, /già aggiornata/);
});
