// uses-cert: stamp-file GOLD 7A44-2358-46E6-A6ED
// Versions are esp_app_desc texts: three numbers, an optional leading "v"
// and an optional "-suffix". Only the three numbers order them.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const shape = /^v?(\d+)\.(\d+)\.(\d+)(-[0-9A-Za-z.+_-]+)?$/;

  // The three numbers, or null when the text is not a version.
  // uses-cert: stamp GOLD 445A-0FE4-F360-BFA5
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
  // uses-cert: stamp GOLD DC85-6391-22E3-2C63
  DR.compareVersions = (left, right) => {
    const a = DR.parseVersion(left);
    const b = DR.parseVersion(right);
    if (!a || !b) {
      return null;
    }
    // uses-cert: stamp GOLD 2D9D-A28B-217F-8BC3
    const at = a.findIndex((part, index) => part !== b[index]);
    return at < 0 ? 0 : Math.sign(a[at] - b[at]);
  };
}
