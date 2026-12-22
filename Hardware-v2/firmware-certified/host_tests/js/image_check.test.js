// uses-cert: stamp-file GOLD C131-C794-0901-F342
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const DR = require("./load.js")();
const { sha, seal, digestOf, makeImage, makeManifest } =
  require("./fixtures.js");

const running = { version: "v1.2.0", sha256: "0".repeat(64) };
// uses-cert: stamp GOLD C850-2290-DCC0-948D
const check = (image, manifest, now = running) =>
  DR.checkImage(image, manifest, now);
// uses-cert: stamp GOLD EF01-512C-8F8C-AEB8
const refuses = (image, manifest, pattern, now = running) =>
  // uses-cert: stamp GOLD FFB8-E640-7FB8-B394
  assert.throws(() => check(image, manifest, now),
    // uses-cert: stamp GOLD 3C6E-EBB4-C112-02BB
    (error) => error instanceof DR.UpdateError &&
      pattern.test(error.message), String(pattern));

// uses-cert: stamp GOLD 833C-1839-198C-E6E9
test("a good image is accepted", () => {
  const image = makeImage();
  check(image, makeManifest(image));
});

// uses-cert: stamp GOLD 8D6D-B3AD-299F-0FFF
test("wrong first byte", () => {
  const image = makeImage();
  image[0] = 0xea;
  refuses(image, makeManifest(image), /non è un firmware/);
});

// uses-cert: stamp GOLD F1E7-D7FE-357B-066C
test("wrong app descriptor magic", () => {
  const image = makeImage();
  image[32] = 0;
  refuses(image, makeManifest(image), /non è un firmware/);
});

// uses-cert: stamp GOLD 1725-741D-E3C9-AC84
test("too short to hold a descriptor", () => {
  const image = makeImage().subarray(0, 100);
  refuses(image, makeManifest(image), /non è un firmware/);
});

// uses-cert: stamp GOLD 04E6-BE9B-B8C5-7692
test("another project", () => {
  // uses-cert: stamp GOLD E414-3901-8236-5503
  ["digiradio_v2", "digiradio", "digiradio_certified2"].forEach((project) => {
    const image = makeImage({ project });
    refuses(image, makeManifest(image), /non è per questa radio/);
  });
});

// uses-cert: stamp GOLD 859B-3A95-E59C-8718
test("version in the image differs from the manifest", () => {
  const image = makeImage({ version: "v1.4.0" });
  refuses(image, makeManifest(image), /versione del file/);
});

// uses-cert: stamp GOLD DC04-C99D-22E1-C8B3
test("wrong size", () => {
  const image = makeImage();
  refuses(image, makeManifest(image, { size: image.length + 1 }),
    /dimensione/);
});

// uses-cert: stamp GOLD D79D-78E3-1533-0F09
test("larger than 4 MiB even with a matching manifest", () => {
  const image = makeImage({ size: 4 * 1024 * 1024 + 1 });
  refuses(image, makeManifest(image), /dimensione/);
});

// uses-cert: stamp GOLD 4F71-E63F-90D4-4A97
test("wrong sha256", () => {
  const image = makeImage();
  const manifest = makeManifest(image);
  image[image.length - 1] ^= 1;
  refuses(image, manifest, /rovinato/);
});

// uses-cert: stamp GOLD F60B-2DEF-6B3E-9FA8
test("the running image, by the digest appended to it", () => {
  const image = makeImage();
  refuses(image, makeManifest(image), /già installata/,
    { ...running, sha256: digestOf(image) });
});

// uses-cert: stamp GOLD F439-8058-600B-0F40
test("a valid layout is accepted and gives the appended digest", () => {
  const image = makeImage();
  assert.strictEqual(check(image, makeManifest(image)),
    sha(image.subarray(0, image.length - 32)));
});

// The file digest of the manifest is the one of the damaged file: only the
// structure and the appended digest are left to refuse it.
// uses-cert: stamp GOLD 316E-551D-6B28-02DB
test("a corrupted byte does not match the appended digest", () => {
  const image = makeImage();
  image[1000] ^= 1;
  refuses(image, makeManifest(image), /impronta dell'immagine non/);
});

// uses-cert: stamp GOLD 4C7C-6D39-568C-2DC6
test("data after the appended digest", () => {
  const whole = makeImage();
  const image = new Uint8Array(whole.length + 16);
  image.set(whole);
  refuses(image, makeManifest(image, { approved: [digestOf(whole)] }),
    /altri dati/);
});

// uses-cert: stamp GOLD 8ECE-E9A0-D203-507D
test("an image without hash_appended", () => {
  const image = makeImage();
  image[23] = 0;
  refuses(seal(image), makeManifest(image), /non ha l'impronta/);
});

// uses-cert: stamp GOLD C9A8-8D1C-AEE0-04A7
test("segments that do not fit in the file", () => {
  for (const [at, value] of [[1, 0], [1, 17], [1, 16], [31, 0xff]]) {
    const image = makeImage();
    image[at] = value;
    refuses(seal(image), makeManifest(image), /struttura/);
  }
});

// uses-cert: stamp GOLD 5404-6421-E27A-ACE1
test("an image that is not in the approved list", () => {
  const image = makeImage();
  for (const approved of [[], ["0".repeat(64)], [sha(image)]]) {
    refuses(image, makeManifest(image, { approved }),
      /questa versione non è approvata/);
  }
});
