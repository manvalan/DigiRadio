// uses-cert: stamp-file GOLD 5292-FF59-E358-A65B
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

// uses-cert: stamp GOLD AB2D-6D7A-9C75-CA04
test("happy path: one tap, same address, in order", async () => {
  const { world, flow } = await ready();
  const result = await update(world, flow);
  assert.strictEqual(result.status, "updated");
  assert.deepStrictEqual(story(world), [
    "GET /api/system/version @home",
    "GET site:manifest.json @home",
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

// uses-cert: stamp GOLD B896-1B22-33BD-726F
test("the final screen is read from the new radio", async () => {
  const { world, flow } = await ready();
  const { message } = await update(world, flow);
  assert.strictEqual(message, "Aggiornata alla versione v1.3.0. Lascia " +
    "la radio accesa su una stazione per un'ora. Mancano 55 minuti di " +
    "ascolto.");
});

// uses-cert: stamp GOLD 270F-E113-3DE1-6486
test("a safe image that joins home after 90 s still gets it", async () => {
  const { world, flow } = await ready();
  world.safeBootMs = 90000;
  assert.strictEqual((await update(world, flow)).status, "updated");
  assert.strictEqual(world.posts("/api/system/ota").length, 1);
});

test("a safe image never seen at home: its network, after 5 min",
  // uses-cert: stamp GOLD 1CF6-5B4D-3888-8992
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

// uses-cert: stamp GOLD 58C7-5E9D-F359-F044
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

// uses-cert: stamp GOLD 2215-91BB-0927-7DDF
test("409 on safe stops: nothing else is sent", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD 2DF0-7DF8-776F-09C8
  world.safeAnswer = () => json({}, 409);
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, false);
  assert.strictEqual(world.posts("/api/system/ota").length, 0);
});

// uses-cert: stamp GOLD 1795-598F-881F-26AC
test("an error on safe can be retried", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD BA04-AFA6-BC85-E94A
  world.safeAnswer = () => json({}, 500);
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
});

// uses-cert: stamp GOLD D996-3F50-ADC2-A91D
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

// uses-cert: stamp GOLD 81BD-012E-BAC4-18E0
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
  // uses-cert: stamp GOLD EB7B-F400-F973-C51E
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

// uses-cert: stamp GOLD D4F2-C5B1-FB5E-5449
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
  // uses-cert: stamp GOLD BD38-3CFD-35D3-398B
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
  // uses-cert: stamp GOLD CE4A-4B58-ADCD-D73D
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

// uses-cert: stamp GOLD C3F6-D22A-1B72-3BFF
test("a radio that says nothing of the copy is not moved", async () => {
  const { world, result } = await updateWith({});
  assert.strictEqual(result.message, notSaved);
  assert.strictEqual(world.posts("/api/recovery/safe").length, 0);
});

// uses-cert: stamp GOLD CE3C-2067-99CE-98CF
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

// uses-cert: stamp GOLD 95AE-7A03-EFDC-5282
test("a radio silent before it leaves is not moved", async () => {
  const { world, flow } = await ready();
  world.mode = "down";
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
  assert.match(result.message, /La radio non risponde/);
  assert.strictEqual(world.posts("/api/recovery/safe").length, 0);
});

// uses-cert: stamp GOLD 3B48-BEBD-9DED-A79C
test("the old way through the access point stays no-cors", async () => {
  const { world, flow } = await ready();
  world.safeAtHome = false;
  await update(world, flow);
  await resume(world, flow);
  // uses-cert: stamp GOLD F50F-7F6A-6D8A-3EC0
  const ap = world.log.filter((e) => e.url.startsWith("http://192.168.4.1"));
  assert.ok(ap.length > 0);
  // uses-cert: stamp GOLD 6539-BBF8-0DC2-9B7E
  ap.forEach((entry) => {
    assert.strictEqual(entry.options.mode, "no-cors");
    assert.deepStrictEqual(entry.options.headers,
      { "Content-Type": "text/plain" });
  });
});
