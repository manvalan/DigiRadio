// uses-cert: stamp-file GOLD 3CE4-6A79-89E5-4EFA
// The radio page's way to the radio: one request at a time, an end for
// each, the radio's word on failure, and reads only while visible.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const { json, FakeRadio, FakeClock } = require("./radio_fakes.js");
const DR = require("./radio_load.js")();

// uses-cert: stamp GOLD 70A9-01EB-B1C0-7468
const apiOf = (radio) => new DR.RadioApi(radio.fetch, new DR.RequestQueue());

// uses-cert: stamp GOLD 4B7E-BC33-ACDE-7905
test("requests go one at a time, in order", async () => {
  const radio = new FakeRadio({
    // uses-cert: stamp GOLD F00C-E565-C9D8-554E
    "GET /api/health": () => json({ status: "ok" }),
    // uses-cert: stamp GOLD 604F-447E-7F00-695D
    "POST /api/tuner/seek": () => json({ frequency_khz: 101500 }),
  });
  const api = apiOf(radio);
  await Promise.all([api.get("/api/health"),
    api.post("/api/tuner/seek", { direction: "up" }),
    api.get("/api/health")]);
  assert.strictEqual(radio.mostOpen, 1);
  // uses-cert: stamp GOLD 7867-935E-8057-9D83
  assert.deepStrictEqual(radio.seen.map((request) => request.key),
    ["GET /api/health", "POST /api/tuner/seek", "GET /api/health"]);
  assert.deepStrictEqual(radio.seen[1].body, { direction: "up" });
});

// uses-cert: stamp GOLD A1A0-FE90-BCEB-2C2C
test("a failed request does not stop the queue", async () => {
  const queue = new DR.RequestQueue();
  // uses-cert: stamp GOLD F4E6-20D9-A7BB-D2CF
  const first = queue.run(() => Promise.reject(new Error("x")));
  // uses-cert: stamp GOLD E08D-0BC6-D198-6DAB
  const second = queue.run(() => Promise.resolve("next"));
  await assert.rejects(first);
  assert.strictEqual(await second, "next");
  assert.strictEqual(queue.pending(), 0);
});

// uses-cert: stamp GOLD BB23-2C9C-5E2B-B7E7
test("an error body gives the radio's word", async () => {
  const radio = new FakeRadio({
    // uses-cert: stamp GOLD 65C4-1A64-362A-FEFC
    "POST /api/tuner/play": () => json({ status: "error",
      reason: "analog_off" }, 503),
    // uses-cert: stamp GOLD 9802-D013-09D9-5583
    "GET /api/tuner/signal": () => json({ status: "error",
      reason: "not_composed" }, 503),
    // uses-cert: stamp GOLD 5015-460F-7B99-AF35
    "GET /api/legacy": () => json({ error: "busy" }, 409),
  });
  const api = apiOf(radio);
  const play = await api.post("/api/tuner/play", {});
  assert.deepStrictEqual([play.ok, play.status, play.reason],
    [false, 503, "analog_off"]);
  assert.strictEqual(DR.isUnavailable(play), false);
  assert.strictEqual(DR.isUnavailable(await api.get("/api/tuner/signal")),
    true);
  assert.strictEqual((await api.get("/api/legacy")).reason, "busy");
});

// uses-cert: stamp GOLD E4CD-0B91-74FD-2712
test("the code in error wins over its detail in reason", async () => {
  const radio = new FakeRadio({
    // uses-cert: stamp GOLD 6335-D8E3-885F-493E
    "POST /api/audio/mixer": () => json({ error: "sound_held",
      reason: "stopping" }, 409),
  });
  const held = await apiOf(radio).post("/api/audio/mixer", {});
  assert.deepStrictEqual([held.status, held.reason], [409, "sound_held"]);
  assert.strictEqual(DR.reasonOf(held), DR.reasonText.sound_held);
});

// uses-cert: stamp GOLD ACC7-7C41-EDE0-A974
test("a Bluetooth module not booted has its own sentence", async () => {
  const radio = new FakeRadio({
    // uses-cert: stamp GOLD 27A1-2C74-FB71-FA3E
    "POST /api/bluetooth/disconnect": () => json({ status: "error",
      reason: "not_booted" }, 409),
  });
  const refused = await apiOf(radio).post("/api/bluetooth/disconnect", {});
  assert.deepStrictEqual([refused.status, refused.reason],
    [409, "not_booted"]);
  assert.strictEqual(DR.reasonOf(refused), DR.reasonText.not_booted);
  assert.notStrictEqual(DR.reasonOf(refused), DR.unknownReason);
});

// uses-cert: stamp GOLD 802B-D739-415D-584B
test("without error the code is in reason", async () => {
  const radio = new FakeRadio({
    // uses-cert: stamp GOLD 4090-FEC1-A36B-B273
    "POST /api/bt/connect": () => json({ status: "error",
      reason: "at_timeout" }, 504),
  });
  const answer = await apiOf(radio).post("/api/bt/connect", {});
  assert.deepStrictEqual([answer.status, answer.reason],
    [504, "at_timeout"]);
});

// uses-cert: stamp GOLD D9C7-50DC-5B96-9B46
test("a body past the reply limit is refused", async () => {
  const big = "x".repeat(DR.radioLimits.replyBytes + 1);
  const radio = new FakeRadio({
    // uses-cert: stamp GOLD E7D8-9FD8-30D5-C8E4
    "GET /api/health": () => new Response(big, { status: 200 }),
  });
  const answer = await apiOf(radio).get("/api/health");
  assert.deepStrictEqual([answer.ok, answer.reason],
    [false, "reply_too_large"]);
  assert.strictEqual(DR.reasonOf(answer),
    DR.reasonText.reply_too_large);
});

// uses-cert: stamp GOLD 4D72-EAB8-CB22-26FE
test("a body that is not JSON is an invalid reply", async () => {
  const radio = new FakeRadio({
    // uses-cert: stamp GOLD 56DA-9752-EC99-E2AF
    "GET /api/health": () => new Response("<html>", { status: 200 }),
  });
  const answer = await apiOf(radio).get("/api/health");
  assert.deepStrictEqual([answer.ok, answer.reason],
    [false, "invalid_reply"]);
});

// uses-cert: stamp GOLD 5C20-3AC4-D1E8-5CE5
test("no answer and an abort are unreachable", async () => {
  // uses-cert: stamp GOLD 4114-3AA3-B63B-574E
  const api = new DR.RadioApi(() => Promise.reject(new TypeError("net")),
    new DR.RequestQueue());
  const answer = await api.get("/api/health");
  assert.deepStrictEqual([answer.ok, answer.status, answer.reason],
    [false, 0, "unreachable"]);
});

// uses-cert: stamp GOLD C06E-FFDE-CD3F-802A
test("a request that never ends is aborted after its time", async () => {
  // uses-cert: stamp GOLD 61FB-6908-947B-09B0
  // uses-cert: stamp GOLD FA0F-66F8-9B6D-B268
  const hang = (url, options) => new Promise((resolve, reject) => {
    // uses-cert: stamp GOLD 41BF-68F9-F1FA-FDC7
    options.signal.addEventListener("abort", () => reject(new Error("a")));
  });
  const api = new DR.RadioApi(hang, new DR.RequestQueue());
  const answer = await api.call({ method: "GET", path: "/x",
    timeoutMs: 5 });
  assert.strictEqual(answer.reason, "unreachable");
});

// uses-cert: stamp GOLD DD90-ECBA-7AE7-FB6A
test("a read sends no body, a command sends JSON", async () => {
  const options = [];
  // uses-cert: stamp GOLD DA31-A0B4-3CD1-7B66
  const spy = (url, given) => {
    options.push(given);
    return Promise.resolve(json({}));
  };
  const api = new DR.RadioApi(spy, new DR.RequestQueue());
  await api.get("/api/health");
  await api.post("/api/analog/off", {});
  await api.put("/api/audio/profile", { a: 1 });
  await api.remove("/api/bluetooth/speaker");
  // uses-cert: stamp GOLD E1A4-D8B1-4F05-4C7B
  assert.deepStrictEqual(options.map((given) => given.method),
    ["GET", "POST", "PUT", "DELETE"]);
  assert.strictEqual(options[0].body, undefined);
  assert.strictEqual(options[1].body, "{}");
  assert.strictEqual(options[1].headers["Content-Type"], "application/json");
  assert.strictEqual(options[3].body, undefined);
});

// uses-cert: stamp GOLD 3846-69F2-824F-63B4
test("only declared features show their part", () => {
  const parts = DR.partsOf(DR.featureSet({ features:
    ["tuner", "stations", "speaker", 7] }));
  assert.deepStrictEqual([parts.listen, parts.stations, parts.speaker,
    parts.outputs, parts.timer, parts.sound], [true, true, true, false,
    false, false]);
  assert.strictEqual(DR.featureSet(null).size, 0);
  assert.strictEqual(DR.featureSet({ features: "tuner" }).size, 0);
});

// A poller with one read every 3 s, counting its reads.
// uses-cert: stamp GOLD 9154-3464-46E1-12B1
const counted = () => {
  const clock = new FakeClock();
  const poller = new DR.Poller(clock);
  const count = { reads: 0 };
  // uses-cert: stamp GOLD 13BF-4CB2-D529-1B4C
  poller.every(3000, async () => {
    count.reads += 1;
  });
  return { clock, poller, count };
};

// uses-cert: stamp GOLD D2BA-9B7A-2959-6A27
test("reads run now, then at their period; a stop ends them", async () => {
  const { clock, poller, count } = counted();
  poller.start();
  poller.start();
  await clock.fireAll();
  assert.strictEqual(count.reads, 1);
  assert.strictEqual([...clock.timers.values()][0].delayMs, 3000);
  poller.stop();
  assert.strictEqual(clock.timers.size, 0);
});

// uses-cert: stamp GOLD E3FB-6D91-C42B-8470
test("no read runs while a long operation holds them", async () => {
  const { clock, poller, count } = counted();
  poller.start();
  await clock.fireAll();
  let release;
  // uses-cert: stamp GOLD 64FA-BB1C-D7AA-0A87
  // uses-cert: stamp GOLD 588D-7F2E-EA51-1875
  const held = poller.during(() => new Promise((resolve) => {
    release = resolve;
  }));
  await clock.fireAll();
  assert.strictEqual(count.reads, 1);
  release("done");
  assert.strictEqual(await held, "done");
  await clock.fireAll();
  assert.strictEqual(count.reads, 2);
});

// uses-cert: stamp GOLD 28E8-51C4-9301-1235
test("a read that ends after a restart schedules nothing more", async () => {
  const clock = new FakeClock();
  const poller = new DR.Poller(clock);
  let finish;
  // uses-cert: stamp GOLD B0AC-486A-EC84-A2A0
  // uses-cert: stamp GOLD 174A-F255-530B-4DBC
  poller.every(3000, () => new Promise((resolve) => {
    finish = resolve;
  }));
  poller.start();
  const firing = clock.fireAll();
  poller.stop();
  poller.start();
  finish();
  await firing;
  assert.strictEqual(clock.timers.size, 1);
});
