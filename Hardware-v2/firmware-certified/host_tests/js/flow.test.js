// uses-cert: stamp-file GOLD 7AC1-AC83-C2E6-2EF2
// Before the radio is touched: what stops the update.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const { DR, atIp, ready } = require("./steps.js");
const { makeImage, makeManifest } = require("./fixtures.js");
const { FakeWorld, site } = require("./fake_world.js");

// uses-cert: stamp GOLD 656F-E9D6-7D1C-0C29
test("the site is asked with cors and no redirect", async () => {
  const { world } = await ready();
  // uses-cert: stamp GOLD ACB1-20B1-8CEF-30BE
  // uses-cert: stamp GOLD 940C-DDC8-B3AD-0169
  world.log.filter((entry) => entry.url.startsWith(site)).forEach((entry) => {
    assert.strictEqual(entry.options.mode, "cors");
    assert.strictEqual(entry.options.redirect, "error");
  });
});

// uses-cert: stamp GOLD 195C-8869-8428-2515
test("a .local name moves the page to the address first", async () => {
  const world = new FakeWorld();
  const flow = new DR.UpdateFlow(world.deps());
  const result = await flow.start(
    { hostname: "igiradio-a1b2c3.local", port: "" });
  assert.deepStrictEqual(result,
    { status: "redirect", url: "http://192.168.1.20/update" });
  assert.strictEqual(world.log.length, 1);
});

// uses-cert: stamp GOLD C370-6A9B-29CB-666E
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
    // uses-cert: stamp GOLD 3211-4DB1-3A82-CECF
    assert.ok(!world.log.some((entry) => entry.url.endsWith(".bin")));
  }
});

// uses-cert: stamp GOLD EB7D-D777-B326-B5F7
test("already updated and still on trial: the countdown", async () => {
  const world = new FakeWorld({ running: "v1.3.0" });
  const result = await new DR.UpdateFlow(world.deps()).start(atIp);
  assert.match(result.message, /Mancano 55 minuti/);
});

// uses-cert: stamp GOLD 93BC-1F3F-B446-2ADB
test("nothing is downloaded before the yes", async () => {
  const world = new FakeWorld();
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  await assert.rejects(flow.download(), DR.UpdateError);
  // uses-cert: stamp GOLD 691B-5803-25AA-769A
  assert.ok(!world.log.some((entry) => entry.url.endsWith(".bin")));
});




// uses-cert: stamp GOLD 9B52-7015-C9E3-D5BD
test("a version that is not newer sends nothing", async () => {
  const world = new FakeWorld({ running: "v1.3.0" });
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  // uses-cert: stamp GOLD AB76-48F2-E7AB-6CB2
  // uses-cert: stamp GOLD FF05-1F01-A210-2DA7
  await assert.rejects(flow.update(() => {}, () => {}), DR.UpdateError);
  await assert.rejects(flow.resume(), DR.UpdateError);
  // uses-cert: stamp GOLD CC75-60DE-3A64-E0E4
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD AA87-916E-B56B-6DD5
test("a foreign image is never sent", async () => {
  const image = makeImage({ project: "digiradio_v2" });
  const world = new FakeWorld({ image });
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  // uses-cert: stamp GOLD 265B-2004-AC23-2E9E
  // uses-cert: stamp GOLD F509-78C9-5537-34F4
  await assert.rejects(flow.update(() => {}, () => {}),
    /non è per questa radio/);
  await assert.rejects(flow.resume(), DR.UpdateError);
  // uses-cert: stamp GOLD 52AF-61A4-2D82-C5FD
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD 197A-AC0A-E04A-46F7
test("an image that is not approved is never sent", async () => {
  const image = makeImage();
  const manifest = makeManifest(image, { approved: [] });
  const world = new FakeWorld({ image, manifest });
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  // uses-cert: stamp GOLD 58C6-0CBD-74AC-D3C6
  // uses-cert: stamp GOLD 5B97-E94D-F50C-D41E
  await assert.rejects(flow.update(() => {}, () => {}), /non è approvata/);
  // uses-cert: stamp GOLD 49EF-EF04-37BE-37AC
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD 098C-109F-5009-0C54
test("a download longer than announced is cut", async () => {
  const image = makeImage();
  const manifest = makeManifest(image, { size: 1000 });
  const world = new FakeWorld({ image, manifest });
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  flow.accept();
  await assert.rejects(flow.download(), /troppo grande/);
});

// uses-cert: stamp GOLD 5DC4-2DE5-09D9-AD79
test("download reports progress up to the size", async () => {
  const world = new FakeWorld();
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  flow.accept();
  const seen = [];
  // uses-cert: stamp GOLD 63B4-8195-D59B-7712
  await flow.download((done, total) => seen.push([done, total]));
  assert.deepStrictEqual(seen.at(-1),
    [world.image.length, world.image.length]);
});

// uses-cert: stamp GOLD B038-12E4-753E-F068
test("site unreachable and radio unreachable are said", async () => {
  const world = new FakeWorld();
  // uses-cert: stamp GOLD FDE2-F738-F747-CA5A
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

// uses-cert: stamp GOLD 306B-0745-CF14-B2AE
test("a silent download is abandoned", async () => {
  const whole = DR.times;
  DR.times = { ...whole, stallTimeoutMs: 20 };
  const world = new FakeWorld();
  // uses-cert: stamp GOLD 5176-C5D3-A564-FD56
  const silent = async (url, options) => {
    if (!url.endsWith(".bin")) {
      return world.fetch(url, options);
    }
    return new Response(new ReadableStream({
      // uses-cert: stamp GOLD CE06-D281-D483-E6EE
      start(controller) {
        options.signal.addEventListener("abort",
          // uses-cert: stamp GOLD 26D6-077D-FBA8-CD51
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

// uses-cert: stamp GOLD FDD2-CD87-5682-264B
test("without its recovery image the radio is not updated", async () => {
  for (const recovery of [{ stage: "idle", slot: "empty" }]) {
    const world = new FakeWorld();
    world.recovery = recovery;
    const flow = new DR.UpdateFlow(world.deps());
    const result = await flow.start(atIp);
    assert.strictEqual(result.status, "stop");
    assert.match(result.message, /Recupero assente/);
    flow.accept();
    await assert.rejects(flow.download(), DR.UpdateError);
    // uses-cert: stamp GOLD 2F00-8EC1-F8FB-E60E
    assert.ok(!world.log.some((entry) => entry.url.endsWith(".bin")));
  }
});

test("while its recovery image is written the radio is not updated",
  // uses-cert: stamp GOLD E311-27C5-B3CE-B4C0
  async () => {
    for (const stage of DR.config.recoveryBusyStages) {
      const world = new FakeWorld();
      world.recovery = { stage, slot: "unknown" };
      const flow = new DR.UpdateFlow(world.deps());
      const result = await flow.start(atIp);
      assert.strictEqual(result.status, "stop");
      assert.match(result.message, /Sto aggiornando il recupero/);
      flow.accept();
      await assert.rejects(flow.download(), DR.UpdateError);
    }
  });

test("a radio with its recovery image, or without the card, is offered",
  // uses-cert: stamp GOLD A96F-2A61-ED41-E60F
  async () => {
    for (const recovery of [null, { stage: "idle", slot: "installed" }]) {
      const world = new FakeWorld();
      world.recovery = recovery;
      const flow = new DR.UpdateFlow(world.deps());
      assert.strictEqual((await flow.start(atIp)).status, "available");
    }
  });

// uses-cert: stamp GOLD 5CF7-5DB7-8523-C669
test("a version not newer is said before a missing recovery", async () => {
  const world = new FakeWorld({ running: "v1.3.0" });
  world.recovery = { stage: "idle", slot: "empty" };
  const flow = new DR.UpdateFlow(world.deps());
  assert.match((await flow.start(atIp)).message, /già aggiornata/);
});
