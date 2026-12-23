// uses-cert: stamp-file GOLD 22A0-D1B8-456D-878F
// The way through the safe image's access point.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const { ready, resume, update, story } = require("./steps.js");
const { json, opaque, safeName } = require("./fake_world.js");

const otaUrl = "http://192.168.4.1/api/system/ota";

// uses-cert: stamp GOLD FAF5-44D5-D9A5-0E69
const neverConfirms = (world) => assert.ok(!world.log.some(
  // uses-cert: stamp GOLD 7F1D-2776-84D5-1633
  (entry) => /confirm|reboot|suite/.test(entry.url)));

// uses-cert: stamp GOLD 84E7-C29C-C916-276A
function sentAsContracted(world) {
  const [safe] = world.posts("/api/recovery/safe");
  assert.strictEqual(safe.options.body, "{}");
  assert.strictEqual(safe.options.headers["Content-Type"],
    "application/json");
  const [ota] = world.posts("/api/system/ota");
  assert.strictEqual(ota.url, otaUrl);
  assert.strictEqual(ota.options.mode, "no-cors");
  assert.ok(ota.options.body instanceof ArrayBuffer);
  assert.deepStrictEqual(new Uint8Array(ota.options.body), world.image);
}

// uses-cert: stamp GOLD 1380-E556-A6B2-9508
test("happy path, in order", async () => {
  const { world, flow } = await ready();
  const result = await update(world, flow);
  assert.strictEqual(result.status, "updated");
  assert.deepStrictEqual(story(world), [
    "GET /api/system/version @home",
    "GET site:manifest.json @home",
    "GET site:digiradio-v2-v1.3.0.bin @home",
    "GET /api/system/version @home",
    "POST /api/recovery/safe @home",
    "GET http://192.168.4.1/ @safeAp",
    `POST ${otaUrl} @safeAp`,
    "GET http://192.168.1.20/api/system/version @home",
  ]);
  sentAsContracted(world);
  neverConfirms(world);
});

// uses-cert: stamp GOLD 5B40-2F96-D0BE-D8D1
test("the person is told which network to join", async () => {
  const { flow } = await ready();
  const result = await flow.install();
  assert.strictEqual(result.message, "Collega il telefono alla rete Wi-Fi " +
    `${safeName} (password digiradio), poi torna qui e premi Continua.`);
});

// uses-cert: stamp GOLD BA08-CA44-32B5-EDAE
test("on trial: the countdown and the pending checks", async () => {
  const { world, flow } = await ready();
  const { message } = await update(world, flow);
  assert.match(message, /Aggiornata alla versione v1\.3\.0/);
  assert.match(message, /Mancano 55 minuti di ascolto \(5 su 60\)/);
  assert.match(message, /Controlli in attesa: tuner/);
});

// uses-cert: stamp GOLD 7B4C-9A7E-ECE8-6268
test("every no-cors request is a text/plain one", async () => {
  const { world, flow } = await ready();
  await update(world, flow);
  // uses-cert: stamp GOLD 4059-EE05-8857-69C1
  const silent = world.log.filter((e) => e.options.mode === "no-cors");
  assert.strictEqual(silent.length, 2);
  // uses-cert: stamp GOLD 08E4-1C04-8DD4-4BBC
  silent.forEach((entry) => assert.deepStrictEqual(entry.options.headers,
    { "Content-Type": "text/plain" }));
  // uses-cert: stamp GOLD 0BAE-FE21-2BFC-E74A
  assert.ok(world.log.filter((e) => e.url.startsWith("http://192.168.4.1"))
    // uses-cert: stamp GOLD ED4C-6F14-D8AC-3B65
    .every((e) => e.options.mode === "no-cors"));
});

// uses-cert: stamp GOLD AF92-079E-971A-4CFF
test("the probe fails: the page asks again and sends nothing", async () => {
  const { world, flow } = await ready();
  await flow.install();
  const first = await flow.resume();
  assert.strictEqual(first.status, "joinAp");
  assert.match(first.message, /Non trovo la radio.*DigiRadio-SAFE-A1B2/);
  assert.strictEqual(world.posts("/api/system/ota").length, 0);
  await world.sleep(10000);
  assert.strictEqual((await resume(world, flow)).status, "updated");
});

// uses-cert: stamp GOLD 26AD-8243-FAC8-BBEE
test("409 on safe stops: nothing else is sent", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD A290-58B4-E16B-40AB
  world.safeAnswer = () => json({}, 409);
  const result = await flow.install();
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, false);
  assert.strictEqual(world.posts("/api/system/ota").length, 0);
});

// uses-cert: stamp GOLD F682-3C12-CF9D-14B2
test("an error on safe can be retried", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD 1F35-8166-002F-EACF
  world.safeAnswer = () => json({}, 500);
  const result = await flow.install();
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
});

// uses-cert: stamp GOLD A891-5E2F-A75A-3EDA
test("lost safe answer: still the radio's network", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD B96F-8C21-1CD6-54BA
  world.safeAnswer = () => {
    world.reboot("safe");
    throw new TypeError("connection reset");
  };
  const result = await flow.install();
  assert.strictEqual(result.status, "joinAp");
  assert.match(result.message, /non compare.*ricarica/);
  await world.sleep(10000);
  assert.strictEqual((await resume(world, flow)).status, "updated");
  assert.strictEqual(world.posts("/api/recovery/safe").length, 1);
});

// uses-cert: stamp GOLD AA29-CB87-1745-009D
test("a lost POST is not sent again by itself", async () => {
  const { world, flow } = await ready();
  const deliver = world.otaAnswer;
  // uses-cert: stamp GOLD 43A1-64AC-AC23-7019
  world.otaAnswer = () => {
    throw new TypeError("connection reset");
  };
  const said = [];
  await flow.install();
  await world.sleep(10000);
  const first = await resume(world, flow, said);
  assert.strictEqual(first.status, "fallback");
  assert.match(said.join(" "), /L'invio si è interrotto/);
  assert.strictEqual(world.posts("/api/system/ota").length, 1);
  world.otaAnswer = deliver;
  assert.strictEqual((await resume(world, flow)).status, "updated");
  assert.strictEqual(world.posts("/api/system/ota").length, 2);
});

// uses-cert: stamp GOLD 68A8-36F6-6888-4651
test("stored, but the answer lost: found at home, one POST", async () => {
  const { world, flow } = await ready();
  const deliver = world.otaAnswer;
  // uses-cert: stamp GOLD 93F2-1866-D0E7-415E
  world.otaAnswer = () => {
    deliver();
    throw new TypeError("connection reset");
  };
  assert.strictEqual((await update(world, flow)).status, "updated");
  assert.strictEqual(world.posts("/api/system/ota").length, 1);
});

// uses-cert: stamp GOLD B58C-931A-8EC2-1F51
test("the radio comes back old: the fallback at once", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD B249-168D-94EA-2FE1
  world.otaAnswer = () => {
    world.reboot("production", "v1.2.0");
    return opaque();
  };
  const start = world.time;
  const result = await update(world, flow);
  assert.strictEqual(result.status, "fallback");
  assert.match(result.message, /versione v1\.2\.0/);
  assert.ok(world.time - start < 180000);
});

// uses-cert: stamp GOLD F048-C5F5-E234-2CEC
test("the radio does not come back: fallback after 180 s", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD E5B1-B0A2-66CA-53E1
  world.otaAnswer = () => opaque();
  const start = world.time;
  const result = await update(world, flow);
  assert.strictEqual(result.status, "fallback");
  assert.match(result.message, /non è tornata/);
  assert.ok(world.time - start >= 180000);
  assert.strictEqual(world.posts("/api/system/ota").length, 1);
});

const notSaved = "La rete di casa non è ancora salvata nell'immagine " +
  "sicura: l'aggiornamento non può partire. Lascia la radio accesa e " +
  "riprova tra qualche minuto.";
const tooLong = "Rete non copiabile nella sicura: nome o password troppo " +
  "lunghi o con caratteri non ammessi. L'aggiornamento non può partire.";

// The answer to install() when the radio says this of its safe image.
// uses-cert: stamp GOLD AEF6-9C17-4658-89D1
async function installWith(safeNetwork) {
  const { world, flow } = await ready();
  world.safeNetwork = safeNetwork;
  return { world, flow, result: await flow.install() };
}

// uses-cert: stamp GOLD 2E1C-8222-4293-3C17
test("a network not copied yet: the page stops, no POST", async () => {
  for (const reason of ["not_tried", "store_failed", "something_new"]) {
    const { world, result } = await installWith(
      { safe_network: "not_copied", safe_network_reason: reason });
    assert.strictEqual(result.status, "failed");
    assert.strictEqual(result.retry, true);
    assert.strictEqual(result.message, notSaved);
    // uses-cert: stamp GOLD 18E9-1C47-2596-A343
    assert.strictEqual(world.log.filter((e) => e.method === "POST").length,
      0);
  }
});

// uses-cert: stamp GOLD 3837-118F-1736-C79F
test("a network that can never be copied is said, no POST", async () => {
  for (const reason of
    ["ssid_too_long", "key_is_hex64", "value_not_copyable"]) {
    const { world, result } = await installWith(
      { safe_network: "not_copied", safe_network_reason: reason });
    assert.strictEqual(result.retry, false);
    assert.strictEqual(result.message, tooLong);
    // uses-cert: stamp GOLD 2497-BE76-AC43-8C25
    assert.strictEqual(world.log.filter((e) => e.method === "POST").length,
      0);
  }
});

// uses-cert: stamp GOLD 88E8-5DA4-5DFB-E0F0
test("a radio that says nothing of the copy is not moved", async () => {
  const { world, result } = await installWith({});
  assert.strictEqual(result.message, notSaved);
  assert.strictEqual(world.posts("/api/recovery/safe").length, 0);
});

// uses-cert: stamp GOLD DFD6-E564-C356-E571
test("copied later: the same page then goes on", async () => {
  const { world, flow } = await installWith(
    { safe_network: "not_copied", safe_network_reason: "not_tried" });
  world.safeNetwork = { safe_network: "copied" };

  assert.strictEqual((await flow.install()).status, "joinAp");
  assert.strictEqual(world.posts("/api/recovery/safe").length, 1);
});

test("a radio silent at the start of the install is not moved",
  // uses-cert: stamp GOLD B21F-F81A-D1D0-7534
  async () => {
    const { world, flow } = await ready();
    world.mode = "down";

    const result = await flow.install();

    assert.strictEqual(result.status, "failed");
    assert.strictEqual(result.retry, true);
    assert.match(result.message, /La radio non risponde/);
    assert.strictEqual(world.posts("/api/recovery/safe").length, 0);
  });
