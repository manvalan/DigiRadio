// uses-cert: stamp-file GOLD 2B78-41CE-6932-2187
// What the page checks in a downloaded image before the radio gets it.
// The structure of the image is read by DR.image.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // uses-cert: stamp GOLD B95D-849B-4E61-54CF
  const fail = (message) => {
    throw new DR.UpdateError(message);
  };

  // uses-cert: stamp GOLD DF09-CFB3-2738-C998
  function checkShape(image, manifest) {
    if (image.length !== manifest.size ||
        image.length > DR.limits.imageBytes) {
      fail("Il file scaricato ha una dimensione sbagliata.");
    }
    if (!DR.image.isApp(image)) {
      fail("Il file scaricato non è un firmware.");
    }
  }

  // uses-cert: stamp GOLD FF31-CCE8-B885-BEB5
  function checkIdentity(image, manifest) {
    if (DR.image.project(image) !== DR.config.project) {
      fail("Il file scaricato non è per questa radio.");
    }
    if (DR.image.version(image) !== manifest.version) {
      fail("La versione del file non è quella annunciata dal sito.");
    }
  }

  // uses-cert: stamp GOLD DD8C-5B30-C035-B351
  function checkFile(image, manifest) {
    if (DR.sha256Hex(image) !== manifest.sha256) {
      fail("Il file scaricato è rovinato (impronta diversa).");
    }
  }

  // The appended digest of an image that may be installed: not the one that
  // runs, and one the manifest approves.
  // uses-cert: stamp GOLD 4A17-C072-42F9-B7B6
  function checkDigest(image, manifest, running) {
    const digest = DR.image.appendedDigest(image);
    if (String(running.sha256).toLowerCase() === digest) {
      fail("Questa versione è già installata nella radio.");
    }
    if (!manifest.approved.includes(digest)) {
      fail("Non installo: questa versione non è approvata.");
    }
    return digest;
  }

  // Throws an UpdateError on the first check that fails, else gives the
  // image's appended digest.
  // uses-cert: stamp GOLD 965D-6988-07EE-26CE
  DR.checkImage = (image, manifest, running) => {
    checkShape(image, manifest);
    checkIdentity(image, manifest);
    checkFile(image, manifest);
    return checkDigest(image, manifest, running);
  };
}
