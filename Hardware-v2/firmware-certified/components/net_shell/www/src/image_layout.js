// uses-cert: stamp-file GOLD A4F4-D4F4-765D-8C1E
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
    // uses-cert: stamp GOLD B1B9-D435-B782-9212
    project: (image) => readText(image, DR.imageLayout.projectAt),
    // uses-cert: stamp GOLD 2D96-71AF-67E4-8590
    version: (image) => readText(image, DR.imageLayout.versionAt),
  });
}
