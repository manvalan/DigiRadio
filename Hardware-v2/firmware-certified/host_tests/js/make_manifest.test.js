// uses-cert: stamp-file GOLD 47DD-7EE7-CA8D-2D0C
// The release tool: the manifest it writes from a .bin.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const { spawnSync } = require("node:child_process");
const DR = require("./load.js")();
const { sha, seal, digestOf, makeImage, makeManifest } =
  require("./fixtures.js");

const tool = path.join(__dirname, "../../tools/release/make_manifest.js");
const base = "https://digiradio.michelebigi.it/firmware/v2/";

// The manifests the tool may write in the folder; null for one not written.
// uses-cert: stamp GOLD 102E-A9A4-E0D4-412D
function outputsOf(folder) {
  // uses-cert: stamp GOLD EFBB-EF52-3AB9-2667
  const read = (name) => {
    const file = path.join(folder, name);
    return fs.existsSync(file) ? fs.readFileSync(file, "utf8") : null;
  };
  return { text: read("manifest.json"), trial: read("prova/manifest.json"),
    withdrawal: read("ritiro/manifest.json") };
}

// Runs the tool on the image, in a directory of its own.
// Other files are written next to it, and "@name" in extra is their path.
// The result holds the manifest written next to the image (text), the one
// of the trial (trial), the copy kept to withdraw (withdrawal) and stdout.
// uses-cert: stamp GOLD 4454-2461-92D9-7B3F
function release(image,
  { version = "v1.3.0", url = base, extra = [], files = {},
    notes = "Più stabile." } = {}) {
  const folder = fs.mkdtempSync(path.join(os.tmpdir(), "release-"));
  const bin = path.join(folder, "digiradio-v2-v1.3.0.bin");
  fs.writeFileSync(bin, image);
  // uses-cert: stamp GOLD D288-9ED1-D4EA-C233
  Object.entries(files).forEach(([name, bytes]) => {
    fs.mkdirSync(path.dirname(path.join(folder, name)), { recursive: true });
    fs.writeFileSync(path.join(folder, name), bytes);
  });
  // uses-cert: stamp GOLD AC11-F337-B773-60F2
  const args = extra.map((value) =>
    value.startsWith("@") ? path.join(folder, value.slice(1)) : value);
  const run = spawnSync(process.execPath,
    [tool, bin, version, notes, url, ...args],
    { encoding: "utf8" });
  const result = { status: run.status, errors: run.stderr, out: run.stdout,
    ...outputsOf(folder) };
  fs.rmSync(folder, { recursive: true });
  return result;
}

// uses-cert: stamp GOLD F21D-E1DA-1CEA-1E09
const refused = (run, pattern) => {
  assert.strictEqual(run.status, 1);
  assert.match(run.errors, pattern);
  assert.strictEqual(run.text, null);
  assert.strictEqual(run.trial, null);
};

// uses-cert: stamp GOLD 1EC4-57C6-1187-18F7
test("the manifest of an image", () => {
  const image = makeImage();
  const run = release(image);
  assert.strictEqual(run.status, 0, run.errors);
  assert.deepStrictEqual(JSON.parse(run.text), {
    schema: 1,
    board: "digiradio-v2",
    project: "digiradio_certified",
    version: "v1.3.0",
    size: image.length,
    sha256: sha(image),
    url: `${base}digiradio-v2-v1.3.0.bin`,
    notes: "Più stabile.",
    approved: [digestOf(image)],
  });
});

// uses-cert: stamp GOLD 3E11-DC0F-F3EB-5C1B
test("the page takes the manifest and the image", () => {
  const image = makeImage();
  const manifest = DR.parseManifest(
    new TextEncoder().encode(release(image).text));
  assert.strictEqual(DR.checkImage(image, manifest,
    { sha256: "0".repeat(64) }), digestOf(image));
});

// uses-cert: stamp GOLD 0F26-E485-0FA5-961C
test("data after the appended digest", () => {
  const image = new Uint8Array(4112);
  image.set(makeImage());
  refused(release(image), /altri dati/);
});

// uses-cert: stamp GOLD CA49-63F0-9D41-C547
test("an image without hash_appended", () => {
  const image = makeImage();
  image[23] = 0;
  refused(release(seal(image)), /non ha l'impronta/);
});

// uses-cert: stamp GOLD 5194-8354-A0EF-E80C
test("an image of another project, or no image at all", () => {
  refused(release(makeImage({ project: "digiradio_v2" })), /progetto/);
  refused(release(new Uint8Array(4096)), /non è un firmware/);
});

// uses-cert: stamp GOLD 1CA4-E95E-6E33-9A92
test("a version that is not the one in the image", () => {
  refused(release(makeImage(), { version: "v1.4.0" }), /versione/);
});

// uses-cert: stamp GOLD 72A4-C26C-424D-C341
test("an address the radio would not read", () => {
  refused(release(makeImage(), { url: "https://example.org/v2/" }),
    /non sono valide/);
  refused(release(makeImage(), { url: `${base}sub` }), /finire con/);
});

// uses-cert: stamp GOLD 4670-B696-A8CC-CC63
test("a missing argument", () => {
  const run = spawnSync(process.execPath, [tool], { encoding: "utf8" });
  assert.strictEqual(run.status, 1);
  assert.match(run.stderr, /Uso:/);
});

// Runs the tool with --released and the given reference.
// A release is always made over the manifest on the site: here one of an
// older image, released by nobody.
// uses-cert: stamp GOLD CD99-8ACD-74DF-655F
const releaseWith = (image, reference, version = "v1.3.0") => release(image, {
  version, extra: ["--released", reference, "--previous", "@site.json"],
  files: { "site.json": JSON.stringify(makeManifest(
    makeImage({ version: "v1.2.0", size: 4160 }), { version: "v1.2.0" })) },
});

// uses-cert: stamp GOLD FFE9-37DF-4A48-DF3F
test("a manifest without --released releases nothing", () => {
  const manifest = JSON.parse(release(makeImage()).text);
  assert.strictEqual(manifest.released, undefined);
  assert.strictEqual(manifest.released_by, undefined);
});

// uses-cert: stamp GOLD 675D-7CE7-87BF-ED5C
test("a released image is listed with the reference to the yes", () => {
  const image = makeImage();
  const run = releaseWith(image, "Michele, 25/12 10:00 UTC");
  assert.strictEqual(run.status, 0, run.errors);
  const manifest = JSON.parse(run.text);
  assert.deepStrictEqual(manifest.released, [digestOf(image)]);
  assert.strictEqual(manifest.released_by, "Michele, 25/12 10:00 UTC");
});

// uses-cert: stamp GOLD BB8E-3DB0-C268-FBEB
test("the page still takes a released manifest", () => {
  const image = makeImage();
  const manifest = DR.parseManifest(new TextEncoder().encode(
    releaseWith(image, "Michele").text));
  assert.strictEqual(manifest.approved[0], digestOf(image));
});

// uses-cert: stamp GOLD CE44-192C-3F44-16EE
test("a test version is never released", () => {
  refused(releaseWith(makeImage({ version: "v1.3.0-sim" }), "Michele",
    "v1.3.0-sim"), /di prova/);
});

// uses-cert: stamp GOLD E96C-824A-215B-5A56
test("a release without the reference is refused", () => {
  refused(releaseWith(makeImage(), " "), /riferimento/);
});

// uses-cert: stamp GOLD E8FB-2E6F-5F2B-D916
test("a flag other than --released is refused", () => {
  refused(release(makeImage(), { extra: ["--approved", "x"] }), /Uso/);
});

// The recovery image of the tests, and the entry it gives.
// uses-cert: stamp GOLD 453D-0086-C1DA-556F
const recoveryImage = () =>
  makeImage({ project: "digiradio_safe", version: "v1.0.0-safe" });
const safeName = "digiradio-v2-safe-v1.0.0.bin";
// uses-cert: stamp GOLD 8303-22C1-DFBE-7C6B
const withRecovery = (image, extra = []) => release(makeImage(), {
  files: { [safeName]: image },
  extra: ["--recovery", `@${safeName}`, "v1.0.0-safe", ...extra],
});

// uses-cert: stamp GOLD 9A86-F0C2-58AB-A87E
test("the recovery image is listed under recovery", () => {
  const image = recoveryImage();
  const run = withRecovery(image);
  assert.strictEqual(run.status, 0, run.errors);
  assert.deepStrictEqual(JSON.parse(run.text).recovery, {
    version: "v1.0.0-safe",
    url: `${base}${safeName}`,
    size: image.length,
    sha256: sha(image),
    approved: [digestOf(image)],
  });
});

// uses-cert: stamp GOLD F9FC-854E-066D-5719
test("the page still takes a manifest with recovery", () => {
  const manifest = DR.parseManifest(
    new TextEncoder().encode(withRecovery(recoveryImage()).text));
  assert.strictEqual(manifest.version, "v1.3.0");
});

// uses-cert: stamp GOLD 9245-416D-8AA8-190A
test("without --recovery the published entry is copied", () => {
  const published = JSON.parse(withRecovery(recoveryImage()).text);
  const run = release(makeImage(), {
    files: { "published.json": JSON.stringify(published) },
    extra: ["--previous", "@published.json"],
  });
  assert.strictEqual(run.status, 0, run.errors);
  assert.deepStrictEqual(JSON.parse(run.text).recovery, published.recovery);
});

// uses-cert: stamp GOLD D2EC-DCC2-BA46-1F35
test("a previous manifest without recovery adds none", () => {
  const run = release(makeImage(), {
    files: { "published.json": release(makeImage()).text },
    extra: ["--previous", "@published.json"],
  });
  assert.strictEqual(JSON.parse(run.text).recovery, undefined);
});

// uses-cert: stamp GOLD FB3B-9CE2-7599-C6F1
test("a recovery outside the firmware folder or too large is refused", () => {
  const published = JSON.parse(withRecovery(recoveryImage()).text);
  for (const change of [{ url: "https://example.org/safe.bin" },
    { url: `${base.replace("/v2/", "/v1/")}safe.bin` },
    { size: DR.limits.imageBytes + 1 }]) {
    refused(release(makeImage(), {
      files: { "published.json": JSON.stringify(
        { ...published, recovery: { ...published.recovery, ...change } }) },
      extra: ["--previous", "@published.json"],
    }), /recupero/i);
  }
});

// uses-cert: stamp GOLD 33EC-F73D-83E8-0998
test("a recovery of another version, or a folder of another site", () => {
  refused(release(makeImage(), {
    files: { [safeName]: recoveryImage() },
    extra: ["--recovery", `@${safeName}`, "v1.0.1-safe"],
  }), /versione nel recupero/);
  refused(release(makeImage(), {
    url: "https://digiradio.michelebigi.it/firmware/v3/",
    files: { [safeName]: recoveryImage() },
    extra: ["--recovery", `@${safeName}`, "v1.0.0-safe"],
  }), /recupero/i);
});

// uses-cert: stamp GOLD B782-435E-F4D6-8557
test("a flag given twice or without its value is refused", () => {
  refused(release(makeImage(),
    { extra: ["--released", "a", "--released", "b"] }), /Uso/);
  refused(release(makeImage(), { extra: ["--released", "Michele"] }),
    /--released vuole --previous/);
  refused(release(makeImage(), { extra: ["--recovery", "x"] }), /Uso/);
});

// The manifest on the site before this release: an older image, released.
const older = makeImage({ version: "v1.2.0", size: 4160 });
// uses-cert: stamp GOLD C627-D0CD-C06A-646A
const publishedText = (changes = {}) => `${JSON.stringify(makeManifest(older,
  { version: "v1.2.0", released: [digestOf(older)], released_by: "Michele",
    ...changes }), null, 2)}\n`;
// Runs the tool with --previous on that manifest, and the extra flags.
// uses-cert: stamp GOLD D32F-E377-23A1-3B7C
const afterPublished = (image, extra = [], changes = {}) => release(image, {
  files: { "published.json": publishedText(changes) },
  extra: ["--previous", "@published.json", ...extra],
});
// Digests other than the image's, as many as asked.
// uses-cert: stamp GOLD AF87-5167-CF5F-5622
const otherDigests = (count) => Array.from({ length: count },
  // uses-cert: stamp GOLD 0FF3-901A-FF3D-3180
  (_, index) => index.toString(16).padStart(64, "f"));

// uses-cert: stamp GOLD FDED-CE3D-806F-C3C8
test("the previous approved are kept after the new one", () => {
  const image = makeImage();
  const run = afterPublished(image);
  assert.strictEqual(run.status, 0, run.errors);
  assert.deepStrictEqual(JSON.parse(run.text).approved,
    [digestOf(image), digestOf(older)]);
});

// uses-cert: stamp GOLD 553B-EE63-1C40-3658
test("at most 16 approved: the oldest are dropped and named", () => {
  const image = makeImage();
  const previous = otherDigests(DR.limits.approvedEntries);
  const run = afterPublished(image, [], { approved: previous, released: [] });
  assert.strictEqual(run.status, 0, run.errors);
  assert.deepStrictEqual(JSON.parse(run.text).approved,
    [digestOf(image), ...previous.slice(0, -1)]);
  assert.match(run.out, new RegExp(previous.at(-1)));
});

// uses-cert: stamp GOLD 4ECB-21E3-54C9-541D
test("an image already approved is not listed twice", () => {
  const image = makeImage();
  const run = afterPublished(image, [],
    { approved: [digestOf(image), digestOf(older)] });
  assert.deepStrictEqual(JSON.parse(run.text).approved,
    [digestOf(image), digestOf(older)]);
});

// uses-cert: stamp GOLD 2580-F5CD-8A48-F68A
test("a release keeps the previous released that stay approved", () => {
  const image = makeImage();
  const run = afterPublished(image, ["--released", "Michele, 26/12"]);
  assert.strictEqual(run.status, 0, run.errors);
  assert.deepStrictEqual(JSON.parse(run.text).released,
    [digestOf(image), digestOf(older)]);
  assert.strictEqual(JSON.parse(afterPublished(image).text).released,
    undefined);
});

test("a released digest dropped from approved is dropped from released",
  // uses-cert: stamp GOLD E809-E02D-82A0-BCBD
  () => {
    const previous = otherDigests(DR.limits.approvedEntries);
    const run = afterPublished(makeImage(), ["--released", "Michele"],
      { approved: previous, released: [previous.at(-1), previous[0]] });
    assert.strictEqual(run.status, 0, run.errors);
    assert.deepStrictEqual(JSON.parse(run.text).released,
      [digestOf(makeImage()), previous[0]]);
  });

test("--trial writes the published manifest with the new digest first",
  // uses-cert: stamp GOLD 593C-2FB5-4B04-4BF2
  () => {
    const image = makeImage();
    const run = afterPublished(image, ["--trial"]);
    assert.strictEqual(run.status, 0, run.errors);
    assert.strictEqual(run.text, null);
    assert.deepStrictEqual(JSON.parse(run.trial), {
      ...JSON.parse(publishedText()),
      approved: [digestOf(image), digestOf(older)] });
  });

// uses-cert: stamp GOLD ACC1-2468-BE2D-72B8
test("a trial needs --previous, releases nothing and adds a new image", () => {
  refused(release(makeImage(), { extra: ["--trial"] }), /--previous/);
  refused(afterPublished(makeImage(), ["--trial", "--released", "M"]),
    /--released/);
  refused(afterPublished(makeImage(), ["--trial"],
    { approved: [digestOf(makeImage())], released: [] }), /già/);
});

// uses-cert: stamp GOLD 5025-712C-1E28-D912
test("the published manifest is kept, ready to withdraw", () => {
  for (const extra of [[], ["--trial"]]) {
    const run = afterPublished(makeImage(), extra);
    assert.strictEqual(run.withdrawal, publishedText());
    assert.match(run.out, new RegExp(sha(Buffer.from(publishedText()))));
  }
});

// uses-cert: stamp GOLD 7587-B4FF-2A7A-A3A1
test("a manifest above the limit of the tool is refused", () => {
  refused(release(makeImage(),
    { notes: "n".repeat(DR.limits.manifestToolBytes) }),
  new RegExp(String(DR.limits.manifestToolBytes)));
});

// The notes that make the manifest exactly the given number of bytes.
// uses-cert: stamp GOLD F5C3-A242-2EBD-B153
function notesFilling(bytes) {
  const shortest = release(makeImage(), { notes: "n" });
  assert.strictEqual(shortest.status, 0, shortest.errors);
  const length = bytes - Buffer.byteLength(shortest.text) + 1;
  return "n".repeat(length);
}

// uses-cert: stamp GOLD EF14-A9DF-14CF-A042
test("a manifest of exactly the limit of the tool is written", () => {
  const limit = DR.limits.manifestToolBytes;
  const run = release(makeImage(), { notes: notesFilling(limit) });
  assert.strictEqual(run.status, 0, run.errors);
  assert.strictEqual(Buffer.byteLength(run.text), limit);
});

// uses-cert: stamp GOLD 3A7E-5B03-744C-97BD
test("a manifest one byte above the limit of the tool is refused", () => {
  const limit = DR.limits.manifestToolBytes;
  refused(release(makeImage(), { notes: notesFilling(limit + 1) }),
    new RegExp(String(limit)));
});

// uses-cert: stamp GOLD 663A-E66B-0F3C-FEC9
test("a trial drops a released digest that leaves approved", () => {
  const previous = otherDigests(DR.limits.approvedEntries);
  const kept = afterPublished(makeImage(), ["--trial"],
    { approved: previous, released: [previous.at(-1), previous[0]] });
  assert.deepStrictEqual(JSON.parse(kept.trial).released, [previous[0]]);
  const none = JSON.parse(afterPublished(makeImage(), ["--trial"],
    { approved: previous, released: [previous.at(-1)] }).trial);
  assert.strictEqual(none.released, undefined);
  assert.strictEqual(none.released_by, undefined);
});

// Runs the tool with --notes-file on the given text, written as name.
// uses-cert: stamp GOLD D0DA-9CDA-A443-B8AD
const withNotes = (bytes, name = "note-v1.3.0.txt") => release(makeImage(), {
  files: { [name]: bytes }, extra: ["--notes-file", `@${name}`] });

// uses-cert: stamp GOLD C4DB-D252-3972-E78D
test("--notes-file names the whole notes and their sha", () => {
  const notes = Buffer.from("Tutte le note.\nàèìòù");
  const run = withNotes(notes);
  assert.strictEqual(run.status, 0, run.errors);
  const manifest = JSON.parse(run.text);
  assert.strictEqual(manifest.notes, "Più stabile.");
  assert.strictEqual(manifest.notes_url, `${base}note-v1.3.0.txt`);
  assert.strictEqual(manifest.notes_sha256, sha(notes));
});

// uses-cert: stamp GOLD E431-D829-1A34-FDCF
test("notes too large, not UTF-8 or in another folder are refused", () => {
  refused(withNotes(Buffer.alloc(DR.limits.notesFileBytes + 1, 0x6e)),
    /note/);
  refused(withNotes(Buffer.from([0xc3, 0x28])), /UTF-8/);
  refused(withNotes(Buffer.from("x"), "altra/note.txt"), /cartella/);
  refused(afterPublished(makeImage(), ["--trial", "--notes-file", "x"]),
    /--trial/);
});

// The limits the tool and the page check are those of the radio's parser.
// uses-cert: stamp GOLD 994D-5244-5E51-5227
test("the limits are those of release_constants.hpp", () => {
  const header = fs.readFileSync(path.join(__dirname,
    "../../components/net_api/include/api/release_constants.hpp"), "utf8");
  // uses-cert: stamp GOLD 2B12-2FAA-62D8-DBDC
  const value = (name) => Number(new RegExp(
    `${name}(?:\\{|\\s*=\\s*)(\\d+)`).exec(header)[1]);
  assert.strictEqual(DR.limits.approvedEntries, value("kMaxApprovedImages"));
  assert.strictEqual(DR.limits.manifestBytes, value("kManifestMaxBytes"));
  assert.ok(DR.limits.manifestToolBytes < DR.limits.manifestBytes);
});
