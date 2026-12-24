// uses-cert: stamp-file GOLD 79F5-857E-8720-16B4
// The one tap: the radio goes to the safe image, which joins the home
// network on the same address and gets the image there.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const { DR, ready, update, resume, story } = require("./steps.js");
const { json, safeName } = require("./fake_world.js");

// The version is read this many times before the copy is made.
const asksBeforeTheCopy = 3;

// uses-cert: stamp GOLD FAF5-44D5-D9A5-0E69
const neverConfirms = (world) => assert.ok(!world.log.some(
  // uses-cert: stamp GOLD 7F1D-2776-84D5-1633
  (entry) => /confirm|reboot|suite/.test(entry.url)));

// uses-cert: stamp GOLD 4A25-7C88-0937-2027
// uses-cert: stamp GOLD C905-5CB1-D18E-0A7D
const posts = (world) => world.log.filter((e) => e.method === "POST");

// uses-cert: stamp GOLD D2D6-9649-B896-C527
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

// uses-cert: stamp GOLD BFAC-2557-1D23-1549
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
  // uses-cert: stamp GOLD B727-E391-A159-88A2
  assert.ok(!world.log.some((e) => e.url.includes("192.168.4.1")));
});

// uses-cert: stamp GOLD 97D1-FFF9-578E-83EE
test("every phase is said, in order", async () => {
  const { world, flow } = await ready();
  const said = [];
  await update(world, flow, said);
  const m = DR.messages;
  assert.deepStrictEqual(said, [m.downloading, m.preparing, m.restarting,
    m.sending, m.installing]);
});

test("away is said once, after the checks, before the radio moves",
  // uses-cert: stamp GOLD DF9E-C88C-D68C-2A40
  async () => {
    const { world, flow } = await ready();
    const moments = [];
    // uses-cert: stamp GOLD 6BF2-084B-C292-F1A6
    // uses-cert: stamp GOLD 41DB-D8E9-6619-66D5
    // uses-cert: stamp GOLD 6C94-E227-C30F-4E8D
    await flow.update(() => {}, () => {}, () => moments.push(
      // uses-cert: stamp GOLD BE14-6D0E-7226-9DF5
      [world.log.some((e) => e.url.endsWith(".bin")),
        world.posts("/api/recovery/safe").length]));
    assert.deepStrictEqual(moments, [[true, 0]]);
  });

// uses-cert: stamp GOLD A9EC-AC4A-B4F4-C863
test("the final screen is read from the new radio", async () => {
  const { world, flow } = await ready();
  const { message } = await update(world, flow);
  assert.strictEqual(message, "Aggiornata alla versione v1.3.0. Lascia " +
    "la radio accesa su una stazione per un'ora. Mancano 55 minuti di " +
    "ascolto.");
});

// uses-cert: stamp GOLD 96E3-6A73-1388-6E21
test("a version already tried asks its minutes, not the hour", async () => {
  const { world, flow } = await ready();
  world.trial = { ...world.trial, trial_audio_s: 120,
    trial_required_s: 300 };
  const { message } = await update(world, flow);
  assert.strictEqual(message, "Aggiornata alla versione v1.3.0. Lascia " +
    "la radio accesa su una stazione per 5 minuti. Mancano 3 minuti di " +
    "ascolto.");
});

// uses-cert: stamp GOLD 8157-FCAD-4B06-6357
test("a safe image that joins home after 90 s still gets it", async () => {
  const { world, flow } = await ready();
  world.safeBootMs = 90000;
  assert.strictEqual((await update(world, flow)).status, "updated");
  assert.strictEqual(world.posts("/api/system/ota").length, 1);
});

test("a safe image never seen at home: its network, after 5 min",
  // uses-cert: stamp GOLD 910C-3CA7-95C1-284A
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

// uses-cert: stamp GOLD 2553-A07D-0A6C-A087
test("a radio that never leaves: nothing changed, retry", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD 31CB-FB29-23AB-E728
  world.safeAnswer = () => json({});
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
  assert.match(result.message, /non è passata/);
  assert.strictEqual(world.posts("/api/system/ota").length, 0);
});

// uses-cert: stamp GOLD 1881-6E67-DBC3-985A
test("409 on safe stops: nothing else is sent", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD 2DF0-7DF8-776F-09C8
  world.safeAnswer = () => json({}, 409);
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, false);
  assert.strictEqual(world.posts("/api/system/ota").length, 0);
});

// uses-cert: stamp GOLD 588B-B0C0-AA05-31CA
test("an error on safe can be retried", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD BA04-AFA6-BC85-E94A
  world.safeAnswer = () => json({}, 500);
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
});

// uses-cert: stamp GOLD 994C-F2CC-F78E-4B85
test("a lost answer to safe: the wait tells, one POST", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD F970-9926-7E1E-B16F
  world.safeAnswer = () => {
    world.reboot("safe");
    throw new TypeError("connection reset");
  };
  assert.strictEqual((await update(world, flow)).status, "updated");
  assert.strictEqual(world.posts("/api/recovery/safe").length, 1);
});

// uses-cert: stamp GOLD 1BD0-0C86-DD7B-130E
test("stored, but the answer lost: found at home, one POST", async () => {
  const { world, flow } = await ready();
  const deliver = world.homeOtaAnswer;
  // uses-cert: stamp GOLD 9531-70CF-955D-2D90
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
  // uses-cert: stamp GOLD 10AF-230F-AC30-5CBA
  async () => {
    const { world, flow } = await ready();
    // uses-cert: stamp GOLD 776D-F132-9863-FD56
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

// uses-cert: stamp GOLD 5A20-48BB-A93D-B221
test("the radio comes back old: said at once, retry", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD FCC2-1A89-A0F0-7EB6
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
// uses-cert: stamp GOLD 6CC2-AD15-8345-9C41
async function updateWith(safeNetwork) {
  const { world, flow } = await ready();
  world.safeNetwork = safeNetwork;
  const start = world.time;
  const result = await update(world, flow);
  return { world, flow, result, waited: world.time - start };
}

test("a network not copied in 5 min: the page stops, no POST",
  // uses-cert: stamp GOLD 87BA-A706-1FA3-6968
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
  // uses-cert: stamp GOLD 4FC5-F11D-3713-EBD3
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

// uses-cert: stamp GOLD 1447-AA61-3623-AF63
test("a radio that says nothing of the copy is not moved", async () => {
  const { world, result } = await updateWith({});
  assert.strictEqual(result.message, notSaved);
  assert.strictEqual(world.posts("/api/recovery/safe").length, 0);
});

// uses-cert: stamp GOLD EC12-4890-A8F5-D4E8
test("copied while the page waits: the same tap goes on", async () => {
  const { world, flow } = await ready();
  world.safeNetwork = { safe_network: "not_copied",
    safe_network_reason: "not_tried" };
  const info = world.info.bind(world);
  let asked = 0;
  // uses-cert: stamp GOLD 1956-1937-99AA-2E76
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

// uses-cert: stamp GOLD CEDF-DFD4-77CA-EDD3
test("a radio silent before it leaves is not moved", async () => {
  const { world, flow } = await ready();
  world.mode = "down";
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
  assert.match(result.message, /La radio non risponde/);
  assert.strictEqual(world.posts("/api/recovery/safe").length, 0);
});

// uses-cert: stamp GOLD F4B6-7629-4349-9AF1
test("the old way through the access point stays no-cors", async () => {
  const { world, flow } = await ready();
  world.safeAtHome = false;
  await update(world, flow);
  await resume(world, flow);
  // uses-cert: stamp GOLD 0DB5-A077-7D53-899F
  const ap = world.log.filter((e) => e.url.startsWith("http://192.168.4.1"));
  assert.ok(ap.length > 0);
  // uses-cert: stamp GOLD 519A-FF74-EB71-5B5B
  ap.forEach((entry) => {
    assert.strictEqual(entry.options.mode, "no-cors");
    assert.deepStrictEqual(entry.options.headers,
      { "Content-Type": "text/plain" });
  });
});
