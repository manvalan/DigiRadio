// uses-cert: stamp-file GOLD 7C84-F875-1C85-1D6F
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const DR = require("./load.js")();
const { makeImage, makeManifest } = require("./fixtures.js");
const { FakeWorld, json, site } = require("./fake_world.js");

const atIp = { hostname: "192.168.1.20", port: "" };

// uses-cert: stamp GOLD 63CE-F900-483C-ECEB
async function ready(options) {
  const world = new FakeWorld(options);
  const flow = new DR.UpdateFlow(world.deps());
  assert.strictEqual((await flow.start(atIp)).status, "available");
  await flow.download();
  return { world, flow };
}

// The log without the repeated polls: one line per change.
// uses-cert: stamp GOLD 8669-E236-738D-8D5D
function story(world) {
  // uses-cert: stamp GOLD C330-C2CD-E766-AF09
  const lines = world.log.map((entry) =>
    `${entry.method} ${entry.url.replace(site, "site:")} @${entry.mode}`);
  // uses-cert: stamp GOLD 377F-491E-A1F5-6105
  return lines.filter((line, index) => line !== lines[index - 1]);
}

// uses-cert: stamp GOLD CF11-9134-51CB-35D6
const neverConfirms = (world) => assert.ok(!world.log.some(
  // uses-cert: stamp GOLD 44BC-D881-901E-7478
  (entry) => /confirm|reboot|suite/.test(entry.url)));

// uses-cert: stamp GOLD 1D64-E948-B8B3-D327
function sentAsContracted(world) {
  const [safe] = world.posts("/api/recovery/safe");
  assert.strictEqual(safe.options.body, "{}");
  assert.strictEqual(safe.options.headers["Content-Type"],
    "application/json");
  const [ota] = world.posts("/api/system/ota");
  assert.ok(ota.options.body instanceof ArrayBuffer);
  assert.deepStrictEqual(new Uint8Array(ota.options.body), world.image);
}

// uses-cert: stamp GOLD D0EF-BA14-14C5-8E6F
test("happy path: version, manifest, bin, safe, poll, ota, poll", async () => {
  const { world, flow } = await ready();
  const result = await flow.install();
  assert.strictEqual(result.status, "updated");
  assert.match(result.message,
    /Aggiornata alla versione v1\.3\.0\. Resta in prova/);
  // uses-cert: stamp GOLD 930C-50A4-5DC7-7B76
  assert.deepStrictEqual(story(world).filter((line) => !/@down/.test(line)), [
    "GET /api/system/version @production",
    "GET site:manifest.json @production",
    "GET site:digiradio-v2-v1.3.0.bin @production",
    "GET /api/system/version @production",
    "POST /api/recovery/safe @production",
    "GET /api/system/version @safe",
    "GET / @safe",
    "GET /api/system/version @safe",
    "GET / @safe",
    "POST /api/system/ota @safe",
    "GET /api/system/version @production",
  ]);
  sentAsContracted(world);
  neverConfirms(world);
});

// uses-cert: stamp GOLD B449-ACEE-8F9D-BE2D
test("the site is asked with cors and no redirect", async () => {
  const { world } = await ready();
  // uses-cert: stamp GOLD A055-48EB-C8FA-817B
  // uses-cert: stamp GOLD 6D07-7C58-DEE5-33BC
  world.log.filter((entry) => entry.url.startsWith(site)).forEach((entry) => {
    assert.strictEqual(entry.options.mode, "cors");
    assert.strictEqual(entry.options.redirect, "error");
  });
});

// uses-cert: stamp GOLD 1034-B0F3-959A-F4ED
test("a .local name moves the page to the address first", async () => {
  const world = new FakeWorld();
  const flow = new DR.UpdateFlow(world.deps());
  const result = await flow.start(
    { hostname: "igiradio-a1b2c3.local", port: "" });
  assert.deepStrictEqual(result,
    { status: "redirect", url: "http://192.168.1.20/update" });
  assert.strictEqual(world.log.length, 1);
});

// uses-cert: stamp GOLD 9660-3A18-C0CD-AB9C
test("not newer, older and unrecognised versions stop", async () => {
  for (const [running, pattern] of [["v1.3.0", /già aggiornata/],
    ["v2.0.0", /più vecchia/], ["9709c886", /non riconosciuta/]]) {
    const world = new FakeWorld({ running });
    const flow = new DR.UpdateFlow(world.deps());
    const result = await flow.start(atIp);
    assert.strictEqual(result.status, "stop");
    assert.match(result.message, pattern);
    await assert.rejects(flow.download(), DR.UpdateError);
    // uses-cert: stamp GOLD 9F76-E796-C597-C9C8
    assert.ok(!world.log.some((entry) => entry.url.endsWith(".bin")));
  }
});

// uses-cert: stamp GOLD 015C-0174-F1F8-4EB3
test("a foreign image is refused before any POST", async () => {
  const image = makeImage({ project: "digiradio_v2" });
  const world = new FakeWorld({ image });
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  await assert.rejects(flow.download(), /non è per questa radio/);
  await assert.rejects(flow.install(), DR.UpdateError);
  // uses-cert: stamp GOLD 4986-9765-C4D8-5948
  assert.strictEqual(world.log.filter((e) => e.method === "POST").length, 0);
});

// uses-cert: stamp GOLD 22E9-8A01-23C2-D148
test("a download longer than announced is cut", async () => {
  const image = makeImage();
  const manifest = makeManifest(image, { size: 1000 });
  const world = new FakeWorld({ image, manifest });
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  await assert.rejects(flow.download(), /troppo grande/);
});

// uses-cert: stamp GOLD B22A-4026-F07A-587C
test("download reports progress up to the size", async () => {
  const world = new FakeWorld();
  const flow = new DR.UpdateFlow(world.deps());
  await flow.start(atIp);
  const seen = [];
  // uses-cert: stamp GOLD 15BB-88A3-A5FF-8F3B
  await flow.download((done, total) => seen.push([done, total]));
  assert.deepStrictEqual(seen.at(-1),
    [world.image.length, world.image.length]);
});

// uses-cert: stamp GOLD D22E-2CEC-010B-A5DA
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

// uses-cert: stamp GOLD A447-CB20-E03D-F10D
test("409 on safe stops: nothing else is sent", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD 13D4-FFA9-F931-2278
  world.safeAnswer = () => json({}, 409);
  const result = await flow.install();
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, false);
  assert.strictEqual(world.posts("/api/system/ota").length, 0);
});

// uses-cert: stamp GOLD 77CF-7594-0476-89C2
test("lost safe answer: wait for the safe page, one POST", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD 7ED1-C688-00FC-5721
  world.safeAnswer = () => {
    world.reboot("safe");
    throw new TypeError("connection reset");
  };
  assert.strictEqual((await flow.install()).status, "updated");
  assert.strictEqual(world.posts("/api/recovery/safe").length, 1);
});

// uses-cert: stamp GOLD D526-A963-3BDE-E456
test("the safe image never shows: nothing is delivered", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD 1849-C481-EB00-A3BA
  world.safeAnswer = () => {
    world.mode = "down";
    return json({});
  };
  const result = await flow.install();
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
  assert.ok(world.time >= 120000);
  assert.strictEqual(world.posts("/api/system/ota").length, 0);
});

// uses-cert: stamp GOLD 4D88-BFC2-0E59-0A32
test("interrupted delivery: not re-sent until asked, then done", async () => {
  const { world, flow } = await ready();
  const deliver = world.otaAnswer;
  // uses-cert: stamp GOLD 0300-5A51-22EF-15DE
  world.otaAnswer = () => {
    throw new TypeError("connection reset");
  };
  const first = await flow.install();
  assert.strictEqual(first.status, "failed");
  assert.strictEqual(first.retry, true);
  assert.match(first.message, /non ha ricevuto/);
  assert.strictEqual(world.posts("/api/system/ota").length, 1);
  world.otaAnswer = deliver;
  assert.strictEqual((await flow.install()).status, "updated");
  assert.strictEqual(world.posts("/api/system/ota").length, 2);
  assert.strictEqual(world.posts("/api/recovery/safe").length, 1);
});

// uses-cert: stamp GOLD 3610-A70E-AD3C-4FF5
test("lost answer after storing: no second POST", async () => {
  const { world, flow } = await ready();
  const deliver = world.otaAnswer;
  // uses-cert: stamp GOLD C42A-0A64-C70D-EA70
  world.otaAnswer = () => {
    deliver();
    throw new TypeError("connection reset");
  };
  assert.strictEqual((await flow.install()).status, "updated");
  assert.strictEqual(world.posts("/api/system/ota").length, 1);
  neverConfirms(world);
});

// uses-cert: stamp GOLD 7E5D-C6D7-13F0-35E0
test("400 from the safe image: shown, and a retry delivers", async () => {
  const { world, flow } = await ready();
  const deliver = world.otaAnswer;
  // uses-cert: stamp GOLD 946E-EA89-168B-7271
  world.otaAnswer = () => json({ error: "image" }, 400);
  const first = await flow.install();
  assert.match(first.message, /rifiutato.*image/);
  assert.strictEqual(first.retry, true);
  world.otaAnswer = deliver;
  assert.strictEqual((await flow.install()).status, "updated");
});

// uses-cert: stamp GOLD 5247-8254-F501-0D3B
test("the radio comes back with the old version", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD 5A4F-413A-05EE-3634
  world.otaAnswer = () => {
    world.reboot("production", "v1.2.0");
    return json({ status: "stored" });
  };
  const result = await flow.install();
  assert.strictEqual(result.status, "failed");
  assert.match(result.message, /versione v1\.2\.0/);
});

// uses-cert: stamp GOLD 71C3-1D47-1331-B5F9
test("the radio never comes back", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD DB3A-2545-15ED-5DD6
  world.otaAnswer = () => {
    world.mode = "down";
    return json({ status: "stored" });
  };
  const result = await flow.install();
  assert.strictEqual(result.status, "failed");
  assert.strictEqual(result.retry, true);
  assert.ok(world.time >= 180000);
});

// uses-cert: stamp GOLD A8DE-72C5-54CF-9465
test("a stored image that does not start leaves the safe one", async () => {
  const { world, flow } = await ready();
  // uses-cert: stamp GOLD BCFC-7D70-19F7-4B51
  world.otaAnswer = () => {
    world.reboot("safe");
    return json({ status: "stored" });
  };
  const result = await flow.install();
  assert.match(result.message, /non è partita/);
  assert.strictEqual(result.retry, true);
});

// uses-cert: stamp GOLD 288D-2F20-9429-6815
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
          // uses-cert: stamp GOLD A094-CCB7-BC75-D70F
          () => controller.error(new Error("aborted")));
      },
    }));
  };
  const flow = new DR.UpdateFlow({ ...world.deps(), fetch: silent });
  await flow.start(atIp);
  await assert.rejects(flow.download(), /sito/);
  DR.times = whole;
});
