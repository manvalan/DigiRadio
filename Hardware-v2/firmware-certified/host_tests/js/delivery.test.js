// uses-cert: stamp-file GOLD E356-E15A-8098-D7F2
// The one tap: the radio goes to the safe image, which joins the home
// network on the same address and gets the image there.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const { DR, ready, update, resume, story } = require("./steps.js");
const { json, safeName } = require("./fake_world.js");

// The version is read this many times before the copy is made.
const asksBeforeTheCopy = 3;

// uses-cert: stamp GOLD 9196-3EED-5E93-F0F1
const neverConfirms = (world) => assert.ok(!world.log.some(
  // uses-cert: stamp GOLD CFA5-3A0F-05F8-5491
  (entry) => /confirm|reboot|suite/.test(entry.url)));

// uses-cert: stamp GOLD 5996-06C4-4A4F-89E7
// uses-cert: stamp GOLD AFEF-89E9-044D-7ECB
const posts = (world) => world.log.filter((e) => e.method === "POST");

// uses-cert: stamp GOLD 0136-587F-F763-3740
function sentAsContracted(world) {
  const [safe] = world.posts("/api/recovery/safe");
  assert.strictEqual(safe.options.body, "{}");
  assert.strictEqual(safe.options.headers["Content-Type"],
    "application/json");
  const [ota] = world.posts("/api/system/ota");
  assert.strictEqual(ota.url, "/api/system/ota");
  assert.strictEqual(ota.mode, "safe");
  assert.strictEqual(ota.options.headers["Content-Type"],
    "application/octet-stream");
  assert.notStrictEqual(ota.options.mode, "no-cors");
  assert.deepStrictEqual(new Uint8Array(ota.options.body), world.image);
}

// uses-cert: stamp GOLD E5A5-5144-6E62-1257
test("happy path: one tap, same address, in order", async () => {
  const { world, flow } = await ready();
  const result = await update(world, flow);
  assert.strictEqual(result.status, "updated");
  assert.deepStrictEqual(story(world), [
    "GET /api/system/version @home",
    "GET site:manifest.json @home",
    "GET /api/health @home",
    "GET site:digiradio-v2-v1.3.0.bin @home",
    "GET /api/system/version @home",
    "POST /api/recovery/safe @home",
    "GET /api/system/version @home",
    "POST /api/system/ota @home",
    "GET http://192.168.1.20/api/system/version @home",
  ]);
  sentAsContracted(world);
  neverConfirms(world);
  // uses-cert: stamp GOLD D488-B5DD-BF7C-0E4E
  assert.ok(!world.log.some((e) => e.url.includes("192.168.4.1")));
});

// uses-cert: stamp GOLD AA22-7DCD-BA38-E738
test("every phase is said, in order", async () => {
  const { world, flow } = await ready();
  const said = [];
  await update(world, flow, said);
  const m = DR.messages;
  assert.deepStrictEqual(said, [m.downloading, m.preparing, m.restarting,
    m.sending, m.installing]);
});

test("away is said once, after the checks, before the radio moves",
  // uses-cert: stamp GOLD 28DA-4B4E-39DA-273D
  async () => {
    const { world, flow } = await ready();
    const moments = [];
    // uses-cert: stamp GOLD D0D1-B5EA-3606-C8D0
    // uses-cert: stamp GOLD BA83-6B15-15A2-8944
    // uses-cert: stamp GOLD 1A43-022B-5D93-8BE7
    await flow.update(() => {}, () => {}, () => moments.push(
      // uses-cert: stamp GOLD 056D-EB32-406B-11EA
      [world.log.some((e) => e.url.endsWith(".bin")),
        world.posts("/api/recovery/safe").length]));
    assert.deepStrictEqual(moments, [[true, 0]]);
  });

// uses-cert: stamp GOLD B66F-A3D6-680D-551C
test("the final screen is read from the new radio", async () => {
  const { world, flow } = await ready();
  const { message } = await update(world, flow);
  assert.strictEqual(message, "Aggiornata alla versione v1.3.0. Lascia " +
    "la radio accesa su una stazione per un'ora. Mancano 55 minuti di " +
    "ascolto.");
});

// uses-cert: stamp GOLD A93A-6E3F-B04D-C1C9
test("a version already tried asks its minutes, not the hour", async () => {
  const { world, flow } = await ready();
  world.trial = { ...world.trial, trial_audio_s: 120,
    trial_required_s: 300 };
  const { message } = await update(world, flow);
  assert.strictEqual(message, "Aggiornata alla versione v1.3.0. Lascia " +
    "la radio accesa su una stazione per 5 minuti. Mancano 3 minuti di " +
    "ascolto.");
});

// uses-cert: stamp GOLD A405-A772-8D84-36BB
test("a safe image that joins home after 90 s still gets it", async () => {
  const { world, flow } = await ready();
  world.safeBootMs = 90000;
  assert.strictEqual((await update(world, flow)).status, "updated");
  assert.strictEqual(world.posts("/api/system/ota").length, 1);
});

test("a safe image never seen at home: its network, after 5 min",
  // uses-cert: stamp GOLD DD3F-1827-9F7D-AF61
  async () => {
    const { world, flow } = await ready();
    world.safeAtHome = false;
    const start = world.time;
    const result = await update(world, flow);
    assert.strictEqual(result.status, "joinAp");
    assert.match(result.message, new RegExp(safeName));
    assert.ok(world.time - start >= DR.times.safeWaitMs);
    assert.strictEqual(world.posts("/api/system/ota").length, 0);
    const said = [];
    assert.strictEqual((await resume(world, flow, said)).status, "updated");
    assert.strictEqual(world.posts("/api/system/ota").length, 1);
    assert.strictEqual(world.posts("/api/system/ota")[0].url,
      "http://192.168.4.1/api/system/ota");
  });

// uses-cert: stamp GOLD 01D5-2547-B769-3101
test("a radio that never leaves: nothing changed, retry", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD E07F-E111-D501-DC50
  world.safeAnswer = () => json({});
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
  assert.match(result.message, /non è passata/);
  assert.strictEqual(world.posts("/api/system/ota").length, 0);
});

// uses-cert: stamp GOLD 58EE-DD8D-3B3A-2FCA
test("409 on safe stops: nothing else is sent", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD CCA9-9339-A956-3980
  world.safeAnswer = () => json({}, 409);
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, false);
  assert.strictEqual(world.posts("/api/system/ota").length, 0);
});

test("409 recovery_installing says to try again in a few minutes",
  // uses-cert: stamp GOLD 22CD-ACFE-E63A-AAA6
  async () => {
    const { world, flow } = await ready();
    // uses-cert: stamp GOLD CA9D-3AAB-917E-D6A3
    world.safeAnswer = () => json({ error: "recovery_installing" }, 409);
    const result = await update(world, flow);
    assert.strictEqual(result.status, "failed");
    assert.strictEqual(result.retry, true);
    assert.match(result.message, /Sto aggiornando il recupero/);
    assert.strictEqual(world.posts("/api/system/ota").length, 0);
  });

test("409 recovery_installing on the image: no wait, try again later",
  // uses-cert: stamp GOLD 617B-9F8B-711A-27AC
  async () => {
    const { world, flow } = await ready();
    // uses-cert: stamp GOLD 8549-E8E9-EB3E-9585
    world.homeOtaAnswer = () =>
      json({ error: "recovery_installing" }, 409);
    const result = await update(world, flow);
    assert.strictEqual(result.status, "failed");
    assert.strictEqual(result.retry, true);
    assert.match(result.message, /Sto aggiornando il recupero/);
    assert.strictEqual(world.posts("/api/system/ota").length, 1);
  });

// uses-cert: stamp GOLD 99C1-BFF5-041E-8163
test("an error on safe can be retried", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD 1DBD-5B9A-9123-625E
  world.safeAnswer = () => json({}, 500);
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
});

// uses-cert: stamp GOLD FF2B-9551-2321-0633
test("a lost answer to safe: the wait tells, one POST", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD 6EFB-D7AE-0B6B-C512
  world.safeAnswer = () => {
    world.reboot("safe");
    throw new TypeError("connection reset");
  };
  assert.strictEqual((await update(world, flow)).status, "updated");
  assert.strictEqual(world.posts("/api/recovery/safe").length, 1);
});

// uses-cert: stamp GOLD 5E3C-49EC-636F-9E74
test("stored, but the answer lost: found at home, one POST", async () => {
  const { world, flow } = await ready();
  const deliver = world.homeOtaAnswer;
  // uses-cert: stamp GOLD 157D-9A13-74F7-7192
  world.homeOtaAnswer = () => {
    deliver();
    throw new TypeError("connection reset");
  };
  const said = [];
  assert.strictEqual((await update(world, flow, said)).status, "updated");
  assert.ok(said.includes(DR.messages.checking));
  assert.strictEqual(world.posts("/api/system/ota").length, 1);
});

test("a POST lost for good: the fallback with the file, one POST",
  // uses-cert: stamp GOLD 99E9-FBDA-AF7F-B5B6
  async () => {
    const { world, flow } = await ready();
    // uses-cert: stamp GOLD 0473-5625-9C27-68C9
    world.homeOtaAnswer = () => {
      throw new TypeError("connection reset");
    };
    const start = world.time;
    const result = await update(world, flow);
    assert.strictEqual(result.status, "fallback");
    assert.match(result.message, /La radio non risponde/);
    assert.ok(world.time - start >= DR.times.returnWaitMs);
    assert.strictEqual(world.posts("/api/system/ota").length, 1);
    assert.ok(flow.image);
  });

// uses-cert: stamp GOLD 0656-9720-8D7D-853A
test("the radio comes back old: said at once, retry", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD F594-27AC-AC3F-30A8
  world.homeOtaAnswer = () => {
    world.reboot("production", "v1.2.0");
    return new Response("OK");
  };
  const start = world.time;
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
  assert.strictEqual(result.message, "Aggiornamento non riuscito: la " +
    "radio è tornata alla versione v1.2.0. Non è cambiato nulla.");
  assert.ok(world.time - start < DR.times.returnWaitMs);
});

const notSaved = "La rete di casa non è ancora salvata nell'immagine " +
  "sicura: l'aggiornamento non può partire. Lascia la radio accesa e " +
  "riprova tra qualche minuto.";
const tooLong = "Rete non copiabile nella sicura: nome o password troppo " +
  "lunghi o con caratteri non ammessi. L'aggiornamento non può partire.";

// The answer to the tap when the radio says this of its safe image.
// uses-cert: stamp GOLD DCAB-61C2-850C-0336
async function updateWith(safeNetwork) {
  const { world, flow } = await ready();
  world.safeNetwork = safeNetwork;
  const start = world.time;
  const result = await update(world, flow);
  return { world, flow, result, waited: world.time - start };
}

test("a network not copied in 5 min: the page stops, no POST",
  // uses-cert: stamp GOLD 5909-1FF6-9981-0118
  async () => {
    for (const reason of ["not_tried", "store_failed", "something_new"]) {
      const { world, result, waited } = await updateWith(
        { safe_network: "not_copied", safe_network_reason: reason });
      assert.strictEqual(result.status, "failed");
      assert.strictEqual(result.retry, true);
      assert.strictEqual(result.message, notSaved);
      assert.ok(waited >= DR.times.copyWaitMs);
      assert.strictEqual(posts(world).length, 0);
    }
  });

test("a network that can never be copied is said at once, no POST",
  // uses-cert: stamp GOLD 60F6-D5E7-C32B-2EC3
  async () => {
    for (const reason of
      ["ssid_too_long", "key_is_hex64", "value_not_copyable"]) {
      const { world, result, waited } = await updateWith(
        { safe_network: "not_copied", safe_network_reason: reason });
      assert.strictEqual(result.retry, false);
      assert.strictEqual(result.message, tooLong);
      assert.strictEqual(waited, 0);
      assert.strictEqual(posts(world).length, 0);
    }
  });

// uses-cert: stamp GOLD FD7D-72A5-1AFF-3196
test("a radio that says nothing of the copy is not moved", async () => {
  const { world, result } = await updateWith({});
  assert.strictEqual(result.message, notSaved);
  assert.strictEqual(world.posts("/api/recovery/safe").length, 0);
});

// uses-cert: stamp GOLD 9926-FC1B-5113-E4C8
test("copied while the page waits: the same tap goes on", async () => {
  const { world, flow } = await ready();
  world.safeNetwork = { safe_network: "not_copied",
    safe_network_reason: "not_tried" };
  const info = world.info.bind(world);
  let asked = 0;
  // uses-cert: stamp GOLD 0837-0942-4F8F-51FC
  world.info = () => {
    asked += 1;
    if (asked > asksBeforeTheCopy) {
      world.safeNetwork = { safe_network: "copied" };
    }
    return info();
  };
  assert.strictEqual((await update(world, flow)).status, "updated");
  assert.strictEqual(world.posts("/api/recovery/safe").length, 1);
});

// uses-cert: stamp GOLD C556-DAAA-D07B-8EDB
test("a radio silent before it leaves is not moved", async () => {
  const { world, flow } = await ready();
  world.mode = "down";
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
  assert.match(result.message, /La radio non risponde/);
  assert.strictEqual(world.posts("/api/recovery/safe").length, 0);
});

// uses-cert: stamp GOLD FC6E-A7EC-8D58-69FE
test("the old way through the access point stays no-cors", async () => {
  const { world, flow } = await ready();
  world.safeAtHome = false;
  await update(world, flow);
  await resume(world, flow);
  // uses-cert: stamp GOLD 9EA6-3487-4390-7A4F
  const ap = world.log.filter((e) => e.url.startsWith("http://192.168.4.1"));
  assert.ok(ap.length > 0);
  // uses-cert: stamp GOLD 044F-09FB-82DB-D029
  ap.forEach((entry) => {
    assert.strictEqual(entry.options.mode, "no-cors");
    assert.deepStrictEqual(entry.options.headers,
      { "Content-Type": "text/plain" });
  });
});
