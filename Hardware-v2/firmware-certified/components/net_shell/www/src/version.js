// uses-cert: stamp-file GOLD 7BB7-80EE-1CCD-6293
// Versions are esp_app_desc texts: three numbers, an optional leading "v"
// and an optional "-suffix". Only the three numbers order them.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const shape = /^v?(\d+)\.(\d+)\.(\d+)(-[0-9A-Za-z.+_-]+)?$/;

  // The three numbers, or null when the text is not a version.
  // uses-cert: stamp GOLD B0E0-9F54-2F71-F89F
  DR.parseVersion = (text) => {
    if (typeof text !== "string" ||
        text.length > DR.limits.versionTextLength) {
      return null;
    }
    const match = shape.exec(text);
    // Group 0 is the whole text, the last group the suffix.
    return match && match.slice(1, -1).map(Number);
  };

  // 1 newer, -1 older, 0 equal, null when either is not a version.
  // uses-cert: stamp GOLD 3C26-2516-0998-FC67
  DR.compareVersions = (left, right) => {
    const a = DR.parseVersion(left);
    const b = DR.parseVersion(right);
    if (!a || !b) {
      return null;
    }
    // uses-cert: stamp GOLD 56A8-1135-1356-C60E
    const at = a.findIndex((part, index) => part !== b[index]);
    return at < 0 ? 0 : Math.sign(a[at] - b[at]);
  };
}
