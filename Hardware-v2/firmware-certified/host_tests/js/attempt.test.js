// uses-cert: stamp-file GOLD DFBE-2663-8DEF-8FA2
// The page opened again: how the update this phone started ended.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const { DR, atIp, ready, reopen, update } = require("./steps.js");
const { FakeWorld } = require("./fake_world.js");

const key = "digiradio-update";

// uses-cert: stamp GOLD 6E04-2434-2CDF-1E28
test("the record is written just before the radio leaves", async () => {
  const { world, flow } = await ready();
  const seen = [];
  const save = flow.attempt.save.bind(flow.attempt);
  // uses-cert: stamp GOLD 02FE-FECF-EE43-25D8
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

// uses-cert: stamp GOLD 45EF-13EC-0184-567B
test("opened again on the new version: the final screen", async () => {
  const { world, flow } = await ready();
  await update(world, flow);
  const result = await reopen(world).start(atIp);
  assert.strictEqual(result.status, "updated");
  assert.match(result.message, /Aggiornata alla versione v1\.3\.0/);
  assert.match(result.message, /Mancano 55 minuti/);
  assert.notStrictEqual(world.storage.getItem(key), null);
});

// uses-cert: stamp GOLD 37FC-B2A5-29D7-D57D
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
  // uses-cert: stamp GOLD 8FC2-CADC-F991-4C76
  async () => {
    const { world, flow } = await ready();
    // uses-cert: stamp GOLD D3DB-80D7-2464-711F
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

// uses-cert: stamp GOLD 292A-F200-4F70-42E4
test("opened again while the safe image waits: it goes on", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD 551A-1087-3165-C7D9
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
  // uses-cert: stamp GOLD 3282-C7B1-E064-BDCE
  const result = await again.resumeAfterReload((text) => said.push(text),
    // uses-cert: stamp GOLD EF68-81B9-F765-1D5C
    () => {});
  assert.strictEqual(result.status, "updated");
  assert.strictEqual(said[0], DR.messages.resuming);
  assert.strictEqual(world.posts("/api/system/ota").length, 1);
  assert.strictEqual(world.posts("/api/recovery/safe").length, 1);
});

// uses-cert: stamp GOLD C105-F5DD-C675-CCD4
test("the safe image without a record is never fed", async () => {
  const world = new FakeWorld();
  world.mode = "safe";
  await assert.rejects(reopen(world).start(atIp), /radio non risponde/);
  // uses-cert: stamp GOLD 886D-F89F-FD23-F184
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD ABEB-8B80-488C-84E5
test("a record older than an hour is ignored", async () => {
  const world = new FakeWorld();
  world.storage.setItem(key, JSON.stringify({ target: "v1.3.0",
    from: "v1.2.0", at: 0 }));
  world.time = DR.times.attemptMaxAgeMs;
  world.mode = "safe";
  await assert.rejects(reopen(world).start(atIp), /radio non risponde/);
});

// uses-cert: stamp GOLD F108-BC1A-C6D6-90BA
test("a site moved on since: the safe image is not fed", async () => {
  const world = new FakeWorld();
  world.storage.setItem(key, JSON.stringify({ target: "v1.4.0",
    from: "v1.2.0", at: 0 }));
  world.mode = "safe";
  const again = reopen(world);
  assert.strictEqual((await again.start(atIp)).status, "resumable");
  // uses-cert: stamp GOLD 76B0-0ABD-9399-975B
  // uses-cert: stamp GOLD 1238-A050-B967-73AE
  await assert.rejects(again.resumeAfterReload(() => {}, () => {}),
    DR.UpdateError);
  assert.strictEqual(world.posts("/api/system/ota").length, 0);
});

// uses-cert: stamp GOLD A01A-95F2-57BF-E7AC
test("a phone that keeps nothing still updates", async () => {
  const world = new FakeWorld();
  // uses-cert: stamp GOLD C3D7-1775-F936-A412
  const refusing = { getItem() {
    throw new Error("denied");
  // uses-cert: stamp GOLD 0C62-D509-A4D7-F1A8
  }, setItem() {
    throw new Error("denied");
  // uses-cert: stamp GOLD 65C4-5103-28E1-15B1
  }, removeItem() {
    throw new Error("denied");
  } };
  const flow = new DR.UpdateFlow({ ...world.deps(), storage: refusing });
  await flow.start(atIp);
  assert.strictEqual((await update(world, flow)).status, "updated");
});

// uses-cert: stamp GOLD 0FCF-9C00-C041-0357
test("no storage at all still updates", async () => {
  const world = new FakeWorld();
  const flow = new DR.UpdateFlow({ ...world.deps(), storage: null });
  await flow.start(atIp);
  assert.strictEqual((await update(world, flow)).status, "updated");
});
