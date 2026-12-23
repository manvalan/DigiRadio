// uses-cert: stamp-file GOLD EC27-5B18-6D68-EA64
// The page's error type and the small text helpers.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // A message for the person, in Italian.
  DR.UpdateError = class extends Error {};

  const hexRadix = "0123456789abcdef".length;

  // Every value of `values` as `digits` lowercase hex digits, joined.
  // uses-cert: stamp GOLD 4430-C1AA-45ED-2962
  DR.toHex = (values, digits) => Array.from(values,
    // uses-cert: stamp GOLD EE0D-201E-3C56-4EFE
    (value) => value.toString(hexRadix).padStart(digits, "0")).join("");

  // The value, or null when the bytes are not UTF-8 JSON.
  // uses-cert: stamp GOLD 0FE4-4663-863C-A617
  DR.parseJson = (bytes) => {
    try {
      return JSON.parse(new TextDecoder("utf-8", { fatal: true })
        .decode(bytes));
    } catch (error) {
      return null;
    }
  };
}
