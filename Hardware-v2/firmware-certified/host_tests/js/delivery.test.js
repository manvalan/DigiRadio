// uses-cert: stamp-file GOLD 336D-B3DC-F9F0-2682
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

// uses-cert: stamp GOLD 79B2-705B-2C12-70B7
test("a safe image that joins home after 90 s still gets it", async () => {
  const { world, flow } = await ready();
  world.safeBootMs = 90000;
  assert.strictEqual((await update(world, flow)).status, "updated");
  assert.strictEqual(world.posts("/api/system/ota").length, 1);
});

test("a safe image never seen at home: its network, after 5 min",
  // uses-cert: stamp GOLD 046A-E62C-D020-AFD4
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

// uses-cert: stamp GOLD B150-E693-0BE5-94BE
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

// uses-cert: stamp GOLD FE56-A69F-7E1A-8F4E
test("409 on safe stops: nothing else is sent", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD CCA9-9339-A956-3980
  world.safeAnswer = () => json({}, 409);
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, false);
  assert.strictEqual(world.posts("/api/system/ota").length, 0);
});

// uses-cert: stamp GOLD DE70-12F5-2850-BC7E
test("an error on safe can be retried", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD B8ED-5822-D4B5-CA4D
  world.safeAnswer = () => json({}, 500);
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
});

// uses-cert: stamp GOLD A1F9-889D-F4EB-4035
test("a lost answer to safe: the wait tells, one POST", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD BAA9-1E8D-94A1-F774
  world.safeAnswer = () => {
    world.reboot("safe");
    throw new TypeError("connection reset");
  };
  assert.strictEqual((await update(world, flow)).status, "updated");
  assert.strictEqual(world.posts("/api/recovery/safe").length, 1);
});

// uses-cert: stamp GOLD DD38-56B7-65D4-9C0E
test("stored, but the answer lost: found at home, one POST", async () => {
  const { world, flow } = await ready();
  const deliver = world.homeOtaAnswer;
  // uses-cert: stamp GOLD 8A68-B232-8F74-2A5B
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
  // uses-cert: stamp GOLD 3634-ECFB-17A6-3441
  async () => {
    const { world, flow } = await ready();
    // uses-cert: stamp GOLD 6D24-0FCD-04F7-C18E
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

// uses-cert: stamp GOLD A66F-8039-9C5C-B840
test("the radio comes back old: said at once, retry", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD 3094-DC4D-6523-203A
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
  // uses-cert: stamp GOLD 2615-8ED5-4767-1CFD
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
  // uses-cert: stamp GOLD A79B-C758-2111-1208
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

// uses-cert: stamp GOLD 956B-FA8A-3735-0DB6
test("a radio that says nothing of the copy is not moved", async () => {
  const { world, result } = await updateWith({});
  assert.strictEqual(result.message, notSaved);
  assert.strictEqual(world.posts("/api/recovery/safe").length, 0);
});

// uses-cert: stamp GOLD 99DE-0AF2-384C-9237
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

// uses-cert: stamp GOLD D86A-23CF-BEB9-DD95
test("a radio silent before it leaves is not moved", async () => {
  const { world, flow } = await ready();
  world.mode = "down";
  const result = await update(world, flow);
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
  assert.match(result.message, /La radio non risponde/);
  assert.strictEqual(world.posts("/api/recovery/safe").length, 0);
});

// uses-cert: stamp GOLD D0FE-AE33-36FC-29B6
test("the old way through the access point stays no-cors", async () => {
  const { world, flow } = await ready();
  world.safeAtHome = false;
  await update(world, flow);
  await resume(world, flow);
  // uses-cert: stamp GOLD E28D-1C81-EC84-D2CC
  const ap = world.log.filter((e) => e.url.startsWith("http://192.168.4.1"));
  assert.ok(ap.length > 0);
  // uses-cert: stamp GOLD 6758-F0B3-62FF-768C
  ap.forEach((entry) => {
    assert.strictEqual(entry.options.mode, "no-cors");
    assert.deepStrictEqual(entry.options.headers,
      { "Content-Type": "text/plain" });
  });
});
