// uses-cert: stamp-file GOLD C5C9-805A-F7D5-2C4F
// The structure of an ESP-IDF application image, as the page and the release
// tool read it from a .bin. The offsets are DR.imageLayout.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const printable = /^[\x20-\x7e]+$/;

  // A NUL-terminated printable ASCII text, or null.
  // uses-cert: stamp GOLD 5144-643A-00BE-6108
  function readText(image, at) {
    const field = image.subarray(at, at + DR.imageLayout.textBytes);
    const end = field.indexOf(0);
    const text = end < 0 ? null : String.fromCharCode(...field.slice(0, end));
    return text && printable.test(text) ? text : null;
  }

  // uses-cert: stamp GOLD B6C4-C2B4-4F63-9639
  const fail = (message) => {
    throw new DR.UpdateError(message);
  };

  // uses-cert: stamp GOLD F1D8-C11F-2996-6067
  const viewOf = (image) =>
    new DataView(image.buffer, image.byteOffset, image.byteLength);

  // Where the segment that starts at `at` ends: Infinity when its header is
  // not in the file.
  // uses-cert: stamp GOLD B207-12A9-A739-7544
  function segmentEnd(view, at) {
    const data = at + DR.imageLayout.segmentHeaderBytes;
    return data > view.byteLength ? Infinity :
      data + view.getUint32(at + DR.imageLayout.segmentLengthAt, true);
  }

  // Where the last segment ends, Infinity when they do not fit in the file.
  // uses-cert: stamp GOLD A985-3498-D7AA-FF05
  function segmentsEnd(image) {
    const count = image[DR.imageLayout.segmentCountAt];
    if (count === 0 || count > DR.imageLayout.maxSegments) {
      return Infinity;
    }
    const view = viewOf(image);
    let at = DR.imageLayout.headerBytes;
    for (let i = 0; i < count; i += 1) {
      at = segmentEnd(view, at);
    }
    return at;
  }

  // Where the appended digest starts, as `esptool image_info` finds it. The
  // file must end right after it: anything more, a signature for one, is
  // refused rather than read as the digest.
  // uses-cert: stamp GOLD 25B1-1E30-B0BC-86AE
  function digestStart(image) {
    const end = segmentsEnd(image);
    const align = DR.imageLayout.checksumAlign;
    const at = end + align - end % align;
    const whole = at + DR.imageLayout.digestBytes;
    if (!(whole <= image.length)) {
      fail("La struttura del file scaricato non è quella di un firmware.");
    }
    if (whole !== image.length) {
      fail("Dopo l'impronta dell'immagine ci sono altri dati.");
    }
    return at;
  }

  // The digest ESP-IDF appends to the image, checked against the bytes
  // before it: the one that esp_partition_get_sha256 reports for a running
  // app, and the one an approval names.
  // uses-cert: stamp GOLD FB87-CB9D-EA48-EC88
  function appendedDigest(image) {
    const layout = DR.imageLayout;
    if (image[layout.hashAppendedAt] !== layout.hashAppendedYes) {
      fail("Il file scaricato non ha l'impronta dell'immagine.");
    }
    const at = digestStart(image);
    const stored = DR.toHex(image.subarray(at), 2);
    if (DR.sha256Hex(image.subarray(0, at)) !== stored) {
      fail("L'impronta dell'immagine non corrisponde al suo contenuto.");
    }
    return stored;
  }

  // uses-cert: stamp GOLD 92F4-21D4-B6D2-BAA9
  function isApp(image) {
    const layout = DR.imageLayout;
    if (image.length < layout.descriptorAt + layout.descriptorBytes) {
      return false;
    }
    const view = new DataView(image.buffer, image.byteOffset);
    return image[0] === layout.imageMagic &&
      view.getUint32(layout.descriptorAt, true) === layout.descriptorMagic;
  }

  DR.image = Object.freeze({
    isApp,
    appendedDigest,
    // uses-cert: stamp GOLD 29A0-7ECE-CE9D-2B83
    project: (image) => readText(image, DR.imageLayout.projectAt),
    // uses-cert: stamp GOLD DF2E-2663-DF9E-452A
    version: (image) => readText(image, DR.imageLayout.versionAt),
  });
}
