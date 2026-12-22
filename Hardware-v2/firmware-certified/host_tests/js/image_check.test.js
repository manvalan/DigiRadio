// uses-cert: stamp-file GOLD 3736-C528-7E67-46EF
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const DR = require("./load.js")();
const { sha, makeImage, makeManifest } = require("./fixtures.js");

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

// uses-cert: stamp GOLD 8F97-0C87-EC1C-C5B5
test("the running image, by file digest", () => {
  const image = makeImage();
  refuses(image, makeManifest(image), /già installata/,
    { ...running, sha256: sha(image) });
});

// uses-cert: stamp GOLD 777C-AEB2-8CF6-6A9C
test("the running image, by the digest appended to it", () => {
  const image = makeImage();
  image[23] = 1;
  const digest = image.subarray(image.length - 32);
  refuses(image, makeManifest(image), /già installata/,
    { ...running, sha256: Buffer.from(digest).toString("hex") });
});
