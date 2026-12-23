// uses-cert: stamp-file GOLD 4269-0627-BBC1-D91B
// The structure of an ESP-IDF application image, as the page and the release
// tool read it from a .bin. The offsets are DR.imageLayout.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const printable = /^[\x20-\x7e]+$/;

  // A NUL-terminated printable ASCII text, or null.
  // uses-cert: stamp GOLD 2602-2783-59D4-F60F
  function readText(image, at) {
    const field = image.subarray(at, at + DR.imageLayout.textBytes);
    const end = field.indexOf(0);
    const text = end < 0 ? null : String.fromCharCode(...field.slice(0, end));
    return text && printable.test(text) ? text : null;
  }

  // uses-cert: stamp GOLD 19FE-3165-F4B2-8469
  const fail = (message) => {
    throw new DR.UpdateError(message);
  };

  // uses-cert: stamp GOLD DA1B-402F-323F-A1A3
  const viewOf = (image) =>
    new DataView(image.buffer, image.byteOffset, image.byteLength);

  // Where the segment that starts at `at` ends: Infinity when its header is
  // not in the file.
  // uses-cert: stamp GOLD 2959-DB2F-F076-EB64
  function segmentEnd(view, at) {
    const data = at + DR.imageLayout.segmentHeaderBytes;
    return data > view.byteLength ? Infinity :
      data + view.getUint32(at + DR.imageLayout.segmentLengthAt, true);
  }

  // Where the last segment ends, Infinity when they do not fit in the file.
  // uses-cert: stamp GOLD 250F-A46D-F43E-5248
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
  // uses-cert: stamp GOLD 0BB9-A0FA-15CE-3EFD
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
  // uses-cert: stamp GOLD 7AEF-5940-5429-EE01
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

  // uses-cert: stamp GOLD 8821-325A-59D2-9FAF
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
    // uses-cert: stamp GOLD B1B9-D435-B782-9212
    project: (image) => readText(image, DR.imageLayout.projectAt),
    // uses-cert: stamp GOLD 2D96-71AF-67E4-8590
    version: (image) => readText(image, DR.imageLayout.versionAt),
  });
}
