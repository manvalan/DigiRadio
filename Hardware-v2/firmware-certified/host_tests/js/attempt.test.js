// uses-cert: stamp-file GOLD B429-2677-CA30-25C6
// The page opened again: how the update this phone started ended.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const { DR, atIp, ready, reopen, update } = require("./steps.js");
const { FakeWorld } = require("./fake_world.js");

const key = "digiradio-update";

// uses-cert: stamp GOLD FA37-8CD3-E38E-911F
test("the record is written just before the radio leaves", async () => {
  const { world, flow } = await ready();
  const seen = [];
  const save = flow.attempt.save.bind(flow.attempt);
  // uses-cert: stamp GOLD 4A35-2CD2-00B7-92FE
  flow.attempt.save = (...args) => {
    seen.push(world.posts("/api/recovery/safe").length);
    save(...args);
  };
  await update(world, flow);
  assert.deepStrictEqual(seen, [0]);
  const record = JSON.parse(world.storage.getItem(key));
  assert.strictEqual(record.target, "v1.3.0");
  assert.strictEqual(record.from, "v1.2.0");
});

// uses-cert: stamp GOLD 67D1-B2E4-6758-B19F
test("opened again on the new version: the final screen", async () => {
  const { world, flow } = await ready();
  await update(world, flow);
  const result = await reopen(world).start(atIp);
  assert.strictEqual(result.status, "updated");
  assert.match(result.message, /Aggiornata alla versione v1\.3\.0/);
  assert.match(result.message, /Mancano 55 minuti/);
  assert.notStrictEqual(world.storage.getItem(key), null);
});

// uses-cert: stamp GOLD 65C1-F0F1-018C-8B54
test("confirmed after the hour: said once, then forgotten", async () => {
  const { world, flow } = await ready();
  await update(world, flow);
  world.trial = { trial: false };
  const result = await reopen(world).start(atIp);
  assert.strictEqual(result.status, "updated");
  assert.doesNotMatch(result.message, /Mancano/);
  assert.strictEqual(world.storage.getItem(key), null);
  assert.strictEqual((await reopen(world).start(atIp)).status, "stop");
});

test("opened again on the old version: said, and offered again",
  // uses-cert: stamp GOLD F59F-1D64-0286-AD72
  async () => {
    const { world, flow } = await ready();
    // uses-cert: stamp GOLD 5A3E-4B08-84E7-EBF9
    world.homeOtaAnswer = () => {
      world.reboot("production", "v1.2.0");
      return new Response("OK");
    };
    await update(world, flow);
    const result = await reopen(world).start(atIp);
    assert.strictEqual(result.status, "available");
    assert.strictEqual(result.note, "L'aggiornamento non è riuscito: la " +
      "radio ha ancora la versione v1.2.0. Puoi riprovare.");
    assert.strictEqual(world.storage.getItem(key), null);
  });

// uses-cert: stamp GOLD 040D-5148-DC57-19A8
test("opened again while the safe image waits: it goes on", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD C6FC-643F-A3B4-AB3C
  world.safeAnswer = () => {
    world.mode = "safe";
    return new Response("{}");
  };
  world.safeAtHome = false;
  await update(world, flow);
  world.safeAtHome = true;
  const again = reopen(world);
  assert.strictEqual((await again.start(atIp)).status, "resumable");
  const said = [];
  // uses-cert: stamp GOLD 981D-12D9-E1BF-24B9
  const result = await again.resumeAfterReload((text) => said.push(text),
    // uses-cert: stamp GOLD F3B7-AC86-17ED-0AF6
    () => {});
  assert.strictEqual(result.status, "updated");
  assert.strictEqual(said[0], DR.messages.resuming);
  assert.strictEqual(world.posts("/api/system/ota").length, 1);
  assert.strictEqual(world.posts("/api/recovery/safe").length, 1);
});

// uses-cert: stamp GOLD 99D4-CC8C-D7FC-F1F5
test("the safe image without a record is never fed", async () => {
  const world = new FakeWorld();
  world.mode = "safe";
  await assert.rejects(reopen(world).start(atIp), /radio non risponde/);
  // uses-cert: stamp GOLD 81D5-AB1E-6C1B-7279
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD AE14-32E9-ACEF-A4BB
test("a record older than an hour is ignored", async () => {
  const world = new FakeWorld();
  world.storage.setItem(key, JSON.stringify({ target: "v1.3.0",
    from: "v1.2.0", at: 0 }));
  world.time = DR.times.attemptMaxAgeMs;
  world.mode = "safe";
  await assert.rejects(reopen(world).start(atIp), /radio non risponde/);
});

// uses-cert: stamp GOLD FFAF-37CE-C912-3DC4
test("a site moved on since: the safe image is not fed", async () => {
  const world = new FakeWorld();
  world.storage.setItem(key, JSON.stringify({ target: "v1.4.0",
    from: "v1.2.0", at: 0 }));
  world.mode = "safe";
  const again = reopen(world);
  assert.strictEqual((await again.start(atIp)).status, "resumable");
  // uses-cert: stamp GOLD A8C4-3E49-AFE0-D1BF
  // uses-cert: stamp GOLD 0B03-6EFF-4483-D5D3
  await assert.rejects(again.resumeAfterReload(() => {}, () => {}),
    DR.UpdateError);
  assert.strictEqual(world.posts("/api/system/ota").length, 0);
});

// uses-cert: stamp GOLD 5327-1512-0C5C-1C9D
test("a phone that keeps nothing still updates", async () => {
  const world = new FakeWorld();
  // uses-cert: stamp GOLD EE90-23F7-A453-6DD4
  const refusing = { getItem() {
    throw new Error("denied");
  // uses-cert: stamp GOLD B596-D8B9-98AF-ED43
  }, setItem() {
    throw new Error("denied");
  // uses-cert: stamp GOLD 85E2-0F09-5A98-F63A
  }, removeItem() {
    throw new Error("denied");
  } };
  const flow = new DR.UpdateFlow({ ...world.deps(), storage: refusing });
  await flow.start(atIp);
  assert.strictEqual((await update(world, flow)).status, "updated");
});

// uses-cert: stamp GOLD 8361-E194-F63F-3E45
test("no storage at all still updates", async () => {
  const world = new FakeWorld();
  const flow = new DR.UpdateFlow({ ...world.deps(), storage: null });
  await flow.start(atIp);
  assert.strictEqual((await update(world, flow)).status, "updated");
});
