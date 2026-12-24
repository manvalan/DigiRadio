// uses-cert: stamp-file GOLD 5A87-9AF4-4914-D104
// What the page checks in a downloaded image before the radio gets it.
// The structure of the image is read by DR.image.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // uses-cert: stamp GOLD F308-080E-2126-6EC5
  const fail = (message) => {
    throw new DR.UpdateError(message);
  };

  // uses-cert: stamp GOLD DDBC-4036-F7F3-E354
  function checkShape(image, manifest) {
    if (image.length !== manifest.size ||
        image.length > DR.limits.imageBytes) {
      fail("Il file scaricato ha una dimensione sbagliata.");
    }
    if (!DR.image.isApp(image)) {
      fail("Il file scaricato non è un firmware.");
    }
  }

  // uses-cert: stamp GOLD 9A4C-A0D8-B543-9CD4
  function checkIdentity(image, manifest) {
    if (DR.image.project(image) !== DR.config.project) {
      fail("Il file scaricato non è per questa radio.");
    }
    if (DR.image.version(image) !== manifest.version) {
      fail("La versione del file non è quella annunciata dal sito.");
    }
  }

  // uses-cert: stamp GOLD 218F-07A8-CB03-4319
  function checkFile(image, manifest) {
    if (DR.sha256Hex(image) !== manifest.sha256) {
      fail("Il file scaricato è rovinato (impronta diversa).");
    }
  }

  // The appended digest of an image that may be installed: not the one that
  // runs, and one the manifest approves.
  // uses-cert: stamp GOLD 374D-A1C4-3772-1E6F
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
  // uses-cert: stamp GOLD B1E5-28C8-D244-D1E1
  DR.checkImage = (image, manifest, running) => {
    checkShape(image, manifest);
    checkIdentity(image, manifest);
    checkFile(image, manifest);
    return checkDigest(image, manifest, running);
  };
}
