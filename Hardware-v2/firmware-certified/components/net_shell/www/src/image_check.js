// uses-cert: stamp-file GOLD 1FA6-88DC-DB6B-69A9
// What the page checks in a downloaded image before the radio gets it.
// The structure of the image is read by DR.image.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // uses-cert: stamp GOLD B95D-849B-4E61-54CF
  const fail = (message) => {
    throw new DR.UpdateError(message);
  };

  // The digest ESP-IDF appends to the image: the one that
  // esp_partition_get_sha256 reports for a running app.
  // uses-cert: stamp GOLD B56E-300A-145D-8C0B
  function appendedDigest(image) {
    const layout = DR.imageLayout;
    if (image[layout.hashAppendedAt] !== layout.hashAppendedYes) {
      return null;
    }
    return DR.toHex(image.subarray(image.length - layout.digestBytes), 2);
  }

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

  // uses-cert: stamp GOLD BB90-8F50-5334-9D77
  function checkContent(image, manifest, running) {
    const digest = DR.sha256Hex(image);
    if (digest !== manifest.sha256) {
      fail("Il file scaricato è rovinato (impronta diversa).");
    }
    const installed = String(running.sha256).toLowerCase();
    if (installed === digest || installed === appendedDigest(image)) {
      fail("Questa versione è già installata nella radio.");
    }
  }

  // Throws an UpdateError on the first check that fails.
  // uses-cert: stamp GOLD D56A-562E-3977-6155
  DR.checkImage = (image, manifest, running) => {
    checkShape(image, manifest);
    checkIdentity(image, manifest);
    checkContent(image, manifest, running);
  };
}
