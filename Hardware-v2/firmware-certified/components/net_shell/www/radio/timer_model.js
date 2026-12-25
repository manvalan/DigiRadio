// uses-cert: stamp-file GOLD C674-EF91-B8E8-02EB
// The Timer sheet: the sleep timer of GET /api/system/sleep. Pure
// functions over its JSON.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const LIMITS = DR.radioLimits;
  const TEXT = DR.sheetText;

  // "Si spegne tra 25 min", or "Spento".
  // uses-cert: stamp GOLD 4A3B-5915-F5D8-4319
  DR.sleepText = (sleep) => {
    if (!sleep || sleep.active !== true) {
      return TEXT.sleepOff;
    }
    const minutes = Math.ceil(Number(sleep.seconds_left) /
      LIMITS.secondsPerMinute);
    return `${TEXT.sleepIn} ${minutes} ${TEXT.minutes}`;
  };

  // The lengths the sheet offers, in minutes.
  // uses-cert: stamp GOLD 532F-84FF-AB55-DF59
  DR.sleepChoices = () => [...LIMITS.sleepMinutes];

  // The body of POST /api/system/sleep; 0 cancels.
  // uses-cert: stamp GOLD 49D6-89A1-983A-ADF5
  DR.sleepBody = (minutes) => ({ minutes });

  // The body that cancels the timer.
  // uses-cert: stamp GOLD 04F1-ACE7-ECE8-5297
  DR.sleepCancelBody = () => DR.sleepBody(LIMITS.sleepOff);
}
