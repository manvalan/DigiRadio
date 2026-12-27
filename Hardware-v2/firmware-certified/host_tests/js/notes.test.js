// uses-cert: stamp-file GOLD 28DA-08DB-0EC9-0DF7
// The notes the update page shows: the whole ones of the site when their
// sha matches, the summary of the manifest otherwise.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const { DR, atIp } = require("./steps.js");
const { sha, makeImage, makeManifest } = require("./fixtures.js");
const { FakeWorld, site } = require("./fake_world.js");

const whole = "Tutte le note della versione.\nSeconda riga.";
const notesUrl = `${site}note-v1.3.0.txt`;

// The notes shown when the manifest names a file, served as given.
// uses-cert: stamp GOLD AC6C-686A-B1FA-CF68
async function shownNotes(changes, served = whole) {
  const image = makeImage();
  const world = new FakeWorld({ image, manifest: makeManifest(image,
    { notes_url: notesUrl, notes_sha256: sha(Buffer.from(whole)),
      ...changes }) });
  world.siteFiles[notesUrl] = served;
  const result = await new DR.UpdateFlow(world.deps()).start(atIp);
  return { result, world };
}

// uses-cert: stamp GOLD 132C-949D-32D6-D681
test("the whole notes are shown when their sha matches", async () => {
  const { result } = await shownNotes({});
  assert.strictEqual(result.status, "available");
  assert.strictEqual(result.manifest.notes, whole);
});

// uses-cert: stamp GOLD A512-DFCB-7E8A-61F3
test("another sha, or notes too large, show the summary", async () => {
  const large = "n".repeat(DR.limits.notesFileBytes + 1);
  for (const [changes, served] of [[{}, `${whole}!`],
    [{ notes_sha256: sha(Buffer.from(large)) }, large],
    [{ notes_sha256: "zz" }, whole]]) {
    const { result } = await shownNotes(changes, served);
    assert.strictEqual(result.status, "available");
    assert.strictEqual(result.manifest.notes, "Correzioni varie.");
  }
});

// uses-cert: stamp GOLD EB96-3076-5006-782C
test("notes from another site, or with no sha, are never read", async () => {
  const other = "https://example.org/firmware/v2/note.txt";
  for (const [changes, url] of [[{ notes_url: other }, other],
    [{ notes_sha256: "zz" }, notesUrl]]) {
    const { result, world } = await shownNotes(changes);
    assert.strictEqual(result.manifest.notes, "Correzioni varie.");
    // uses-cert: stamp GOLD 3573-A7AC-9883-4F17
    assert.ok(world.log.every((entry) => entry.url !== url));
  }
});

// uses-cert: stamp GOLD EA1D-ADA1-F091-2BB3
test("an unreachable notes file stops nothing", async () => {
  const image = makeImage();
  const world = new FakeWorld({ image, manifest: makeManifest(image,
    { notes_url: notesUrl, notes_sha256: sha(Buffer.from(whole)) }) });
  world.siteFiles[notesUrl] = null;
  const original = world.atSite.bind(world);
  // uses-cert: stamp GOLD D346-F1FD-D399-B797
  world.atSite = (url) => {
    if (url === notesUrl) {
      throw new TypeError("network error");
    }
    return original(url);
  };
  const result = await new DR.UpdateFlow(world.deps()).start(atIp);
  assert.strictEqual(result.status, "available");
  assert.strictEqual(result.manifest.notes, "Correzioni varie.");
});

test("without notes_url the summary is shown and nothing more is read",
  // uses-cert: stamp GOLD 70C9-9B28-E5A0-441F
  async () => {
    const world = new FakeWorld();
    const result = await new DR.UpdateFlow(world.deps()).start(atIp);
    assert.strictEqual(result.manifest.notes, "Correzioni varie.");
    // uses-cert: stamp GOLD 79B8-D790-B8C5-790A
    assert.strictEqual(world.log.filter((entry) =>
      entry.url.startsWith(site)).length, 1);
  });
