// uses-cert: stamp-file GOLD D297-6746-A758-0BBA
// The Outputs sheet: the mixer of GET /api/audio/mixer (feature "mixer"),
// and the power of the optical output of GET /api/audio/output/toslink
// (feature "outputs"). Pure functions over their JSON.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const TEXT = DR.sheetText;
  const WORDS = DR.radioWords;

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

  // The two choices of the optical output, the one it has pressed; none
  // when its power was not read, so that no switch is drawn.
  // uses-cert: stamp GOLD C2CE-9D56-5034-9C66
  DR.toslinkChoices = (output) => {
    const power = output && output.power;
    if (power !== WORDS.on && power !== WORDS.off) {
      return [];
    }
    return [
      { power: WORDS.on, name: TEXT.toslinkOn, pressed: power === WORDS.on },
      { power: WORDS.off, name: TEXT.toslinkOff,
        pressed: power === WORDS.off },
    ];
  };

  // The body of PUT /api/audio/output/toslink that switches it: the power
  // alone, so that correction and delay stay as they are.
  // uses-cert: stamp GOLD F5F2-3E78-D5FC-0C0C
  DR.toslinkPowerBody = (power) => ({ power });
}
