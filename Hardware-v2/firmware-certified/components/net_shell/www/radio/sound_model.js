// uses-cert: stamp-file GOLD EAEF-FE4F-1F1C-D6EC
// The Sound sheet: source and equaliser of the audio profile. Pure
// functions over the JSON of GET /api/audio/profile.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const LIMITS = DR.radioLimits;
  const TEXT = DR.sheetText;

  // "1 kHz" or "400 Hz" for a band centre.
  // uses-cert: stamp GOLD 251A-C7A8-185A-8373
  DR.bandName = (hz) => (hz >= LIMITS.khzPerMhz ?
    `${hz / LIMITS.khzPerMhz} ${TEXT.khz}` : `${hz} ${TEXT.hz}`);

  // The bands the sheet draws: each with its place, name and gain; a
  // locked band is shown but not moved.
  // uses-cert: stamp GOLD CFFF-3DB5-0D16-BF9B
  DR.eqBands = (profile) => ((profile && profile.eq) || [])
    // uses-cert: stamp GOLD 3A4C-7442-D687-6827
    .map((band, index) => ({ index, name: DR.bandName(band.center_hz),
      gain: Number(band.gain_db), locked: band.locked === true }));

  // A gain held within the sheet's range.
  // uses-cert: stamp GOLD 7D28-EAA7-5F2B-86A9
  const clampGain = (db) =>
    Math.min(Math.max(db, LIMITS.eqMinDb), LIMITS.eqMaxDb);

  // A copy of the profile with one band at a new gain.
  // uses-cert: stamp GOLD D334-7692-4CC6-EDCC
  DR.withBandGain = (profile, index, db) => ({ ...profile,
    // uses-cert: stamp GOLD E19F-3FCD-21B0-C0AD
    eq: profile.eq.map((band, at) =>
      (at === index ? { ...band, gain_db: clampGain(db) } : band)) });

  // A copy of the profile listening to another source.
  // uses-cert: stamp GOLD BBCD-0B7E-1886-ABA6
  DR.withSource = (profile, source) => ({ ...profile,
    active_source: source });

  // The sources the sheet offers, in its order.
  // uses-cert: stamp GOLD 5A5D-16E3-B2F7-CFFE
  DR.soundSources = () => Object.keys(TEXT.sources);
}
