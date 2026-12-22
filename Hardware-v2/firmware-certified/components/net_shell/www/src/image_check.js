// uses-cert: stamp-file GOLD B7BA-68FB-B234-EAA7
// What the page checks in a downloaded image before the radio gets it.
// The layout of the image is DR.imageLayout.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const printable = /^[\x20-\x7e]+$/;

  // uses-cert: stamp GOLD B95D-849B-4E61-54CF
  const fail = (message) => {
    throw new DR.UpdateError(message);
  };

  // A NUL-terminated printable ASCII text, or null.
  // uses-cert: stamp GOLD 52F1-0C96-473E-2648
  function readText(image, at) {
    const field = image.subarray(at, at + DR.imageLayout.textBytes);
    const end = field.indexOf(0);
    const text = end < 0 ? null : String.fromCharCode(...field.slice(0, end));
    return text && printable.test(text) ? text : null;
  }

  // uses-cert: stamp GOLD AACD-5A26-9075-9E93
  function isAppImage(image) {
    const layout = DR.imageLayout;
    if (image.length < layout.descriptorAt + layout.descriptorBytes) {
      return false;
    }
    const view = new DataView(image.buffer, image.byteOffset);
    return image[0] === layout.imageMagic &&
      view.getUint32(layout.descriptorAt, true) === layout.descriptorMagic;
  }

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

  // uses-cert: stamp GOLD 8F37-70DD-8A38-7A8F
  function checkShape(image, manifest) {
    if (image.length !== manifest.size ||
        image.length > DR.limits.imageBytes) {
      fail("Il file scaricato ha una dimensione sbagliata.");
    }
    if (!isAppImage(image)) {
      fail("Il file scaricato non è un firmware.");
    }
  }

  // uses-cert: stamp GOLD F9A2-E9C9-007A-655D
  function checkIdentity(image, manifest) {
    if (readText(image, DR.imageLayout.projectAt) !== DR.config.project) {
      fail("Il file scaricato non è per questa radio.");
    }
    if (readText(image, DR.imageLayout.versionAt) !== manifest.version) {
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
