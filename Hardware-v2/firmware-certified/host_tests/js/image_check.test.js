// uses-cert: stamp-file GOLD B3EF-BC3C-E3DB-55C3
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const DR = require("./load.js")();
const { sha, seal, digestOf, makeImage, makeManifest } =
  require("./fixtures.js");

const running = { version: "v1.2.0", sha256: "0".repeat(64) };
// uses-cert: stamp GOLD EBBB-2F93-AC3D-6220
const check = (image, manifest, now = running) =>
  DR.checkImage(image, manifest, now);
// uses-cert: stamp GOLD 547E-FDED-F1C9-0932
const refuses = (image, manifest, pattern, now = running) =>
  // uses-cert: stamp GOLD EF5A-61CA-6497-9CC5
  assert.throws(() => check(image, manifest, now),
    // uses-cert: stamp GOLD 427D-78A8-AF4D-A3A6
    (error) => error instanceof DR.UpdateError &&
      pattern.test(error.message), String(pattern));

// uses-cert: stamp GOLD CC28-8376-483B-3542
test("a good image is accepted", () => {
  const image = makeImage();
  check(image, makeManifest(image));
});

// uses-cert: stamp GOLD CAD7-97C7-7B7C-DA1C
test("wrong first byte", () => {
  const image = makeImage();
  image[0] = 0xea;
  refuses(image, makeManifest(image), /non è un firmware/);
});

// uses-cert: stamp GOLD B1F1-45F0-6B7D-FF56
test("wrong app descriptor magic", () => {
  const image = makeImage();
  image[32] = 0;
  refuses(image, makeManifest(image), /non è un firmware/);
});

// uses-cert: stamp GOLD 3855-8B5B-58A6-D897
test("too short to hold a descriptor", () => {
  const image = makeImage().subarray(0, 100);
  refuses(image, makeManifest(image), /non è un firmware/);
});

// uses-cert: stamp GOLD 0300-6E60-BBF0-04D1
test("another project", () => {
  // uses-cert: stamp GOLD D0AE-E059-5BF3-4BA7
  ["digiradio_v2", "digiradio", "digiradio_certified2"].forEach((project) => {
    const image = makeImage({ project });
    refuses(image, makeManifest(image), /non è per questa radio/);
  });
});

// uses-cert: stamp GOLD 136A-27D6-E0E0-C974
test("version in the image differs from the manifest", () => {
  const image = makeImage({ version: "v1.4.0" });
  refuses(image, makeManifest(image), /versione del file/);
});

// uses-cert: stamp GOLD 9906-5639-32D8-2F59
test("wrong size", () => {
  const image = makeImage();
  refuses(image, makeManifest(image, { size: image.length + 1 }),
    /dimensione/);
});

// uses-cert: stamp GOLD 83C9-4164-75E1-28B5
test("larger than 4 MiB even with a matching manifest", () => {
  const image = makeImage({ size: 4 * 1024 * 1024 + 1 });
  refuses(image, makeManifest(image), /dimensione/);
});

// uses-cert: stamp GOLD 1EE4-004F-3156-F916
test("wrong sha256", () => {
  const image = makeImage();
  const manifest = makeManifest(image);
  image[image.length - 1] ^= 1;
  refuses(image, manifest, /rovinato/);
});

// uses-cert: stamp GOLD ABCF-D86C-5A2E-E936
test("the running image, by the digest appended to it", () => {
  const image = makeImage();
  refuses(image, makeManifest(image), /già installata/,
    { ...running, sha256: digestOf(image) });
});

// uses-cert: stamp GOLD E4F3-1EC0-F35A-404E
test("a valid layout is accepted and gives the appended digest", () => {
  const image = makeImage();
  assert.strictEqual(check(image, makeManifest(image)),
    sha(image.subarray(0, image.length - 32)));
});

// The file digest of the manifest is the one of the damaged file: only the
// structure and the appended digest are left to refuse it.
// uses-cert: stamp GOLD AAB6-A093-8842-EB7F
test("a corrupted byte does not match the appended digest", () => {
  const image = makeImage();
  image[1000] ^= 1;
  refuses(image, makeManifest(image), /impronta dell'immagine non/);
});

// uses-cert: stamp GOLD F6FE-FE67-67C7-3069
test("data after the appended digest", () => {
  const whole = makeImage();
  const image = new Uint8Array(whole.length + 16);
  image.set(whole);
  refuses(image, makeManifest(image, { approved: [digestOf(whole)] }),
    /altri dati/);
});

// uses-cert: stamp GOLD 51A4-CAC9-9962-7017
test("an image without hash_appended", () => {
  const image = makeImage();
  image[23] = 0;
  refuses(seal(image), makeManifest(image), /non ha l'impronta/);
});

// uses-cert: stamp GOLD 97C8-64B6-E958-22B8
test("segments that do not fit in the file", () => {
  for (const [at, value] of [[1, 0], [1, 17], [1, 16], [31, 0xff]]) {
    const image = makeImage();
    image[at] = value;
    refuses(seal(image), makeManifest(image), /struttura/);
  }
});

// uses-cert: stamp GOLD 068D-5A17-CD1B-E2BB
test("an image that is not in the approved list", () => {
  const image = makeImage();
  for (const approved of [[], ["0".repeat(64)], [sha(image)]]) {
    refuses(image, makeManifest(image, { approved }),
      /questa versione non è approvata/);
  }
});
