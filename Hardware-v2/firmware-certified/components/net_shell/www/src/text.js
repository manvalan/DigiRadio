// uses-cert: stamp-file GOLD C9BB-BA9D-D2E0-ADE8
// The page's error type and the small text helpers.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // A message for the person, in Italian.
  DR.UpdateError = class extends Error {};

  const hexRadix = "0123456789abcdef".length;

  // Every value of `values` as `digits` lowercase hex digits, joined.
  // uses-cert: stamp GOLD 3A22-247D-7633-520F
  DR.toHex = (values, digits) => Array.from(values,
    // uses-cert: stamp GOLD 60A8-D0A9-B528-0063
    (value) => value.toString(hexRadix).padStart(digits, "0")).join("");

  // The value, or null when the bytes are not UTF-8 JSON.
  // uses-cert: stamp GOLD 599D-386E-B053-0543
  DR.parseJson = (bytes) => {
    try {
      return JSON.parse(new TextDecoder("utf-8", { fatal: true })
        .decode(bytes));
    } catch (error) {
      return null;
    }
  };
}
