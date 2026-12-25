// uses-cert: stamp-file GOLD 74BA-C733-1280-ACAA
// The Outputs sheet: the mixer of GET /api/audio/mixer (feature "mixer").
// Pure functions over its JSON.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const TEXT = DR.sheetText;

  // One strip as the sheet draws it.
  // uses-cert: stamp GOLD DAD5-790B-378F-FCEB
  function stripOf(strip, side) {
    return {
      side,
      id: String(strip.id),
      name: TEXT.strips[strip.id] || String(strip.id),
      level: Number(strip.level_db),
      min: Number(strip.min_db),
      max: Number(strip.max_db),
      adjustable: strip.level === "variable",
      mutable: strip.mute !== "unavailable",
      muted: strip.muted === true,
    };
  }

  // The inputs, then the outputs, of the mixer.
  // uses-cert: stamp GOLD 7674-4E88-8E84-1DB8
  DR.mixerStrips = (mixer) => {
    const known = mixer || {};
    // uses-cert: stamp GOLD 6E63-7059-B055-290B
    // uses-cert: stamp GOLD A516-04AB-264A-49B3
    const of = (list, side) => (list || []).map((strip) =>
      stripOf(strip, side));
    return [...of(known.inputs, "inputs"), ...of(known.outputs, "outputs")];
  };

  // The body of PUT /api/audio/mixer that changes one strip: only what it
  // names changes.
  // uses-cert: stamp GOLD D92A-1383-7B81-B278
  DR.mixerChange = (strip, change) => ({
    [strip.side]: [{ id: strip.id, ...change }],
  });
}
